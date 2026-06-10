#include <stdio.h>
#include "mythread.h"

void* worker(void* arg) {
    char* name = (char*)arg;
    for (int i = 0; i < 5; i++) {
        printf("%s is working (Step %d)\n", name, i);
        for (volatile int j = 0; j < 30000000; j++); 
    }
    return NULL;
}

int main() {
    printf("--- TEST 2: Round Robin Scheduling ---\n");
    mythread_init();

    mythread_create(worker, "A");
    mythread_create(worker, "B");
    mythread_create(worker, "C");

    mythread_join(0, NULL); 
    return 0;
}