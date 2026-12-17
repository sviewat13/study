# Week 7: eBPF Programming in C (Part 1)
**Duration:** 8 hours | **Topics:** C fundamentals for eBPF, pointers, structs, integers, BPF map programming

## 🎯 Learning Objectives

By the end of this week you will understand:
- C fundamentals applied to eBPF
- Pointers and memory access
- Structs and kernel data structures
- Verifier-safe code patterns
- Writing eBPF programs with maps

---

## 📚 C Fundamentals for eBPF

### 1. Basic Types in eBPF (What?)

**Standard C types in eBPF:**
```c
__u8    = unsigned 8-bit  (0-255)
__u16   = unsigned 16-bit (0-65535)
__u32   = unsigned 32-bit (0-4294967295)
__u64   = unsigned 64-bit
__s8    = signed 8-bit    (-128 to 127)
__s16   = signed 16-bit   (-32768 to 32767)
__s32   = signed 32-bit   
__s64   = signed 64-bit
```

**Why different names?** Portable across architectures

**Example:**
```c
__u32 count = 0;
__u64 timestamp = 0;
__s32 temperature = -10;
```

---

### 2. Pointers in eBPF (What?)

**Pointer** = address of data

**Simple example:**
```c
__u32 value = 42;
__u32 *ptr = &value;  // ptr points to value

printf("%u", *ptr);   // dereference: prints 42
```

**Key rule for eBPF verifier:**
```
✓ SAFE: Access after bounds check
  if (ptr >= start && ptr < end) {
      int x = *ptr;  // OK
  }

✗ UNSAFE: Dereference without check
  int x = *ptr;  // Verifier rejects!
```

**Why strict rules?**
```
If you dereference invalid pointer in kernel:
  Kernel crashes (kernel panic)
  Entire system stops
  
Verifier prevents this by checking ALL pointers
```

---

### 3. Structs (What?)

**Struct** = collection of fields

**Example:**
```c
struct process {
    __u32 pid;
    __u32 ppid;
    char comm[16];
};

struct process p;
p.pid = 123;
p.ppid = 1;
```

**Accessing kernel structs:**
```c
// Kernel has task_struct:
struct task_struct {
    pid_t pid;
    pid_t tgid;
    struct list_head children;
    char comm[16];
};

// You can read these fields safely
struct task_struct *task = ...;
__u32 pid = task->pid;  // ← Verifier checks this is safe
```

---

### 4. eBPF Helpers (What?)

**Helpers** = functions you can call from eBPF

**Common helpers:**
```c
bpf_map_lookup_elem()     // read from map
bpf_map_update_elem()     // write to map
bpf_map_delete_elem()     // delete from map
bpf_get_current_pid_tgid() // get current PID/TGID
bpf_get_current_comm()    // get process name
bpf_ktime_get_ns()        // get current time
bpf_printk()              // print (for debugging)
bpf_ringbuf_reserve()     // reserve ring buffer space
bpf_ringbuf_submit()      // submit event
```

**You cannot call arbitrary functions** - only kernel-approved helpers!

---

## 🔧 Hands-On Labs

### Lab 7.1: Simple Counter with Map

**Goal:** Read and write BPF map

**Program:**
```bash
cat > simple_counter.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);
    __uint(max_entries, 1);
} counter SEC(".maps");

SEC("tracepoint/raw_syscalls/sys_enter")
int count_syscalls(void *ctx) {
    __u32 key = 0;
    __u64 *count_ptr = bpf_map_lookup_elem(&counter, &key);
    
    if (!count_ptr)
        return 0;
    
    __sync_fetch_and_add(count_ptr, 1);
    return 0;
}

char LICENSE[] SEC("license") = "GPL";
EOF

clang -O2 -target bpf -c simple_counter.bpf.c -o simple_counter.bpf.o
```

**Explanation:**
```
struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);  // array type
    __uint(max_entries, 1);             // 1 element
} counter SEC(".maps");
  = define a map

bpf_map_lookup_elem(&counter, &key)
  = look up element at key
  = returns pointer to value or NULL

if (!count_ptr) return 0;
  = safety check (verifier requires this)

__sync_fetch_and_add(count_ptr, 1)
  = atomic increment (thread-safe)
```

---

### Lab 7.2: Track Process Names

**Goal:** Store variable-size data in maps

**Program:**
```bash
cat > track_procs.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

struct proc_info {
    __u32 pid;
    char comm[16];
    __u64 count;
};

struct {
    __uint(type, BPF_MAP_TYPE_HASH);
    __type(key, __u32);
    __type(value, struct proc_info);
    __uint(max_entries, 10000);
} processes SEC(".maps");

SEC("tracepoint/sched/sched_process_fork")
int trace_fork(void *ctx) {
    __u32 pid = bpf_get_current_pid_tgid() >> 32;
    
    struct proc_info *info = bpf_map_lookup_elem(&processes, &pid);
    if (!info) {
        // New process
        struct proc_info new_info = {};
        new_info.pid = pid;
        new_info.count = 1;
        bpf_get_current_comm(&new_info.comm, sizeof(new_info.comm));
        bpf_map_update_elem(&processes, &pid, &new_info, 0);
    } else {
        // Increment count
        info->count++;
    }
    
    return 0;
}

char LICENSE[] SEC("license") = "GPL";
EOF

clang -O2 -target bpf -c track_procs.bpf.c -o track_procs.bpf.o
```

