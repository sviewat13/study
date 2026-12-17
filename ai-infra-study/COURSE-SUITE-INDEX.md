# 🎓 AI Infrastructure Engineering — Complete Course Suite

**Welcome to the comprehensive 200-hour AI infrastructure course!**

This suite contains two specialized, complementary courses:
1. **eBPF & Cilium Engineering** (120 hours) — Linux kernel, networking, Kubernetes
2. **GPU/CUDA Engineering** (80 hours) — GPU architecture, CUDA, AI deployment

---

## 📚 Course Overview

### Course 1: eBPF & Cilium Engineering

**Location:** `ebpf-cilium/`

**Duration:** 120 hours | 15 weeks | 50+ labs

**Topics:**
- Linux fundamentals (processes, threads, syscalls)
- TCP/IP networking (Ethernet, IP, TCP, UDP, HTTP)
- Container networking (namespaces, veth, bridges, Docker)
- eBPF programming (architecture, tracing, maps, XDP)
- Kubernetes networking (IPAM, CNI, NetworkPolicy)
- Cilium (architecture, deployment, policies, troubleshooting)
- Capstone: Secure industrial simulator with .NET API + Modbus

**Start Here:** `ebpf-cilium/START-HERE.md`

**Key Files:**
- `README.md` — Course overview
- `WEEK-MODULES-INDEX.md` — Full 15-week map
- `QUICK-REFERENCE-CHEATSHEET.md` — Commands and syntax
- Week-1 through Week-15 modules

---

### Course 2: GPU/CUDA Engineering

**Location:** `gpu-cuda/`

**Duration:** 80 hours | 10 weeks | 40+ labs

**Topics:**
- GPU architecture (cores, SMs, warps, PCIe bandwidth)
- CUDA programming (kernels, grids, blocks, memory)
- Parallel algorithms (warps, synchronization, reduction)
- Memory optimization (shared memory, coalescing, tiling)
- Numerical precision (FP32, FP16, BF16, INT8, quantization)
- PyTorch and AI inference (transformers, LLMs, KV cache)
- Profiling and optimization (Nsight Systems, vLLM)
- Kubernetes GPU infrastructure (operator, device plugin)
- Multi-GPU computing (NCCL, collectives, scaling)
- Capstone: GPU inference service with benchmarking

**Start Here:** `gpu-cuda/START-HERE.md`

**Key Files:**
- `README.md` — Course overview
- `WEEK-MODULES-INDEX.md` — Full 10-week map
- `QUICK-REFERENCE-CHEATSHEET.md` — Commands and code
- Week-1 through Week-10 modules (Weeks 6-10 condensed)

---

## 🎯 Choose Your Path

### Path 1: Full Stack (200 hours, 25 weeks)
Complete both courses sequentially.

**Recommended order:**
1. **eBPF course first** (120 hours) — Build foundation in Linux/networking
2. **GPU course second** (80 hours) — Learn GPU computing and deployment
3. **Integration capstone** — Deploy GPU-accelerated Cilium system

**Outcome:** Expert AI infrastructure engineer; can design, build, and troubleshoot complete systems

---

### Path 2: GPU Focus (80 hours, 10 weeks)
Skip eBPF; go straight to GPU/CUDA.

**Prerequisites:** Linux command line, C/C++ basics

**Outcome:** GPU/CUDA engineer; can write kernels and deploy AI workloads

---

### Path 3: Networking Focus (120 hours, 15 weeks)
Skip GPU; focus on eBPF/Cilium.

**Outcome:** eBPF/networking engineer; expert in kernel programming and network optimization

---

### Path 4: Survey (56 hours, 7 weeks)
Sample both courses.

**Coverage:**
- eBPF: Weeks 1-3 (Linux + networking) + Week 15 (capstone skim)
- GPU: Weeks 1-2 (architecture) + Week 6 (inference skim)

**Outcome:** Broad understanding of both domains

---

## 📂 Directory Structure

