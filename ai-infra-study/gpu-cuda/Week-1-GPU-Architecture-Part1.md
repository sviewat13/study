# Week 1: GPU Architecture Part 1 — CPU vs GPU and CUDA Fundamentals

**Duration:** 8 hours | **Labs:** 6 hands-on exercises | **Status:** Foundational

---

## Learning Objectives

By the end of this week, you will:
- Understand the fundamental differences between CPU and GPU architectures
- Explain latency vs throughput computing paradigms
- Identify streaming multiprocessors and CUDA cores in NVIDIA GPUs
- Set up your GPU environment and verify NVIDIA drivers
- Run basic GPU device queries and understand GPU capabilities
- Create your first GPU inventory diagram

---

## Concept Explanations

### What is a GPU?

A **GPU (Graphics Processing Unit)** is a specialized processor designed for massive parallelism. Unlike CPUs which optimize for single-threaded performance and low latency, GPUs prioritize **throughput**—processing many operations simultaneously.

**Simple Analogy:**
- **CPU:** A highly skilled chef preparing one complex dish perfectly (low latency, high quality per operation)
- **GPU:** A team of cooks each preparing a simple task from the same recipe (high throughput, many operations in parallel)

### What: CPU vs GPU Architecture

#### **CPU (Central Processing Unit)**
- **Design goal:** Low latency per instruction
- **Core count:** 4-128 cores (high-end CPUs)
- **Cache:** Large per-core caches (8-16 MB per core)
- **Memory bandwidth:** 100-200 GB/s
- **Power efficiency:** Excellent for sequential tasks
- **Thread switching:** Few threads; each thread complex

#### **GPU (Graphics Processing Unit)**
- **Design goal:** Maximum throughput
- **Core count:** 1,000s to 10,000s of cores
- **Cache:** Small per-core caches (96 KB shared per 32 cores)
- **Memory bandwidth:** 200-900 GB/s (much higher!)
- **Power efficiency:** Excellent for parallel, repetitive tasks
- **Thread management:** Millions of lightweight threads

**Key Insight:** GPUs trade per-thread performance for massive parallelism. A GPU core is slower than a CPU core, but you have thousands of them.

### Why: When Are GPUs Faster?

GPUs shine when:
1. **Massive parallelism** — Your problem can run the same operation on thousands of data elements
2. **Arithmetic intensity** — The computation complexity per byte of data justifies moving data to the GPU
3. **Throughput-oriented** — You can tolerate latency if you get higher total throughput

GPUs struggle when:
1. **Sequential logic** — Your algorithm requires results from one step before proceeding
2. **Low arithmetic intensity** — You load 1 byte of data but perform 1 operation (high bandwidth overhead)
3. **Branching** — Different threads follow different code paths (inefficient on GPU)

### What: Streaming Multiprocessors and CUDA Cores

#### **CUDA Core**
A CUDA core performs a single floating-point operation (add, multiply, etc.). Think of it as a simple calculator.

#### **Streaming Multiprocessor (SM)**
A group of CUDA cores that share memory, caches, and control logic. Modern GPUs have 50-150 SMs.

**Organization:**
```
GPU (e.g., RTX A2000)
├── SM 1 (64 CUDA cores, shared memory)
├── SM 2 (64 CUDA cores, shared memory)
├── ...
└── SM N (64 CUDA cores, shared memory)

Each SM can:
- Run multiple independent programs (kernels)
- Share data via fast shared memory (96 KB)
- Synchronize threads
```

#### **Warp**
GPUs execute threads in groups of 32 called **warps**. All threads in a warp execute the same instruction simultaneously (SIMT = Single Instruction, Multiple Threads). This is the fundamental execution model.

**Important:** If threads in a warp take different code paths, they execute sequentially (branch divergence), which kills performance.

### Why: Why Warps?

Warps reduce the control logic overhead. Instead of managing 1000s of independent thread states, the GPU manages 1000s of warps, each with 32 threads following the same instruction.

### What: Tensor Cores

Modern NVIDIA GPUs (Volta+) include **Tensor Cores**—specialized hardware for matrix multiplication (critical for AI workloads). Tensor Cores can perform 4×4 matrix multiply-accumulate in a single operation. For AI, Tensor Cores often matter more than raw CUDA core count.

### How: Host/Device Execution Model

