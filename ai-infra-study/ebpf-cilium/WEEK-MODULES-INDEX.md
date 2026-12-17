# eBPF & Cilium Engineering Course - Week Modules Index

## Course Overview
**Duration:** 120 hours | **15 weeks** | **12 modules** | **Beginner-friendly hands-on learning**

This index organizes all week modules with descriptions and learning paths.

**New to Linux commands?** See the [Weeks 1–4 Linux Command Reference](WEEKS-1-4-LINUX-COMMAND-REFERENCE.md) for beginner explanations of the commands used in the foundation modules.

---

## Foundation: Linux & Networking (Weeks 1-3)

### [Week 1: Linux Operating System Fundamentals (Part 1)](Week-1-Linux-Fundamentals-Part1.md)
- **Duration:** 8 hours | **Topics:** User/kernel space, processes, threads, system calls
- **Labs:** 5 practical exercises
- **Deliverable:** System call trace and execution diagram
- **Key Skills:** Understanding kernel/userspace separation, process management

### [Week 2: Linux Fundamentals (Part 2) + TCP/IP (Part 1)](Week-2-Linux-Fundamentals-Part2-and-TCP-IP-Part1.md)
- **Duration:** 8 hours | **Topics:** File descriptors, sockets, interrupts, context switching, Ethernet/IP/ARP
- **Labs:** 8 practical exercises (network setup, ARP, routing)
- **Deliverable:** Network config, routing table, diagrams
- **Key Skills:** Understanding I/O fundamentals, basic networking protocols

### [Week 3: TCP/IP (Part 2) + Container Networking (Part 1)](Week-3-TCP-IP-Part2-and-Container-Networking-Part1.md)
- **Duration:** 8 hours | **Topics:** TCP handshake, flow control, UDP, HTTP, Modbus, namespaces, veth, bridges
- **Labs:** 7 practical exercises (packet capture, namespace creation, bridge setup)
- **Deliverable:** TCP handshake capture, namespace networking lab, bridge diagrams
- **Key Skills:** Protocol analysis, container networking fundamentals

---

## eBPF Fundamentals (Weeks 4-6)

### [Week 4: Container Networking (Part 2) + eBPF Architecture (Part 1)](Week-4-Container-Networking-Part2-and-eBPF-Architecture-Part1.md)
- **Duration:** 8 hours | **Topics:** Docker networking, Netfilter/NAT, eBPF bytecode, verifier, program types
- **Labs:** 5 practical exercises (Docker networking, eBPF compilation, program types)
- **Deliverable:** Docker diagram, eBPF bytecode inspection, verifier examples
- **Key Skills:** Understanding eBPF safety model, program types

### [Week 5: eBPF Architecture (Part 2) + Toolchain](Week-5-eBPF-Architecture-Part2-and-Toolchain.md)
- **Duration:** 8 hours | **Topics:** BPF maps, ring buffers, Clang/LLVM, libbpf, BTF, CO-RE
- **Labs:** 5 practical exercises (map creation, ring buffer, compilation)
- **Deliverable:** Compiled eBPF programs, user-space loader, BTF inspection
- **Key Skills:** eBPF development workflow, map programming, portable eBPF

### [Week 6: eBPF Tracing with bpftrace](Week-6-eBPF-Tracing-with-bpftrace.md)
- **Duration:** 8 hours | **Topics:** Tracepoints, kprobes, uprobes, bpftrace scripts, event aggregation, latency
- **Labs:** 8 practical exercises (syscall counting, latency measurement, process tracking)
- **Deliverable:** Tracing scripts, latency histograms, process lifecycle events
- **Key Skills:** System observability, event collection, performance measurement

---

## eBPF Programming & XDP (Weeks 7-9)

### [Week 7: eBPF C Programming (Part 1)](Week-7-eBPF-Programming-in-C-Part1.md)
- **Duration:** 8 hours | **Topics:** C fundamentals for eBPF, pointers, structs, integers, BPF map programming
- **Labs:** 5 practical exercises (counter maps, process tracking, ring buffers, verifier constraints)
- **Deliverable:** Compiled C programs, verifier-safe code examples
- **Key Skills:** eBPF C programming, verifier constraints, kernel data structures

