# Bounded-Buffer Homework (Processes vs Threads)

This repository contains two C programs implementing the circular bounded-buffer (Producer/Consumer) algorithm for the **Advanced Robot Programming** course.

## Overview
Both programs transfer a large number of random integers (default: **10,000,000 items**) one by one through a circular buffer (default: **1024 ints = 4 KB**, similar to a pipe) and measure the execution time of the producer (Task 1) and the consumer (Task 2).

The synchronization follows the 3-semaphore scheme from the course slides:
- `mutex` (initial value = `1`): protects access to the buffer.
- `empty` (initial value = `buf_size`): blocks the producer when the buffer is full.
- `full` (initial value = `0`): blocks the consumer when the buffer is empty.

## Files
- `processes.c`: Uses two child processes (`fork`) communicating through POSIX shared memory (`shm_open`, `ftruncate`, `mmap`) and process-shared semaphores (`sem_init` with `pshared = 1`).
- `threads.c`: Uses two POSIX threads (`pthread_create`) sharing a buffer in memory with thread-shared semaphores (`sem_init` with `pshared = 0`).

## How to Compile and Run (Linux)

### 1. Processes Version
```bash
gcc processes.c -o processes -lrt -pthread
./processes
```

### 2. Threads Version
```bash
gcc threads.c -o threads -pthread
./threads
```

When you run either program, you can enter custom values for the number of items and the buffer size, or enter `0` to use the default values (`10,000,000` items and `1024` ints = 4 KB).

## Comparison
Both versions use the same circular buffer algorithm and semaphore logic. In general, the **threads** version is slightly faster because threads share the same memory space and have lower creation and context-switching overhead compared to separate processes.