```
CPU (Host)                    GPU (Device)
┌──────────────┐             ┌──────────────┐
│ Main program │ ──PCIe───→  │ GPU memory   │
│ Launches     │ ←──────── │ Executes     │
│ kernels      │             │ kernel       │
└──────────────┘             └──────────────┘
   cudaMemcpy (transfer data)
   Kernel launch (transfer code/params)
   Wait/synchronize (CPU blocks until GPU finishes)
```

**PCIe Bandwidth Limitation:**
- PCIe 4.0: ~32 GB/s (slower than GPU memory at 800+ GB/s)
- PCIe 5.0: ~64 GB/s (still a bottleneck)
- NVLink (future/server GPUs): 200+ GB/s

This is why minimizing data transfers is critical for GPU performance.

### What: Driver, Runtime, and Toolkit

- **NVIDIA Driver:** Kernel-level software that enables OS ↔ GPU communication
- **CUDA Runtime:** High-level C++ API (cudaMalloc, cudaMemcpy, etc.)
- **CUDA Toolkit:** Compiler (nvcc), libraries (cuBLAS, cuDNN), and tools
- **Compatibility:** Driver version must be compatible with toolkit version; older drivers support newer CUDA versions

---

## Hands-On Labs

### Lab 1.1: Check NVIDIA Driver Installation

**Goal:** Verify your GPU driver is installed and functional.

**Steps:**

```bash
# Check NVIDIA driver version
nvidia-smi

# Expected output:
# NVIDIA-SMI 535.104.05    Driver Version: 535.104.05
# CUDA Version: 12.2
# (many lines about GPU details)
```

**What to look for:**
- Driver version (e.g., 535.104.05)
- CUDA version (e.g., 12.2)
- GPU name, VRAM, temperature
- GPU utilization (should be 0% when idle)

**Troubleshooting:**
- **Command not found:** Driver not installed. Install NVIDIA driver from https://www.nvidia.com/Download/driverDetails.aspx
- **No devices found:** GPU not detected. Check Device Manager (Windows) or `lspci | grep -i nvidia` (Linux)
- **Permission denied:** Add your user to `video` group (Linux) or run as admin (Windows)

**Deliverable:** Screenshot or output of `nvidia-smi`

---

### Lab 1.2: Verify CUDA Toolkit Installation

**Goal:** Confirm CUDA toolkit and nvcc compiler are installed.

**Steps:**

```bash
# Check CUDA toolkit version
nvcc --version

# Expected output:
# nvcc: NVIDIA (R) Cuda compiler driver
# Cuda compilation tools, release 12.2, V12.2.91
# Built on Mon_May_6_19:16:46_PDT_2024
```

**What to check:**
- CUDA version (matches driver capability)
- If CUDA 12.2 installed but driver old, update driver or downgrade CUDA

**Next step:** Verify the CUDA samples are available

```bash
# Find CUDA samples location (varies by OS)
ls /usr/local/cuda/samples           # Linux
ls "C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.2\samples"  # Windows

# Or query the path
whereis cuda                         # Linux
where nvcc                           # Windows
```

**Deliverable:** Output of `nvcc --version` and location of CUDA samples

---

### Lab 1.3: Run deviceQuery Sample

**Goal:** Execute the CUDA deviceQuery program to explore GPU capabilities.

**Steps:**

```bash
# Navigate to CUDA samples
cd /usr/local/cuda/samples/1_Utilities/deviceQuery

# Compile and run (or run pre-built binary if available)
./deviceQuery              # Linux/Mac
./deviceQuery.exe          # Windows

# Expected output includes:
# CUDA Device Query (Runtime API)
# Detected 1 CUDA Capable device(s)
# 
# Device 0: "NVIDIA RTX A2000"
#   CUDA Capability Major/Minor version number:    8.6
#   Total amount of global memory:                 8000 MBytes
#   (256) Multiprocessors, (64) CUDA Cores/MP: 16384 total CUDA Cores
#   GPU Max Clock rate:                            2505 MHz
#   ...
```

**Key metrics to record:**
- **Device name:** GPU model (RTX A2000, A100, H100, etc.)
- **Compute capability:** Major.Minor (e.g., 8.6 = Ampere architecture)
- **Total CUDA cores:** Sum of all cores
- **Global memory:** Total VRAM
- **Multiprocessors:** Number of SMs
- **GPU clock:** Boost clock speed

