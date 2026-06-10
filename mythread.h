#ifndef MYTHREAD_H
#define MYTHREAD_H

#include <ucontext.h>


int mythread_create(void* (*func)(void*), void* arg);

int mythread_create_priority(void* (*func)(void*), void* arg, int priority);

void mythread_join(int tid, void** retval);
void mythread_exit(void* retval);
void mythread_init();
void mythread_yield();

void mythread_print_stats();

struct TCB; 

typedef struct mythread_mutex_t {
    int locked;             
    struct TCB* owner;      
    struct TCB* wait_head;  
    struct TCB* wait_tail;
    int id;                 
} mythread_mutex_t;

void mythread_mutex_init(mythread_mutex_t *mutex, int id);
void mythread_mutex_lock(mythread_mutex_t *mutex);
void mythread_mutex_unlock(mythread_mutex_t *mutex);

#endif