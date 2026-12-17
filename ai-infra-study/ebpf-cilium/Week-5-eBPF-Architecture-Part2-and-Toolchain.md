# Week 5: eBPF Architecture (Part 2) + Toolchain
**Duration:** 8 hours | **Topics:** BPF maps deep dive, ring buffers, Clang/LLVM, libbpf, BTF, CO-RE

## 🎯 Learning Objectives

By the end of this week you will understand:
- Advanced BPF map types and operations
- Ring buffers for data communication
- Clang/LLVM compilation process
- ELF object files
- libbpf library
- BTF and CO-RE (portable eBPF)

---

## 📚 BPF Maps Deep Dive

### 1. How Maps Work (What?)

**Maps** = Shared memory between kernel and user space

**Concept:**
```
Your eBPF Program (kernel)
        ↓ (write data)
    BPF Map
        ↓ (read data)
Your User Program (application)
```

**Key operations:**
```
- bpf_map_lookup_elem()   - read from map
- bpf_map_update_elem()   - write to map
- bpf_map_delete_elem()   - remove entry
- bpf_map_get_next_key()  - iterate
```

---

### 2. Common Map Types (What?)

**BPF_MAP_TYPE_ARRAY:**
```c
struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);
    __type(key, __u32);        // key type
    __type(value, __u64);      // value type
    __uint(max_entries, 10);   // 10 elements
} counter_map SEC(".maps");

// Access: counter_map[0] through counter_map[9]
// Fast because it's just an array
```

**BPF_MAP_TYPE_HASH:**
```c
struct {
    __uint(type, BPF_MAP_TYPE_HASH);
    __type(key, __u32);         // can be any size
    __type(value, __u64);       // can be any size
    __uint(max_entries, 100);   // up to 100 entries
} connection_map SEC(".maps");

// Access: connection_map[pid] = value
// Slower than ARRAY but flexible
```

**BPF_MAP_TYPE_RINGBUF:**
```c
struct {
    __uint(type, BPF_MAP_TYPE_RINGBUF);
    __uint(max_entries, 256 * 1024);  // 256KB ringbuffer
} events_rb SEC(".maps");

// kernel sends events, user reads
// Good for high-volume data
```

**BPF_MAP_TYPE_PERF_ARRAY:**
```
Similar to RINGBUF but older
One ring buffer per CPU
Used for performance monitoring
```

---

### 3. Ring Buffers (What?)

**Ring buffer** = circular buffer for event streaming

**Concept:**
```
Memory: [0][1][2][3][4][5]... (circular, end wraps to start)

Kernel writes:
  Write events at current position
  Advances write pointer
  When reaches end, wraps around to start

User reads:
  Reads from read pointer
  Advances read pointer
  Waits if no data available
```

