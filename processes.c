// Bounded-Buffer (Producer / Consumer) - Processes version
// Uses POSIX shared memory and semaphores

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <time.h>

#define MAX_BUFFER 65536
#define SHM_NAME "/my_bounded_buffer"

// Data shared between producer and consumer processes
struct SharedData {
    int buf[MAX_BUFFER];
    int in;
    int out;
    int buf_size;
    int num_items;

    sem_t mutex; // locks the buffer
    sem_t empty; // counts empty slots
    sem_t full;  // counts filled slots

    double producer_time;
    double consumer_time;
};

int main() {
    int num_items;
    int buf_size;

    // Simple user interface to set parameters
    printf("=== Bounded Buffer (Processes Version) ===\n");
    printf("Enter number of items (enter 0 for default 10000000): ");
    scanf("%d", &num_items);
    if (num_items <= 0) {
        num_items = 10000000; // 10 million items
    }

    printf("Enter buffer size in ints (enter 0 for default 1024 = 4 KB): ");
    scanf("%d", &buf_size);
    if (buf_size <= 0 || buf_size > MAX_BUFFER) {
        buf_size = 1024; // 1024 * 4 bytes = 4096 bytes (4 KB)
    }

    // 1. Create and map POSIX shared memory
    int shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    ftruncate(shm_fd, sizeof(struct SharedData));
    struct SharedData *data = mmap(NULL, sizeof(struct SharedData),
                                   PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);

    // 2. Initialize buffer variables
    data->in = 0;
    data->out = 0;
    data->buf_size = buf_size;
    data->num_items = num_items;

    // 3. Initialize semaphores (1 means shared between processes)
    sem_init(&data->mutex, 1, 1);
    sem_init(&data->empty, 1, buf_size);
    sem_init(&data->full, 1, 0);

    printf("\nRunning with %d items and buffer of %d ints (%d bytes)...\n",
           num_items, buf_size, buf_size * (int)sizeof(int));
    fflush(stdout);

    // 4. Create Producer process (Task 1)
    pid_t p1 = fork();
    if (p1 == 0) {
        struct timespec start, end;
        srand(time(NULL));

        clock_gettime(CLOCK_MONOTONIC, &start);

        for (int i = 0; i < data->num_items; i++) {
            int item = rand(); // generate random data

            sem_wait(&data->empty); // wait if buffer is full
            sem_wait(&data->mutex); // lock buffer

            // deposit item into circular buffer
            data->buf[data->in] = item;
            data->in = (data->in + 1) % data->buf_size;

            sem_post(&data->mutex); // unlock buffer
            sem_post(&data->full);  // signal buffer is not empty
        }

        clock_gettime(CLOCK_MONOTONIC, &end);
        data->producer_time = (end.tv_sec - start.tv_sec) +
                              (end.tv_nsec - start.tv_nsec) / 1e9;

        munmap(data, sizeof(struct SharedData));
        exit(0);
    }

    // 5. Create Consumer process (Task 2)
    pid_t p2 = fork();
    if (p2 == 0) {
        struct timespec start, end;
        int item;

        clock_gettime(CLOCK_MONOTONIC, &start);

        for (int i = 0; i < data->num_items; i++) {
            sem_wait(&data->full);  // wait if buffer is empty
            sem_wait(&data->mutex); // lock buffer

            // retrieve item from circular buffer
            item = data->buf[data->out];
            data->out = (data->out + 1) % data->buf_size;

            sem_post(&data->mutex); // unlock buffer
            sem_post(&data->empty); // signal buffer is not full
        }

        (void)item; // value is meaningless, avoids unused warning

        clock_gettime(CLOCK_MONOTONIC, &end);
        data->consumer_time = (end.tv_sec - start.tv_sec) +
                              (end.tv_nsec - start.tv_nsec) / 1e9;

        munmap(data, sizeof(struct SharedData));
        exit(0);
    }

    // 6. Wait for both processes to finish
    waitpid(p1, NULL, 0);
    waitpid(p2, NULL, 0);

    // 7. Print execution times
    printf("\n--- Results (Processes) ---\n");
    printf("Producer (Task 1) time: %.4f seconds\n", data->producer_time);
    printf("Consumer (Task 2) time: %.4f seconds\n", data->consumer_time);

    // 8. Clean up semaphores and shared memory
    sem_destroy(&data->mutex);
    sem_destroy(&data->empty);
    sem_destroy(&data->full);
    munmap(data, sizeof(struct SharedData));
    close(shm_fd);
    shm_unlink(SHM_NAME);

    return 0;
}
