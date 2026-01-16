#pragma once
#ifndef UR_H
#define UR_H

#include <linux/futex.h>
#include <stdatomic.h>
#include <stdint.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#define SOCKET_PATH "/run/universalrouter.sock"
#define SHM_PATH    "/unirouter.data"

#define REQ_RELOAD_CONFIG 0
#define REQ_DISCONNECT 1
#define REQ_SEND 2

#define STATE_SLEEPING (1 << 0)

struct UniRouterRequest {
  uint8_t requestType;
  uint8_t padding[3];
  union {
    struct {
      uint32_t filenameLength;
      uint32_t errorLength;
      char filename[256];
    } reloadConfig;
    struct {
      uint32_t moduleNameLength;
      uint32_t argumentsLength;
      char moduleName[64];
      char arguments[256];
    } send;
  };
} __attribute__((aligned(64)));

struct UniRouterBuffer {
    struct UniRouterRequest requests[256] __attribute__((aligned(64)));
    atomic_size_t head __attribute__((aligned(64)));
    atomic_size_t tail __attribute__((aligned(64)));
    int futexState __attribute__((aligned(64)));
    char errorBuffer[256] __attribute__((aligned(64)));
} __attribute__((aligned(64)));

static inline long futex(int *uaddr, int futex_op, int val, const struct timespec *timeout, int *uaddr2, int val3) {
    return syscall(SYS_futex, uaddr, futex_op, val, timeout, uaddr2, val3);
}

#endif