# Week 6: eBPF Tracing with bpftrace
**Duration:** 8 hours | **Topics:** Tracepoints, kprobes, uprobes, bpftrace scripts, event aggregation

## 🎯 Learning Objectives

By the end of this week you will understand:
- Different tracing hooks: tracepoints, kprobes, uprobes
- bpftrace: quick eBPF scripting language
- Writing tracing scripts
- Event aggregation and histograms
- Filtering and latency measurement

---

## 📚 eBPF Tracing Fundamentals

### 1. Tracing Hooks (What?)

**Tracing** = monitoring events without modifying code

**Types of hooks:**

**Tracepoint** - Predefined kernel events
```
Statically added by kernel developers
Every syscall has a tracepoint
Every important kernel function

Examples:
  syscalls:sys_enter_read    (entering read syscall)
  syscalls:sys_exit_read     (exiting read syscall)
  sched:sched_switch         (process switches)
  sched:sched_wakeup         (process wakes up)
```

**Kprobe** - Breakpoint at any kernel function
```
Like debugger breakpoint but dynamic
Works even without source code modification

Examples:
  tcp_v4_connect             (TCP connecting)
  do_mmap                    (memory mapping)
  Any function in /proc/kallsyms
```

**Uprobe** - Breakpoint at userspace function
```
Trace functions in your application
Requires knowing function address

Examples:
  malloc (memory allocation)
  pthread_create (thread creation)
  Your custom functions
```

**Return probe** - Trigger on function return
```
Kretprobe (kernel function return)
Uretprobe (user function return)
Can capture return value
```

---

### 2. bpftrace Language (What?)

**bpftrace** = easy scripting language for eBPF tracing

**Why?** Writing eBPF in C is complex, bpftrace simplifies it

**Simple syntax:**
```
probe_type:probe_name /filter/ { action }

probe_type:    xdp, tracepoint, kprobe, etc
probe_name:    which event to trace
/filter/:      optional condition (run action only if true)
action:        what to do (print, count, etc)
```

**Example:**
```bpftrace
# Count all read() syscalls
tracepoint:syscalls:sys_enter_read { count++; }

# Print when a process runs for more than 100ms
tracepoint:sched:sched_switch /duration > 100000000/ { print("slow switch"); }

# Record process names
tracepoint:syscalls:sys_enter_open { print(comm); }
```

---

### 3. Event Aggregation (What?)

**Aggregation** = summarizing many events into statistics

**Without aggregation:**
```
Print every read() call:
  read() from bash
  read() from python
  read() from systemd
  ... millions of prints (too much data)
```

**With aggregation:**
```
Count syscalls by process:
  bash:    1234 reads
  python:  567 reads
  systemd: 2341 reads
  Total:   4142 reads (much simpler)
```

**Techniques:**
```
Counting:     @count[key]++
Summing:      @sum[key] += value
Averaging:    @avg[key] = avg(value)
Histograms:   @hist[key] = hist(value)
Max/Min:      @max[key] = max(value)
```

---

## 🔧 Hands-On Labs

### Lab 6.1: Install bpftrace

**Goal:** Get bpftrace working

**What to do:**
```bash
# Install bpftrace
sudo apt-get update
sudo apt-get install bpftrace

# Verify installation
bpftrace --version
# Output: bpftrace v0.11.x (or similar)
```

---

### Lab 6.2: First bpftrace Script

**Goal:** Write and run your first tracing script

**Simple script:**
```bash
# Count all syscalls
sudo bpftrace -e 'tracepoint:raw_syscalls:sys_enter { @[execname] = count(); }' -c 'sleep 1'

# Output might show:
# @[bash]: 123
# @[cat]: 56
# @[sleep]: 23
# (which processes made syscalls, how many)
```

**Let's break it down:**
```
tracepoint:raw_syscalls:sys_enter
  = trace all syscall entries

{ @[execname] = count(); }
  = count by executable name
  @ means global variable
  @[key] = aggregation
  count() = count function
```

---

### Lab 6.3: Filter Syscalls by Process

**Goal:** Trace only specific processes

**Create script:**
```bash
# Trace read syscalls only from bash
sudo bpftrace -e 'tracepoint:syscalls:sys_enter_read /comm == "bash"/ { print(arg0, arg1); }'

# In another terminal, run bash commands
# ls
# cat file.txt

# bpftrace output shows file descriptors being read
```

**Explanation:**
```
/comm == "bash"/    = filter: only run if executable name is "bash"
print(arg0, arg1)   = print first two arguments to read()
                      arg0 = file descriptor
                      arg1 = buffer address
```

---

### Lab 6.4: Count Syscalls by Type

**Goal:** See which syscalls your system uses most

