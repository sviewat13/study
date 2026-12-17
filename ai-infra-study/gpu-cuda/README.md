# GPU/CUDA Engineering Course — Quick Start Guide

**Welcome!** This is your entry point for the 80-hour GPU/CUDA engineering course.

---

## 📋 What's This Course About?

Learn to **deploy, profile, and optimize GPU-accelerated AI workloads**. You'll go from GPU fundamentals to running LLMs on Kubernetes.

**Course structure:**
- **80 hours total** = 10 weeks at 8 hours/week
- **8 modules** (A1-A8) covering architecture through multi-GPU computing
- **40+ hands-on labs** with real code you can run today
- **Capstone project:** Build an inference service and benchmark it

---

## 🚀 Quick Start (5 minutes)

### Step 1: Verify GPU Setup

```bash
# Check NVIDIA driver
nvidia-smi

# Check CUDA toolkit
nvcc --version

# If either fails, see Prerequisites below
```

### Step 2: Navigate the Course

| When | Do This |
|------|---------|
| **First time?** | Read [README.md](#) → Start Week 1 |
| **Know CUDA?** | Check [WEEK-MODULES-INDEX.md](#) for your level |
| **Need a command?** | Search [QUICK-REFERENCE-CHEATSHEET.md](#) |
| **Stuck?** | Check [TROUBLESHOOTING.md](#) or Week-specific notes |

### Step 3: Start Week 1

```bash
cd gpu-cuda
# Read Week 1 learning objectives
cat Week-1-GPU-Architecture-Part1.md | head -50
```

---

## 📚 Course Structure

### Part 1: GPU Fundamentals (Weeks 1-5)
- **Week 1:** GPU architecture basics (CPU vs GPU, cores, memory)
- **Week 2:** CUDA programming intro (kernels, memory, grids)
- **Week 3:** Warps, synchronization, reduction algorithms
- **Week 4:** Matrix multiplication and shared memory optimization
- **Week 5:** Numerical precision (FP32→FP16→INT8) and PyTorch

**Skills by Week 5:** Write optimized CUDA kernels; understand performance bottlenecks

### Part 2: AI Frameworks & Deployment (Weeks 6-10)
- **Week 6:** Transformers, LLMs, KV cache
- **Week 7:** Profiling (Nsight, nvidia-smi) and optimization
- **Week 8:** Kubernetes GPU infrastructure
- **Week 9:** Multi-GPU computing and collectives
- **Week 10:** Capstone project (inference service)

**Skills by Week 10:** Deploy, profile, and scale GPU workloads in production

---

## 📖 All Modules At a Glance

| Week | Module | Key Topics | Labs | Hours |
|------|--------|-----------|------|-------|
| 1 | A1 — GPU Architecture | Cores, SMs, warps, PCIe bandwidth | 6 | 8 |
| 2 | A1/A2 — CUDA Intro | Kernels, grids, blocks, `cudaMalloc`, `cudaMemcpy` | 6 | 8 |
| 3 | A2 — Warps & Reduction | Branch divergence, `__syncthreads()`, tree reduction | 6 | 8 |
| 4 | A3 — Matrix Multiply | Naive vs tiled matmul, shared memory, coalescing | 5 | 8 |
| 5 | A4/A5 — Precision & PyTorch | FP32/FP16/INT8, quantization, PyTorch tensors | 5 | 8 |
| 6 | A5 — Transformers & vLLM | LLM inference, KV cache, batching | 5 | 8 |
| 7 | A6 — Profiling & Tuning | Nsight Systems, latency analysis, vLLM config | 5 | 8 |
| 8 | A7 — Kubernetes GPUs | GPU Operator, device plugin, DCGM metrics | 4 | 8 |
| 9 | A8 — Multi-GPU | NCCL, all-reduce, tensor parallelism | 5 | 8 |
| 10 | A8 — Capstone | Build inference service, benchmark, optimize | Integration | 8 |

---

## ✅ Prerequisites

**You need:**
- General programming experience (C/C++/Python)
- Pointers and arrays (C/C++)
- Linux command line basics
- An NVIDIA GPU (RTX A2000 8GB is fine; laptops work too)

**You should have installed:**
1. NVIDIA driver (latest)
2. CUDA toolkit (12.x recommended)
3. Python 3.8+ with pip
4. Git

**Setup verification:**

```bash
# Driver
nvidia-smi --query-gpu=driver_version --format=csv,noheader

# CUDA
nvcc --version | grep release

# Python
python3 --version

# Git
git --version

# Optional: PyTorch
python3 -c "import torch; print(f'PyTorch: {torch.__version__}, CUDA: {torch.version.cuda}')"
```

If any fails, see **Installation Guides** at the end.

---

## 📂 File Organization

```
gpu-cuda/
├── README.md                           ← You are here
├── START-HERE.md                       ← Completion checklist
├── WEEK-MODULES-INDEX.md               ← Full course index
├── QUICK-REFERENCE-CHEATSHEET.md       ← Commands & syntax
├── TROUBLESHOOTING.md                  ← Common issues
│
├── Week-1-GPU-Architecture-Part1.md
├── Week-2-GPU-Architecture-Part2-and-CUDA-Intro.md
├── Week-3-CUDA-Warps-Sync-Reduction.md
├── Week-4-Matrix-Multiplication-Optimization.md
├── Week-5-Precision-Quantization-PyTorch.md
├── Week-6-10-Advanced-Topics-Bundle.md ← Weeks 6-10 condensed
│
├── labs/                               ← Sample code from labs
│   ├── Week1/
│   ├── Week2/
│   └── ...
│
└── capstone/                           ← Week 10 capstone project
    ├── inference_service.py
    ├── load_generator.py
    └── CAPSTONE-REPORT.md
```

---

## 🎯 Learning Paths

### Path A: Full Stack (All 10 weeks)
**For:** "I want to master GPU programming from fundamentals to production"
1. Week 1-5: Build CUDA foundation
2. Week 6-10: Deploy AI workloads
3. Capstone: Inference service

**Time:** 80 hours over 10 weeks

---

### Path B: CUDA Focus (Weeks 1-5)
**For:** "I want to write fast CUDA kernels and understand optimization"
1. Week 1-5: GPU architecture → matrix multiply → precision
2. Skip: Kubernetes, multi-GPU
3. Capstone: Custom kernel optimization

**Time:** 40 hours over 5 weeks

---

### Path C: AI Infrastructure (Weeks 6-10)
**For:** "I already know CUDA; show me modern AI deployment"
1. Week 6-10: LLMs, profiling, Kubernetes, capstone
2. Skip: Weeks 1-5 (assume knowledge)

**Time:** 40 hours over 5 weeks

---

## 📖 How to Use Each Week Module

Each week file has this structure:

```
# Week X: [Topic]

## Learning Objectives
← Read first; defines what you'll learn

## Concept Explanations
← "What?", "Why?", "How?" — beginner-friendly explanations

## Hands-On Labs (5-8 each)
← Run these! Each lab has:
  1. Goal
  2. Step-by-step instructions
  3. Expected output
  4. Deliverable

## Review Questions
← Self-check; answers provided

## Deliverables Checklist
← Track your progress

## Next Week Preview
← What's coming next

## Resources
← Links to documentation
```

**Recommended pace per week:**
- Day 1-2: Read concepts
- Day 3-5: Run all labs
- Day 6: Review questions + fix bugs
- Day 7: Document and prepare for next week

---

## 🔧 Installation Guides

### NVIDIA Driver (Windows/Linux/Mac)

```bash
# Check if installed
nvidia-smi

# If missing, download from:
https://www.nvidia.com/Download/driverDetails.aspx

# Linux (Ubuntu example)
sudo apt update
sudo apt install nvidia-driver-535

# Windows: Run installer from nvidia.com

# Mac: Use CUDA on WSL2 (not native macOS)
```

### CUDA Toolkit

```bash
# Download from https://developer.nvidia.com/cuda-downloads
# Select your OS, architecture, distribution

# Linux (Ubuntu 22.04)
wget https://developer.download.nvidia.com/compute/cuda/repos/ubuntu2204/x86_64/cuda-keyring_1.0-1_all.deb
sudo dpkg -i cuda-keyring_1.0-1_all.deb
sudo apt update
sudo apt install cuda-toolkit-12-2

# Add to PATH
export PATH=/usr/local/cuda/bin:$PATH
export LD_LIBRARY_PATH=/usr/local/cuda/lib64:$LD_LIBRARY_PATH

# Windows: Run installer from https://developer.nvidia.com/cuda-downloads
# (Add C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.2\bin to PATH)

# Verify
nvcc --version
```

### PyTorch with CUDA Support

```bash
# Using pip
pip install torch torchvision torchaudio --index-url https://download.pytorch.org/whl/cu118

# Verify
python3 -c "import torch; print(torch.cuda.is_available())"
```

---

## 📊 Expected Outcomes

| Week | You Can Do... | Evidence |
|------|---------------|----------|
| 1 | Query GPU specs and explain architecture | `nvidia-smi` output + architecture diagram |
| 2 | Write & run basic CUDA kernel | `vector_add.cu` with correct output |
| 3 | Implement data-parallel algorithm | `reduction.cu` with timing |
| 4 | Optimize memory access patterns | `matmul_tiled.cu` with 50x speedup |
| 5 | Use PyTorch on GPU at scale | `pytorch_gpu_ops.py` with FP16 speedup |
| 6 | Serve LLMs with vLLM | Running inference service on port 5000 |
| 7 | Profile and find bottlenecks | Nsight Systems timeline + analysis |
| 8 | Deploy to Kubernetes | GPU pod running on k8s |
| 9 | Explain multi-GPU trade-offs | NCCL all-reduce implementation |
| 10 | Build & benchmark inference service | Capstone report with perf data |

---

## 🆘 Getting Help

### During Labs

1. **Code won't compile?**
   - Check error message; look for typos
   - Verify `nvcc` is in PATH: `which nvcc`
   - See QUICK-REFERENCE-CHEATSHEET.md for compile flags

2. **Wrong results?**
   - Add print statements to debug
   - Compare with CPU reference implementation
   - Check bounds checking and synchronization

3. **GPU doesn't respond?**
   - Check `nvidia-smi` to see if GPU is locked
   - Try `nvidia-smi -r` to reset (careful!)
   - See TROUBLESHOOTING.md

### Between Weeks

- Refer to official documentation: https://docs.nvidia.com/cuda/
- Search GitHub for similar issues
- Create a GitHub issue in your fork

---

## 💡 Tips for Success

1. **Don't skip the labs.** Theory is important, but hands-on is how you learn.
2. **Modify and experiment.** Change parameters, try different approaches.
3. **Measure everything.** Use `nvidia-smi`, `nvprof`, `nsys`; don't guess.
4. **Keep notes.** Document what you learn; it's valuable later.
5. **Build in Git.** Commit week-by-week; track your progress.
6. **Share questions.** Post bugs/questions to communities; this is how everyone learns.

---

## 🎓 After Completing the Course

**Recommended next steps:**

1. **Contribute:** Optimize an open-source CUDA project
2. **Specialize:** Deep dive into one area (quantization, vision models, training, etc.)
3. **Scale up:** Use multi-GPU or cloud GPUs for larger experiments
4. **Build:** Create a production GPU service (inference API, model server, etc.)
5. **Teach:** Help others; teaching solidifies understanding

---

## 📞 Support & Feedback

**Have feedback on this course?**
- Found an error? File an issue on GitHub.
- Lab doesn't work on your hardware? Let us know the specs.
- Want more labs on a topic? Request in discussions.

---

## 📋 License & Attribution

This course is designed for learners. Use labs for learning and education. For commercial use, ensure NVIDIA software license compliance.

**Key References:**
- NVIDIA CUDA C++ Programming Guide
- NVIDIA GPU Architecture White Papers
- PyTorch and vLLM Documentation
- NVIDIA Best Practices Guides

---

## ✨ Ready to Begin?

1. **Check prerequisites:** Run the verification commands above
2. **Read Week 1:** Open `Week-1-GPU-Architecture-Part1.md`
3. **Do Lab 1.1:** Run `nvidia-smi` and check your GPU
4. **Progress:** Finish Week 1 labs, move to Week 2

**You've got this!** 🚀

---

**Next step:** Open [Week-1-GPU-Architecture-Part1.md](./Week-1-GPU-Architecture-Part1.md) or check [START-HERE.md](./START-HERE.md) for your learning path.