### [Week 8: eBPF C Programming (Part 2) + XDP (Part 1)](Week-8-eBPF-C-Programming-Part2-and-XDP-Part1.md)
- **Duration:** 8 hours | **Topics:** Packet parsing, bounds checking, XDP architecture, actions, modes
- **Labs:** 4 practical exercises (packet counter, Ethernet/IP/TCP parsing, port filtering)
- **Deliverable:** Packet parser programs, XDP action examples, bounds checking patterns
- **Key Skills:** Safe packet header parsing, XDP program development

### [Week 9: Advanced XDP (Part 2) + Benchmarking (Part 1)](Week-9-Advanced-XDP-and-Benchmarking-Part1.md)
- **Duration:** 8 hours | **Topics:** XDP redirect, AF_XDP, zero-copy, traffic control, performance measurement
- **Labs:** 4 practical exercises (baseline iperf3, CPU profiling, XDP performance testing)
- **Deliverable:** Performance baselines, CPU profile output, comparison data
- **Key Skills:** Performance benchmarking, XDP optimization, measurement techniques

---

## Kubernetes & Networking (Weeks 10-11)

### [Week 10: Advanced Benchmarking (Part 2) + Kubernetes Intro](Week-10-Advanced-Benchmarking-and-Kubernetes-Intro.md)
- **Duration:** 8 hours | **Topics:** Performance tuning, XDP paper analysis, Kubernetes fundamentals, CNI, kube-proxy
- **Labs:** 5 practical exercises (CPU profiling, cluster setup, kube-proxy inspection)
- **Deliverable:** Performance profiles, Kubernetes networking diagram, kube-proxy rules
- **Key Skills:** Kubernetes networking architecture, performance analysis

### [Week 11: Kubernetes Networking Deep Dive](Week-11-Kubernetes-Networking-Deep-Dive.md)
- **Duration:** 8 hours | **Topics:** Pod IP assignment (IPAM), overlay vs native routing, DNS, NetworkPolicy
- **Labs:** 5 practical exercises (pod networking inspection, cross-node communication, DNS, policies)
- **Deliverable:** Network configuration output, routing table, NetworkPolicy testing
- **Key Skills:** Kubernetes networking internals, policy enforcement

---

## Cilium & eBPF-based Networking (Weeks 12-15)

### [Week 12: Cilium Architecture and Installation](Week-12-Cilium-Architecture-and-Installation.md)
- **Duration:** 8 hours | **Topics:** Cilium components, eBPF datapath, endpoint identities, kube-proxy replacement
- **Labs:** 6 practical exercises (installation, agent inspection, app deployment, endpoint listing)
- **Deliverable:** Working Cilium cluster, endpoint list, eBPF programs loaded
- **Key Skills:** Cilium architecture understanding, cluster setup

### [Week 13: Cilium Network Policies and Security](Week-13-Cilium-Network-Policies-and-Security.md)
- **Duration:** 8 hours | **Topics:** CiliumNetworkPolicy, L3/L4/L7 rules, Hubble visualization, policy enforcement
- **Labs:** 5 practical exercises (policy creation, L7 rules, Hubble monitoring, troubleshooting)
- **Deliverable:** Working policies, Hubble visualizations, policy test results
- **Key Skills:** Network security policy design, traffic visualization

### [Week 14: Cilium Operations and Troubleshooting](Week-14-Cilium-Operations-and-Troubleshooting.md)
- **Duration:** 8 hours | **Topics:** Metrics, monitoring, debugging dropped packets, DNS issues, performance troubleshooting
- **Labs:** 6 practical exercises (metrics setup, Prometheus/Grafana, diagnostics, performance profiling)
- **Deliverable:** Monitoring setup, Grafana dashboard, troubleshooting examples
- **Key Skills:** Operational monitoring, debugging network issues