**Script:**
```bash
sudo bpftrace -e 'tracepoint:raw_syscalls:sys_enter { @syscalls[syscall]; @total++; }'

# Wait 5 seconds
# Press Ctrl+C

# Output shows top syscalls
```

**What it does:**
```
@syscalls[syscall]    = count syscalls by name
@total++               = count total
When you Ctrl+C, bpftrace prints all aggregations sorted by count
```

---

### Lab 6.5: Measure Syscall Latency

**Goal:** See how long syscalls take

**Script:**
```bash
cat > syscall_latency.bt << 'EOF'
tracepoint:raw_syscalls:sys_enter
{
    @start[tid] = nsecs;
}

tracepoint:raw_syscalls:sys_exit
/@start[tid]/
{
    @latency_us[syscall] = hist((nsecs - @start[tid]) / 1000);
    delete(@start[tid]);
}
EOF

sudo bpftrace syscall_latency.bt

# Wait 5 seconds, then Ctrl+C
# Output shows histogram of latencies
```

**Explanation:**
```
@start[tid] = nsecs              = record start time per thread
(nsecs - @start[tid]) / 1000     = calculate microseconds elapsed
hist()                           = build histogram
delete(@start[tid])              = cleanup
```

**Output looks like:**
```
@latency_us[read]:
[0, 1)              1 |                                |
[1, 2)             10 |@                               |
[2, 4)            100 |@@@@@@@@@                       |
[4, 8)           1000 |@@@@@@@@@@@@@@@@@@@@@@@@@@@@@   |
[8, 16)          5000 |@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@|
[16, 32)         2000 |@@@@@@@@@@@@@@@@@                |
[32, 64)          500 |@@                              |
```

---

### Lab 6.6: Track Process Lifecycle

**Goal:** See when processes start and exit

**Script:**
```bash
sudo bpftrace -e '
tracepoint:sched:sched_process_fork { printf("fork: %s (%d) -> %d\n", comm, pid, args->child_pid); }
tracepoint:sched:sched_process_exec { printf("exec: %s\n", comm); }
tracepoint:sched:sched_process_exit { printf("exit: %s (%d)\n", comm, pid); }
'

# In another terminal, run commands
# ls
# python -c "print('hello')"
# bash

# bpftrace shows all process events
```

---

### Lab 6.7: Measure Time Between Process Switch

**Goal:** Understand context switching overhead

**Script:**
```bash
cat > switch_time.bt << 'EOF'
tracepoint:sched:sched_switch
{
    @switch_time[args->prev_comm] = hist((nsecs - @last_ns) / 1000);
    @last_ns = nsecs;
}
EOF

sudo bpftrace switch_time.bt
# Wait 5 seconds, Ctrl+C

# Shows context switch intervals by process
```

---

### Lab 6.8: Check Measurement Overhead

**Goal:** See how much tracing costs

**Without tracing:**
```bash
# Baseline performance
time bash -c 'for i in {1..1000000}; do true; done'
# Output: real 0m0.234s
```

**With light tracing:**
```bash
# Start tracing
sudo bpftrace -e 'tracepoint:raw_syscalls:sys_enter { @n++; }' &
TRACE_PID=$!

# Run same command
time bash -c 'for i in {1..1000000}; do true; done'
# Output: real 0m0.235s (almost same)

kill $TRACE_PID
```

**With heavy tracing:**
```bash
# Trace every syscall with data collection
sudo bpftrace -e '
tracepoint:syscalls:sys_enter_read { @latency[arg0] = hist((nsecs - @start) / 1000); @start = nsecs; }
' &

time bash -c 'for i in {1..1000000}; do true; done'
# Output: real 0m2.5s (much slower due to overhead)

# Lesson: even eBPF has overhead, choose wisely
```

---

## 📝 Review Questions

1. What are three types of tracing hooks?
2. When would you use kprobe vs tracepoint?
3. What is bpftrace and why use it?
4. What does aggregation do?
5. How do you filter events?
6. How do you measure latency?
7. What's the overhead of tracing?

---

## 📋 Deliverable

1. ✅ bpftrace script: count syscalls by process
2. ✅ bpftrace script: measure read() latency
3. ✅ bpftrace script: show process lifecycle events
4. ✅ Histogram output from latency script
5. ✅ Answer all review questions

---

## ⬜ Next Steps

- ✅ Complete all 8 labs
- ✅ Create deliverable with scripts and output
- ⬜ Next week: eBPF programming in C

---

## 🔗 Additional Resources

- **bpftrace reference:** https://github.com/iovisor/bpftrace
- **Linux syscalls:** https://man7.org/linux/man-pages/man2/syscalls.2.html
- **Tracepoint list:** `sudo perf list | grep tracepoint`
