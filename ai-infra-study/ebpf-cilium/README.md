# eBPF & Cilium Engineering Study Course
## Complete 15-Week Beginner-Friendly Hands-On Learning Program

📚 **120 hours of structured learning** | 🔬 **50+ hands-on labs** | 🎯 **Real-world capstone project**

---

## 🎯 What You'll Learn

This comprehensive course takes you from Linux kernel basics to deploying production-ready Cilium clusters with eBPF-based networking.

### By Week 15, You Can:

✅ Understand Linux kernel internals (processes, memory, syscalls)  
✅ Analyze network protocols (Ethernet, IP, TCP, UDP, HTTP, Modbus)  
✅ Write eBPF programs in C (tracing, networking, security)  
✅ Debug with eBPF tools (bpftrace, Hubble, perf)  
✅ Design Kubernetes networks (CNI, services, DNS)  
✅ Deploy and secure Cilium on K8s clusters  
✅ Enforce network policies with eBPF datapath  
✅ Monitor and troubleshoot network issues  
✅ Benchmark performance and optimize  
✅ Build real production systems  

---

## 📋 Course Structure

### 15 Weeks, 12 Core Modules

| Week | Module | Topics | Hours |
|------|--------|--------|-------|
| 1 | Linux Fundamentals (Part 1) | User/kernel space, processes, threads, syscalls | 8 |
| 2 | Linux Fundamentals (Part 2) + TCP/IP (Part 1) | File descriptors, sockets, interrupts, Ethernet, IP, ARP | 8 |
| 3 | TCP/IP (Part 2) + Container Networking (Part 1) | TCP handshake, UDP, HTTP, namespaces, veth, bridges | 8 |
| 4 | Container Networking (Part 2) + eBPF Architecture (Part 1) | Docker networking, Netfilter, NAT, eBPF bytecode, verifier | 8 |
| 5 | eBPF Architecture (Part 2) + Toolchain | BPF maps, ring buffers, Clang/LLVM, libbpf, BTF, CO-RE | 8 |
| 6 | eBPF Tracing with bpftrace | Tracepoints, kprobes, uprobes, bpftrace scripts, latency | 8 |
| 7 | eBPF C Programming (Part 1) | C fundamentals, pointers, structs, map programming | 8 |
| 8 | eBPF C Programming (Part 2) + XDP (Part 1) | Packet parsing, bounds checking, XDP architecture, actions | 8 |
| 9 | Advanced XDP (Part 2) + Benchmarking (Part 1) | XDP redirect, AF_XDP, zero-copy, iperf3, CPU profiling | 8 |
| 10 | Benchmarking (Part 2) + Kubernetes Intro | Performance tuning, Kubernetes networking, CNI, kube-proxy | 8 |
| 11 | Kubernetes Networking Deep Dive | IPAM, overlay vs native routing, DNS, NetworkPolicy | 8 |
| 12 | Cilium Architecture & Installation | Cilium components, eBPF datapath, identities, kube-proxy replacement | 8 |
| 13 | Cilium Network Policies & Security | CiliumNetworkPolicy, L3/L4/L7 rules, Hubble visualization | 8 |
| 14 | Cilium Operations & Troubleshooting | Metrics, monitoring, debugging, DNS, MTU, performance | 8 |
| 15 | Capstone Project | Complete secure industrial simulator network | 8 |

**Total: 120 hours | 15 weeks at 8 hours/week | 50+ labs | 1 capstone project**

---

## 🗂️ Files in This Course

### Core Documentation
- **[WEEK-MODULES-INDEX.md](WEEK-MODULES-INDEX.md)** - Complete index of all 15 weeks
- **[QUICK-REFERENCE-CHEATSHEET.md](QUICK-REFERENCE-CHEATSHEET.md)** - Commands, syntax, one-liners
- **[ebpf-cilium-study-plan.md](../ebpf-cilium-study-plan.md)** - Original study plan

### Weekly Modules (Click to Start)
1. [Week 1: Linux OS Fundamentals](Week-1-Linux-Fundamentals-Part1.md)
2. [Week 2: Linux Fundamentals Part 2 + TCP/IP Part 1](Week-2-Linux-Fundamentals-Part2-and-TCP-IP-Part1.md)
3. [Week 3: TCP/IP Part 2 + Container Networking](Week-3-TCP-IP-Part2-and-Container-Networking-Part1.md)
4. [Week 4: Container Networking Part 2 + eBPF Architecture](Week-4-Container-Networking-Part2-and-eBPF-Architecture-Part1.md)
5. [Week 5: eBPF Architecture Part 2 + Toolchain](Week-5-eBPF-Architecture-Part2-and-Toolchain.md)
6. [Week 6: eBPF Tracing with bpftrace](Week-6-eBPF-Tracing-with-bpftrace.md)
7. [Week 7: eBPF C Programming Part 1](Week-7-eBPF-Programming-in-C-Part1.md)
8. [Week 8: eBPF C Programming Part 2 + XDP Part 1](Week-8-eBPF-C-Programming-Part2-and-XDP-Part1.md)
9. [Week 9: Advanced XDP + Benchmarking Part 1](Week-9-Advanced-XDP-and-Benchmarking-Part1.md)
10. [Week 10: Benchmarking Part 2 + Kubernetes Intro](Week-10-Advanced-Benchmarking-and-Kubernetes-Intro.md)
11. [Week 11: Kubernetes Networking Deep Dive](Week-11-Kubernetes-Networking-Deep-Dive.md)
12. [Week 12: Cilium Architecture & Installation](Week-12-Cilium-Architecture-and-Installation.md)
13. [Week 13: Cilium Network Policies & Security](Week-13-Cilium-Network-Policies-and-Security.md)
14. [Week 14: Cilium Operations & Troubleshooting](Week-14-Cilium-Operations-and-Troubleshooting.md)
15. [Week 15: Capstone Project](Week-15-Capstone-Project.md)

