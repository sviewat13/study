# Linux networking, eBPF and XDP — course index

80 lessons total: original Lesson 1.1 plus 79 new lessons. The new lessons are compact guided study notes, not full-length replicas of the original. Read [LAB_SETUP.md](LAB_SETUP.md) first.

[Original lesson 1.1](01_linux_networking_fundamentals_1.1_original.md) · [Reference guide](reference_ebpf_xdp_study_guide.md)

## Module 1 — Linux networking fundamentals

- [1.1 How two computers communicate](01_linux_networking_fundamentals_1.1_original.md)
- [1.2 Bits, bytes, frames, packets and encapsulation](module_01/lesson_01_02.md)
- [1.3 Ethernet, MAC addresses and network switches](module_01/lesson_01_03.md)
- [1.4 IP addresses, subnets, ARP and routing](module_01/lesson_01_04.md)
- [1.5 Gateways, NAT and DNS](module_01/lesson_01_05.md)
- [1.6 TCP, UDP, ports and connections](module_01/lesson_01_06.md)
- [1.7 Sockets and Linux system calls](module_01/lesson_01_07.md)
- [1.8 Network namespaces, virtual Ethernet and bridges](module_01/lesson_01_08.md)
- [1.9 Docker and Kubernetes networking fundamentals](module_01/lesson_01_09.md)
- [1.10 Packet capture and network troubleshooting](module_01/lesson_01_10.md)
- [1.11 The complete journey of an HTTP request](module_01/lesson_01_11.md)
- [1.12 Hands-on laboratory and final assessment](module_01/lesson_01_12.md)

## Module 2 — NIC, DMA, interrupts and NAPI

- [2.1 NIC hardware and device drivers](module_02/lesson_02_01.md)
- [2.2 DMA and descriptor rings](module_02/lesson_02_02.md)
- [2.3 Interrupts and interrupt moderation](module_02/lesson_02_03.md)
- [2.4 NAPI polling and receive budgets](module_02/lesson_02_04.md)
- [2.5 RSS, queues and CPU affinity](module_02/lesson_02_05.md)
- [2.6 Transmit path and offloads](module_02/lesson_02_06.md)

## Module 3 — Linux kernel networking stack

- [3.1 Kernel receive path and protocol dispatch](module_03/lesson_03_01.md)
- [3.2 IP routing and local delivery](module_03/lesson_03_02.md)
- [3.3 Netfilter, nftables and connection tracking](module_03/lesson_03_03.md)
- [3.4 TCP receive processing and socket queues](module_03/lesson_03_04.md)
- [3.5 Transmit stack, traffic control and qdisc](module_03/lesson_03_05.md)

## Module 4 — Socket buffers and memory management

- [4.1 sk_buff anatomy](module_04/lesson_04_01.md)
- [4.2 Memory allocation and slab caches](module_04/lesson_04_02.md)
- [4.3 Packet copies, clones and reference counts](module_04/lesson_04_03.md)
- [4.4 CPU caches, NUMA and locality](module_04/lesson_04_04.md)
- [4.5 Socket buffers and backpressure](module_04/lesson_04_05.md)

## Module 5 — eBPF architecture and execution

- [5.1 From classic BPF to eBPF](module_05/lesson_05_01.md)
- [5.2 BPF instruction set and registers](module_05/lesson_05_02.md)
- [5.3 Hooks and program types](module_05/lesson_05_03.md)
- [5.4 Compilation, ELF and loaders](module_05/lesson_05_04.md)
- [5.5 BTF, CO-RE and program lifetime](module_05/lesson_05_05.md)

## Module 6 — Verifier, JIT compilation and BPF maps

- [6.1 Verifier fundamentals](module_06/lesson_06_01.md)
- [6.2 Packet bounds and pointer reasoning](module_06/lesson_06_02.md)
- [6.3 JIT compilation and execution cost](module_06/lesson_06_03.md)
- [6.4 BPF map types and shared state](module_06/lesson_06_04.md)
- [6.5 Map concurrency, lifetime and control plane](module_06/lesson_06_05.md)

