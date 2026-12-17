# WEEK-MODULES-INDEX — Complete Course Map

This document is your master index for all 10 weeks and 8 modules.

---

## 📍 Course Overview

| Dimension | Details |
|-----------|---------|
| **Total Hours** | 80 hours |
| **Weeks** | 10 weeks @ 8 hours/week |
| **Modules** | 8 (A1-A8) |
| **Labs** | 40+ hands-on exercises |
| **Capstone** | Week 10 (inference service) |

---

## 🗺️ Module Map

### **Part 1: GPU Fundamentals (Weeks 1-5, 40 hours)**

#### **Module A1: GPU Architecture (10 hours)**
Learn how GPUs work from first principles.

| Week | Coverage | Hours | File | Labs |
|------|----------|-------|------|------|
| 1 | GPU cores, SMs, warps, PCIe | 8 | `Week-1-GPU-Architecture-Part1.md` | 6 |
| 2 | Device properties, launch config, vector addition | 2 | `Week-2-GPU-Architecture-Part2-and-CUDA-Intro.md` | 6 |

**What You Learn:**
- CPU vs GPU: latency vs throughput trade-off
- Streaming multiprocessors (SMs) and CUDA cores
- Warps: 32 threads executing in lockstep
- Host/device execution model and PCIe bandwidth
- CUDA toolkit: compiler (`nvcc`), runtime, driver

**Key Lab:** `deviceQuery` to explore your GPU's capabilities

**Pass Criteria:**
- Explain why GPU is not automatically faster than CPU
- Identify your GPU's core count, memory, and compute capability
- Measure PCIe bandwidth with `bandwidthTest`

---

#### **Module A2: CUDA Programming (15 hours)**
Write your first GPU kernels.

| Week | Coverage | Hours | File | Labs |
|------|----------|-------|------|------|
| 2 | C++ basics, kernels, grids, blocks, threads | 6 | `Week-2-...` | 6 |
| 3 | Warps, branch divergence, synchronization, reduction | 8 | `Week-3-...` | 6 |
| 4 | Matrix multiply basics | 1 | (combined with A3) | — |

**What You Learn:**
- Kernel launches: `kernel<<<gridDim, blockDim>>>(args)`
- Thread indexing: `blockIdx`, `threadIdx`, grid organization
- Memory management: `cudaMalloc`, `cudaMemcpy`, `cudaFree`
- Error checking: `CHECK_CUDA()` macro
- Warps and SIMT (Single Instruction, Multiple Threads)
- Branch divergence: cost of if/else inside warps
- Block synchronization: `__syncthreads()`

**Key Lab:** Vector addition → tree reduction algorithm

**Pass Criteria:**
- Write working vector addition kernel
- Explain thread index mapping to data elements
- Distinguish kernel launch time (async) from GPU execution
- Implement efficient reduction

---

#### **Module A3: GPU Memory and Performance (10 hours)**
Optimize using memory hierarchy.

| Week | Coverage | Hours | File | Labs |
|------|----------|-------|------|------|
| 4 | Shared memory, coalescing, tiling, matrix multiply | 7 | `Week-4-...` | 5 |
| 5 | Occupancy, register pressure | 3 | (combined with A4) | — |

**What You Learn:**
- Memory hierarchy: registers (fast) → shared (medium) → global (slow)
- Memory bandwidth and coalescing patterns
- Shared memory tiling for reuse
- Tiled matrix multiplication (naive → optimized)
- Occupancy: how many warps can run simultaneously
- Register pressure: why occupancy drops with complex kernels

**Key Lab:** Naive matmul (2.5 GFLOPS) → Tiled matmul (140 GFLOPS) = 56x speedup!

**Pass Criteria:**
- Implement naive and tiled matrix multiply
- Measure arithmetic intensity (ops/byte)
- Identify memory vs compute bottleneck
- Explain how tiling improves performance

---

#### **Module A4: Numerical Precision (5 hours)**
Data types and accuracy trade-offs.

| Week | Coverage | Hours | File | Labs |
|------|----------|-------|------|------|
| 5 | FP32, FP16, BF16, INT8, quantization | 5 | `Week-5-...` | 5 |