```
ai-k8s-study/
├── ebpf-cilium/
│   ├── START-HERE.md                     ← Read first for eBPF path
│   ├── README.md                         ← Course overview
│   ├── WEEK-MODULES-INDEX.md            ← 15-week map
│   ├── QUICK-REFERENCE-CHEATSHEET.md    ← Linux, networking, eBPF, Cilium commands
│   ├── Week-1-Linux-Fundamentals-Part1.md
│   ├── Week-2-Linux-Fundamentals-Part2-and-TCP-IP-Part1.md
│   ├── ...
│   ├── Week-15-Capstone-Project.md
│   └── RESOURCES.md
│
└── gpu-cuda/
    ├── START-HERE.md                     ← Read first for GPU path
    ├── README.md                         ← Course overview
    ├── WEEK-MODULES-INDEX.md            ← 10-week map
    ├── QUICK-REFERENCE-CHEATSHEET.md    ← CUDA, PyTorch, Kubernetes, profiling
    ├── TROUBLESHOOTING.md               ← Common issues and fixes
    ├── Week-1-GPU-Architecture-Part1.md
    ├── Week-2-GPU-Architecture-Part2-and-CUDA-Intro.md
    ├── ...
    ├── Week-6-10-Advanced-Topics-Bundle.md
    ├── capstone/                         ← Week 10 inference service project
    │   ├── inference_service.py
    │   ├── load_generator.py
    │   └── CAPSTONE-REPORT.md
    └── RESOURCES.md
```

---

## ✅ Getting Started

### First Time Here?

