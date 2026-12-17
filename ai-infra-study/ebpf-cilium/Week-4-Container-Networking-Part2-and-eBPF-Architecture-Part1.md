# Week 4: Container Networking (Part 2) + eBPF Architecture (Part 1)
**Duration:** 8 hours | **Topics:** Docker networking, Netfilter/NAT + eBPF bytecode, verifier, program types

## 🎯 Learning Objectives

By the end of this week you will understand:
- How Docker networking works
- Netfilter and connection tracking
- NAT (Network Address Translation)
- eBPF bytecode and instruction set
- eBPF verifier and safety
- Different eBPF program types

---

## 📚 Part 1: Container Networking (Continued)

### 1. Docker Networking (What?)

**Docker** uses namespaces and bridges we learned about, plus additional features.

**Default setup:**
```
Host Machine
    |
    └─── docker0 bridge (172.17.0.1/16)
         |
         ├─── Container 1 (veth) 172.17.0.2
         ├─── Container 2 (veth) 172.17.0.3
         └─── Container 3 (veth) 172.17.0.4
```

**Container to Container (same host):**
```
Container 1 (172.17.0.2) → docker0 bridge → Container 2 (172.17.0.3)
Works via bridge forwarding (like Lab 3.7)
```

**Container to External (different host):**
```
Container 1 → docker0 → Host eth0 → Network → Other machine
Requires routing/NAT if not on same local network
```

**Port Mapping:**
```
When you do: docker run -p 8080:80 myapp
           |            |   |
      Host port    Container port

Host receives on :8080
        ↓
Kernel forwards to Container :80
        ↓
Container receives (doesn't know it's on :8080)
```

---

### 2. Netfilter & Connection Tracking (What?)

**Netfilter** = Kernel's packet processing framework

**Concept:**
```
Packet arrives at Network Card
        ↓
Netfilter Hook 1: Packet capture
        ↓
Netfilter Hook 2: Pre-routing (NAT)
        ↓
Netfilter Hook 3: Routing decision
        ↓
Netfilter Hook 4: Post-routing (NAT)
        ↓
Packet goes to destination
```

**Connection Tracking:**
```
Container 1 connects to External Server
        ↓
Connection Tracking remembers:
  "Container 1 (172.17.0.2:12345) → Server (8.8.8.8:443)"
        ↓
When server responds:
  Response arrives at host
        ↓
Connection Tracking says:
  "This response is for 172.17.0.2:12345, forward it to container"
        ↓
Response arrives back at container
```

**Why needed?**
- Containers have private IPs (172.17.x.x)
- External servers have public IPs (8.8.8.8)
- Kernel needs to remember which container sent which request
- So it knows where to route the response

---

### 3. NAT (Network Address Translation) (What?)

**NAT** changes IP/port in packets

**Container sending to internet:**
```
Container (172.17.0.2:50000) sends to google.com:443
        ↓
Netfilter sees: Private IP trying to reach public IP
        ↓
NAT rewrites packet:
  Original: Src=172.17.0.2:50000  Dst=google.com:443
  Rewritten: Src=host.ip:60000    Dst=google.com:443
        ↓
Google responds to host.ip:60000
        ↓
Netfilter sees response, checks connection tracking
        ↓
"Oh, this is for container 172.17.0.2:50000"
        ↓
Rewrites response back:
  Src=google.com:443  Dst=172.17.0.2:50000
        ↓
Container receives (looks like direct connection!)
```

**Port Mapping (docker run -p 8080:80):**
```
Listener on :8080
        ↓
Client connects to host:8080
        ↓
NAT rewrites:
  Dst=host:8080 → Dst=container:80
        ↓
Container receives on :80
        ↓
Container responds
        ↓
NAT rewrites response back
        ↓
Client sees response from :8080
```

---

## 🔧 Hands-On Labs (Part 1)

### Lab 4.1: Understand Docker Networking

**Goal:** See how Docker uses namespaces and bridges

