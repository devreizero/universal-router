#include <errno.h>      // errno
#include <fcntl.h>      // O_CREAT, O_RDWR
#include <linux/futex.h>
#include <pthread.h>    // pthread_cancel, pthread_create, pthread_join
#include <stddef.h>     // size_t
#include <stdint.h>     // uint32_t, uint64_t
#include <stdio.h>      // printf
#include <stdlib.h>     // exit
#include <string.h>     // strncpy, memset
#include <stdatomic.h>  // atomic_init, atomic_load_explicit, atomic_store_explicit, memory_order_acquire, memory_order_relaxed, memory_order_release
#include <sys/syslog.h> // openlog, syslog, closelog
#include <sys/mman.h>   // mmap, shm_open, shm_unlink
#include <sys/stat.h>   // umask
#include <time.h>
#include <unistd.h>     // unlink, read, close, fork, setsid, chdir
#include <sys/syscall.h>
#include <ur.h>

struct UniRouterBuffer *setupSHM() {
    int fd = shm_open(SHM_PATH, O_CREAT | O_RDWR, 0666);
    if (fd < 0) {
        return NULL;
    }

    ftruncate(fd, sizeof(struct UniRouterBuffer));

    struct UniRouterBuffer *data = mmap(NULL, sizeof(struct UniRouterBuffer), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    atomic_init(&data->head, 0);
    atomic_init(&data->tail, 0);
    __atomic_store_n(&data->futexState, 0, __ATOMIC_RELAXED);

    return data;
}

void waitForClient(struct UniRouterBuffer *data) {
    __atomic_store_n(&data->futexState, 1, __ATOMIC_RELEASE);

    size_t head = atomic_load_explicit(&data->head, memory_order_acquire);
    size_t tail = atomic_load_explicit(&data->tail, memory_order_relaxed);

    if (head != tail) {
        __atomic_store_n(&data->futexState, 0, __ATOMIC_RELAXED);
        return;
    }

    if (futex(&data->futexState, FUTEX_WAIT, 1, NULL, NULL, 0) < 0) {
        if (errno != EAGAIN) {
            syslog(LOG_ERR, "Futex wait error: %d", errno);
        }
    }

    __atomic_store_n(&data->futexState, 0, __ATOMIC_RELEASE);
}

int daemonLoop(struct UniRouterBuffer *data) {
    size_t head, tail;
    while (1) {
        head = atomic_load_explicit(&data->head, memory_order_acquire);
        tail = atomic_load_explicit(&data->tail, memory_order_relaxed);

        if (head == tail) {
            waitForClient(data);
            continue;
        }

        struct UniRouterRequest *req = &data->requests[tail % 256];

        if (req->requestType == REQ_SEND) {
            syslog(LOG_INFO, "Received command %.*s with overrides %.*s\n", req->send.moduleNameLength, req->send.moduleName, req->send.argumentsLength, req->send.arguments);
        }
        
        // logic based on req->requestType

        atomic_store_explicit(&data->tail, tail + 1, memory_order_release);
    }
}

void makeMeDaemon() {
    if (fork() != 0) exit(0);
    setsid();

    if (fork() != 0) exit(0);
    chdir("/");

    umask(0);
    
    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);
}

int main() {
    struct UniRouterBuffer *data = setupSHM();
    if (!data) {
        perror("Failed to open shared memory");
        return EXIT_FAILURE;
    }

    openlog("urd", LOG_PID, LOG_DAEMON);

    makeMeDaemon();
    syslog(LOG_INFO, "Daemon started using futex");

    int ret = daemonLoop(data);

    shm_unlink(SHM_PATH);
    closelog();

    return ret;
}