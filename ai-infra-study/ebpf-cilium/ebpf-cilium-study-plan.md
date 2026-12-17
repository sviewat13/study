# Course B — eBPF / Cilium Engineering

**120 hours | 12 modules | 15 weeks at 8 hours/week**

## Goal and scope

Understand Linux packet processing, write basic eBPF/XDP programs, and operate, secure and troubleshoot Kubernetes networking with Cilium. The target is practical AI systems and platform engineering competence, not Linux kernel maintainer-level mastery. The hours are estimates.

Prerequisites: general programming, basic Linux shell, Docker and Kubernetes concepts. Learn necessary C and Go fundamentals in context. Use a disposable Ubuntu Linux VM (native Linux also works) with a supported kernel, BTF, appropriate privileges and snapshots. A VM is preferable to WSL for labs needing predictable kernel/network capabilities; native-driver XDP and hardware offload depend on the NIC and driver. Use isolated network namespaces, veth devices and a disposable kind cluster. Never attach experimental programs or modify network rules on a production interface. Capture only your lab traffic.

## Modules (10 hours each)

### B1 — Linux operating system fundamentals
- [ ] B1.1 (2h): User space, kernel space, processes, threads and system calls.
- [ ] B1.2 (2h): File descriptors, sockets, interrupts and context switching.
- [ ] B1.3 (2h): Namespaces, cgroups, containers and isolation.
- [ ] B1.4 (2h): Explore `strace`, `ps`, `/proc`, `lsns`, `vmstat`, `pidstat`.
- [ ] B1.5 (2h): Follow a simple .NET HTTP request from application to system calls.

**Deliverable:** System call trace and annotated execution diagram. **Pass:** distinguish kernel work from application work.

### B2 — TCP/IP and packet fundamentals
- [ ] B2.1 (2h): Ethernet, MAC, IP, subnetting, routing, ARP and neighbor discovery.
- [ ] B2.2 (2h): TCP, UDP, ports, three-way handshake, retransmission and flow control.
- [ ] B2.3 (2h): HTTP and Modbus TCP as application protocols; sockets and connections.
- [ ] B2.4 (2h): `ip addr`, `ip route`, `ip neigh`, `ss`, `ping`, `tcpdump`.
- [ ] B2.5 (2h): Capture a lab TCP connection and explain each protocol header.

**Deliverable:** Packet capture with annotated handshake and request/response. **Pass:** distinguish packets, TCP streams, ports and application messages.

### B3 — Linux and container networking
- [ ] B3.1 (2h): NIC receive/transmit, queues, NAPI, socket buffers and packet processing path.
- [ ] B3.2 (2h): Network namespaces, veth, bridges and routes.
- [ ] B3.3 (2h): Netfilter, nftables, NAT and connection tracking concepts.
- [ ] B3.4 (2h): Build two network namespaces linked by veth; inspect traffic.
- [ ] B3.5 (2h): Map Docker container networking and host port forwarding to the same primitives.

**Deliverable:** Reproducible namespace networking lab. **Pass:** trace a packet between containers and explain NAT.

### B4 — eBPF architecture and toolchain
- [ ] B4.1 (2h): eBPF bytecode, instruction set, program types and attachment hooks.
- [ ] B4.2 (2h): Verifier, JIT compiler, helper functions and safety constraints.
- [ ] B4.3 (2h): BPF maps, ring buffers and communication with user space.
- [ ] B4.4 (2h): Clang/LLVM, ELF object files, libbpf, BTF and CO-RE concepts.
- [ ] B4.5 (2h): Check kernel features with `bpftool feature probe`; inspect loaded programs and maps.

**Deliverable:** Toolchain setup and eBPF lifecycle diagram. **Pass:** explain compile, verify, load, attach and detach.

### B5 — eBPF tracing with bpftrace
- [ ] B5.1 (2h): Tracepoints, kprobes, uprobes and event aggregation.
- [ ] B5.2 (2h): Count process execution and selected system calls using bpftrace.
- [ ] B5.3 (2h): Histograms, latency and filtering by PID or process name.
- [ ] B5.4 (2h): Observe TCP-related events and compare with `ss` and `tcpdump`.
- [ ] B5.5 (2h): Diagnose a deliberately slow local HTTP server; document what is measured.

