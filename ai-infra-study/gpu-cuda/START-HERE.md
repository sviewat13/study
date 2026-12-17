# START-HERE — Your Learning Path

**Welcome to the 80-hour GPU/CUDA Engineering Course!**

This file helps you choose your learning path and get started today.

---

## ⚡ 2-Minute Quick Start

1. **Verify you're ready:**
   ```bash
   nvidia-smi          # Check GPU
   nvcc --version      # Check CUDA toolkit
   python3 --version   # Check Python
   ```

2. **Choose your path** (see below)

3. **Open the first week module** and start Lab 1.1

4. **Ask questions** if stuck (see TROUBLESHOOTING.md)

---

## 🛤️ Choose Your Learning Path

### **Path A: I'm New to GPUs**
*Full stack learning: weeks 1-10, 80 hours*

**Start here:**
1. Read [README.md](./README.md) (10 minutes)
2. Open [Week-1-GPU-Architecture-Part1.md](./Week-1-GPU-Architecture-Part1.md)
3. Complete all labs for Week 1 (8 hours)
4. Proceed to Week 2, then Week 3, etc.

**Timeline:** 10 weeks, can go faster if you dedicate 16 hours/week

**Outcome:** Expert GPU engineer; can write CUDA kernels AND deploy AI systems

---

### **Path B: I Know CUDA, Show Me AI**
*Fast-track: weeks 6-10, 40 hours*

**Start here:**
1. Skim [README.md](./README.md) (5 minutes)
2. Review [WEEK-MODULES-INDEX.md](./WEEK-MODULES-INDEX.md) (10 minutes)
3. Jump to [Week-6-10-Advanced-Topics-Bundle.md](./Week-6-10-Advanced-Topics-Bundle.md)
4. Follow Week 6 → Week 10 capstone

**Timeline:** 5 weeks

**Outcome:** Deploy and optimize AI workloads on GPU

---

### **Path C: I Want CUDA Deep Dive Only**
*Specialist track: weeks 1-5, 40 hours*

**Start here:**
1. Read [README.md](./README.md) (10 minutes)
2. Open [Week-1-GPU-Architecture-Part1.md](./Week-1-GPU-Architecture-Part1.md)
3. Complete Weeks 1-5 sequentially
4. Skip: Kubernetes, multi-GPU, inference frameworks

**Timeline:** 5 weeks

**Outcome:** Master CUDA kernel optimization

---

### **Path D: Quick Survey**
*Introduction: weeks 1-2, 6; 24 hours*

**Start here:**
1. Week 1: GPU fundamentals (8 hours)
2. Week 2: Basic CUDA (8 hours)
3. Week 6 (skim): LLM inference (8 hours)

**Timeline:** 3 weeks

**Outcome:** Understand GPU capabilities and AI on GPU

---

## ✅ Week-by-Week Checklist

Use this to track your progress. Update as you complete each week.

### **Week 1: GPU Architecture**
- [ ] Read Learning Objectives
- [ ] Read Concept Explanations (CPU vs GPU, warps, SM, PCIe)
- [ ] Complete Lab 1.1: `nvidia-smi` driver check
- [ ] Complete Lab 1.2: `nvcc --version` toolkit check
- [ ] Complete Lab 1.3: Run `deviceQuery`
- [ ] Complete Lab 1.4: Run `bandwidthTest`
- [ ] Complete Lab 1.5: Create GPU-INVENTORY.md
- [ ] Complete Lab 1.6: Check GPU topology (or single GPU)
- [ ] Answer all review questions
- [ ] Save all deliverables to `week1_deliverables/`
- [ ] ✅ Ready for Week 2

**Time estimate:** 8 hours
**Key file:** `Week-1-GPU-Architecture-Part1.md`

---

### **Week 2: CUDA Programming Basics**
- [ ] Read Learning Objectives
- [ ] Read Concept Explanations (kernels, grids, blocks, memory)
- [ ] Complete Lab 2.1: Query device properties
- [ ] Complete Lab 2.2: Calculate launch parameters
- [ ] Complete Lab 2.3: Write vector addition kernel
- [ ] Complete Lab 2.4: Add timing to vector addition
- [ ] Complete Lab 2.5: Bounds checking and thread divergence
- [ ] Complete Lab 2.6: Kernel launch timing vs execution
- [ ] Answer all review questions
- [ ] Save all deliverables to `week2_deliverables/`
- [ ] ✅ Ready for Week 3

**Time estimate:** 8 hours
**Key file:** `Week-2-GPU-Architecture-Part2-and-CUDA-Intro.md`

---