### [Week 15: Capstone Project - Secure Industrial Simulator](Week-15-Capstone-Project.md)
- **Duration:** 8 hours | **Topics:** Integration, security testing, benchmarking, documentation
- **Project:** Complete Kubernetes + Cilium + .NET + Modbus simulator
- **Deliverable:** Working cluster, security tests, benchmarks, complete documentation
- **Key Skills:** System integration, project delivery, real-world application

---

## Learning Paths

### Quick Start (Weeks 1-6): eBPF Fundamentals
Focus: Understanding eBPF and running basic tracing
- Complete Weeks 1-6
- Skip: advanced XDP, Kubernetes details

### Networking Focus (Weeks 1-11): Deep Kubernetes Networking
Focus: Kubernetes networking architecture
- Complete Weeks 1-11
- Skip: advanced eBPF programming

### Full Stack (Weeks 1-15): Complete Master
Focus: Everything - from Linux kernel to Cilium operations
- Complete all 15 weeks
- Target: Platform engineers, security engineers, DevOps architects

---

## Prerequisites

**Hardware:**
- Linux-based system (VM or native)
- 4+ CPU cores, 8GB+ RAM
- 10GB free disk space

**Software:**
- Linux kernel 5.4+ (Ubuntu 20.04 LTS or newer)
- Docker or container runtime
- kubectl and kind (Kubernetes in Docker)
- C compiler (clang), Go, Python3

**Knowledge:**
- Basic Linux shell commands
- General programming concepts
- Docker/containers familiarity
- Kubernetes concepts (pods, services, namespaces)

---

## Deliverables Summary

By completing this course, you will produce:

1. **Linux & Networking** (Weeks 1-3)
   - System call traces, network diagrams, packet captures

2. **eBPF Development** (Weeks 4-6)
   - Compiled eBPF programs, tracing scripts, bytecode analysis

3. **Packet Processing** (Weeks 7-9)
   - XDP programs, packet parsers, performance benchmarks

4. **Kubernetes** (Weeks 10-11)
   - Network policies, DNS verification, routing tables

5. **Cilium Deployment** (Weeks 12-14)
   - Working Cilium cluster, security policies, monitoring setup

6. **Capstone** (Week 15)
   - Complete production-ready Kubernetes network with Cilium

---

## Recommended Study Schedule

### Full-time (8 hours/week = ~2 hours/day)
- 15 weeks total
- Perfect for: Dedicated learning, bootcamp, corporate training

### Part-time (4 hours/week = ~1 hour/day)
- 30 weeks total (7.5 months)
- Perfect for: Working professionals, self-paced learning

### Intensive (20 hours/week = intensive bootcamp)
- 6 weeks total
- Perfect for: Career changers, immersive programs

---

## Tips for Success

1. **Don't skip labs** - Hands-on practice is essential
2. **Experiment** - Try variations on each exercise
3. **Document** - Keep notes and screenshots
4. **Troubleshoot** - Solve problems yourself first
5. **Share** - Discuss with others learning
6. **Deep dive** - Read referenced papers and docs
7. **Build projects** - Apply knowledge to your use cases

---

## Resources

- **Official Docs:** https://ebpf.io/, https://docs.cilium.io/
- **Linux Kernel:** https://www.kernel.org/doc/html/latest/bpf/
- **XDP Tutorial:** https://github.com/xdp-project/xdp-tutorial
- **bpftrace:** https://github.com/iovisor/bpftrace
- **Kubernetes:** https://kubernetes.io/docs/

---

## Next Steps After Course

✅ **Completed Course?** Now you can:
1. Deploy Cilium on production clusters
2. Write custom eBPF programs
3. Troubleshoot Kubernetes networking
4. Contribute to open source projects
5. Design and implement network security
6. Optimize cloud infrastructure

---

**Last Updated:** December 2024
**Total Content:** 120 hours of structured learning
**Status:** ✅ All 15 weeks complete with labs and deliverables
