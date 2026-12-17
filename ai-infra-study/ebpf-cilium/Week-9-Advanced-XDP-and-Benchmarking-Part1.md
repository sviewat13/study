# Week 9: Advanced XDP (Part 2) + Benchmarking (Part 1)
**Duration:** 8 hours | **Topics:** XDP redirect, AF_XDP, zero-copy, traffic control, performance measurement

## 🎯 Learning Objectives

By the end of this week you will understand:
- XDP redirect and AF_XDP sockets
- Zero-copy packet processing
- Traffic control (tc) hooks
- Performance benchmarking with iperf3
- Measuring CPU and throughput

---

## 📚 Advanced Packet Processing

### 1. XDP Redirect (What?)

**Redirect** = send packet to another interface or socket

**Redirect to another interface:**
```c
int action = bpf_redirect(ifindex, 0);
return action;
```

**Use cases:**
```
- Port mirroring (copy traffic to monitor interface)
- Load balancing (send to different interface based on hash)
- Packet steering (direct traffic based on rules)
```

**Example:**
```
Packet arrives on eth0
        ↓
XDP program checks destination IP
        ↓
If 10.0.0.0/8, redirect to eth1
        ↓
If 192.168.0.0/16, redirect to eth2
        ↓
Traffic steered based on rules
```

---

### 2. AF_XDP Sockets (What?)

**AF_XDP** = userspace receives packets from XDP

**Flow:**
```
Packet arrives
        ↓
XDP program receives
        ↓
XDP program calls: bpf_redirect_map(map, index, 0)
        ↓
Maps to AF_XDP socket in map
        ↓
Userspace application receives packet
        ↓
Userspace processes (custom application logic)
```

**Advantages:**
```
- Zero-copy (kernel passes pointer, not copy)
- Very fast (bypass kernel network stack)
- Userspace control (application logic)
```

**Use cases:**
```
- Custom packet processing (DPI, compression)
- Load balancing
- Firewalls
- Packet capture
```

---

### 3. Traffic Control (tc) (What?)

**tc** = quality of service and traffic shaping in kernel

**Where it hooks:**
```
Ingress (incoming):
  Packet arrives → tc ingress qdisc → Network layer

Egress (outgoing):
  Network layer → tc egress qdisc → Packet transmitted
```

**tc eBPF hooks:**
```
Both allow eBPF programs (like XDP but on queuing layer)
Can modify packets, drop, reroute
```

**Comparison:**
```
XDP    = very early (driver level), limited features, fastest
tc     = later (qdisc level), more features, slower than XDP
Socket = even later (application level), most features, slowest
```

---

## 🔧 Hands-On Labs (Part 1)

### Lab 9.1: Measure Baseline Network Performance

**Goal:** Get baseline metrics before optimization

**What to do:**

Terminal 1 - Start iperf3 server:
```bash
# Install iperf3 if needed
sudo apt-get install iperf3

iperf3 -s -p 5201
# -s = server mode
# -p 5201 = listen on port 5201
```

Terminal 2 - Run client test:
```bash
iperf3 -c 127.0.0.1 -p 5201 -t 10
# -c = client
# -t 10 = test for 10 seconds
```

**Output shows:**
```
Interval      Transfer    Bitrate
0.00-1.00    1.23 GBytes  10.5 Gbits/sec
1.00-2.00    1.19 GBytes  10.2 Gbits/sec
...
Sent 12 GBytes  10.4 Gbits/sec
Received 12 GBytes 10.4 Gbits/sec
```

**Key metrics:**
```
- Bitrate (Gbits/sec) = throughput
- CPU usage = processor load
- Latency = delay (use -R for reverse, -b for bandwidth)
```

---

### Lab 9.2: Measure CPU During Network Activity

**Goal:** See CPU cost of network processing

**Terminal 1 - Monitor CPU:**
```bash
# Watch CPU usage for iperf3 process
pidstat -u 1 | grep iperf
# Output shows % CPU used by iperf
```

**Terminal 2 - Start iperf server:**
```bash
iperf3 -s
```

**Terminal 3 - Run client:**
```bash
iperf3 -c 127.0.0.1 -t 30
```

**Back to Terminal 1 - See CPU:**
```
UID  PID %usr %sys %guest %CPU
user 123  5.2  15.1  0.0   20.3

This means:
  5.2% user space (application)
  15.1% kernel space (system calls, networking)
  20.3% total
```

---

### Lab 9.3: Test XDP Performance Impact

**Goal:** See if XDP program slows things down

**Create XDP program:**
```bash
cat > xdp_pass.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

SEC("xdp")
int simple_pass(struct xdp_md *ctx) {
    return XDP_PASS;
}

char LICENSE[] SEC("license") = "GPL";
EOF

clang -O2 -target bpf -c xdp_pass.bpf.c -o xdp_pass.bpf.o
```

**Create user loader:**
```bash
cat > load_xdp.c << 'EOF'
#include <bpf/libbpf.h>
#include <net/if.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <interface>\n", argv[0]);
        return 1;
    }
    
    struct bpf_object *obj = bpf_object__open_file("xdp_pass.bpf.o", NULL);
    bpf_object__load(obj);
    
    struct bpf_program *prog = bpf_object__find_program_by_name(obj, "simple_pass");
    int ifindex = if_nametoindex(argv[1]);
    
    struct bpf_link *link = bpf_program__attach_xdp(prog, ifindex);
    printf("XDP loaded on %s\n", argv[1]);
    
    sleep(100);
    
    bpf_link__destroy(link);
    bpf_object__close(obj);
    return 0;
}
EOF

gcc -o load_xdp load_xdp.c `pkg-config --cflags --libs libbpf`
```

**Measure with and without XDP:**

Without:
```bash
iperf3 -c 127.0.0.1 -t 10
# Records baseline
```

With:
```bash
sudo ./load_xdp lo &
sleep 1
iperf3 -c 127.0.0.1 -t 10
# Records with XDP (usually same or better)
killall load_xdp
```

---

### Lab 9.4: Measure TCP-Level Performance

**Goal:** See throughput and latency

**TCP throughput test:**
```bash
# Terminal 1
iperf3 -s

# Terminal 2
iperf3 -c 127.0.0.1 -t 10 -P 4
# -P 4 = 4 parallel streams
# Shows total throughput
```

**TCP latency test:**
```bash
# Terminal 1
iperf3 -s

# Terminal 2 - Use netcat for latency
time nc -d 127.0.0.1 5201 < /dev/zero > /dev/null &

# Shows round-trip time
```

---

## 📝 Review Questions (Part 1)

1. What is XDP redirect and when use it?
2. What is AF_XDP and how is it different from XDP?
3. Where does tc hook vs XDP in packet path?
4. What is zero-copy and why important?
5. How do you measure network throughput?
6. What does iperf3 show?
7. What CPU overhead for networking?

---

## 📋 Partial Deliverable

1. ✅ Baseline iperf3 output (without XDP)
2. ✅ CPU usage with pidstat
3. ✅ Comparison: with/without XDP
4. ✅ Diagram: tc vs XDP vs Socket hooks
5. ✅ Answer review questions

---

## ⬜ Next Steps

- ✅ Complete labs 1-4
- ✅ Understand performance measurement basics
- ⬜ Next week: Continue benchmarking and Kubernetes

---

## 🔗 Additional Resources

- **iperf3 manual:** `man iperf3`
- **Network performance:** `man netperf`
- **XDP performance paper:** XDP eXpress Data Path (CoNEXT 2018)