1. **Read this file** (you're doing it!)
2. **Choose your path** (1, 2, 3, or 4 above)
3. **Go to the appropriate course folder:**
   - GPU: Open `gpu-cuda/START-HERE.md`
   - eBPF: Open `ebpf-cilium/START-HERE.md`
4. **Follow the instructions** in that START-HERE.md

### Quick Checklist

- [ ] Verify prerequisites (Linux command line, C/C++, Python)
- [ ] Check hardware (Linux system or WSL2 with GPU for GPU course)
- [ ] Install required tools (see course README files)
- [ ] Choose your learning path
- [ ] Read the course START-HERE.md
- [ ] Begin Week 1 (or appropriate week for your path)
- [ ] Complete labs sequentially
- [ ] Document your learning

---

## 🎓 Learning Outcomes

### By Course

**After eBPF & Cilium (120 hours):**
- Write eBPF programs for tracing and packet filtering
- Deploy and manage Cilium on Kubernetes
- Implement network policies and security controls
- Monitor and troubleshoot Cilium systems
- Understand kernel/network integration

**After GPU/CUDA (80 hours):**
- Write optimized CUDA kernels
- Deploy AI inference services on GPU
- Profile and optimize GPU code
- Manage GPU resources on Kubernetes
- Scale across multiple GPUs

### By Path

**Path 1 (Full Stack, 200 hours):**
- Design and deploy end-to-end GPU-accelerated systems
- Optimize both network (eBPF) and compute (GPU)
- Deploy secure, scalable AI infrastructure
- Troubleshoot complex systems combining multiple layers

**Path 2 (GPU Focus, 80 hours):**
- Write production GPU code
- Deploy AI on Kubernetes
- Profile and optimize performance

**Path 3 (Networking Focus, 120 hours):**
- Master Linux kernel programming
- Optimize network performance
- Implement advanced Kubernetes features

**Path 4 (Survey, 56 hours):**
- Understand GPU and networking capabilities
- Know when and how to use each technology
- Navigate both communities

---

## 💡 Tips for Success

✅ **Do:**
- Complete labs in order; they build on each other
- Measure real performance with timing/profiling
- Modify labs and experiment with different values
- Keep notes on what you learn
- Ask questions in the community
- Build the capstone project (even if optional)

❌ **Don't:**
- Skip labs; reading alone doesn't teach enough
- Guess at performance; always measure
- Try to do multiple weeks at once
- Give up on first error; debug it!
- Copy-paste code without understanding

---

## 🛠️ System Requirements

### Both Courses (Minimum)

- **OS:** Linux (native, VM, or WSL2 on Windows)
- **Compiler:** GCC/Clang for eBPF, NVCC for CUDA
- **Language:** Python 3.8+
- **Disk space:** 2-5 GB for tools and workloads

### GPU/CUDA Specific

- **GPU:** NVIDIA GPU (even old ones work; RTX 2060 or better recommended)
- **Driver:** Latest NVIDIA driver (download from nvidia.com)
- **CUDA toolkit:** 11.8 or 12.x
- **VRAM:** 2 GB minimum (8+ GB recommended for labs)

### eBPF Specific

- **Kernel:** Linux 5.8+ (for most eBPF features)
- **Networking tools:** tcpdump, ip, iptables
- **Container runtime:** Docker or similar

---

## 📞 Support

### During a Lab

1. Check TROUBLESHOOTING.md (in your course folder)
2. Review the week's Concept Explanations
3. Consult QUICK-REFERENCE-CHEATSHEET.md
4. Search GitHub for similar issues
5. Ask on community forums

### Communities

- **NVIDIA CUDA:** https://forums.developer.nvidia.com/
- **Linux/eBPF:** https://www.kernel.org/ and mailing lists
- **Cilium:** https://cilium.io/community/ and Slack
- **Stack Overflow:** Tag with `cuda`, `ebpf`, `cilium`

---

## 📊 Comparison: Course 1 vs Course 2

| Aspect | eBPF (Course 1) | GPU (Course 2) |
|--------|---|---|
| **Duration** | 120 hours | 80 hours |
| **Focus** | Kernel/Network | Compute/AI |
| **Language** | C + eBPF | C/C++ + CUDA |
| **Platform** | Linux kernel | GPU hardware |
| **Deployment** | Kubernetes network layer | Kubernetes compute layer |
| **Profiling** | bpftrace, strace, Hubble | nvidia-smi, Nsight Systems |
| **Capstone** | Secure industrial system | Inference service |
| **Difficulty** | Moderate | Moderate-Hard |

---

## 🚀 After You Finish

### Next Steps

1. **Specialize:** Deep dive into one area (quantization, sparsity, kernel fusion, etc.)
2. **Build projects:** Use your skills on real problems
3. **Contribute:** Optimize open-source code (LLVM, Cilium, etc.)
4. **Teach:** Help others learn; teaching solidifies understanding
5. **Follow research:** Stay updated on new GPUs, kernels, techniques

### Advanced Topics (Post-Course)

**GPU:**
- Custom CUDA kernels for specific problems
- Tensor Core optimization and mixed precision
- Multi-node distributed training
- Specialized languages (Triton, CuPy)

**eBPF:**
- Advanced tracing (dynamic tracing, profiling)
- Kernel module development
- Real-time network acceleration
- Custom protocol handling

**Integration:**
- GPU-accelerated Cilium features
- Optimized AI network stacks
- Edge computing with eBPF + GPU
- Security-critical AI systems

---

## 📝 License & Attribution

These courses are designed for educational purposes. Use labs for learning and development. For commercial use, comply with NVIDIA and Linux kernel software licenses.

**Key References:**
- NVIDIA CUDA C++ Programming Guide
- Linux kernel documentation
- PyTorch official tutorials
- Cilium documentation
- eBPF projects and examples

---

## 🎉 You're Ready!

### Path 1 (Full Stack): Both courses
```
Week 1-15:   eBPF & Cilium (120 hours)
Week 16-25:  GPU/CUDA (80 hours)
Week 26+:    Capstone integration, advanced topics
```

### Path 2 (GPU Only): GPU/CUDA course
```
Week 1-10:   GPU/CUDA (80 hours)
Week 11+:    Advanced topics, custom kernels
```

### Path 3 (Networking): eBPF & Cilium course
```
Week 1-15:   eBPF & Cilium (120 hours)
Week 16+:    Advanced network optimization, kernel hacking
```

### Path 4 (Survey): Sample both
```
Week 1-7:    eBPF weeks 1-3 + GPU weeks 1-2 + summaries
Week 8+:     Choose depth or continue on chosen path
```

---

## 🌟 Final Words

Congratulations on committing to this learning journey! Both eBPF and GPU are cutting-edge technologies with real-world impact in cloud infrastructure, AI systems, and network optimization.

The skills you'll gain are highly valuable and in-demand. You'll be able to:
- Understand how modern systems actually work
- Optimize performance at multiple layers
- Design and troubleshoot complex systems
- Contribute to important open-source projects
- Build scalable AI infrastructure

**Let's begin!** Pick your path, open the appropriate course folder, and start Week 1.

Good luck! 🚀

---

**Quick Links to Start:**
- [GPU Course Start](./gpu-cuda/START-HERE.md)
- [eBPF Course Start](./ebpf-cilium/START-HERE.md)
- [GPU Course README](./gpu-cuda/README.md)
- [eBPF Course README](./ebpf-cilium/README.md)
