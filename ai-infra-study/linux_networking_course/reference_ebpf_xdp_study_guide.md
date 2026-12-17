# eBPF and XDP: from first principles to a hands-on Linux lab

## Scope and sources

This is an original beginner-friendly study guide inspired by Høiland-Jørgensen et al., *The eXpress Data Path: Fast Programmable Packet Processing in the Operating System Kernel*, ACM CoNEXT 2018, DOI [10.1145/3281411.3281443](https://doi.org/10.1145/3281411.3281443). [Accessible paper (PDF)](https://courses.grainger.illinois.edu/ece598hpn/fa2023/papers/xdp.pdf), [authors' code and data](https://github.com/tohojo/xdp-paper). The ACM page was inaccessible directly; the mirrored paper, including figures 1–4, was inspected. The [YouTube Short](https://www.youtube.com/shorts/sscbn_kryNo) was inaccessible, so this is not a transcript or a verification of its claims. Examples, analogies and lab below are original teaching material, not experiments reproduced from the paper. The lab has not been executed in a Linux VM in this session.

## 1. Networking vocabulary

Imagine a postal service. A long message may be split across envelopes. A packet is a formatted unit of information; headers describe its delivery and payload is what it carries. Ethernet frames contain IP packets, which can contain TCP segments or UDP datagrams. These are distinct layers, though engineers often say packet for all of them.

| Term | Meaning | Example |
|---|---|---|
| NIC | Network interface card; hardware that sends and receives network signals | Ethernet adapter |
| Interface | OS-visible network endpoint, physical or virtual | eth0, veth0, lo |
| Driver | Software that controls a device | Linux Ethernet driver |
| MAC address | Link-layer address | 02:00:00:00:00:01 |
| IP address | Network-layer address used for routing | 192.168.1.10 |
| Port | Transport-layer endpoint number | TCP 502 for Modbus, TCP 8080 for HTTP |
| Ethernet | Local link framing protocol | MAC addresses and EtherType |
| IP | Packet addressing and routing protocol | IPv4/IPv6 |
| TCP | Reliable ordered byte stream | HTTP/1.1 or Modbus TCP |
| UDP | Datagram transport without inherent reliable delivery | DNS queries, some telemetry |
| HTTP | Application-layer request/response protocol | GET /api/data |
| TLS | Cryptographic protection for communication | HTTPS |
| Ingress / egress | Traffic entering / leaving an interface | Receive / transmit |
| Header / payload | Delivery information / carried data | IP header and TCP segment |
| MTU | Maximum network-layer packet size for a link | Often 1500 bytes on Ethernet |
| Flow | Related packets, often identified by five fields | Source/destination IP, source/destination port, protocol |
| Socket | OS-provided communication endpoint | TCP listening socket |
| Buffer | Memory used to hold data temporarily | Receive buffer |
| Queue | Ordered collection of work or descriptors | NIC RX queue |
| PPS / Mpps | Packets per second / million packets per second | 24 Mpps = 24,000,000 packets/s |
| Throughput / latency | Work per unit time / delay of one operation | Gbps / microseconds |

Example frame (simplified; no options, VLAN, trailer or TLS):

```text
[ Ethernet header ][ IPv4 header ][ TCP header ][ HTTP bytes ]
      14 bytes         20 bytes       20 bytes      variable
```

The network stack is the OS's implementation of networking. The kernel manages hardware, memory, processes, permissions and networking. User space contains regular applications such as ASP.NET Core. Kernel space contains privileged OS code. A syscall is a controlled request into the kernel, e.g. socket(), recv(), send(). A privilege-mode transition is not necessarily a thread context switch. A context switch saves one execution context and restores another.

## 2. How packets arrive

```text
Wire -> NIC -> driver -> sk_buff -> network stack -> TCP/UDP
     -> socket receive buffer -> application -> business logic
```

`sk_buff` (SKB) is the Linux packet-management structure that holds metadata and references packet bytes. It is like an inventory record created for a parcel. It is not necessarily a second full copy of the packet. Allocating and managing it has a cost.

DMA (direct memory access) lets a device transfer bytes into RAM without the CPU copying each byte. A descriptor tells hardware/software where a buffer is. A ring is a circular queue of descriptors. RX/TX mean receive/transmit. An interrupt notifies the CPU of work; NAPI combines interrupts and polling to process batches efficiently. RSS (receive-side scaling) hashes flows to distribute traffic across NIC queues and CPU cores. A cache stores recently accessed information near the CPU; cache misses cost time. NUMA means memory access cost depends on CPU/memory placement. These details matter at very high packet rates.

## 3. The problem and the paper's idea

A general-purpose stack provides many features, some unnecessary for a simple task such as rejecting a packet. DPDK (Data Plane Development Kit) lets specialized user-space applications handle networking queues outside the conventional stack. Busy polling can reserve CPU time even when little traffic arrives. Kernel bypass is useful but changes integration, resource isolation and management requirements. It is not inherently insecure.

XDP instead brings a restricted program to an early receive location, while retaining the kernel's control of networking hardware. Packets needing regular TCP/IP can still follow the normal path. The paper compares this cooperative design with bypass solutions.

```text
NIC -> driver -> native XDP program -> PASS -> SKB -> normal stack
                              |-----> DROP -> discard
                              |-----> TX -> same interface
                              `-----> REDIRECT -> configured target
```

Imagine one million arrivals per second, 900,000 of which policy rejects. Early rejection avoids normal stack work for those 900,000. This is a hypothetical workload, not a benchmark.

## 4. eBPF vocabulary

BPF (Berkeley Packet Filter) originally enabled efficient packet filtering. cBPF means classic BPF. eBPF, historically extended BPF, is a broader restricted program execution technology. XDP (eXpress Data Path) is one networking attachment point for it, not a synonym for eBPF.

A hook is an event location where a program can be invoked; think of a callback. XDP runs on receive, TC (traffic control) handles traffic at later ingress and egress hooks, kprobes/tracepoints observe kernel events, uprobes observe user-space code, and LSM hooks relate to Linux security policy. bpftrace is a tracing tool, not XDP itself.

| Term | Meaning |
|---|---|
| Bytecode | Portable instructions for an abstract machine |
| ISA | Instruction set architecture: available operations and registers |
| VM | Here, an abstract instruction execution model, not a full guest OS |
| Clang/LLVM | Compiler toolchain that can compile restricted C to BPF bytecode |
| ELF | Object-file format carrying code, maps and metadata |
| Loader | Privileged user-space program that requests loading and attaching BPF code |
| Verifier | Kernel checks for permitted execution, memory safety and termination |
| JIT | Just-in-time compilation from BPF instructions to native CPU instructions |
| Helper | Approved kernel function callable from a BPF program |
| Map | Kernel-managed shared data structure (e.g., key/value dictionary) |
| Per-CPU map | Separate values per CPU, reducing shared-counter contention |
| Tail call | Transfer to another BPF program through an allowed mechanism |
| BTF | BPF Type Format, metadata describing types |
| CO-RE | Compile Once, Run Everywhere; relocations help handle kernel type differences |
| libbpf | C library for loading, attaching and interacting with BPF |
| bpftool | CLI for inspecting/managing BPF objects |
| Pinning | Retain references to BPF objects in bpffs so they can outlive a process |
| bpffs | BPF filesystem, commonly mounted at /sys/fs/bpf |
| Context | Event-specific object passed to the program; XDP uses xdp_md |
| data / data_end | Bounds of the accessible packet memory |

```text
C source -> Clang -> BPF object -> loader -> kernel verifier
                                            | reject if unsafe
                                            ` accept -> JIT -> attach -> run on event
```

Verification occurs at load time, not on every packet. For example, before accessing an Ethernet header, the program must establish that enough packet bytes exist. Modern BPF permits bounded loops subject to verifier constraints; do not interpret the 2018 limitations as current universal rules. The verifier is a safety mechanism, not a proof that a filtering policy is correct or that all implementation vulnerabilities are impossible. Loading programs is privileged in typical systems.

## 5. XDP actions and operating modes

| Action | Result |
|---|---|
| XDP_PASS | Continue normal receive processing |
| XDP_DROP | Discard frame early |
| XDP_TX | Send frame out the same interface |
| XDP_REDIRECT | Send to configured interface, CPU or AF_XDP socket, as supported |
| XDP_ABORTED | Abnormal termination/drop; useful for detecting program errors |

Native (driver) mode runs before ordinary SKB creation and requires driver support. Generic (SKB) mode runs later and is useful for learning and compatibility, but does not provide the same fast path. Hardware-offloaded mode requires a supported programmable NIC and has hardware-specific restrictions. Most native programs run on the host CPU, not on the NIC.

AF_XDP is a special socket family for delivering raw frames to user space. UMEM is a registered memory region holding packet buffers. Its RX/TX/FILL/COMPLETION rings coordinate buffers and ownership. Zero-copy avoids copying packet bytes between certain buffers when supported; it does not mean no memory traffic or CPU work. AF_XDP applications do not automatically get ordinary TCP stream semantics. See [kernel AF_XDP documentation](https://docs.kernel.org/networking/af_xdp.html).

## 6. Control plane and data plane

The control plane decides rules; data plane applies them on every packet. A .NET service could manage an allowlist and read counters through a native loader/helper process. The XDP program would consult a BPF map rather than call an HTTP service per packet.

```text
.NET management service -> privileged, constrained native helper -> BPF map
                                                                    ^   |
Network -> XDP program ---------------------------------------------+   |
            | update per-CPU packet counters                            |
            ` PASS -> Linux TCP/IP -> .NET application                  |
```

Maps can be hash tables, arrays or prefix tries, among other types. An LPM trie (longest prefix match) chooses the most specific matching network prefix. Control-plane map updates need defined authorization, concurrency, lifetime and rollback semantics.

## 7. Reading the paper's results

Section 1 introduces the performance/integration problem; section 2 contrasts prior approaches; section 3 describes the design; section 4 evaluates it; section 5 presents routing, DDoS protection and load balancing; sections 6–7 discuss future directions and conclusions.

Figures 1 and 2 show architecture and program execution; figure 3 shows packet-drop throughput and figure 4 CPU utilization. Section 4.1 reports the following single-core packet-drop measurements:

| Method | Mpps |
|---|---:|
| DPDK | 43.5 |
| XDP | 24 |
| Linux raw iptables | 4.8 |
| Linux with conntrack | 1.8 |

XDP is 5 times the raw Linux figure, but slower than DPDK in this benchmark. At 24 Mpps, a core has an average throughput budget of about 41.7 ns per packet (1/24,000,000 seconds). This is not measured end-to-end request latency. A 64-byte Ethernet frame consumes 84 byte-times including preamble and interframe gap, so 10 Gbps carries about 14.88 Mpps at minimum frame size. Actual throughput depends on frame size, hardware, drivers, rules and load. The paper used tuned experimental settings, including disabling certain CPU vulnerability mitigations; do not copy that security-sensitive tuning into production. DPDK's polling core remained busy while XDP CPU use varied with offered traffic in the reported experiment. No benchmark result here predicts HTTP request throughput.

Conntrack tracks network connection state. iptables/nftables configure kernel filtering rules; XDP is programmable and can act earlier, but does not replace their full functionality. A stateful firewall has knowledge of connections; a stateless filter considers individual packets or simple rules.

## 8. Use cases

- Layer-3 routing: choose the next hop by IP destination; routing tables describe paths. Forwarding means moving the actual packet. TTL limits hops; checksums detect certain data errors. Proper routing may require updating headers, resolving neighbors and handling exceptional packets.
- Inline DDoS defense: distributed denial of service overloads resources. Early filtering can reduce host CPU work for clearly unwanted traffic. It cannot recover an already saturated upstream connection. Use appropriate upstream defenses too.
- Layer-4 load balancing: distribute TCP/UDP flows among backends. Maintain flow consistency; forwarding individual packets arbitrarily would break connections. Layer-7 load balancing understands application protocols such as HTTP, normally handled outside XDP.
- Monitoring: count traffic per interface/protocol/source and export aggregated metrics rather than a user-space event for each packet.

## 9. Safe first lab: count packets without dropping them

Use a disposable Debian/Ubuntu Linux VM. The following commands are illustrative and untested here. Package availability and permissions vary. A private veth pair (virtual Ethernet cable) prevents attaching the experiment to your management interface. Do not run XDP drop experiments on an SSH-connected production NIC.

```bash
sudo apt-get update
sudo apt-get install -y clang llvm libbpf-dev linux-libc-dev iproute2 bpftool gcc
uname -r
sudo bpftool feature probe kernel
```

Create `xdp_count.c`:

```c
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>

struct {
    __uint(type, BPF_MAP_TYPE_PERCPU_ARRAY);
    __uint(max_entries, 1);
    __type(key, __u32);
    __type(value, __u64);
} packets SEC(".maps");

SEC("xdp")
int count_packets(struct xdp_md *ctx)
{
    __u32 key = 0;
    __u64 *count = bpf_map_lookup_elem(&packets, &key);
    if (count)
        (*count)++;
    return XDP_PASS;
}
char LICENSE[] SEC("license") = "GPL";
```

The map has one logical key (0) and a counter per CPU. The lookup may return null, so check it before dereferencing. XDP_PASS preserves normal delivery. This code counts incoming frames at the hook, not HTTP requests, bytes or connections.

```bash
clang -O2 -g -target bpf -I/usr/include/$(gcc -dumpmachine) -c xdp_count.c -o xdp_count.o
sudo ip netns add xdplab
sudo ip link add xdp-host type veth peer name xdp-peer
sudo ip link set xdp-peer netns xdplab
sudo ip addr add 10.203.0.1/30 dev xdp-host
sudo ip link set xdp-host up
sudo ip -n xdplab addr add 10.203.0.2/30 dev xdp-peer
sudo ip -n xdplab link set xdp-peer up
sudo ip -n xdplab link set lo up
sudo ip link set dev xdp-host xdpgeneric obj xdp_count.o sec xdp
sudo ip netns exec xdplab ping -c 5 10.203.0.1
sudo bpftool net
sudo bpftool map show
# Identify the packets map ID associated with this program:
sudo bpftool prog show
sudo bpftool map dump id MAP_ID
```

Replace MAP_ID with the numeric ID. If several maps share the same name, match the program's map_ids. Sum per-CPU values to obtain the total. The count need not equal five because ARP and other frames can also arrive. Generic mode is intentional for portability; it is not a native-XDP performance experiment. If attachment fails, inspect the verifier/CLI error; do not disable security settings to force it.

Cleanup:

```bash
sudo ip link set dev xdp-host xdpgeneric off
sudo ip link del xdp-host
sudo ip netns del xdplab
```

## 10. Packet parsing example (read only)

To recognize IPv4, first verify the Ethernet header is in bounds. Add linux/if_ether.h and bpf/bpf_endian.h to the includes. This is a snippet, not a second standalone program:

```c
void *data = (void *)(long)ctx->data;
void *end = (void *)(long)ctx->data_end;
struct ethhdr *eth = data;
if ((void *)(eth + 1) > end)
    return XDP_PASS;
if (eth->h_proto == bpf_htons(ETH_P_IP)) {
    // This is a non-VLAN IPv4 frame. Count or inspect further.
}
return XDP_PASS;
```

`bpf_htons` converts host byte order to network byte order. Real parsers must handle VLANs, IPv4 header options and fragmentation, IPv6 extension headers, truncation, and other edge cases. Validate every accessed header. Do not assume a TCP segment contains an entire Modbus or HTTP message, particularly with segmentation, retransmission and TLS.

## 11. Application to industrial adapters and simulators

For a .NET HTTP simulator with many logical endpoints on one port, XDP cannot distinguish URL routes reliably from raw frames, especially when HTTPS is used. Kestrel still handles TCP, TLS and HTTP. First measure the actual bottleneck: CPU, allocations, connection churn, TLS, serialization, socket queues, NIC drops, or client limits. Use ss -s, ip -s link, ethtool -S INTERFACE, mpstat, perf and application request metrics. XDP is interesting for packet counters, simple network admission policy or high-rate forwarding, not a universal application accelerator.

Suggested experiment: establish a baseline with no XDP; compare with the pass-and-count program; then compare equivalent filtering policies in a dedicated test network. Record packet size, PPS, throughput, CPU/core, drops and application p50/p95/p99 latency. Keep identical hardware and offered workload. Do not extrapolate packet-drop performance into number of simulators supported.

In Kubernetes, eBPF networking can be used by a CNI (Container Network Interface implementation) such as Cilium. CNI configures workload networking. A veth pair links virtual network namespaces. Not all eBPF CNI processing uses XDP. Coordinate with existing CNI attachments and policy; never blindly replace an existing program. Container root is not automatically authorized to load host BPF programs.

## 12. Review questions

1. What is the difference between eBPF and XDP? **eBPF is an execution/programming mechanism; XDP is an early receive hook.**
2. Why can native XDP drop traffic efficiently? **It can avoid SKB creation and later processing.**
3. Does XDP automatically speed up every HTTP request? **No. Passed traffic still needs normal processing and XDP adds some work.**
4. Is 24 Mpps equal to 24 million HTTP requests/s? **No; the benchmark measured packet drops.**
5. Where does a native XDP program execute? **Normally on the host CPU in driver receive context.**
6. How does user space communicate rules? **Through controlled BPF map access and a loader/control plane.**
7. What is the verifier for? **Checking restricted execution safety before load, not validating business policy.**
8. Why is generic mode useful? **Compatibility and learning, not maximum performance.**

## Further reading

- [Original 2018 paper](https://doi.org/10.1145/3281411.3281443), [accessible PDF](https://courses.grainger.illinois.edu/ece598hpn/fa2023/papers/xdp.pdf).
- [Authors' experiment repository](https://github.com/tohojo/xdp-paper).
- [XDP tutorial](https://github.com/xdp-project/xdp-tutorial).
- [XDP program type and actions](https://docs.ebpf.io/linux/program-type/BPF_PROG_TYPE_XDP/).
- [Linux AF_XDP documentation](https://docs.kernel.org/networking/af_xdp.html).

**Takeaway:** Move only the packet-level decisions that benefit from early execution into XDP. Keep complex application logic in user space and measure before optimizing.
