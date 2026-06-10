#include <stdio.h>
#include "mythread.h"

mythread_mutex_t lock;

void* holder(void* arg) {
    int id = *(int*)arg;
    
    printf("Thread %d (Holder): Grabbing lock.\n", id);
    mythread_mutex_lock(&lock);
    printf("Thread %d (Holder): ACQUIRED lock.\n", id);
    for(int i=0; i<3; i++) {
        printf("Thread %d (Holder): holding... (%d/3)\n", id, i+1);
        mythread_yield();
    }
    
    printf("Thread %d (Holder): Unlocking.\n", id);
    mythread_mutex_unlock(&lock);
    return NULL;
}

void* waiter(void* arg) {
    int id = *(int*)arg; 
    
    printf("Thread %d (Waiter): I want the lock.\n", id);
    mythread_mutex_lock(&lock);
    
    printf("Thread %d (Waiter): I finally got the lock!\n", id);
    mythread_mutex_unlock(&lock);
    return NULL;
}

int main() {
    printf("--- Blocking Mutex with IDs ---\n");
    mythread_init();
    mythread_mutex_init(&lock, 1);

    int id1 = 1; 
    int id2 = 2;

    int t1 = mythread_create(holder, &id1);
    int t2 = mythread_create(waiter, &id2);

    mythread_join(t1, NULL);
    mythread_join(t2, NULL);
    
    return 0;
}