**Deliverable:** Three small tracing scripts and an analysis report. **Pass:** choose the appropriate tracing hook and explain measurement overhead.

### B6 — eBPF programming in C
- [ ] B6.1 (2h): C pointers, structs, integer types, bounds and compiler basics.
- [ ] B6.2 (2h): Compile and load a minimal libbpf-bootstrap example.
- [ ] B6.3 (2h): Implement a counter with a BPF map and read results from user space.
- [ ] B6.4 (2h): Send structured events via a ring buffer; handle lost events.
- [ ] B6.5 (2h): Inspect verifier output and fix a deliberately invalid lab program.

**Deliverable:** Minimal C eBPF program plus userspace loader. **Pass:** explain verifier-safe access, map lifetime and cleanup.

### B7 — XDP packet processing
- [ ] B7.1 (2h): XDP position in ingress, driver/native versus generic modes, XDP actions.
- [ ] B7.2 (2h): Read sections 1–3 of the 2018 XDP paper; identify motivation and design.
- [ ] B7.3 (2h): Attach a pass-through packet counter to an isolated lab interface.
- [ ] B7.4 (2h): Safely parse Ethernet, IPv4 and TCP/UDP headers with bounds checks.
- [ ] B7.5 (2h): Implement a lab-only filter for selected traffic; verify both allowed and blocked flows, detach and clean up.

**Deliverable:** XDP packet counter and bounded parser. **Pass:** explain why early packet processing can reduce overhead, and what XDP cannot infer from arbitrary TCP packets.

### B8 — Advanced packet processing and benchmarking
- [ ] B8.1 (2h): Traffic control (tc) ingress/egress hooks versus XDP and socket hooks.
- [ ] B8.2 (2h): Hash maps, per-CPU counters and concurrency considerations.
- [ ] B8.3 (2h): XDP redirect, AF_XDP and zero-copy concepts (hardware-dependent).
- [ ] B8.4 (2h): Benchmark baseline versus instrumented lab traffic with `iperf3`; record CPU and throughput.
- [ ] B8.5 (2h): Read the XDP paper evaluation; distinguish VM/generic-mode results from native hardware results.

**Deliverable:** Measured performance comparison and limitations. **Pass:** distinguish packets/s, bits/s, CPU cost, and application latency.

### B9 — Kubernetes networking fundamentals
- [ ] B9.1 (2h): Pod IPs, Services, ClusterIP, NodePort and DNS.
- [ ] B9.2 (2h): CNI (Container Network Interface), IPAM and kube-proxy responsibilities.
- [ ] B9.3 (2h): Overlay versus native routing, encapsulation and MTU.
- [ ] B9.4 (2h): Deploy two apps and a Service on a disposable kind cluster.
- [ ] B9.5 (2h): Trace pod-to-pod and pod-to-Service requests; inspect endpoints and routes.

**Deliverable:** Kubernetes traffic-path diagram. **Pass:** explain pod IP versus service virtual IP and why DNS resolution differs from connection success.

### B10 — Cilium architecture and installation
- [ ] B10.1 (2h): Cilium agent/operator, eBPF datapath and endpoint identities.
- [ ] B10.2 (2h): Cilium routing, service load balancing and kube-proxy replacement concepts.
- [ ] B10.3 (2h): Create a fresh kind cluster configured for Cilium per stable docs; install and validate.
- [ ] B10.4 (2h): Inspect `cilium status`, `cilium connectivity test` and endpoint information.
- [ ] B10.5 (2h): Compare Cilium's packet path with traditional Kubernetes networking.

**Deliverable:** Working Cilium lab and architecture notes. **Pass:** explain agent control-plane work versus kernel datapath work.

### B11 — Cilium network security and Hubble
- [ ] B11.1 (2h): Kubernetes NetworkPolicy, default deny, identity/label based policies.
- [ ] B11.2 (2h): CiliumNetworkPolicy and L3/L4 versus L7 enforcement concepts.
- [ ] B11.3 (2h): Deploy a .NET client, Modbus simulator and mock unauthorized client; permit only intended access to TCP 502.
- [ ] B11.4 (2h): Enable Hubble; inspect allowed/dropped flows and DNS events as supported by the configuration.
- [ ] B11.5 (2h): Diagnose deliberately misconfigured policy, DNS or Service; collect evidence before and after fixing.