**What You Learn:**
- Floating-point formats: FP32 (baseline), FP16 (2x speed), BF16 (better range), INT8 (extreme compression)
- Tensor Cores: specialized hardware for matrix ops in lower precision
- Quantization: convert FP32 → INT8, trading accuracy for speed/memory
- Mixed precision training: FP16 compute, FP32 accumulation
- Hardware support: query your GPU's precision capabilities

**Key Lab:** Benchmark FP32 vs FP16 performance; implement quantization

**Pass Criteria:**
- Explain when each precision type is useful
- Measure performance trade-offs (speed vs accuracy)
- Understand quantization process and error bounds

---

#### **Module A5: PyTorch and AI Inference (10 hours)**
Use Python frameworks on GPU.

| Week | Coverage | Hours | File | Labs |
|------|----------|-------|------|------|
| 5 | PyTorch tensors, matrix ops, neural networks | 2 | `Week-5-...` | 5 |
| 6 | LLMs, Transformers, KV cache, vLLM | 8 | `Week-6-10-...` | 5 |

**What You Learn:**
- PyTorch tensors: creating, moving to GPU, operations
- Automatic differentiation (gradients)
- Model inference vs training
- Transformer architecture: attention, tokens, embeddings
- KV cache: memory optimization for inference
- vLLM: batch serving, continuous batching
- Measuring: tokens/second, time-to-first-token (TTFT), peak VRAM

**Key Lab:** Run Llama 2 7B inference locally; measure throughput

**Pass Criteria:**
- Run PyTorch operations on GPU
- Load and run a small language model
- Explain KV cache impact on memory and speed
- Measure inference metrics (latency, throughput)

---

### **Part 2: AI Deployment (Weeks 6-10, 40 hours)**

#### **Module A6: Profiling and Inference Optimization (10 hours)**
Find and fix performance bottlenecks.

| Week | Coverage | Hours | File | Labs |
|------|----------|-------|------|------|
| 7 | nvidia-smi, Nsight Systems, Nsight Compute, vLLM tuning | 10 | `Week-6-10-...` | 5 |

**What You Learn:**
- Profiling tools: `nvidia-smi` (utilization), Nsight Systems (timeline), Nsight Compute (kernel details)
- Reading profiler output: kernel time, memory copies, idle time
- Identifying bottlenecks: compute-bound vs memory-bound vs communication-bound
- vLLM optimization: batch size, context length, quantization
- Load sweep: measure latency and throughput at concurrency 1, 4, 8, 16
- P50/P95 latency analysis

**Key Lab:** Profile inference service; identify bottleneck (compute/memory/PCIe)

**Pass Criteria:**
- Use Nsight Systems to visualize GPU execution timeline
- Distinguish compute from memory bottleneck
- Tune vLLM configuration; measure impact
- Report latency/throughput at different loads

---

#### **Module A7: GPU Infrastructure on Kubernetes (10 hours)**
Deploy GPU workloads in production.

| Week | Coverage | Hours | File | Labs |
|------|----------|-------|------|------|
| 8 | NVIDIA driver, container toolkit, device plugin, GPU Operator, DCGM | 10 | `Week-6-10-...` | 4 |

**What You Learn:**
- Kubernetes GPU stack: driver → runtime → container → orchestration
- NVIDIA GPU Operator: automated setup (driver, runtime, monitoring)
- Device plugin: announces GPUs to Kubernetes API
- GPU requests/limits: resource allocation per pod
- DCGM metrics: temperature, utilization, power
- Troubleshooting: OOM, driver mismatch, resource contention
- Time-slicing: share GPU across pods (trade throughput for latency)

**Key Lab:** Deploy GPU pod to Kubernetes; scrape DCGM metrics with Prometheus

**Pass Criteria:**
- Deploy GPU workload to Kubernetes
- Explain device plugin role in GPU allocation
- Monitor GPU metrics with DCGM/Prometheus
- Troubleshoot common GPU issues

---

#### **Module A8: Multi-GPU Computing (10 hours)**
Scale across multiple GPUs.

| Week | Coverage | Hours | File | Labs |
|------|----------|-------|------|------|
| 9 | PCIe/NVLink topology, NCCL collectives, PyTorch distributed, scaling | 8 | `Week-6-10-...` | 5 |
| 10 | Capstone: inference service, benchmarking | 2 | (capstone) | Integration |

