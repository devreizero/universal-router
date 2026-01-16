#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <stdatomic.h>
#include <sys/syscall.h>
#include <linux/futex.h>
#include <ur.h>

#define HELP_MESSAGE                                                        \
    "ur v1.0.0\n"                                                           \
    "\n"                                                                    \
    "usage:\n"                                                              \
    "   ur help                         - This!\n"                          \
    "   ur reload-config                - Reload config\n"                  \
    "   ur send <command> [overrides]   - Send command\n"                   \
    "   alias: ur <command> [overrides]\n"                                  \
    "   alias: ur -- <command> [overrides]\n"                               \
    "\n"                                                                    \
    "example usage:\n"                                                      \
    "   ur volumedown step=5.5\n"

int main(int argc, char *argv[]) {
    if (argc < 2 || strncmp(argv[1], "help", 4) == 0) {
        printf(HELP_MESSAGE);
        return 0;
    }

    // 1. Access SHM
    int fd = shm_open(SHM_PATH, O_RDWR, 0666);
    if (fd < 0) {
        perror("shm_open (Have you enabled urd?)");
        return 1;
    }

    struct UniRouterBuffer *data = mmap(NULL, sizeof(struct UniRouterBuffer), 
                                        PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED) {
        perror("Failed to map memory");
        return 1;
    }

    // 2. Prepare request
    size_t head = atomic_load_explicit(&data->head, memory_order_relaxed);
    struct UniRouterRequest *req = &data->requests[head % 256];
    if (argc >= 3 && strcmp(argv[1], "send") == 0) {
        req->requestType = REQ_SEND;
        strncpy(req->send.moduleName, argv[2], 63);
        req->send.moduleNameLength = strlen(req->send.moduleName);
        
        if (argc > 3) {
            strncpy(req->send.arguments, argv[3], 255);
            req->send.argumentsLength = strlen(req->send.arguments);
        }
    }

    // 3. Update Head (Publish data)
    atomic_store_explicit(&data->head, head + 1, memory_order_release);

    // 4. Wake up daemon if it is sleeping
    if (__atomic_load_n(&data->futexState, __ATOMIC_ACQUIRE) == 1) {
        futex(&data->futexState, FUTEX_WAKE, 1, NULL, NULL, 0);
    }

    return 0;
}