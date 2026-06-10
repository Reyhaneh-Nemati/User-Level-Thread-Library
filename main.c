#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "mythread.h"

mythread_mutex_t lockA;
mythread_mutex_t lockB;

void* thread_A(void* arg) {
    printf("Thread A: Grabbing Lock A...\n");
    mythread_mutex_lock(&lockA);
    

    mythread_yield(); 
    
    printf("Thread A: Trying to grab Lock B (Potential Deadlock!)...\n");
    mythread_mutex_lock(&lockB);
    
    printf("Thread A: Released locks.\n");
    mythread_mutex_unlock(&lockB);
    mythread_mutex_unlock(&lockA);
    return NULL;
}

void* thread_B(void* arg) {
    printf("Thread B: Grabbing Lock B...\n");
    mythread_mutex_lock(&lockB);
    
    mythread_yield();
    
    printf("Thread B: Trying to grab Lock A (Potential Deadlock!)...\n");
    mythread_mutex_lock(&lockA); 
    
    printf("Thread B: Released locks.\n");
    mythread_mutex_unlock(&lockA);
    mythread_mutex_unlock(&lockB);
    return NULL;
}

void* high_prio_task(void* arg) {
    for(int i=0; i<3; i++) {
        printf("!!! HIGH PRIO Thread running (Loop %d)\n", i);
        for(volatile int j=0; j<50000000; j++); 
    }
    return NULL;
}

void* low_prio_task(void* arg) {
    for(int i=0; i<3; i++) {
        printf("... Low Prio Thread running (Loop %d)\n", i);
         for(volatile int j=0; j<50000000; j++); 
    }
    return NULL;
}

int main() {
    mythread_init();
    
    printf("\n=== SCENARIO 1: DEADLOCK DETECTION ===\n");
    mythread_mutex_init(&lockA, 1); 
    mythread_mutex_init(&lockB, 2); 

    int t1 = mythread_create(thread_A, NULL);
    int t2 = mythread_create(thread_B, NULL);

    mythread_join(t1, NULL);
    mythread_join(t2, NULL);

    printf("\n=== SCENARIO 2: PRIORITY SCHEDULING ===\n");
    printf("Creating Low Priority Thread...\n");
    int t_low = mythread_create_priority(low_prio_task, NULL, 0); 
    
    printf("Creating HIGH Priority Thread...\n");
    int t_high = mythread_create_priority(high_prio_task, NULL, 1); 

    mythread_join(t_low, NULL);
    mythread_join(t_high, NULL);

    mythread_print_stats();

    return 0;
}