---

## 🎓 Prerequisites

### Hardware
- Linux-based system (Ubuntu 20.04 LTS or newer recommended)
- 4+ CPU cores
- 8GB+ RAM
- 10GB free disk space

### Software
```bash
# Install required tools
sudo apt-get update
sudo apt-get install -y \
  linux-headers-$(uname -r) \
  clang llvm \
  python3 python3-pip \
  golang \
  docker.io \
  build-essential

# Install kubectl and kind
curl -LO "https://dl.k8s.io/release/$(curl -L -s https://dl.k8s.io/release/stable.txt)/bin/linux/amd64/kubectl"
sudo install -o root -g root -m 0755 kubectl /usr/local/bin/kubectl

curl -Lo ./kind https://kind.sigs.k8s.io/dl/latest/kind-linux-amd64
chmod +x ./kind
sudo mv ./kind /usr/local/bin/kind
```

### Knowledge
- Basic Linux shell commands
- General programming concepts (loops, functions, variables)
- Comfortable reading code (Python, Go, C)
- Understand containers/Docker basics

---

## 🚀 Getting Started

### Step 1: Choose Your Path

**Option A: Full Stack (Weeks 1-15) - 120 hours**
- Complete beginner journey
- Deepest understanding
- Best for: Dedicated learners, career changers

**Option B: Networking Focus (Weeks 1-11) - 88 hours**
- Skip advanced XDP details
- Focus on Kubernetes + Cilium
- Best for: DevOps engineers, platform engineers

**Option C: eBPF Focus (Weeks 1-9) - 72 hours**
- Deep eBPF fundamentals
- Include tracing and XDP
- Skip Kubernetes details
- Best for: Systems engineers, perf engineers

### Step 2: Set Up Your Environment

```bash
# Create workspace
mkdir -p ~/ebpf-study
cd ~/ebpf-study

# Create symlink to course materials
ln -s /path/to/course/materials ./modules

# Verify setup
cd modules
ls Week-*.md
```

### Step 3: Start Week 1

```bash
# Open Week 1 module
cat Week-1-Linux-Fundamentals-Part1.md | less

# Or your favorite editor
code Week-1-Linux-Fundamentals-Part1.md
```

### Step 4: Follow the Structure

Each week module includes:
- 📚 **Concepts** - Beginner-friendly explanations
- 🔧 **Labs** - Hands-on exercises (2-5 per week)
- 📝 **Review Questions** - Test your understanding
- 📋 **Deliverables** - What to produce
- ✅ **Checklist** - Completion tracking

---

## 💡 Tips for Success

### Study Habits
1. **Dedicated Time** - 2 hours per day, same time each day
2. **Full Labs** - Don't skip exercises - they reinforce concepts
3. **Experiment** - Try variations on each lab
4. **Document** - Keep notes and screenshots
5. **Troubleshoot** - Solve problems yourself before asking

### Labs Approach
1. Read the lab description
2. Run all commands step-by-step
3. Understand what each output means
4. Modify the lab (try different values)
5. Write down key learnings

### When Stuck
1. Re-read the concept section
2. Check QUICK-REFERENCE-CHEATSHEET.md
3. Review similar earlier labs
4. Look at official documentation links
5. Try a simplified version first

---

## 📊 Learning Outcomes by Week

| Week | Skill Level | Key Capability | Confidence |
|------|-----------|-----------------|-----------|
| 1-3 | Beginner | Understand Linux & networking | 30% |
| 4-6 | Beginner+ | Write basic eBPF programs | 50% |
| 7-9 | Intermediate | Write XDP packet processors | 60% |
| 10-11 | Intermediate+ | Design Kubernetes networks | 70% |
| 12-14 | Advanced | Deploy & operate Cilium | 80% |
| 15 | Advanced+ | Build production systems | 90% |

---

## 🎯 Real-World Applications

### After Completing This Course, You Can:

**Platform Engineering**
- Design and implement Kubernetes networks
- Optimize cluster networking performance
- Troubleshoot connectivity issues