**What to do:**
```bash
# Start a container
docker run -d --name web -p 8080:80 nginx
# -d = background
# --name web = name it "web"
# -p 8080:80 = map port 8080 to container port 80

# Find its IP
docker inspect web | grep '"IPAddress"'
# Output: "IPAddress": "172.17.0.2"

# Check the bridge
brctl show
# Shows docker0 bridge with veth connection
```

---

### Lab 4.2: Trace Connection Tracking

**Goal:** See how Netfilter remembers connections

**Setup:**
```bash
# Check current connections
sudo conntrack -L
# Shows all tracked connections
```

**What to do:**
```bash
# Terminal 1 - Monitor connections
watch -n 1 'sudo conntrack -L'

# Terminal 2 - Create some connections
# From container to internet
docker exec web curl http://8.8.8.8

# Back in Terminal 1 - You'll see connection tracking
# Shows container IP connecting to external IP
```

---

## 📚 Part 2: eBPF Architecture

### 1. eBPF Bytecode (What?)

**eBPF bytecode** = special machine code that runs in kernel safely

**Why not just run native code?**
```
Problem: Kernel safety
If you run native code in kernel, one bug crashes entire system

Solution: eBPF
Runs compiled program, but through Verifier first (checks for bugs)
Verifies it's safe, only then loads to kernel
```

**Simple eBPF program:**
```c
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

SEC("xdp")
int my_prog(struct xdp_md *ctx) {
    return XDP_PASS;  // Let packet through
}
```

**After compile (what kernel sees):**
```
Not: mov rax, r10          (native x86)
Instead: mov r0, r1        (eBPF bytecode, looks similar but limited)
         exit              (return from eBPF program)
```

---

### 2. eBPF Instruction Set (What?)

**eBPF instructions** are limited (safer than full CPU instructions)

**Basic operations:**
```
load   - read from memory
store  - write to memory
add    - addition
jump   - conditional branch
call   - call kernel function
exit   - return from program
```

**Example program:**
```
Load register r1 from memory address [ctx]
Add 1 to r1
Store r1 back to memory
If r1 > 100, jump to label "big"
Else jump to "small"
...
```

---

### 3. eBPF Verifier (What?)

**Verifier** checks eBPF program before running. Rejects unsafe programs.

**What it checks:**
```
✓ All memory accesses are bounds-checked
✓ No infinite loops (limits execution)
✓ Only allowed functions can be called
✓ No out-of-bounds jumps
✗ Rejects: pointer arithmetic without checks
✗ Rejects: potentially infinite loops
✗ Rejects: accessing kernel memory unsafely
```

**Example:**
```c
// SAFE - verifier approves
int x = *(int *)data;  // ← Check data is accessible first
return x;

// UNSAFE - verifier rejects
int x = *(int *)any_pointer;  // ← Could be invalid memory!
return x;
```

---

### 4. eBPF Program Types (What?)

Different program types attach to different kernel hooks:

**Common types:**
```
XDP (eXpress Data Path)
  Attaches to: Network device ingress
  Purpose: Early packet processing
  Can do: Filter, redirect, modify packets
  
Tracepoint
  Attaches to: Kernel events (syscalls, functions)
  Purpose: Tracing/monitoring
  Can do: Collect statistics, record events
  
Kprobe
  Attaches to: Any kernel function
  Purpose: Dynamic tracing (like breakpoints)
  Can do: Same as tracepoint
  
Socket Filter
  Attaches to: Berkeley Packet Filter socket
  Purpose: Packet filtering for user programs
  Can do: Accept/reject incoming packets
  
Traffic Control (tc)
  Attaches to: Qdisc (network scheduler)
  Purpose: Advanced packet manipulation
  Can do: Rate limiting, traffic shaping
```

---

## 🔧 Hands-On Labs (Part 2)

### Lab 4.3: See eBPF Programs on Your System

**Goal:** View loaded eBPF programs

**What to do:**
```bash
# If bpftool is installed
bpftool prog list
# Shows all loaded eBPF programs

# If nothing shows, install bpftool
sudo apt-get install linux-tools-generic

# Try again
bpftool prog list
# Output: ID TYPE NAME LOADED
#          1 xdp  my_xdp yes
#          etc.
```

---