---

### Lab 7.3: Ring Buffer Events

**Goal:** Send structured events to user space

**Program:**
```bash
cat > ring_buffer_events.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

struct event {
    __u32 pid;
    __u32 uid;
    char filename[256];
};

struct {
    __uint(type, BPF_MAP_TYPE_RINGBUF);
    __uint(max_entries, 256 * 1024);
} events SEC(".maps");

SEC("tracepoint/syscalls/sys_enter_open")
int trace_open(void *ctx) {
    struct event *e = bpf_ringbuf_reserve(&events, sizeof(*e), 0);
    if (!e)
        return 1;
    
    e->pid = bpf_get_current_pid_tgid() >> 32;
    e->uid = bpf_get_current_uid_gid() & 0xFFFFFFFF;
    
    // Read filename from syscall argument
    // (simplified, real version needs more checks)
    bpf_ringbuf_submit(e, 0);
    return 0;
}

char LICENSE[] SEC("license") = "GPL";
EOF

clang -O2 -target bpf -c ring_buffer_events.bpf.c -o ring_buffer_events.bpf.o
```

---

### Lab 7.4: Understand Verifier Constraints

**Goal:** See what verifier accepts/rejects

**Safe program (verifier accepts):**
```bash
cat > safe.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);
    __uint(max_entries, 10);
} safe_map SEC(".maps");

SEC("tracepoint/raw_syscalls/sys_enter")
int safe_prog(void *ctx) {
    __u32 key = 0;
    __u64 *val = bpf_map_lookup_elem(&safe_map, &key);
    
    // REQUIRED: Check pointer is valid
    if (!val)
        return 0;
    
    // NOW safe to dereference
    *val = 123;
    return 0;
}

char LICENSE[] SEC("license") = "GPL";
EOF

clang -O2 -target bpf -c safe.bpf.c -o safe.bpf.o
# Compiles OK ✓
```

**Unsafe program (verifier rejects):**
```bash
cat > unsafe.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);
    __uint(max_entries, 10);
} unsafe_map SEC(".maps");

SEC("tracepoint/raw_syscalls/sys_enter")
int unsafe_prog(void *ctx) {
    __u32 key = 0;
    __u64 *val = bpf_map_lookup_elem(&unsafe_map, &key);
    
    // NO check! Verifier will reject
    *val = 123;  // Could crash kernel!
    return 0;
}

char LICENSE[] SEC("license") = "GPL";
EOF

clang -O2 -target bpf -c unsafe.bpf.c -o unsafe.bpf.o 2>&1
# Error: verifier rejects because val could be NULL
```

---

### Lab 7.5: Atomic Operations

**Goal:** Thread-safe counter increment

**Program:**
```bash
cat > atomic.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);
    __uint(max_entries, 1);
} counters SEC(".maps");

SEC("tracepoint/raw_syscalls/sys_enter")
int atomic_counter(void *ctx) {
    __u32 key = 0;
    __u64 *count = bpf_map_lookup_elem(&counters, &key);
    
    if (!count)
        return 0;
    
    // Three ways to increment atomically:
    
    // 1. Atomic add (best)
    __sync_fetch_and_add(count, 1);
    
    // 2. Lock-based (can deadlock, avoid)
    // Not recommended in eBPF
    
    // 3. Per-CPU (if multiple CPUs)
    // Use BPF_MAP_TYPE_PERCPU_ARRAY for this
    
    return 0;
}

char LICENSE[] SEC("license") = "GPL";
EOF
```

---

## 📝 Review Questions

1. What are eBPF integer types? Why use `__u32` instead of `int`?
2. Why does verifier require NULL check after `bpf_map_lookup_elem()`?
3. What happens if you dereference invalid pointer in kernel?
4. What are eBPF helpers? Name 5.
5. How do you safely access kernel structs?
6. What is atomic operation and when needed?
7. What data types can you store in maps?

---

## 📋 Deliverable

1. ✅ Compile all 5 lab programs successfully
2. ✅ simple_counter.bpf.o bytecode inspection
3. ✅ Diagram: how map lookup works with verifier check
4. ✅ Comparison: safe vs unsafe code patterns
5. ✅ Answer all review questions

---

## ⬜ Next Steps

- ✅ Complete all 5 labs
- ✅ Understand verifier constraints
- ⬜ Next week: Continue eBPF C programming (parsing, XDP intro)

---

## 🔗 Additional Resources

- **BPF helpers:** `man bpf-helpers` or https://www.kernel.org/doc/html/latest/bpf/helper-function-index.html
- **C type safety:** https://www.kernel.org/doc/html/latest/bpf/
