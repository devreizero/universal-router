# UniversalRouter (`ur`) 🚀

UniversalRouter is a high-performance, ultra-low latency system automation daemon designed for Linux Wayland Compositors (e.g., **Niri**, **Sway**). Built with an **OS-Dev** mindset, it prioritizes cache efficiency, lock-free inter-process communication, and minimal kernel overhead.

---

## ✨ Features & Architecture

* **Futex-Based Sync**: Leverages the `futex` syscall for highly efficient process synchronization. The daemon sleeps until new data arrives, ensuring 0% CPU usage during idle without the latency of standard polling.
* **SHM SPSC Buffer**: Implements a *Single-Producer Single-Consumer* ring buffer over Shared Memory (SHM). Communication happens directly in RAM, bypassing unnecessary kernel context switches.
* **Cache-Line Aggressive**: Data structures are strictly aligned to 64 bytes (`__attribute__((aligned(64)))`) to ensure control variables (`head`, `tail`, `futexState`) reside on separate cache lines, eliminating *false sharing*.
* **Zero-Allocation DSL**: A custom configuration language designed to support nested function calls and dynamic argument overrides with a fast templating engine.
* **Pure C11**: No heavy external dependencies. The entire communication backbone is lightweight, occupying a fixed ~97KB memory segment.

---

## 🏗️ Memory Layout

The memory map is engineered for peak performance and cache isolation:

* **Requests Array**: 256 fixed-size slots (320 bytes each).
* **Atomic Pointers**: `head` and `tail` are isolated to prevent cache contention.
* **Futex State**: Dedicated atomic variable for kernel-level wait/wake signaling.

---

## 🚀 Quick Start

### 1. Build

Build using CMake and Ninja for optimal compilation speed:
```sh
$ cmake -D build -G Ninja ..
$ ninja -C build
```

### 2. DSL Configuration (`ur.conf`)

The DSL supports reusable modules and parameter injection:

```text
notifywaybar(id: int) {
    exec "pkill -SIGRTMIN+{{id}} waybar"
}

volumeup(step: float = 5) {
    exec "wpctl set-volume @DEFAULT_AUDIO_SINK@ {{step}}%+"
    call notifywaybar(8)
}

volumedown(step: float = 5) {
    exec "wpctl set-volume @DEFAULT_AUDIO_SINK@ {{step}}%-"
    call notifywaybar(8)
}
```

### 3. Usage

Start the daemon:

```sh
$ ./daemon/urd
```

Trigger a command with an argument override:

```sh
$ ./ur send volumeup step=10
```

---

## 🛠️ Development Status

The communication backbone is fully implemented:

* `shm_open` + `mmap` for Shared Memory management.
* `stdatomic.h` for thread-safe buffer operations.
* `futex` syscall for low-level process notification.

**Upcoming Milestones:**

* Zero-copy Lexer/Parser based on pointer scanning.
* Execution engine utilizing `posix_spawn` for high-speed process forking.

---

## 📜 License

MIT