**Deliverable:** Policy YAML, allow/deny tests and Hubble observations. **Pass:** demonstrate that authorized clients can connect and unauthorized clients cannot. Port-level rules do not parse Modbus function codes; application-layer authorization is separate.

### B12 — Operations, AKS integration and capstone
- [ ] B12.1 (2h): Hubble/Prometheus/Grafana metrics and alert design.
- [ ] B12.2 (2h): Debugging dropped packets, DNS, MTU, node routing and policy issues.
- [ ] B12.3 (2h): Azure CNI powered by Cilium; compare supported managed features with self-managed Cilium.
- [ ] B12.4 (2h): Capstone benchmark with baseline versus policy-enabled configuration; measure latency, throughput and CPU.
- [ ] B12.5 (2h): Finalize architecture, tests, runbook and cleanup.

**Deliverable:** Operational Cilium test cluster, reproducible security tests and a performance/troubleshooting report. **Pass:** troubleshoot a network failure from symptoms to a documented root cause.

## Weekly sequence (8 hours/week)

| Week | Coverage |
|---|---|
| 1 | B1 first 8h |
| 2 | B1 final 2h + B2 first 6h |
| 3 | B2 final 4h + B3 first 4h |
| 4 | B3 final 6h + B4 first 2h |
| 5 | B4 final 8h |
| 6 | B5 first 8h |
| 7 | B5 final 2h + B6 first 6h |
| 8 | B6 final 4h + B7 first 4h |
| 9 | B7 final 6h + B8 first 2h |
| 10 | B8 final 8h |
| 11 | B9 first 8h |
| 12 | B9 final 2h + B10 first 6h |
| 13 | B10 final 4h + B11 first 4h |
| 14 | B11 final 6h + B12 first 2h |
| 15 | B12 final 8h |

## Capstone — Secure industrial simulator network

Deploy a local Kubernetes cluster with Cilium, a .NET REST API/test runner, one or more Modbus TCP simulators, a mock unauthorized client and Hubble. Apply explicit traffic policies (including DNS and required dependencies), verify permitted/denied connections, observe flows, benchmark with comparable workloads and troubleshoot a deliberately induced configuration fault. Collect source, YAML, test output, measurements and a cleanup guide. The capstone is integrated into B9–B12. AKS validation is optional and should use a separate test cluster, not an existing production cluster.

## Official reading and practical references

- [eBPF introduction and tutorials](https://ebpf.io/get-started/)
- [Linux kernel BPF documentation](https://docs.kernel.org/bpf/)
- [libbpf overview](https://www.kernel.org/doc/html/latest/bpf/libbpf/libbpf_overview.html)
- [libbpf-bootstrap](https://github.com/libbpf/libbpf-bootstrap)
- [bpftrace documentation](https://bpftrace.org/docs/)
- [XDP tutorial](https://github.com/xdp-project/xdp-tutorial)
- [The eXpress Data Path (CoNEXT 2018)](https://doi.org/10.1145/3281411.3281443)
- [Kubernetes networking](https://kubernetes.io/docs/concepts/services-networking/)
- [Cilium documentation](https://docs.cilium.io/en/stable/)
- [Cilium BPF and XDP reference](https://docs.cilium.io/en/stable/reference-guides/bpf/)
- [Cilium on kind](https://docs.cilium.io/en/stable/installation/kind/)
- [Hubble setup](https://docs.cilium.io/en/stable/gettingstarted/hubble_setup/)
- [AKS network policy guidance](https://learn.microsoft.com/en-us/azure/aks/network-policy-best-practices)

## Study method

At 8 hours/week: roughly 2h reading, 4h labs, 1h troubleshooting and 1h review/notes. Record kernel, tool and Cilium versions. Each lesson should define terminology, introduce a simple analogy, draw the internal mechanism, include practical C or shell examples, provide a lab and end with review questions. Learn the protocol and kernel mechanism before memorizing commands.
