# Week 8: eBPF C Programming (Part 2) + XDP Introduction (Part 1)
**Duration:** 8 hours | **Topics:** Packet parsing, bounds checking, XDP program types, XDP actions

## 🎯 Learning Objectives

By the end of this week you will understand:
- Safe packet header parsing in eBPF
- Bounds checking requirements
- XDP (eXpress Data Path) architecture
- XDP modes and actions
- Writing first XDP packet counter

---

## 📚 Packet Parsing in eBPF

### 1. Packet Header Structures (What?)

**Ethernet frame:**
```c
struct ethhdr {
    unsigned char   h_dest[6];      // Destination MAC
    unsigned char   h_source[6];    // Source MAC
    __be16          h_proto;        // Frame type (IP, ARP, etc)
};
```

**IPv4 header:**
```c
struct iphdr {
    __u8    version:4, ihl:4;       // Version + header length
    __u8    tos;                    // Type of service
    __be16  tot_len;                // Total length
    __be16  id;                     // Identification
    __be16  frag_off;               // Fragment offset
    __u8    ttl;                    // Time to live
    __u8    protocol;               // ICMP, TCP, UDP, etc
    __sum16 check;                  // Checksum
    __be32  saddr;                  // Source IP
    __be32  daddr;                  // Dest IP
};
```

**TCP header:**
```c
struct tcphdr {
    __be16  source;                 // Source port
    __be16  dest;                   // Destination port
    __be32  seq;                    // Sequence number
    __be32  ack_seq;                // Acknowledgement
    __u16   res1:4, doff:4;         // Header length
    __u8    fin:1, syn:1, rst:1, psh:1,
            ack:1, urg:1, ece:1, cwr:1;  // Flags
    __be16  window;                 // Window size
    __sum16 check;                  // Checksum
    __be16  urg_ptr;                // Urgent pointer
};
```

---

### 2. Safe Packet Parsing (What?)

**Problem:**
```
Packet could be truncated
If you read past packet end, kernel crashes

Example:
  Packet only 10 bytes long
  You try to read byte 20
  Kernel crash!
```

**Solution: Bounds Checking**

**Unsafe (verifier rejects):**
```c
struct ethhdr *eth = (struct ethhdr *)data;
__u16 proto = eth->h_proto;  // ← Could be invalid!
```

**Safe (verifier accepts):**
```c
struct ethhdr *eth = (struct ethhdr *)data;

// Check: is there enough space for ethernet header?
if ((void *)(eth + 1) > data_end)
    return XDP_DROP;  // Packet too short

__u16 proto = eth->h_proto;  // ← Now safe!
```

**General pattern:**
```c
// Define pointers to packet boundaries
void *data = (void *)(long)ctx->data;
void *data_end = (void *)(long)ctx->data_end;

// Before accessing any header:
if ((void *)(ptr + 1) > data_end)
    return XDP_DROP;

// Now safe to use
int value = *ptr;
```

---

### 3. XDP Program Context (What?)

**XDP context (struct xdp_md):**
```c
struct xdp_md {
    __u32 data;              // Start of packet data
    __u32 data_end;          // End of packet data
    __u32 data_meta;         // Metadata area
    __u32 ingress_ifindex;   // Interface index
    __u32 rx_queue_index;    // Queue index
};
```

**How to use:**
```c
SEC("xdp")
int my_xdp(struct xdp_md *ctx) {
    // Get packet boundaries
    void *data = (void *)(long)ctx->data;
    void *data_end = (void *)(long)ctx->data_end;
    
    // Packet is at [data, data_end)
    __u64 packet_len = data_end - data;
    
    return XDP_PASS;
}
```

---

## 📚 XDP Architecture

### 1. What is XDP? (What?)

**XDP** = fast packet processing in driver/kernel

**Where it runs:**
```
Packet arrives at Network Card
        ↓
Driver processes packet
        ↓
XDP program runs HERE (before creating skb)
        ↓
Very early, very fast!
        ↓
Can: DROP, PASS, REDIRECT, TX
```

