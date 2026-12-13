// Bounded-Buffer (Producer / Consumer) - Threads version
// Uses POSIX threads (pthreads) and semaphores

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>

// Shared global variables between the two threads
int *buf;
int in = 0;
int out = 0;
int buf_size;
int num_items;

sem_t mutex; // locks the buffer
sem_t empty; // counts empty slots
sem_t full;  // counts filled slots

double producer_time = 0.0;
double consumer_time = 0.0;

// Task 1: Producer thread
void *producer(void *arg) {
    (void)arg;
    struct timespec start, end;
    srand(time(NULL));

    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < num_items; i++) {
        int item = rand(); // generate random data

        sem_wait(&empty); // wait if buffer is full
        sem_wait(&mutex); // lock buffer

        // deposit item into circular buffer
        buf[in] = item;
        in = (in + 1) % buf_size;

        sem_post(&mutex); // unlock buffer
        sem_post(&full);  // signal buffer is not empty
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    producer_time = (end.tv_sec - start.tv_sec) +
                    (end.tv_nsec - start.tv_nsec) / 1e9;

    return NULL;
}

// Task 2: Consumer thread
void *consumer(void *arg) {
    (void)arg;
    struct timespec start, end;
    int item;

    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < num_items; i++) {
        sem_wait(&full);  // wait if buffer is empty
        sem_wait(&mutex); // lock buffer

        // retrieve item from circular buffer
        item = buf[out];
        out = (out + 1) % buf_size;

        sem_post(&mutex); // unlock buffer
        sem_post(&empty); // signal buffer is not full
    }

    (void)item; // value is meaningless, avoids unused warning

    clock_gettime(CLOCK_MONOTONIC, &end);
    consumer_time = (end.tv_sec - start.tv_sec) +
                    (end.tv_nsec - start.tv_nsec) / 1e9;

    return NULL;
}

int main() {
    // Simple user interface to set parameters
    printf("=== Bounded Buffer (Threads Version) ===\n");
    printf("Enter number of items (enter 0 for default 10000000): ");
    scanf("%d", &num_items);
    if (num_items <= 0) {
        num_items = 10000000; // 10 million items
    }

    printf("Enter buffer size in ints (enter 0 for default 1024 = 4 KB): ");
    scanf("%d", &buf_size);
    if (buf_size <= 0) {
        buf_size = 1024; // 1024 * 4 bytes = 4096 bytes (4 KB)
    }

    // 1. Allocate circular buffer in memory
    buf = (int *)malloc(buf_size * sizeof(int));

    // 2. Initialize semaphores (0 means shared between threads)
    sem_init(&mutex, 0, 1);
    sem_init(&empty, 0, buf_size);
    sem_init(&full, 0, 0);

    printf("\nRunning with %d items and buffer of %d ints (%d bytes)...\n",
           num_items, buf_size, buf_size * (int)sizeof(int));

    // 3. Create Producer and Consumer threads
    pthread_t t1, t2;
    pthread_create(&t1, NULL, producer, NULL);
    pthread_create(&t2, NULL, consumer, NULL);

    // 4. Wait for both threads to finish
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    // 5. Print execution times
    printf("\n--- Results (Threads) ---\n");
    printf("Producer (Task 1) time: %.4f seconds\n", producer_time);
    printf("Consumer (Task 2) time: %.4f seconds\n", consumer_time);

    // 6. Clean up semaphores and memory
    sem_destroy(&mutex);
    sem_destroy(&empty);
    sem_destroy(&full);
    free(buf);

    return 0;
}
