#define _GNU_SOURCE  /
#include "mythread.h"
#include <stdio.h>
#include <stdlib.h>
#include <ucontext.h>
#include <signal.h>
#include <sys/time.h>
#include <string.h>

#define STACK_SIZE 64 * 1024
#define QUANTUM_USEC 50000 


typedef enum { READY, RUNNING, BLOCKED, TERMINATED } ThreadStatus;

typedef struct TCB {
    int id;
    ucontext_t context;
    void* (*start_routine)(void*);
    void* arg;
    void* return_value;
    ThreadStatus status;
    
    int priority;          
    long ticks;             
    struct mythread_mutex_t* waiting_for; 
    
    struct TCB* next;       
    struct TCB* all_next;  
} TCB;

TCB* current_thread = NULL;

TCB* high_head = NULL;
TCB* high_tail = NULL;
TCB* low_head = NULL;
TCB* low_tail = NULL;

TCB* all_threads_head = NULL; 
ucontext_t main_context;
int global_thread_id_counter = 0;

void disable_interrupts() {
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGVTALRM);
    sigprocmask(SIG_BLOCK, &mask, NULL);
}

void enable_interrupts() {
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGVTALRM);
    sigprocmask(SIG_UNBLOCK, &mask, NULL);
}

void timer_handler(int signum) {
    if (current_thread != NULL) {
        current_thread->ticks++;
    }
    mythread_yield();
}

void setup_timer() {
    struct sigaction sa;
    struct itimerval timer;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = &timer_handler;
    sigaction(SIGVTALRM, &sa, NULL);
    timer.it_value.tv_sec = 0;
    timer.it_value.tv_usec = QUANTUM_USEC;
    timer.it_interval.tv_sec = 0;
    timer.it_interval.tv_usec = QUANTUM_USEC;
    setitimer(ITIMER_VIRTUAL, &timer, NULL);
}


void enqueue(TCB* thread) {
    TCB** head = (thread->priority == 1) ? &high_head : &low_head;
    TCB** tail = (thread->priority == 1) ? &high_tail : &low_tail;

    thread->next = NULL;
    if (*head == NULL) {
        *head = thread;
        *tail = thread;
    } else {
        (*tail)->next = thread;
        *tail = thread;
    }
}

TCB* dequeue() {
    if (high_head != NULL) {
        TCB* thread = high_head;
        high_head = high_head->next;
        if (high_head == NULL) high_tail = NULL;
        return thread;
    }
    if (low_head != NULL) {
        TCB* thread = low_head;
        low_head = low_head->next;
        if (low_head == NULL) low_tail = NULL;
        return thread;
    }

    return NULL; 
}

TCB* find_thread_by_id(int id) {
    TCB* curr = all_threads_head;
    while (curr != NULL) {
        if (curr->id == id) return curr;
        curr = curr->all_next;
    }
    return NULL;
}

void mythread_print_stats() {
    printf("\n--- Thread Execution Statistics ---\n");
    printf("%-5s %-10s %-10s %-10s\n", "ID", "Priority", "Ticks", "Time (approx)");
    
    TCB* curr = all_threads_head;
    while(curr != NULL) {
        printf("%-5d %-10s %-10ld %ld ms\n", 
               curr->id, 
               (curr->priority == 1 ? "HIGH" : "LOW"), 
               curr->ticks, 
               curr->ticks * 50); 
        curr = curr->all_next;
    }
    printf("-----------------------------------\n");
}


void mythread_init() {
    global_thread_id_counter = 1; 
    setup_timer();
}

void thread_wrapper() {
    enable_interrupts();
    void* result = current_thread->start_routine(current_thread->arg);
    disable_interrupts();
    mythread_exit(result);
}

int create_internal(void* (*func)(void*), void* arg, int priority) {
    disable_interrupts();

    TCB* new_thread = (TCB*)malloc(sizeof(TCB));
    new_thread->id = global_thread_id_counter++;
    new_thread->start_routine = func;
    new_thread->arg = arg;
    new_thread->status = READY;
    new_thread->return_value = NULL;
    
    new_thread->priority = priority;
    new_thread->ticks = 0;
    new_thread->waiting_for = NULL;

    getcontext(&new_thread->context);
    new_thread->context.uc_stack.ss_sp = malloc(STACK_SIZE);
    new_thread->context.uc_stack.ss_size = STACK_SIZE;
    new_thread->context.uc_link = &main_context; 
    makecontext(&new_thread->context, thread_wrapper, 0);

    new_thread->all_next = all_threads_head;
    all_threads_head = new_thread;

    enqueue(new_thread);

    enable_interrupts();
    return new_thread->id;
}