**Advantages:**
- One copy per CPU (no cross-CPU overhead)
- Backpressure (stops kernel if user can't keep up)
- Events preserved until read

---

## 🔧 Hands-On Labs

### Lab 5.1: Create Map and Read from User Space

**Goal:** Load an eBPF program and read its map from user space.

This first exercise loads the XDP program but does **not** attach it to a
network interface. The array starts at zero, and its packet counter will
remain zero. Attaching an XDP program is covered in the later XDP labs.

On Ubuntu, install the compiler and development headers if needed:

```bash
sudo apt update
sudo apt install -y clang llvm gcc libc6-dev libbpf-dev linux-libc-dev
```

These commands install packages; ask your administrator first on a managed machine.

**Setup:** If you already created these files, the commands below overwrite
them with the corrected versions. Save any changes you want to keep first.

```bash
mkdir -p ~/ebpf-work
cd ~/ebpf-work

# Create eBPF program
cat > counter.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);
    __uint(max_entries, 10);
    __type(key, __u32);
    __type(value, __u64);
} packet_count SEC(".maps");

SEC("xdp")
int count_packets(struct xdp_md *ctx) {
    __u32 key = 0;
    __u64 *count = bpf_map_lookup_elem(&packet_count, &key);
    if (count) {
        __sync_fetch_and_add(count, 1);  // Increment
    }
    return XDP_PASS;  // Let packet through
}

char LICENSE[] SEC("license") = "GPL";
EOF

# Create user space program
cat > counter_user.c << 'EOF'
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <bpf/libbpf.h>
#include <bpf/bpf.h>

int main(void) {
    int result = 1;

    // Open the eBPF object file
    struct bpf_object *obj = bpf_object__open("counter.bpf.o");
    if (!obj) {
        perror("bpf_object__open");
        return 1;
    }
    // Older libbpf versions may return an error pointer rather than NULL.
    long open_error = libbpf_get_error(obj);
    if (open_error) {
        fprintf(stderr, "bpf_object__open: %s\n", strerror((int)-open_error));
        return 1;
    }

    // Load into kernel
    int err = bpf_object__load(obj);
    if (err) {
        fprintf(stderr, "bpf_object__load: %s\n", strerror(-err));
        goto cleanup;
    }

    // Get the map file descriptor
    struct bpf_map *map = bpf_object__find_map_by_name(obj, "packet_count");
    if (!map) {
        fprintf(stderr, "Map packet_count not found\n");
        goto cleanup;
    }
    int map_fd = bpf_map__fd(map);
    if (map_fd < 0) {
        fprintf(stderr, "bpf_map__fd: %s\n", strerror(-map_fd));
        goto cleanup;
    }

    // Read from map
    __u32 key = 0;
    __u64 count = 0;
    
    for (int i = 0; i < 5; i++) {
        if (bpf_map_lookup_elem(map_fd, &key, &count) != 0) {
            perror("bpf_map_lookup_elem");
            goto cleanup;
        }
        printf("Packet count: %llu\n", (unsigned long long)count);
        sleep(1);
    }

    result = 0;
cleanup:
    bpf_object__close(obj);
    return result;
}
EOF
```

**Compile and run on Ubuntu:**
```bash
# Compile kernel part with BTF metadata and the Ubuntu multiarch header path
clang -O2 -g -target bpf -I/usr/include/$(gcc -print-multiarch) \
  -c counter.bpf.c -o counter.bpf.o
```

Only continue if compilation succeeds. Check that the object exists:

```bash
ls -l counter.bpf.o
```

```bash
# Compile user part
gcc -o counter_user counter_user.c -lbpf
```
Only run the program if both compilation commands succeeded:
```bash
# Run from ~/ebpf-work (needs privileges)
sudo ./counter_user
```

Expected output: `Packet count: 0` five times, about one second apart.
The map uses key `0`; the loop repeats five times to read that entry.

**Troubleshooting:**
- `asm/types.h` not found: check that `gcc -print-multiarch` returns a directory name and `linux-libc-dev` is installed. The `-I` option above includes Ubuntu's architecture-specific headers.
- `failed to open counter.bpf.o`: the first compile failed, or you are not running from `~/ebpf-work`. Fix the compile error before running; an old object file may remain from a previous successful build.
- A load error with `Operation not permitted` or an unsupported feature means the kernel or environment may not permit this BPF program. WSL2 capabilities vary; a full Ubuntu VM is an alternative. Do not ignore the error.

---

### Lab 5.2: Use Ring Buffer for Events

**Goal:** Send process execution events from the kernel to user space.

This lab uses the packages installed in Lab 5.1. On Ubuntu, if they are
missing, install them with:

```bash
sudo apt update
sudo apt install -y clang llvm gcc libc6-dev libbpf-dev linux-libc-dev
```

The following commands replace any existing `events.bpf.c` and
`events_user.c` in `~/ebpf-work`. Save your changes first if needed.

**Create program:**
```bash
mkdir -p ~/ebpf-work
cd ~/ebpf-work

cat > events.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

struct event {
    __u32 pid;
    char comm[16];
};

struct {
    __uint(type, BPF_MAP_TYPE_RINGBUF);
    __uint(max_entries, 256 * 1024);
} events SEC(".maps");

SEC("tracepoint/sched/sched_process_exec")
int trace_exec(void *ctx) {
    struct event *e = bpf_ringbuf_reserve(&events, sizeof(*e), 0);
    if (!e)
        return 0;

    // Fill with data
    e->pid = bpf_get_current_pid_tgid() >> 32;
    bpf_get_current_comm(&e->comm, sizeof(e->comm));

    bpf_ringbuf_submit(e, 0);
    return 0;
}

char LICENSE[] SEC("license") = "GPL";
EOF

# Compile for eBPF, including BTF and Ubuntu's architecture-specific headers
clang -O2 -g -target bpf -I/usr/include/$(gcc -print-multiarch) \
  -c events.bpf.c -o events.bpf.o
```

**Only continue if compilation succeeds.** The `-I` option helps Clang find
`asm/types.h` on Ubuntu; `-g` includes BTF metadata for the map definition.
If the compile fails, an older `events.bpf.o` might still exist; do not use it.

**Create the user-space reader:**
```bash
cat > events_user.c << 'EOF'
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <bpf/libbpf.h>
#include <bpf/bpf.h>

struct event {
    __u32 pid;
    char comm[16];
};

static volatile sig_atomic_t stopping;

static void stop(int signal_number) {
    (void)signal_number;
    stopping = 1;
}

static int handle_event(void *ctx, void *data, size_t size) {
    (void)ctx;
    if (size < sizeof(struct event)) {
        fprintf(stderr, "Event is too small: %zu bytes\n", size);
        return -EINVAL;
    }

    const struct event *event = data;
    printf("PID: %u, command: %.16s\n", event->pid, event->comm);
    return 0;
}

static long pointer_error(const void *pointer) {
    if (!pointer)
        return errno ? -errno : -EINVAL;
    return libbpf_get_error(pointer);
}

int main(void) {
    int result = 1;
    long err;
    struct ring_buffer *rb = NULL;
    struct bpf_link *link = NULL;

    struct bpf_object *obj = bpf_object__open("events.bpf.o");
    err = pointer_error(obj);
    if (err) {
        fprintf(stderr, "Opening events.bpf.o failed: %s\n", strerror((int)-err));
        return 1;
    }

    err = bpf_object__load(obj);
    if (err) {
        fprintf(stderr, "Loading eBPF object failed: %s\n", strerror((int)-err));
        goto cleanup;
    }

    struct bpf_map *rb_map = bpf_object__find_map_by_name(obj, "events");
    if (!rb_map) {
        fprintf(stderr, "Map 'events' not found\n");
        goto cleanup;
    }
    int rb_fd = bpf_map__fd(rb_map);
    if (rb_fd < 0) {
        fprintf(stderr, "Getting map descriptor failed: %s\n", strerror(-rb_fd));
        goto cleanup;
    }

    rb = ring_buffer__new(rb_fd, handle_event, NULL, NULL);
    err = pointer_error(rb);
    if (err) {
        fprintf(stderr, "Creating ring buffer reader failed: %s\n", strerror((int)-err));
        rb = NULL;
        goto cleanup;
    }

    struct bpf_program *program = bpf_object__find_program_by_name(obj, "trace_exec");
    if (!program) {
        fprintf(stderr, "Program 'trace_exec' not found\n");
        goto cleanup;
    }

    link = bpf_program__attach_tracepoint(program, "sched", "sched_process_exec");
    err = pointer_error(link);
    if (err) {
        fprintf(stderr, "Attaching tracepoint failed: %s\n", strerror((int)-err));
        link = NULL;
        goto cleanup;
    }

    if (signal(SIGINT, stop) == SIG_ERR || signal(SIGTERM, stop) == SIG_ERR) {
        perror("signal");
        goto cleanup;
    }

    printf("Listening for process executions. Press Ctrl+C to stop.\n");
    while (!stopping) {
        int polled = ring_buffer__poll(rb, 100);
        if (polled == -EINTR && stopping)
            break;
        if (polled < 0) {
            fprintf(stderr, "Polling ring buffer failed: %s\n", strerror(-polled));
            goto cleanup;
        }
    }
    result = 0;

cleanup:
    bpf_link__destroy(link);
    ring_buffer__free(rb);
    bpf_object__close(obj);
    return result;
}
EOF

gcc -o events_user events_user.c -lbpf
```

After both compilation steps succeed, start the reader from `~/ebpf-work`:

```bash
sudo ./events_user
```

In a second Ubuntu terminal, run `/bin/ls` or another external program.
The first terminal should show an event such as `PID: 1234, command: ls`;
the PID and command vary. Shell built-ins like `echo` may not create a
process execution event. Press **Ctrl+C** in the first terminal to stop;
the reader detaches the tracepoint and releases its resources.

The kernel program writes each event into the ring buffer. The user-space
program attaches it to the `sched_process_exec` tracepoint, polls the buffer,
and calls `handle_event` for each event to print its contents.

**Troubleshooting:** If `asm/types.h` is missing, verify `linux-libc-dev` is
installed and that `gcc -print-multiarch` returns the architecture directory.
If opening `events.bpf.o` fails, compile successfully and run from
`~/ebpf-work`. Loading or attaching may fail if privileges, kernel features,
or tracepoints are unavailable; WSL2 support varies, and a full Ubuntu VM is
an alternative. Read the reported error rather than continuing after failure.

---

## 📚 eBPF Toolchain

### 1. Clang/LLVM (What?)

**Clang** = C compiler that targets eBPF

**How it works:**
```
Your C code
    ↓
Clang parses it
    ↓
Generates LLVM IR (intermediate representation)
    ↓
LLVM backend compiles to eBPF bytecode
    ↓
Output: .o file (ELF object)
```

**Simple compile:**
```bash
# Compile C to eBPF object
clang -O2 -target bpf -c program.c -o program.bpf.o

Flags:
  -O2 = optimize (small, fast)
  -target bpf = compile for eBPF (not x86)
  -c = compile only (don't link)
  -o = output file
```

---

### 2. ELF Object Files (What?)

**ELF** = standard file format for compiled code

**What's inside:**
```
program.bpf.o
├── .text section        (actual eBPF bytecode)
├── .data section        (initialized data)
├── .bss section         (uninitialized data)
├── .maps section        (map definitions)
├── Symbol table         (function/map names)
├── Relocation table     (fixup information)
└── String table         (names as strings)
```

**Inspect it:**
```bash
# See sections
llvm-objdump -h program.bpf.o

# See bytecode
llvm-objdump -d program.bpf.o

# See symbols
llvm-nm program.bpf.o
```

---

### 3. libbpf Library (What?)

**libbpf** = userspace library to work with eBPF

**Main functions:**
```c
bpf_object__open()      // Load .o file
bpf_object__load()      // Compile and verify
bpf_object__close()     // Unload and cleanup

bpf_object__find_program_by_name()  // Find program
bpf_program__attach()               // Attach to kernel hook

bpf_object__find_map_by_name()      // Find map
bpf_map__fd()                       // Get file descriptor
```

---

### 4. BTF and CO-RE (What?)

**BTF** (BPF Type Format) = type information in compiled eBPF

**Problem:**
```
Different kernel versions have different struct layouts
Example: struct task_struct has fields at different offsets in 5.4 vs 5.10

Old solution: Recompile for each kernel version

New solution: BTF + CO-RE
```

**CO-RE** (Compile Once, Run Everywhere)

```
1. eBPF program compiled once
2. BTF included with binary (type information)
3. When loaded, kernel uses BTF to adjust offsets
4. Same binary works on all kernel versions
```

**Example:**
```c
// CO-RE portable code
#include <bpf/bpf_core_read.h>

struct task_struct *task = ...;
int pid;

// Old way (breaks on different kernels)
// pid = task->tgid;

// CO-RE way (works everywhere)
BPF_CORE_READ_INTO(&pid, task, tgid);
```

---

## 🔧 Hands-On Labs (Continued)

### Lab 5.3: Inspect eBPF Object File

**Goal:** See inside compiled eBPF program

**What to do:**
```bash
cd ~/ebpf-work

# Compile the program from Lab 5.1
clang -O2 -g -target bpf -I/usr/include/$(gcc -print-multiarch) \
  -c counter.bpf.c -o counter.bpf.o

# See sections
llvm-objdump -h counter.bpf.o
# Output shows:
# Idx Name      Size
# 0   .text     80 bytes (the code)
# 1   .maps     40 bytes (map definitions)

# See bytecode
llvm-objdump -d counter.bpf.o
# Output shows eBPF instructions with addresses

# See symbol names
llvm-nm counter.bpf.o
# Shows functions and maps
```

---

### Lab 5.4: Use Libbpf to Load Program

**Goal:** Load eBPF with libbpf library

**Create full example:**
```bash
cat > hello_world.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

struct {
    __uint(type, BPF_MAP_TYPE_RINGBUF);
    __uint(max_entries, 256 * 1024);
} rb SEC(".maps");

SEC("tp/sched/sched_switch")
int handle_switch(void *ctx) {
    char msg[] = "Hello from eBPF!";
    bpf_ringbuf_output(&rb, msg, sizeof(msg), 0);
    return 0;
}

char LICENSE[] SEC("license") = "GPL";
EOF

clang -O2 -target bpf -c hello_world.bpf.c -o hello_world.bpf.o
```

**User program:**
```bash
cat > hello_world_user.c << 'EOF'
#include <stdio.h>
#include <bpf/libbpf.h>

int main() {
    struct bpf_object *obj = bpf_object__open_file("hello_world.bpf.o", NULL);
    
    if (bpf_object__load(obj) < 0) {
        fprintf(stderr, "Failed to load\n");
        return 1;
    }

    printf("eBPF program loaded successfully!\n");
    
    // Find and attach the program
    struct bpf_program *prog = bpf_object__find_program_by_name(obj, "handle_switch");
    struct bpf_link *link = bpf_program__attach(prog);
    
    if (!link) {
        fprintf(stderr, "Failed to attach\n");
        return 1;
    }

    printf("Program attached. Running for 10 seconds...\n");
    sleep(10);

    bpf_link__destroy(link);
    bpf_object__close(obj);
    
    return 0;
}
EOF

gcc -o hello_world_user hello_world_user.c `pkg-config --cflags --libs libbpf`
sudo ./hello_world_user
```

---

### Lab 5.5: Check BTF on Your System

**Goal:** See if kernel has BTF support

**What to do:**
```bash
# Check if BTF is available
cat /boot/config-$(uname -r) | grep BTF
# Output: CONFIG_DEBUG_INFO_BTF=y (yes, has BTF)
#         CONFIG_BPF_EVENTS=y

# Or check if vmlinux has BTF
bpftool btf list
# Shows loaded BTF objects

# Dump kernel BTF
bpftool btf dump file /sys/kernel/btf/vmlinux format c | head -50
# Shows struct definitions from kernel
```

---

## 📝 Review Questions

1. What is a BPF map? Why do we need it?
2. Difference between ARRAY and HASH maps?
3. What is a ring buffer used for?
4. How does Clang compile C to eBPF?
5. What information is in an ELF object file?
6. What does libbpf do?
7. What is BTF and why is CO-RE important?
8. Can you run eBPF on different kernel versions?

---

## 📋 Deliverable

1. ✅ Compile counter.bpf.c and show bytecode
2. ✅ Create user program that reads from map
3. ✅ Diagram: how map communicates between kernel and user
4. ✅ Show BTF information on your system
5. ✅ Answer all review questions

---

## ⬜ Next Steps

- ✅ Complete all 5 labs
- ✅ Understand libbpf workflow
- ⬜ Next week: eBPF tracing with bpftrace

---

## 🔗 Additional Resources

- **libbpf documentation:** https://github.com/libbpf/libbpf
- **BPF map types:** https://www.kernel.org/doc/html/latest/bpf/maps.html
- **BTF/CO-RE guide:** https://nakryiko.com/posts/bpf-core-reference-guide/