**Security Engineering**
- Implement network policies and enforcement
- Monitor and audit network traffic
- Detect and prevent attacks

**DevOps / SRE**
- Deploy and maintain Cilium
- Monitor application networks
- Optimize performance
- Troubleshoot network issues

**Systems Engineering**
- Write eBPF tracing tools
- Analyze system performance
- Optimize kernel behavior
- Debug hard problems

---

## 📚 Additional Resources

### Official Documentation
- **eBPF.io:** https://ebpf.io/
- **Cilium:** https://docs.cilium.io/
- **Linux Kernel BPF:** https://www.kernel.org/doc/html/latest/bpf/
- **Kubernetes:** https://kubernetes.io/docs/

### Books & Papers
- "Linux Kernel Networking" - Rami Rosen
- "eXpress Data Path" (XDP) - CoNEXT 2018 paper (linked in Week 9)
- "Kubernetes in Action" - Marko Luksa

### Videos & Tutorials
- Linux Foundation eBPF courses on YouTube
- Cilium weekly office hours (cilium.io)
- Kubernetes community documentation

### Community
- **GitHub:** https://github.com/cilium/cilium
- **Slack:** #cilium channel in Kubernetes Slack
- **Forums:** Stack Overflow [cilium], [ebpf], [kubernetes-networking]

---

## ✅ Completion Checklist

Track your progress:

```
Foundation (Weeks 1-3)
[ ] Week 1 complete with all 5 labs
[ ] Week 2 complete with all 8 labs  
[ ] Week 3 complete with all 7 labs
[ ] All deliverables collected

eBPF Basics (Weeks 4-6)
[ ] Week 4 complete with all 5 labs
[ ] Week 5 complete with all 5 labs
[ ] Week 6 complete with all 8 labs
[ ] eBPF programs compile and run

Programming (Weeks 7-9)
[ ] Week 7 complete with all 5 labs
[ ] Week 8 complete with all 4 labs
[ ] Week 9 complete with all 4 labs
[ ] XDP programs working

Kubernetes (Weeks 10-11)
[ ] Week 10 complete with all 5 labs
[ ] Week 11 complete with all 5 labs
[ ] Kubernetes cluster running

Cilium (Weeks 12-14)
[ ] Week 12 complete with Cilium deployed
[ ] Week 13 complete with policies working
[ ] Week 14 complete with monitoring setup

Capstone (Week 15)
[ ] Project deployed and running
[ ] All security tests passing
[ ] Performance benchmarks collected
[ ] Final documentation complete
```

---

## 🎓 After Course: Next Steps

### Immediate (Week 1-2 after completion)
1. ✅ Deploy Cilium on a test cluster
2. ✅ Write custom network policies
3. ✅ Monitor a real application
4. ✅ Troubleshoot an actual network issue

### Short-term (Month 1-2)
1. 🔧 Contribute to Cilium project
2. 📝 Write a blog post about eBPF
3. 👥 Present to your team
4. 🚀 Deploy Cilium to production (test environment)

### Long-term (Month 3-6)
1. 🏢 Deploy to production clusters
2. 💻 Write custom eBPF tools
3. 🌟 Become go-to expert on team
4. 🤝 Mentor others

---

## 📞 Support & FAQ

### I'm stuck on a lab
1. Check QUICK-REFERENCE-CHEATSHEET.md first
2. Review the concept section in the same week
3. Look at earlier similar labs
4. Try a simpler version first
5. Check the official documentation links

### This is too hard
- Good! It means you're learning
- Slow down - take 2 weeks per module instead of 1
- Do each lab 3-4 times
- Explain concepts to others
- Review previous weeks

### This is too easy
- Excellent! Try:
  - Modifying labs (different parameters)
  - Combining concepts from different weeks
  - Reading referenced papers (Week 9, 10)
  - Contributing to open source
  - Teaching others

### I want to skip to Cilium
- Not recommended (you'll be lost)
- Minimum: Weeks 1-5 + Week 12-15
- Better: Weeks 1-11 + Week 12-15
- Best: All 15 weeks

---

## 📄 License & Attribution

This course was created to teach eBPF and Cilium fundamentals.

- Based on official documentation: https://ebpf.io/, https://docs.cilium.io/
- Inspired by Cilium boot camps and Linux kernel documentation
- Hands-on labs created from scratch

---

## 🎉 You Got This!

This is a challenging but incredibly rewarding course. You're learning skills that:
- Are in high demand
- Unlock powerful system capabilities
- Let you solve hard problems
- Make you a better engineer

**Remember:** Every expert was once a beginner. Take it one week at a time, complete all labs, and you'll emerge as a skilled eBPF and Cilium practitioner.

---

**Last Updated:** December 2024  
**Status:** ✅ All 15 weeks complete with labs and deliverables  
**Total Content:** 120 hours, 50+ labs, comprehensive resources  

**Ready to start? Open [Week-1-Linux-Fundamentals-Part1.md](Week-1-Linux-Fundamentals-Part1.md) now!**