### Lab 4.4: Compile Simple eBPF Program

**Goal:** See what eBPF bytecode looks like

**Setup:**
```bash
# Create a simple eBPF program
mkdir -p ~/ebpf-work
cd ~/ebpf-work

cat > hello.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

// Map to store counter
struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);
    __uint(max_entries, 1);
} my_map SEC(".maps");

SEC("tracepoint/syscalls/sys_enter_read")
int trace_read(void *ctx) {
    // Increment counter
    __u32 key = 0;
    __u32 *count = bpf_map_lookup_elem(&my_map, &key);
    if (count)
        __sync_fetch_and_add(count, 1);
    return 0;
}

char LICENSE[] SEC("license") = "GPL";
EOF
```

**Compile it:**
```bash
# Install LLVM/Clang if needed
sudo apt-get install clang llvm

# Compile
clang -O2 -target bpf -c hello.bpf.c -o hello.bpf.o

# View bytecode
llvm-objdump -d hello.bpf.o
# Shows eBPF instructions
```

**Output looks like:**
```
hello.bpf.o:  file format elf64-bpf

Disassembly of section tracepoint/syscalls/sys_enter_read:

0:    b7 00 00 00 00 00 00 00    r0 = 0
8:    85 00 00 00 15 00 00 00    call 21
10:   ...
```

---

### Lab 4.5: Understand eBPF Map Types

**Goal:** Know what eBPF maps are and how to use them

**What to do:**
```bash
# Create program with different map types
cat > maps.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

// Array map - fixed size, fast access
struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);
    __uint(max_entries, 10);
} array_map SEC(".maps");

// Hash map - dynamic, slower than array
struct {
    __uint(type, BPF_MAP_TYPE_HASH);
    __uint(max_entries, 100);
} hash_map SEC(".maps");

// Ring buffer - for sending data to user space
struct {
    __uint(type, BPF_MAP_TYPE_RINGBUF);
    __uint(max_entries, 256 * 1024);
} rb SEC(".maps");

SEC("tracepoint/syscalls/sys_enter_read")
int trace(void *ctx) {
    // Write to array
    __u32 key = 0;
    __u64 val = 1;
    bpf_map_update_elem(&array_map, &key, &val, 0);
    
    return 0;
}

char LICENSE[] SEC("license") = "GPL";
EOF
```

**Maps explained:**
```
BPF_MAP_TYPE_ARRAY
  - Fixed size array [0..max_entries]
  - Fast O(1) access
  - Use for: counters, small data

BPF_MAP_TYPE_HASH
  - Key-value store (like HashMap)
  - Dynamic entries
  - Slower than ARRAY but flexible
  - Use for: tracking connections, variable-sized data

BPF_MAP_TYPE_RINGBUF
  - Ring buffer for sending events to user space
  - User program reads events
  - Use for: event data, lost packet notifications
```

---

## 📝 Review Questions

**Part 1 (Docker Networking):**

1. How does Docker use namespaces and bridges?
2. What is connection tracking? Why is it needed?
3. How does NAT work for containers?
4. How does port mapping (`-p 8080:80`) work?

**Part 2 (eBPF Architecture):**

5. What does eBPF verifier do?
6. Why is verifier important for kernel safety?
7. What are eBPF program types? Name 3.
8. What is an eBPF map? Name 3 types.

---

## 📋 Deliverable

1. ✅ Diagram: Docker networking with bridge and veth
2. ✅ Diagram: NAT for port mapping
3. ✅ Compile hello.bpf.c and show bytecode output
4. ✅ Answers to review questions
5. ✅ Explain why verifier rejects certain programs

---

## ⬜ Next Steps

- ✅ Complete all labs
- ✅ Create deliverable
- ✅ Clean up: `docker stop web` and remove container
- ⬜ Next week: eBPF toolchain and BPF maps

---

## 🔗 Additional Resources

- **Docker networking guide:** https://docs.docker.com/network/
- **Netfilter documentation:** `man iptables`
- **Connection tracking:** `man conntrack`
- **eBPF program types:** https://www.kernel.org/doc/html/latest/bpf/
