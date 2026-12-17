# Course A — GPU / CUDA Engineering

**80 hours | 8 modules | 10 weeks at 8 hours/week**

## Goal and scope

Learn to deploy, profile, troubleshoot and reason about GPU-powered AI workloads. The target is an AI infrastructure/systems engineer, not an expert CUDA kernel author. The hours are estimates, not guarantees of mastery.

Prerequisites: general programming, basic C/C++ pointers and arrays, Python fundamentals, Linux command line. Review missing prerequisites during the relevant modules. Use a local NVIDIA GPU (e.g., RTX A2000 8 GB) for most labs; use a temporary multi-GPU Linux cloud instance only for optional hardware-dependent exercises. On Windows/WSL2 use the supported Windows NVIDIA driver and install the compatible CUDA toolkit without a Linux display driver inside WSL. Consult the official compatibility guides. Record the driver, toolkit, Python/PyTorch and GPU versions.

## Modules

### A1 — GPU architecture (10 hours)
- [ ] A1.1 (2h): CPU versus GPU, latency versus throughput, parallelism and arithmetic intensity.
- [ ] A1.2 (2h): Streaming multiprocessors (SMs), CUDA cores, Tensor Cores, warps and SIMT.
- [ ] A1.3 (2h): Host/device execution; PCIe, driver, runtime and toolkit responsibilities.
- [ ] A1.4 (2h): Environment setup; `nvidia-smi`, `nvcc --version`, CUDA samples `deviceQuery`.
- [ ] A1.5 (2h): Draw the CPU-to-GPU execution path and explain device capability and memory capacity.

**Deliverable:** GPU inventory and architecture diagram. **Pass:** explain why a GPU is not automatically faster than a CPU.

### A2 — CUDA programming (15 hours)
- [ ] A2.1 (3h): C++ pointers, allocation, array indexing and host/device functions.
- [ ] A2.2 (3h): Kernel launches, grids, blocks, threads and bounds checking; implement vector addition.
- [ ] A2.3 (3h): `cudaMalloc`, `cudaMemcpy`, error checks, synchronization and CUDA events.
- [ ] A2.4 (3h): Warps, branch divergence, block synchronization; implement reduction with a correct reference.
- [ ] A2.5 (3h): Naive matrix multiplication, correctness checks, launch configuration and comparison with cuBLAS.

**Deliverable:** Three runnable kernels, CPU reference checks and timing notes. **Pass:** explain how thread indices map to elements; distinguish launch time from elapsed GPU execution.

### A3 — GPU memory and performance (10 hours)
- [ ] A3.1 (2h): Registers, shared memory, caches, global memory and host RAM.
- [ ] A3.2 (2h): Memory bandwidth, coalescing, contiguous versus strided access.
- [ ] A3.3 (2h): Tiled matrix multiplication and shared-memory reuse.
- [ ] A3.4 (2h): Pinned host memory, asynchronous copies, CUDA streams and dependencies.
- [ ] A3.5 (2h): Occupancy, register pressure, memory-bound versus compute-bound workloads.

**Deliverable:** Compare contiguous/strided and naive/tiled implementations. Report hardware, input size, repeated timing and correctness. **Pass:** identify a plausible bottleneck and verify it with measurements.

### A4 — Numerical precision (5 hours)
- [ ] A4.1 (2h): FP32, FP16, BF16, FP8, INT8 and hardware-dependent support.
- [ ] A4.2 (1h): Quantization, memory footprint and accuracy trade-offs.
- [ ] A4.3 (2h): Compare supported matrix-operation dtypes in PyTorch; measure error against FP32, speed and memory.

**Deliverable:** Precision comparison table. **Pass:** explain why smaller data types do not guarantee speed or accuracy.

### A5 — PyTorch and AI inference (10 hours)
- [ ] A5.1 (2h): Python tensors, shapes, broadcasting and CPU/GPU device placement.
- [ ] A5.2 (2h): Matrix multiplication, neural networks and inference mode; execute a tiny model.
- [ ] A5.3 (2h): Transformer concepts, tokens, attention, model weights, activations and KV cache.
- [ ] A5.4 (2h): Model memory sizing; run a small compatible LLM in a local inference engine.
- [ ] A5.5 (2h): Batching, prefill/decode, time to first token and tokens/second; measure inference.

**Deliverable:** CPU/GPU tensor benchmark and small model serving experiment. **Pass:** explain the path from token input to GPU computation, and why model weights are not the only memory requirement.

### A6 — Profiling and inference optimization (10 hours)
- [ ] A6.1 (2h): `nvidia-smi`, GPU utilization and VRAM metrics; compare idle and active workloads.
- [ ] A6.2 (2h): Nsight Systems timeline; inspect kernel execution, memory copies and GPU idle gaps.
- [ ] A6.3 (2h): Nsight Compute or supported alternative; inspect a simple kernel's bottlenecks.
- [ ] A6.4 (2h): vLLM configuration, continuous batching, KV cache, memory budgets and context length.
- [ ] A6.5 (2h): Run an inference load sweep at concurrency 1, 4, 8 and 16, where feasible. Report throughput, p50/p95 latency, time to first token and errors.