**Why this matters:**
- Compute capability determines supported features and performance characteristics
- VRAM limits model size and batch size
- Core count affects potential throughput
- Clock speed affects wall-clock performance

**Deliverable:** Full `deviceQuery` output saved to a file

---

### Lab 1.4: Explore GPU Memory with bandwidthTest

**Goal:** Measure GPU memory bandwidth and understand memory hierarchy.

**Steps:**

```bash
# Navigate to bandwidth test sample
cd /usr/local/cuda/samples/1_Utilities/bandwidthTest

# Compile and run
./bandwidthTest

# Expected output:
# [CUDA Bandwidth Test] - Starting...
# Running on...
#   Device 0: NVIDIA RTX A2000
#   Quick Mode
# 
# Host to Device Bandwidth, 1 Device(s)
#   Transfer Size (Bytes)        Bandwidth(GB/s)
#   33554432                     13.5
#   ...
# Device to Host Bandwidth
#   Transfer Size (Bytes)        Bandwidth(GB/s)
#   33554432                     13.5
#   ...
# Device to Device Bandwidth
#   Transfer Size (Bytes)        Bandwidth(GB/s)
#   67108864                     250.5
#   ...
```

**What to observe:**
- **Host ↔ Device bandwidth:** ~10-20 GB/s (PCIe bottleneck)
- **Device ↔ Device bandwidth:** 250+ GB/s (GPU memory, much faster!)
- **Asymmetry:** Host to Device may differ from Device to Host

**Why this matters:**
- PCIe bandwidth is precious; minimize host-device transfers
- GPU memory is fast; keep data on device as long as possible
- Bandwidth × latency = data transfer time; use this to predict transfer duration

**Deliverable:** `bandwidthTest` output showing bandwidth measurements

---

### Lab 1.5: Create Your GPU Inventory Document

**Goal:** Document your GPU hardware and create an architecture diagram.

**Steps:**

1. **Gather GPU information:**

```bash
# Comprehensive GPU info
nvidia-smi --query-gpu=name,driver_version,memory.total,compute_cap,gpu_bus_id --format=csv
nvidia-smi --query-gpu=index,name,memory.total,memory.free,memory.used --format=csv

# On Linux, additional info
lspci | grep -i nvidia
```

2. **Create a file `GPU-INVENTORY.md` with:**

```markdown
# GPU Inventory

## Hardware Configuration
- **GPU Model:** NVIDIA RTX A2000
- **CUDA Cores:** 16,384
- **Tensor Cores:** 512
- **Global Memory:** 8 GB GDDR6
- **Memory Bandwidth:** 288 GB/s
- **Compute Capability:** 8.6 (Ampere)
- **Driver Version:** 535.104.05
- **CUDA Toolkit Version:** 12.2
- **Maximum Threads per Block:** 1024
- **Number of Multiprocessors:** 256

## PCIe Configuration
- **PCIe Generation:** PCIe 4.0
- **PCIe Bandwidth:** 32 GB/s
- **Bus ID:** (from lspci)

## Performance Characteristics
- **Peak FP32 Performance:** 16.4 TFLOPS
- **Peak Tensor Performance (TF32):** 65.5 TFLOPS
- **GPU Memory Bandwidth (Device-Device):** 288 GB/s
- **Host-Device Bandwidth (PCIe):** ~13 GB/s
```

3. **Draw an architecture diagram:**

```
Create a visual (ASCII art or draw.io) showing:

GPU (NVIDIA RTX A2000)
├─ 256 Streaming Multiprocessors (SMs)
│  └─ 64 CUDA Cores per SM
│     └─ 2 Tensor Cores per core (for matrix ops)
├─ 8 GB Global Memory
├─ 96 KB Shared Memory per SM
├─ L2 Cache (global)
└─ L1 Cache per SM

Connected to:
  CPU (via PCIe 4.0 @ 32 GB/s)
  Host RAM (via PCIe)
```

**Deliverable:** GPU-INVENTORY.md file with hardware specs and diagram

---

### Lab 1.6: Test Multi-GPU Detection (if available)

**Goal:** Check if your system has multiple GPUs and understand topology.

**Steps:**