### **Week 3: Warps, Synchronization, Reduction**
- [ ] Read Learning Objectives
- [ ] Read Concept Explanations (warps, branch divergence, reduction)
- [ ] Complete Lab 3.1: Measure warp efficiency
- [ ] Complete Lab 3.2: Avoid branch divergence
- [ ] Complete Lab 3.3: Block synchronization with `__syncthreads()`
- [ ] Complete Lab 3.4: Implement tree reduction (efficient)
- [ ] Complete Lab 3.5: Compare naive vs tree reduction performance
- [ ] Complete Lab 3.6: Measure register pressure and occupancy
- [ ] Answer all review questions
- [ ] Save all deliverables to `week3_deliverables/`
- [ ] ✅ Ready for Week 4

**Time estimate:** 8 hours
**Key file:** `Week-3-CUDA-Warps-Sync-Reduction.md`

---

### **Week 4: Matrix Multiplication and Memory Optimization**
- [ ] Read Learning Objectives
- [ ] Read Concept Explanations (naive vs tiled matmul, coalescing)
- [ ] Complete Lab 4.1: Implement naive matrix multiply
- [ ] Complete Lab 4.2: Analyze memory access patterns
- [ ] Complete Lab 4.3: Implement tiled matrix multiply
- [ ] Complete Lab 4.4: Compare tiled vs naive performance
- [ ] Complete Lab 4.5 (optional): Compare with cuBLAS
- [ ] Answer all review questions
- [ ] Save all deliverables to `week4_deliverables/`
- [ ] ✅ Ready for Week 5

**Time estimate:** 8 hours
**Key file:** `Week-4-Matrix-Multiplication-Optimization.md`

---

### **Week 5: Precision, Quantization, and PyTorch**
- [ ] Read Learning Objectives
- [ ] Read Concept Explanations (FP32, FP16, BF16, INT8, quantization)
- [ ] Complete Lab 5.1: Query GPU precision support
- [ ] Complete Lab 5.2: Measure mixed-precision performance
- [ ] Complete Lab 5.3: Implement quantization (FP32→INT8)
- [ ] Complete Lab 5.4: PyTorch tensor operations on GPU
- [ ] Complete Lab 5.5: Accuracy comparison across precisions
- [ ] Answer all review questions
- [ ] Save all deliverables to `week5_deliverables/`
- [ ] ✅ Ready for Week 6 (or done if doing Path C)

**Time estimate:** 8 hours
**Key file:** `Week-5-Precision-Quantization-PyTorch.md`

---

### **Weeks 6-10: Advanced Topics** (If continuing Path A)
- [ ] Read [Week-6-10-Advanced-Topics-Bundle.md](./Week-6-10-Advanced-Topics-Bundle.md)
- [ ] Complete Week 6 labs (LLM inference)
- [ ] Complete Week 7 labs (Profiling)
- [ ] Complete Week 8 labs (Kubernetes)
- [ ] Complete Week 9 labs (Multi-GPU)
- [ ] **Week 10 Capstone:** Build inference service
  - [ ] Write inference backend
  - [ ] Create load generator
  - [ ] Run benchmarks (concurrency 1, 4, 8, 16)
  - [ ] Profile with Nsight Systems
  - [ ] Identify bottleneck
  - [ ] Implement optimization
  - [ ] Write capstone report
- [ ] ✅ **COURSE COMPLETE!**

**Time estimate:** 40 hours (Weeks 6-10)
**Key file:** `Week-6-10-Advanced-Topics-Bundle.md` + `capstone/`

---

## 📊 Progress Dashboard

Print and fill this out weekly:

```
Week 1: ████░░░░░░ [60% complete]
Week 2: ░░░░░░░░░░ [0% complete] 
Week 3: ░░░░░░░░░░ [0% complete]
...

Hours completed: 48 / 80
Weeks remaining: 6 weeks

Est. completion: [Date]

Current bottleneck: (what's slowing you down?)

Next week's focus: (what are you excited about?)
```

---

## 🎯 Daily Checklist (For Each Week)

```
Day 1-2 (Reading Phase):
- [ ] Read Learning Objectives (skim: 15 min)
- [ ] Read Concepts → "What?", "Why?", "How?" (deep: 1-1.5 hours)
- [ ] Review Review Questions (15 min)
- [ ] Plan labs for days 3-5 (15 min)

Day 3-5 (Lab Phase):
- [ ] Complete each lab sequentially
  - [ ] Read goal and expected output
  - [ ] Write code from scratch (don't copy-paste)
  - [ ] Run and verify output matches
  - [ ] Save file
  - [ ] Take screenshot if needed
- [ ] Debug any failures
- [ ] Record timing/performance numbers

Day 6 (Optimization Phase):
- [ ] Modify one lab: change parameters, run again
- [ ] Measure the impact
- [ ] Document findings

Day 7 (Review & Next Week):
- [ ] Re-answer all review questions
- [ ] Save deliverables to dated folder
- [ ] Summarize learning in 1-2 paragraphs
- [ ] Read first part of next week's material
```

---

## 🚀 Launch Your First Lab Right Now