**What You Learn:**
- GPU topology: PCIe (slow) vs NVLink (fast) connections
- NCCL collectives: all-reduce, all-gather, reduce-scatter
- PyTorch distributed: process groups, synchronization
- Data parallelism: replicate model, different data per GPU
- Tensor parallelism: split model across GPUs
- Scaling law: when multi-GPU doesn't scale (communication overhead)
- Profiling multi-GPU: measure communication cost

**Key Lab:** Implement NCCL all-reduce; benchmark 1-GPU vs 2-GPU matmul

**Pass Criteria:**
- Explain GPU topology and communication patterns
- Implement or use NCCL collective operation
- Measure scaling efficiency (speedup vs #GPUs)
- Identify when communication dominates

---

#### **Capstone: GPU Inference Service (8 hours)**
Integrate everything into a production system.

| Week | Coverage | Hours | File | Labs |
|------|----------|-------|------|------|
| 10 | Build, deploy, benchmark inference service | 8 | Capstone/ | Integration |

**Project:**
- Backend: Flask/FastAPI + vLLM serving LLM
- Endpoint: `POST /infer` with text prompt
- Load generator: requests at concurrency 1, 4, 8, 16
- Measurement: throughput (tokens/sec), latency (p50/p95), TTFT, peak VRAM
- Profiling: identify compute/memory/communication bottleneck
- Optimization: implement one tuning change (batch size, precision, etc.)
- Deliverable: benchmarking report with before/after data

**What You Demonstrate:**
- Write production-like inference code
- Measure real performance metrics
- Identify and fix bottleneck
- Document findings clearly

**Pass Criteria:**
- Service runs and serves valid inference
- Latency/throughput measured at multiple loads
- Bottleneck identified with evidence
- One optimization attempted and benchmarked
- Report explains why GPU helps and what limits scaling

---

## 🎯 Learning Paths

### **Path A: Full Stack (All Weeks)**
Complete all 10 weeks, 80 hours.

```
Weeks 1-5: Build CUDA foundation
  → Understand GPU hardware deeply
  → Write optimized kernels
  → Measure and reason about performance

Weeks 6-10: Deploy at scale
  → Run AI workloads on GPU
  → Profile and optimize real systems
  → Deploy to Kubernetes
  → Capstone: Full inference service

Outcome: GPU engineer ready for production AI systems
```

---

### **Path B: CUDA Focus (Weeks 1-5)**
Specialize in kernel development, 40 hours.

```
Weeks 1-3: GPU fundamentals + warps
Weeks 4-5: Memory optimization + precision

Skip: Kubernetes, multi-GPU, inference frameworks

Outcome: Expert CUDA kernel author
```

---

### **Path C: AI Infrastructure (Weeks 6-10)**
Assume CUDA knowledge, focus on AI deployment, 40 hours.

```
Week 6-7: LLM inference + profiling
Week 8: Kubernetes GPU infrastructure
Week 9: Multi-GPU scaling
Week 10: Capstone

Outcome: AI infrastructure engineer
```

---

### **Path D: Quick Introduction (Weeks 1-2, 6)**
Fast survey of GPU and AI, 24 hours.

```
Week 1: GPU architecture
Week 2: Basic CUDA
Week 6: LLM inference (skim)

Outcome: Understand GPU fundamentals and AI on GPU
```

---

## 📂 File Navigation

| File | Purpose | When to Read |
|------|---------|-------------|
| `README.md` | Course overview and setup | First |
| `START-HERE.md` | Completion checklist | Before starting |
| `WEEK-MODULES-INDEX.md` | This file; course map | Planning your path |
| `QUICK-REFERENCE-CHEATSHEET.md` | Commands and syntax | During labs |
| `TROUBLESHOOTING.md` | Common issues and fixes | When stuck |
| `Week-1-*.md` through `Week-5-*.md` | Individual week modules | Follow sequentially |
| `Week-6-10-*.md` | Condensed weeks 6-10 | After week 5 or for Path C |
| `capstone/` | Week 10 capstone project | End of course |

---

## 🕐 Time Estimates

### Full Stack (Path A)

| Week | Module | Topic | Labs | Hours |
|------|--------|-------|------|-------|
| 1 | A1 | GPU architecture | 6 | 8 |
| 2 | A1/A2 | CUDA intro | 6 | 8 |
| 3 | A2 | Warps, reduction | 6 | 8 |
| 4 | A3 | Matrix optimization | 5 | 8 |
| 5 | A4/A5 | Precision, PyTorch | 5 | 8 |
| 6 | A5 | LLM inference | 5 | 8 |
| 7 | A6 | Profiling, tuning | 5 | 8 |
| 8 | A7 | Kubernetes | 4 | 8 |
| 9 | A8 | Multi-GPU | 5 | 8 |
| 10 | A8 | Capstone | 1 | 8 |
| **Total** | | | **48** | **80** |

---

## ✅ Progress Tracking

Track your progress with this checklist:

```markdown
## Week 1
- [ ] Read concepts
- [ ] Complete Lab 1.1-1.6
- [ ] Answer review questions
- [ ] Create GPU-INVENTORY.md
- [ ] Advance to Week 2

## Week 2
- [ ] Read concepts
- [ ] Complete Lab 2.1-2.6
- [ ] Run vector_add kernel
- [ ] Measure timing
- [ ] Advance to Week 3

...

## Week 10
- [ ] Build inference service
- [ ] Run load generator
- [ ] Profile with Nsight
- [ ] Identify bottleneck
- [ ] Implement optimization
- [ ] Write capstone report
- [ ] ✅ COURSE COMPLETE
```

---

## 🔗 External Resources by Module

### A1-A2: GPU Architecture & CUDA Programming
- [CUDA C++ Programming Guide](https://docs.nvidia.com/cuda/cuda-c-programming-guide/)
- [NVIDIA CUDA Toolkit Documentation](https://docs.nvidia.com/cuda/)
- [CUDA Best Practices Guide](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/)
- [CUDA Samples on GitHub](https://github.com/NVIDIA/cuda-samples)

### A3-A4: Memory & Precision
- [Understanding GPU Memory Hierarchy](https://www.youtube.com/watch?v=g5iYLiR9qPo)
- [Mixed Precision Training](https://docs.nvidia.com/deeplearning/performance/mixed-precision-training/)
- [Tensor Core Architecture](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/index.html#tensor-cores)

### A5-A6: PyTorch & Inference
- [PyTorch Tutorials](https://pytorch.org/tutorials/)
- [vLLM Documentation](https://docs.vllm.ai/)
- [Nsight Systems User Guide](https://docs.nvidia.com/nsight-systems/UserGuide/)

### A7-A8: Kubernetes & Multi-GPU
- [NVIDIA GPU Operator](https://docs.nvidia.com/datacenter/cloud-native/gpu-operator/)
- [Kubernetes GPU Scheduling](https://kubernetes.io/docs/tasks/manage-gpus/scheduling-gpus/)
- [NCCL User Guide](https://docs.nvidia.com/deeplearning/nccl/user-guide/docs/usage.html)

---

## 🎓 Completion Recognition

**After 80 hours, you've mastered:**

- ✅ GPU architecture and hardware capabilities
- ✅ CUDA kernel programming and optimization
- ✅ Memory hierarchy and performance analysis
- ✅ Numerical precision and trade-offs
- ✅ AI frameworks (PyTorch) and inference
- ✅ Profiling and bottleneck analysis
- ✅ Production deployment (Kubernetes)
- ✅ Multi-GPU computing and scaling
- ✅ End-to-end system design and benchmarking

**You can now:**
- Write optimized CUDA kernels
- Deploy GPU-accelerated AI workloads
- Profile and optimize real systems
- Explain GPU performance characteristics
- Troubleshoot GPU infrastructure issues
- Scale AI services across multiple GPUs

---

## 📝 Notes

- Each week assumes you've completed prior weeks
- Labs are designed for self-paced learning
- Modify labs and experiment! Learning comes from exploration
- Refer to QUICK-REFERENCE-CHEATSHEET.md for syntax/commands
- See TROUBLESHOOTING.md if labs fail

---

**Ready to start?** Pick your path above and begin with Week 1 (or Week 6 for Path C).

Good luck! 🚀