```bash
# Check number of GPUs
nvidia-smi -L

# Expected output for single GPU:
# GPU 0: NVIDIA RTX A2000

# For multi-GPU setup:
# GPU 0: NVIDIA A100
# GPU 1: NVIDIA A100
# GPU 2: NVIDIA A100

# Check GPU topology (PCIe connections)
nvidia-smi topo -m

# Shows P2P (peer-to-peer) capabilities between GPUs
# P2P = GPUs can communicate directly
# PHB = Through PCIe bridge
```

**What to look for:**
- Number of GPUs detected
- Topology matrix showing which GPUs can communicate directly
- For capstone, you may need 2+ GPUs; if unavailable, note this limitation

**Deliverable:** Output of `nvidia-smi topo -m` and your GPU count

---

## Review Questions

1. **Explain the fundamental difference between CPU and GPU design philosophy.**
   - *Answer:* CPUs optimize for low-latency single-threaded performance; GPUs optimize for high-throughput parallel performance with thousands of cores.

2. **A CUDA core is 10× slower than a CPU core, yet GPUs are often faster. Why?**
   - *Answer:* Because GPUs have 1000× more cores and can parallelize workloads across them. The total throughput (cores × clock × operations/clock) exceeds CPUs for data-parallel tasks.

3. **What is a warp, and why does branch divergence hurt GPU performance?**
   - *Answer:* A warp is 32 threads executing in lockstep (SIMT). If threads take different branches, all branches execute sequentially, wasting parallelism.

4. **Why is PCIe bandwidth a bottleneck, and how would you minimize data transfers?**
   - *Answer:* PCIe is ~10× slower than GPU memory. Minimize transfers by keeping data on GPU, batching transfers, and overlapping compute with communication.

5. **What does "arithmetic intensity" mean, and when does it determine GPU speedup?**
   - *Answer:* Arithmetic intensity = operations per byte of data. If intensity is low (1 operation per byte), PCIe/memory latency dominates; GPU gains are minimal.

---

## Deliverables Checklist

- [ ] Screenshot of `nvidia-smi` output
- [ ] Output of `nvcc --version`
- [ ] `deviceQuery` output saved to file
- [ ] `bandwidthTest` output showing bandwidth measurements
- [ ] `GPU-INVENTORY.md` with hardware specs and architecture diagram
- [ ] `nvidia-smi topo -m` output (single or multi-GPU)

**Pass Criteria:**
- Explain why a GPU is not automatically faster than a CPU (understand parallelism, not all problems are parallel)
- Identify your GPU's compute capability, core count, and memory capacity
- Explain how PCIe bandwidth limits host-device communication

---

## Next Week Preview

**Week 2 combines:**
- Finishing GPU architecture (device capability, memory capacity explanation)
- **Starting CUDA programming:** Write your first kernel, understand kernel launches, grids, blocks, and threads

By the end of Week 2, you'll launch a simple vector addition kernel on your GPU. This is where GPU programming becomes concrete and hands-on.

---

## Tips and Troubleshooting

| Issue | Solution |
|-------|----------|
| `nvidia-smi: command not found` | NVIDIA driver not installed; download from nvidia.com/download |
| `nvcc: command not found` | CUDA toolkit not in PATH; reinstall or add `/usr/local/cuda/bin` to PATH |
| `Driver and CUDA version mismatch` | Older drivers support newer CUDA; downgrade CUDA or update driver |
| `No CUDA capable device` | GPU not detected; check Device Manager (Windows) or `lspci` (Linux); may need BIOS settings |
| `Permission denied` on GPU | Linux: `sudo usermod -aG video $USER`; then log out/in |

---

## Resources

- [NVIDIA Driver Downloads](https://www.nvidia.com/Download/driverDetails.aspx)
- [CUDA Toolkit Installation Guide](https://docs.nvidia.com/cuda/cuda-installation-guide-linux/)
- [CUDA Samples on GitHub](https://github.com/NVIDIA/cuda-samples)
- [NVIDIA GPU Comparison](https://www.nvidia.com/en-us/data-center/gpu-comparison/)
- [GPU Architecture Overview](https://docs.nvidia.com/cuda/cuda-c-programming-guide/index.html#hardware-implementation)

---

## Study Notes

**Key Takeaway:** GPUs are massive-parallelism accelerators, not universal speedups. They excel at data-parallel workloads where:
1. Thousands of threads can run the same code independently
2. Arithmetic intensity justifies the PCIe transfer overhead
3. Sequential branching is minimal

By the end of Week 1, you've verified your GPU is alive and understand the fundamentals. Week 2 starts programming.