## Module 7 — XDP programming

- [7.1 First XDP program: pass](module_07/lesson_07_01.md)
- [7.2 XDP modes and driver support](module_07/lesson_07_02.md)
- [7.3 Packet counters and per-CPU maps](module_07/lesson_07_03.md)
- [7.4 Parsing Ethernet and VLAN headers](module_07/lesson_07_04.md)
- [7.5 Parsing IPv4 and IPv6](module_07/lesson_07_05.md)
- [7.6 Parsing TCP and UDP ports](module_07/lesson_07_06.md)
- [7.7 Safe filtering and XDP_DROP](module_07/lesson_07_07.md)
- [7.8 XDP_TX and redirect concepts](module_07/lesson_07_08.md)
- [7.9 Debugging XDP and observing failures](module_07/lesson_07_09.md)
- [7.10 XDP mini-project: protocol statistics](module_07/lesson_07_10.md)

## Module 8 — AF_XDP and zero-copy networking

- [8.1 AF_XDP socket architecture](module_08/lesson_08_01.md)
- [8.2 UMEM and buffer ownership](module_08/lesson_08_02.md)
- [8.3 RX, TX, FILL and COMPLETION rings](module_08/lesson_08_03.md)
- [8.4 Copy mode and zero-copy mode](module_08/lesson_08_04.md)
- [8.5 AF_XDP design exercise and limitations](module_08/lesson_08_05.md)

## Module 9 — DPDK versus XDP

- [9.1 DPDK architecture and kernel bypass](module_09/lesson_09_01.md)
- [9.2 Busy polling versus interrupt-driven processing](module_09/lesson_09_02.md)
- [9.3 Hugepages, memory pools and queue ownership](module_09/lesson_09_03.md)
- [9.4 Compare DPDK and XDP research results](module_09/lesson_09_04.md)
- [9.5 Choosing a packet processing architecture](module_09/lesson_09_05.md)

## Module 10 — Network performance benchmarking

- [10.1 Benchmark design and reproducibility](module_10/lesson_10_01.md)
- [10.2 Bandwidth, throughput and wire rate](module_10/lesson_10_02.md)
- [10.3 Latency, jitter and percentiles](module_10/lesson_10_03.md)
- [10.4 CPU utilization and scheduling](module_10/lesson_10_04.md)
- [10.5 Network counters and drop diagnosis](module_10/lesson_10_05.md)
- [10.6 TCP throughput with iperf3](module_10/lesson_10_06.md)
- [10.7 Profiling with perf and tracing](module_10/lesson_10_07.md)
- [10.8 XDP baseline versus pass-and-count](module_10/lesson_10_08.md)
- [10.9 Application load testing and bottleneck isolation](module_10/lesson_10_09.md)
- [10.10 Performance report and experiment review](module_10/lesson_10_10.md)

## Module 11 — Kubernetes and Cilium

- [11.1 Kubernetes pod networking and CNI](module_11/lesson_11_01.md)
- [11.2 Services, routing and network policy](module_11/lesson_11_02.md)
- [11.3 Cilium architecture and eBPF hooks](module_11/lesson_11_03.md)
- [11.4 AKS networking and observability](module_11/lesson_11_04.md)
- [11.5 Safe eBPF deployment and troubleshooting in Kubernetes](module_11/lesson_11_05.md)

## Module 12 — Integration with .NET applications

- [12.1 Design .NET control plane and native helper](module_12/lesson_12_01.md)
- [12.2 Native interop and libbpf integration](module_12/lesson_12_02.md)
- [12.3 Reading and aggregating BPF statistics](module_12/lesson_12_03.md)
- [12.4 Prometheus metrics and Grafana dashboards](module_12/lesson_12_04.md)
- [12.5 Policy configuration and security boundaries](module_12/lesson_12_05.md)
- [12.6 Industrial adapter and simulator integration](module_12/lesson_12_06.md)
- [12.7 Capstone: network observability platform](module_12/lesson_12_07.md)

## Shared resources

- [Laboratory setup](LAB_SETUP.md)
- [Validation report](VALIDATION.md)
