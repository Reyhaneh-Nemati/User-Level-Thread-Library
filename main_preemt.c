#include <stdio.h>
#include "mythread.h"

void* greedy(void* arg) {
    printf("thread 1 : I am entering an infinite loop.\n");
    while(1) {
        //printf("thread 1: infinity\n");
    }
    return NULL;
}

void* innocent(void* arg) {
    for(int i=0; i<3; i++) {
        printf("thread2: I am running! Preemption works!\n");
        for (volatile int j = 0; j < 30000000; j++); 
    }
    return NULL;
}

int main() {
    printf("--- TEST 4: Preemption (Timer) ---\n");
    mythread_init();

    int t1 = mythread_create(greedy, NULL);
    int t2 = mythread_create(innocent, NULL);

    mythread_join(t2, NULL);
    printf("Main: Innocent thread finished. Killing process.\n");
    return 0;
}