Pick your path, then run this:

```bash
# Path A: Start Week 1
cd gpu-cuda
cat Week-1-GPU-Architecture-Part1.md | head -100

# Path B: Check Week 6
cat Week-6-10-Advanced-Topics-Bundle.md | head -50

# Path C: Start Week 1
cd gpu-cuda
cat Week-1-GPU-Architecture-Part1.md | head -100

# Path D: Start Week 1 (then jump to Week 6 skim)
cd gpu-cuda
cat Week-1-GPU-Architecture-Part1.md | head -100
```

Then complete Lab 1.1 (or appropriate lab for your path):

```bash
# Lab 1.1: Check NVIDIA driver
nvidia-smi

# Save output
nvidia-smi > gpu_info.txt
cat gpu_info.txt
```

✅ **You just completed your first lab!**

---

## 📞 If You Get Stuck

1. **Check TROUBLESHOOTING.md** — Most issues are there
2. **Review the week's Concept Explanations** — Might have missed something
3. **Look at QUICK-REFERENCE-CHEATSHEET.md** — Syntax/command reference
4. **Search GitHub** — Similar CUDA labs are online
5. **Ask on NVIDIA forums** — CUDA community is very helpful

---

## 💡 Tips for Success

✅ **Do:**
- Write code from scratch (don't copy-paste)
- Actually run all labs, don't just read
- Measure and record all numbers
- Modify labs: change parameters and re-run
- Keep a learning journal
- Ask questions when stuck

❌ **Don't:**
- Skip labs thinking you understand
- Guess at performance without measuring
- Give up on first error; debug it!
- Try to do multiple weeks at once
- Use library defaults without understanding

---

## 🎓 Learning Outcomes by Path

### Path A (Weeks 1-10)
By week 10, you can:
- Write production-grade CUDA kernels
- Optimize complex algorithms (tiling, coalescing, occupancy)
- Deploy AI workloads on GPU and Kubernetes
- Profile and find bottlenecks
- Scale to multiple GPUs
- **Outcome:** GPU systems engineer

### Path B (Weeks 6-10)
By week 10, you can:
- Run LLM inference at scale
- Optimize for throughput vs latency
- Profile with Nsight Systems
- Deploy and monitor on Kubernetes
- **Outcome:** AI infrastructure engineer

### Path C (Weeks 1-5)
By week 5, you can:
- Write and optimize CUDA kernels
- Understand and exploit memory hierarchy
- Measure and explain performance
- **Outcome:** CUDA kernel developer

### Path D (Weeks 1-2, 6)
By week 6, you can:
- Explain GPU architecture and when GPUs help
- Understand basic CUDA programming
- Run LLM inference
- **Outcome:** GPU generalist

---

## 📅 Suggested Schedule

### Path A: 10 weeks (1 week per chapter)
```
Mon-Fri: 2 hours reading + 4 hours labs
Weekend: Review + documentation + rest

Week 1-5:  CUDA fundamentals
Week 6-10: AI deployment
```

### Path A: 5 weeks (2 weeks per chapter)
```
Week 1-2:  GPU arch + vectors (double time)
Week 3:    Matrix multiply (1 week)
Week 4:    Precision + PyTorch (1 week)
Week 5:    AI deployment (1 week, intensive)
```

### Path B: 5 weeks
```
Week 1: LLM inference
Week 2: Profiling and optimization
Week 3: Kubernetes
Week 4: Multi-GPU
Week 5: Capstone
```

---

## 🏁 After You Finish

**Congratulations!** You've completed the course. What's next?

1. **Build a project:** Use what you learned on a real problem
2. **Specialize:** Deep dive into quantization, sparsity, vision models, etc.
3. **Contribute:** Optimize an open-source CUDA project
4. **Teach:** Help someone else learn GPU programming
5. **Stay updated:** Follow NVIDIA research and new GPU architectures

---

## 📝 Quick Links

| Resource | Purpose |
|----------|---------|
| [README.md](./README.md) | Course overview |
| [WEEK-MODULES-INDEX.md](./WEEK-MODULES-INDEX.md) | Full course map |
| [QUICK-REFERENCE-CHEATSHEET.md](./QUICK-REFERENCE-CHEATSHEET.md) | Commands & syntax |
| [TROUBLESHOOTING.md](./TROUBLESHOOTING.md) | Common issues |
| Week 1-5 files | Individual modules |
| [Week-6-10-Advanced-Topics-Bundle.md](./Week-6-10-Advanced-Topics-Bundle.md) | Advanced modules |
| `capstone/` | Week 10 project |

---

## ✨ You're Ready!

Pick your path above, open the corresponding week file, and start Lab 1. 

**Good luck!** 🚀

The GPU/CUDA world is incredibly rewarding. The skills you'll learn have real value in AI infrastructure, game engines, scientific computing, and more.

**Let's go!** 💪