int mythread_create(void* (*func)(void*), void* arg) {
    return create_internal(func, arg, 0); 
}

int mythread_create_priority(void* (*func)(void*), void* arg, int priority) {
    return create_internal(func, arg, priority);
}

void mythread_exit(void* retval) {
    current_thread->return_value = retval;
    current_thread->status = TERMINATED;
    mythread_yield(); 
}

void mythread_yield() {
    disable_interrupts();

    TCB* prev_thread = current_thread;
    
    if (prev_thread != NULL && prev_thread->status != TERMINATED && prev_thread->status != BLOCKED) {
        prev_thread->status = READY;
        enqueue(prev_thread);
    }

    TCB* next_thread = dequeue();
    
    if (next_thread == NULL) {
        enable_interrupts();
        return; 
    }

    current_thread = next_thread;
    current_thread->status = RUNNING;

    if (prev_thread != NULL) {
        swapcontext(&prev_thread->context, &current_thread->context);
    } else {
        swapcontext(&main_context, &current_thread->context);
    }
    
    enable_interrupts();
}

void mythread_join(int tid, void** retval) {
    TCB* target = find_thread_by_id(tid);
    if (target == NULL) return;

    while (target->status != TERMINATED) {
        mythread_yield();
    }

    if (retval != NULL) {
        *retval = target->return_value;
    }
}



void mythread_mutex_init(mythread_mutex_t *mutex, int id) {
    mutex->locked = 0;
    mutex->owner = NULL;
    mutex->wait_head = NULL;
    mutex->wait_tail = NULL;
    mutex->id = id;
}

int check_deadlock(TCB* start, mythread_mutex_t* target_mutex) {
    
    if (target_mutex->owner == NULL) return 0; 
    
    TCB* holder = target_mutex->owner;
    
    while (holder != NULL) {
        if (holder == start) {
            return 1;
        }
        
        if (holder->status == BLOCKED && holder->waiting_for != NULL) {
            holder = holder->waiting_for->owner;
        } else {
            break; 
        }
    }
    return 0;
}

void mythread_mutex_lock(mythread_mutex_t *mutex) {
    disable_interrupts();

    if (mutex->locked == 0) {
        mutex->locked = 1;
        mutex->owner = current_thread;
        enable_interrupts();
        return;
    }

    if (check_deadlock(current_thread, mutex)) {
        printf("\n*** DEADLOCK DETECTED! ***\n");
        printf("Thread %d wants Lock %d, but that would create a cycle.\n", current_thread->id, mutex->id);
        printf("Forcing execution to continue (ignoring lock to prevent freeze).\n\n");
        enable_interrupts();
        return; 
    }

    current_thread->next = NULL; 
    if (mutex->wait_head == NULL) {
        mutex->wait_head = current_thread;
        mutex->wait_tail = current_thread;
    } else {
        mutex->wait_tail->next = current_thread;
        mutex->wait_tail = current_thread;
    }

    current_thread->status = BLOCKED;
    current_thread->waiting_for = mutex; 

    mythread_yield();
    
    current_thread->waiting_for = NULL;
    mutex->owner = current_thread; 
    enable_interrupts();
}

void mythread_mutex_unlock(mythread_mutex_t *mutex) {
    disable_interrupts();

    if (mutex->wait_head == NULL) {
        mutex->locked = 0;
        mutex->owner = NULL;
        enable_interrupts();
        return;
    }

    TCB* next_thread = mutex->wait_head;
    mutex->wait_head = next_thread->next;
    if (mutex->wait_head == NULL) {
        mutex->wait_tail = NULL;
    }

    next_thread->status = READY;
    enqueue(next_thread); 

    mutex->owner = next_thread;

    enable_interrupts();
}