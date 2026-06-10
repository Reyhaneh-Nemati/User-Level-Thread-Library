#include <stdio.h>
#include "mythread.h"

void burn_cpu(int intensity) {
    for (volatile int i = 0; i < intensity * 1000000; i++);
}

void* high_worker(void* arg) {
    int id = *(int*)arg;
    for (int i = 0; i < 4; i++) {
        printf("!!! [HIGH] Thread %d is working (Round %d)\n", id, i+1);
        burn_cpu(40); 
    }
    printf("!!! [HIGH] Thread %d FINISHED.\n", id);
    return NULL;
}

void* low_worker(void* arg) {
    int id = *(int*)arg;
    for (int i = 0; i < 4; i++) {
        printf("... [LOW ] Thread %d is working (Round %d)\n", id, i+1);
        burn_cpu(40); 
    }
    printf("... [LOW ] Thread %d FINISHED.\n", id);
    return NULL;
}


int main() {
    printf("--- TEST 7: Round Robin INSIDE Priorities & Context Switch ---\n");
    mythread_init();

    int arg1 = 1, arg2 = 2, arg3 = 3, arg4 = 4, arg5 = 5;

    printf("Main: Creating Low Priority Threads...\n");
    int t_low1 = mythread_create_priority(low_worker, &arg3, 0);
    int t_low2 = mythread_create_priority(low_worker, &arg4, 0);
    int t_low3 = mythread_create_priority(low_worker, &arg5, 0);

    printf("Main: Creating High Priority Threads...\n");
    int t_high1 = mythread_create_priority(high_worker, &arg1, 1);
    int t_high2 = mythread_create_priority(high_worker, &arg2, 1);

    mythread_join(t_high1, NULL);
    mythread_join(t_high2, NULL);
    mythread_join(t_low1, NULL);
    mythread_join(t_low2, NULL);
    mythread_join(t_low3, NULL);

    mythread_print_stats();
    return 0;
}