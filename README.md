# User-Level Thread Library

A cooperative-and-preemptive **user-level threading library** written in C, built on top of `ucontext`. It implements its own thread control blocks, scheduler, and synchronization primitives entirely in user space — no `pthreads`, no kernel threads — to demonstrate how a threading runtime works under the hood.

---

## Features

- **Thread lifecycle management** — `create`, `join`, `exit`, and `yield`, each thread tracked through its own Thread Control Block (TCB) with `READY` / `RUNNING` / `BLOCKED` / `TERMINATED` states.
- **Preemptive scheduling** — a virtual-time interval timer (`SIGVTALRM`, 50 ms quantum) interrupts running threads, so a thread stuck in an infinite loop can no longer starve the others.
- **Two-level priority scheduling** — separate high- and low-priority ready queues with round-robin ordering inside each level; high-priority threads are always served first.
- **Mutexes with blocking** — `mythread_mutex_t` with owner tracking and a FIFO wait queue. Threads that fail to acquire a lock are blocked and re-queued on release rather than busy-waiting.
- **Critical-section safety** — interrupts are masked around scheduler and queue operations to keep shared runtime state consistent.
- **Execution statistics** — per-thread tick counts and approximate CPU time via `mythread_print_stats()`.

## Public API

```c
void mythread_init(void);

int  mythread_create(void* (*func)(void*), void* arg);
int  mythread_create_priority(void* (*func)(void*), void* arg, int priority);

void mythread_yield(void);
void mythread_join(int tid, void** retval);
void mythread_exit(void* retval);

void mythread_mutex_init(mythread_mutex_t *mutex, int id);
void mythread_mutex_lock(mythread_mutex_t *mutex);
void mythread_mutex_unlock(mythread_mutex_t *mutex);

void mythread_print_stats(void);
```

## Build & Run

The library is `mythread.c` / `mythread.h`. Each `main_*.c` file is a self-contained demo. The `Makefile` builds `main.c` by default:

```bash
make            # builds ./myproject from main.c + mythread.c
./myproject
make clean
```

To run a specific demo, compile it against the library directly:

```bash
gcc -o demo main_mutex.c mythread.c -w
./demo
```

## Demos

| File | Demonstrates |
| --- | --- |
| `main_creation.c`   | Creating threads, passing arguments, and collecting return values via `join` |
| `main_scheduling.c` | Round-robin scheduling across several worker threads |
| `main_priority.c`   | High- vs. low-priority threads competing for the CPU |
| `main_preemt.c`     | Preemption rescuing a thread from a CPU-hogging infinite loop |
| `main_mutex.c`      | Mutual exclusion and blocking/wake-up on a shared lock |
| `main_deadlock.c`   | A classic two-lock deadlock scenario |

## Implementation Notes

Context switching uses `swapcontext`/`makecontext`. The scheduler keeps two ready queues (high/low priority); `dequeue()` drains the high queue before the low one. The preemption timer increments the current thread's tick counter and yields on each `SIGVTALRM`, and interrupts are blocked while the scheduler manipulates queues so a signal can't corrupt them mid-update.

## Requirements

- GCC on a POSIX system (Linux). Relies on `<ucontext.h>` and `setitimer`/`sigaction`.