**Deliverable:** Performance report with one measured tuning change. **Pass:** distinguish CPU bottleneck, GPU compute bottleneck and memory bottleneck. If local VRAM/runtime support is insufficient, use a smaller supported model or a temporary cloud GPU. Do not invent measurements.

### A7 — GPU infrastructure on Kubernetes (10 hours)
- [ ] A7.1 (2h): NVIDIA driver, container toolkit, GPU device plugin, GPU Operator and DCGM exporter.
- [ ] A7.2 (2h): GPU access from Docker; verify a GPU-visible container.
- [ ] A7.3 (2h): Kubernetes GPU extended resources, requests/limits, node pools, taints and tolerations.
- [ ] A7.4 (2h): AKS managed GPU setup versus self-managed GPU Operator; deploy on eligible hardware if available.
- [ ] A7.5 (2h): DCGM/Prometheus metrics, time-slicing versus MIG; OOM and driver/runtime troubleshooting.

**Deliverable:** GPU workload manifest and troubleshooting runbook. **Pass:** explain how a container gets access to a GPU. MIG requires supported hardware; do not expect it on an RTX A2000 laptop GPU. Avoid duplicating managed driver/plugin installations. Delete chargeable test resources after collecting evidence.

### A8 — Multi-GPU computing (10 hours)
- [ ] A8.1 (2h): PCIe, NVLink and topology; data, tensor and pipeline parallelism.
- [ ] A8.2 (2h): NCCL collectives: all-reduce, all-gather and reduce-scatter.
- [ ] A8.3 (2h): PyTorch distributed process groups; use CPU/Gloo locally to practice collective semantics if needed.
- [ ] A8.4 (2h): Optional two-GPU NCCL and tensor-parallel inference lab; compare single/multi-GPU throughput.
- [ ] A8.5 (2h): Capstone report and architecture: scaling, bottlenecks, cost and operational trade-offs.

**Deliverable:** Multi-GPU design and capstone report. **Pass:** explain when multiple GPUs help and why communication overhead can prevent linear scaling. CPU/Gloo is not a GPU/NCCL performance substitute.

## Weekly sequence (8 hours/week)

| Week | Coverage |
|---|---|
| 1 | A1 first 8h |
| 2 | A1 final 2h + A2 first 6h |
| 3 | A2 next 8h |
| 4 | A2 final 1h + A3 first 7h |
| 5 | A3 final 3h + A4 5h |
| 6 | A5 first 8h |
| 7 | A5 final 2h + A6 first 6h |
| 8 | A6 final 4h + A7 first 4h |
| 9 | A7 final 6h + A8 first 2h |
| 10 | A8 final 8h |

## Capstone — GPU inference service

Build a small model inference service on a local NVIDIA GPU or a temporary GPU-enabled VM. Use Python or a .NET HTTP load generator, expose a model endpoint, collect GPU metrics and benchmark request concurrency. Track input/output token counts, model/dtype, request rates, throughput, p50/p95 latency, time to first token, errors and peak VRAM. Compare baseline and tuned settings on equivalent workloads. Provide an optional AKS deployment manifest and a design for multi-GPU scaling. The capstone is integrated across A5–A8, not extra hours. Full AKS deployment and multi-GPU measurements require access to suitable hardware and may take longer.

## Official reading and labs

- [CUDA Toolkit documentation](https://docs.nvidia.com/cuda/) — programming and setup
- [CUDA Best Practices](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/) — timing and optimization
- [CUDA on WSL](https://docs.nvidia.com/cuda/wsl-user-guide/) — Windows laptop setup
- [CUDA samples](https://github.com/NVIDIA/cuda-samples) — examples
- [PyTorch tutorials](https://pytorch.org/tutorials/) — tensor computation
- [PyTorch tuning guide](https://docs.pytorch.org/tutorials/recipes/recipes/tuning_guide.html) — optimization
- [Nsight Systems](https://docs.nvidia.com/nsight-systems/UserGuide/) — profiling
- [vLLM tuning](https://docs.vllm.ai/en/stable/configuration/optimization/) — inference
- [NVIDIA GPU Operator](https://docs.nvidia.com/datacenter/cloud-native/gpu-operator/) — Kubernetes GPU stack
- [AKS GPU guidance](https://learn.microsoft.com/en-us/azure/aks/use-nvidia-gpu) — Azure deployment
- [NCCL guide](https://docs.nvidia.com/deeplearning/nccl/user-guide/docs/usage.html) — GPU collectives

## Study method

At 8 hours per week: approximately 2h reading, 4h hands-on labs, 1h troubleshooting/measurement, 1h notes and review. Keep source code, reproducible commands, diagrams and benchmark data in Git. Each lesson should define terminology, provide an analogy, explain mechanisms, include runnable examples and end with review questions.