**Comparison to other hooks:**
```
XDP        (driver level)      ← Fastest
TC (ingress/egress)            ← Middle
Socket/iptables                ← Slowest but most features
```

**Why fast?**
```
Before XDP: kernel allocated "skb" (packet buffer) for every packet
XDP: runs before skb allocation
No memory allocation = faster
No context switch = faster
Direct hardware access possible
```

---

### 2. XDP Actions (What?)

**Return values from XDP program:**

**XDP_DROP:**
```
Drop packet, don't send further
Used for: filtering malicious traffic, rate limiting
```

**XDP_PASS:**
```
Pass packet to kernel network stack
Used for: observing, counting, default action
```

**XDP_TX:**
```
Send packet back out the interface
Used for: port mirroring, in-kernel NAT
```

**XDP_REDIRECT:**
```
Send to another interface or AF_XDP socket
Used for: load balancing, traffic steering
```

**XDP_ABORTED:**
```
Error - drop packet and log
Used for: program errors
```

---

### 3. XDP Modes (What?)

**Driver Mode (Native XDP):**
```
Hardware support required (not all NICs)
Runs in driver (before kernel)
Fastest!
```

**Generic Mode:**
```
Runs in kernel as software fallback
Works on any NIC
Slower than driver mode but still fast
Used when driver mode not available
```

**Offload Mode:**
```
Hardware offload (SmartNIC)
Packet processing on network card
Extremely fast
Rare, requires special hardware
```

**Automatic fallback:**
```
Try driver mode
  ↓ (if supported)
Fallback to generic mode
  ↓ (if driver mode fails)
Fallback to kernel network stack
```

---

## 🔧 Hands-On Labs

### Lab 8.1: Simple Packet Counter

**Goal:** Count all packets on interface

**Program:**
```bash
cat > packet_counter.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);
    __uint(max_entries, 1);
} packet_count SEC(".maps");

SEC("xdp")
int count_packets(struct xdp_md *ctx) {
    // Get packet bounds
    void *data = (void *)(long)ctx->data;
    void *data_end = (void *)(long)ctx->data_end;
    
    // Calculate packet length
    __u64 pkt_len = data_end - data;
    
    // Increment counter
    __u32 key = 0;
    __u64 *count = bpf_map_lookup_elem(&packet_count, &key);
    if (count) {
        __sync_fetch_and_add(count, 1);
    }
    
    return XDP_PASS;  // Let packet through
}

char LICENSE[] SEC("license") = "GPL";
EOF

clang -O2 -target bpf -c packet_counter.bpf.c -o packet_counter.bpf.o
```

---

### Lab 8.2: Ethernet Header Parsing

**Goal:** Safely read Ethernet header

**Program:**
```bash
cat > eth_parser.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>
#include <linux/if_ether.h>  // Ethernet header defs
#include <linux/ip.h>        // IP header defs

struct {
    __uint(type, BPF_MAP_TYPE_HASH);
    __type(key, __u16);
    __type(value, __u64);
    __uint(max_entries, 10);
} proto_count SEC(".maps");

SEC("xdp")
int parse_eth(struct xdp_md *ctx) {
    void *data = (void *)(long)ctx->data;
    void *data_end = (void *)(long)ctx->data_end;
    
    // 1. Check room for Ethernet header
    struct ethhdr *eth = (struct ethhdr *)data;
    if ((void *)(eth + 1) > data_end)
        return XDP_DROP;  // Packet too short
    
    // 2. Now safe to read Ethernet header
    __u16 proto = eth->h_proto;
    
    // 3. Count by protocol type
    __u64 *count = bpf_map_lookup_elem(&proto_count, &proto);
    if (!count) {
        __u64 init = 1;
        bpf_map_update_elem(&proto_count, &proto, &init, 0);
    } else {
        __sync_fetch_and_add(count, 1);
    }
    
    return XDP_PASS;
}

char LICENSE[] SEC("license") = "GPL";
EOF

clang -O2 -target bpf -c eth_parser.bpf.c -o eth_parser.bpf.o
```

---

### Lab 8.3: IPv4 Header Parsing

**Goal:** Read IP header safely

