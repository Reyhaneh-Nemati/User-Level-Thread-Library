#include <stdio.h>
#include "mythread.h"

mythread_mutex_t lockA;
mythread_mutex_t lockB;

void* threadA(void* arg) {
    mythread_mutex_lock(&lockA);
    printf("Thread A: Got Lock A. Waiting...\n");
    mythread_yield(); 
    
    printf("Thread A: Attempting to get Lock B...\n");
    mythread_mutex_lock(&lockB); 
    mythread_mutex_unlock(&lockA);
    return NULL;
}

void* threadB(void* arg) {
    mythread_mutex_lock(&lockB);
    printf("Thread B: Got Lock B. Waiting...\n");
    mythread_yield();
    
    printf("Thread B: Attempting to get Lock A...\n");
    mythread_mutex_lock(&lockA); 
    
    mythread_mutex_unlock(&lockB);
    return NULL;
}

int main() {
    printf("--- TEST 6: Deadlock Detection ---\n");
    mythread_init();
    mythread_mutex_init(&lockA, 1);
    mythread_mutex_init(&lockB, 2);

    int t1 = mythread_create(threadA, NULL);
    int t2 = mythread_create(threadB, NULL);

    mythread_join(t1, NULL);
    mythread_join(t2, NULL);
    
    return 0;
}