#include <stdio.h>
#include <stdlib.h>
#include "mythread.h"

void* print_number(void* arg) {
    int* num = (int*)arg;
    printf("Thread running: I received number %d\n", *num);
    int* result = malloc(sizeof(int));
    *result = *num * 2;
    return result; 
}

void* print_number2(void* arg) {
    int* num = (int*)arg;
    printf("Thread running: I received number %d\n", *num);
    int* result = malloc(sizeof(int));
    *result = *num / 2;
    return result; 
}

int main() {
    printf("--- TEST 1: Creation & Arguments ---\n");
    mythread_init();

    int val1 = 10;
    int val2 = 55;

    int t1 = mythread_create(print_number, &val1);
    int t2 = mythread_create(print_number2, &val2);

    void *ret1, *ret2;
    mythread_join(t1, &ret1);
    mythread_join(t2, &ret2);

    printf("Main: Thread %d returned %d\n", t1, *(int*)ret1);
    printf("Main: Thread %d returned %d\n", t2, *(int*)ret2);
    return 0;
}