**Program:**
```bash
cat > ip_parser.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>
#include <linux/if_ether.h>
#include <linux/ip.h>

struct {
    __uint(type, BPF_MAP_TYPE_HASH);
    __type(key, __u32);      // Source IP
    __type(value, __u64);    // Count
    __uint(max_entries, 1000);
} src_ip_count SEC(".maps");

SEC("xdp")
int parse_ip(struct xdp_md *ctx) {
    void *data = (void *)(long)ctx->data;
    void *data_end = (void *)(long)ctx->data_end;
    
    // Check Ethernet
    struct ethhdr *eth = (struct ethhdr *)data;
    if ((void *)(eth + 1) > data_end)
        return XDP_DROP;
    
    // Only process IPv4
    if (eth->h_proto != htons(ETH_P_IP))
        return XDP_PASS;
    
    // Check IP header
    struct iphdr *ip = (struct iphdr *)(eth + 1);
    if ((void *)(ip + 1) > data_end)
        return XDP_DROP;
    
    // Count by source IP
    __u32 src_ip = ip->saddr;
    __u64 *count = bpf_map_lookup_elem(&src_ip_count, &src_ip);
    if (!count) {
        __u64 init = 1;
        bpf_map_update_elem(&src_ip_count, &src_ip, &init, 0);
    } else {
        __sync_fetch_and_add(count, 1);
    }
    
    return XDP_PASS;
}

char LICENSE[] SEC("license") = "GPL";
EOF

clang -O2 -target bpf -c ip_parser.bpf.c -o ip_parser.bpf.o
```

---

### Lab 8.4: TCP Port Filtering

**Goal:** Filter traffic by TCP port

**Program:**
```bash
cat > port_filter.bpf.c << 'EOF'
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>
#include <linux/if_ether.h>
#include <linux/ip.h>
#include <linux/tcp.h>

SEC("xdp")
int filter_tcp_port(struct xdp_md *ctx) {
    void *data = (void *)(long)ctx->data;
    void *data_end = (void *)(long)ctx->data_end;
    
    // Parse Ethernet
    struct ethhdr *eth = (struct ethhdr *)data;
    if ((void *)(eth + 1) > data_end)
        return XDP_DROP;
    
    if (eth->h_proto != htons(ETH_P_IP))
        return XDP_PASS;
    
    // Parse IP
    struct iphdr *ip = (struct iphdr *)(eth + 1);
    if ((void *)(ip + 1) > data_end)
        return XDP_DROP;
    
    if (ip->protocol != IPPROTO_TCP)
        return XDP_PASS;
    
    // Parse TCP
    struct tcphdr *tcp = (struct tcphdr *)((void *)ip + (ip->ihl << 2));
    if ((void *)(tcp + 1) > data_end)
        return XDP_DROP;
    
    // Drop traffic to port 22 (SSH)
    if (tcp->dest == htons(22))
        return XDP_DROP;
    
    return XDP_PASS;
}

char LICENSE[] SEC("license") = "GPL";
EOF

clang -O2 -target bpf -c port_filter.bpf.c -o port_filter.bpf.o
```

---

## 📝 Review Questions

1. Why do we need bounds checking before reading packet headers?
2. What is struct xdp_md and what fields does it have?
3. What are 5 XDP actions and when to use each?
4. What's the difference between driver and generic XDP mode?
5. Why is XDP faster than kernel network stack?
6. What happens if you drop a packet in XDP?
7. How do you safely read Ethernet header?

---

## 📋 Deliverable

1. ✅ Compile all 4 lab programs
2. ✅ Diagram: packet buffer layout and bounds checking
3. ✅ Table: XDP actions and use cases
4. ✅ Code walkthrough: ip_parser program with comments
5. ✅ Answer all review questions

---

## ⬜ Next Steps

- ✅ Complete all 4 labs
- ✅ Understand packet parsing patterns
- ⬜ Next week: Advanced XDP and benchmarking

---

## 🔗 Additional Resources

- **Packet headers:** `man 7 packet`
- **XDP tutorial:** https://github.com/xdp-project/xdp-tutorial
- **Linux kernel headers:** `/usr/include/linux/`
