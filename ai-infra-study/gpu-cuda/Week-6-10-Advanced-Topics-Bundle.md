# Week 6-10: Advanced Topics (Weeks 6-10 Module Bundle)

This document covers Weeks 6-10 at a high level with key concepts, labs, and deliverables. Due to length constraints, each week is condensed but complete.

---

## Week 6: PyTorch Inference, Transformers, and KV Cache

**Duration:** 8 hours | **Labs:** 5 hands-on exercises | **Status:** AI Framework Deep Dive

### Learning Objectives
- Run inference on small language models (Llama 2, Mistral)
- Understand KV cache and its memory impact
- Measure tokens/second and time-to-first-token (TTFT)
- Use vLLM for efficient batch inference
- Profile memory usage during inference

### Key Concepts

**What: Transformer Inference**
- **Prefill phase:** Process all input tokens at once (high throughput)
- **Decode phase:** Generate one token at a time (low latency)
- **KV cache:** Store computed key/value matrices to avoid recomputation

**Formula:** KV cache size = batch_size × seq_len × num_heads × hidden_dim / num_heads × 2 (K + V)

For Llama 7B: ~1.4 MB per token per batch item (can be 1-10 GB for long contexts)

**Why:** KV cache eliminates recomputation but requires memory. Larger models → larger cache → fewer tokens/second.

### Labs (Condensed)

**Lab 6.1-6.2:** Load and run Llama 2 7B in PyTorch with FP16 (measure memory, throughput)
**Lab 6.3:** Implement KV cache manually; show memory/speed trade-off
**Lab 6.4:** Use transformers library to measure attention patterns
**Lab 6.5:** Profile with nvidia-smi; identify memory bottlenecks

### Deliverables
- `llama_inference.py` — Run model, record TTFT, tokens/sec, peak VRAM
- `kv_cache_analysis.md` — Explain cache size calculations
- `memory_profile.txt` — nvidia-smi output showing memory timeline

**Pass Criteria:** Run a real LLM, explain KV cache impact, measure performance metrics

---

## Week 7: Profiling and Inference Optimization

**Duration:** 8 hours | **Labs:** 5 hands-on exercises | **Status:** Performance Analysis

### Learning Objectives
- Use Nsight Systems to visualize GPU execution timelines
- Identify bottlenecks (compute vs memory vs PCIe)
- Profile kernel execution and memory copies
- Optimize vLLM batch sizes and context length
- Measure and reduce latency at different concurrency levels

### Key Concepts

**What: Profiling Tools**

1. **nvidia-smi:** High-level GPU utilization and memory
   ```bash
   watch -n 1 nvidia-smi  # Monitor in real-time
   ```

2. **Nsight Systems:** Detailed timeline showing all GPU activity
   ```bash
   nsys profile -o profile.nsys-rep python inference.py
   nsys-ui profile.nsys-rep  # Visual timeline
   ```

3. **Nsight Compute:** Detailed kernel analysis (achieved occupancy, memory coalescing, etc.)
   ```bash
   ncu -o profile.ncu-rep --set full python inference.py
   ```

**Why:** Most GPU code is not bottlenecked where you think. Profilers show actual time distribution.

### Labs (Condensed)

**Lab 7.1:** Profile vector addition with nvidia-smi (see GPU utilization)
**Lab 7.2:** Use Nsight Systems to visualize kernel, memory copies, idle time
**Lab 7.3:** Profile matrix multiply; identify memory vs compute bottleneck
**Lab 7.4:** Run vLLM with batch size 1, 4, 8, 16; measure throughput vs latency curve
**Lab 7.5:** Measure p50/p95 latency at each concurrency level; create report

### Deliverables
- `nsight_analysis.txt` — Screenshots/data from Nsight Systems profile
- `vllm_tuning_report.md` — Batch size vs throughput/latency sweep
- `bottleneck_analysis.md` — Explain which bottleneck (compute/memory/communication)

**Pass Criteria:** Profile real workload, identify bottleneck, propose optimization

---

## Week 8: GPU Infrastructure on Kubernetes

**Duration:** 8 hours | **Labs:** 4 hands-on exercises | **Status:** Deployment

### Learning Objectives
- Install NVIDIA GPU Operator on Kubernetes
- Deploy GPU workloads to Kubernetes
- Configure GPU requests/limits and device plugin
- Monitor GPU metrics with DCGM/Prometheus
- Troubleshoot GPU resource contention

### Key Concepts

**What: GPU Operator Stack**
```
Kubernetes API (requests GPU resource)
     ↓
Device Plugin (announces available GPUs)
     ↓
Container Runtime (nvidia-container-runtime)
     ↓
NVIDIA Driver (kernel module)
     ↓
Physical GPU Hardware
```

**Why:** Kubernetes doesn't natively understand GPUs. The stack bridges this gap.

### Labs (Condensed)

**Lab 8.1:** Set up Kubernetes GPU device plugin (or use pre-installed)
**Lab 8.2:** Deploy hello-world GPU pod; verify GPU access inside container
**Lab 8.3:** Create Deployment requesting 1 GPU; scale to 2 replicas (resource contention)
**Lab 8.4:** Install Prometheus + DCGM exporter; scrape GPU metrics
**Lab 8.5:** Troubleshoot OOM and driver issues; create runbook

### Deliverables
- `gpu-pod.yaml` — Kubernetes manifest requesting GPU
- `gpu-deployment.yaml` — Multi-pod deployment with GPU limits
- `troubleshooting-runbook.md` — Common GPU issues and fixes
- `dcgm-metrics.txt` — Prometheus GPU metrics sample

**Pass Criteria:** Deploy and monitor GPU workload on K8s, explain device plugin role

---

## Week 9: Multi-GPU Computing and Collectives

**Duration:** 8 hours | **Labs:** 5 hands-on exercises | **Status:** Distributed Computing

### Learning Objectives
- Understand GPU topology (PCIe, NVLink, switches)
- Implement NCCL collectives (all-reduce, all-gather, reduce-scatter)
- Use PyTorch distributed process groups
- Measure communication overhead vs compute
- Identify when multi-GPU doesn't scale

### Key Concepts

**What: Communication Patterns**

```
Single GPU:        Multi-GPU Parallel:   
A → GPU1           A → GPU1              A → GPU1
(compute)          B → GPU2  ← (compute together, then sync)
↓                  AllReduce (all GPUs see combined result)
Result             Result in GPU1,2,...,N
```

**Why:** Multi-GPU speeds up compute but adds communication overhead. Communication ≈ 2% to 50% of time depending on network/workload.

**When Multi-GPU Scales:**
- Large enough model/batch that compute >> communication
- Good network (NVLink > Ethernet)
- Collective-friendly pattern (data parallel, not pipeline parallel)

### Labs (Condensed)

**Lab 9.1:** Query GPU topology (nvidia-smi topo -m; PCIe vs NVLink)
**Lab 9.2:** Implement NCCL all-reduce in CUDA (sum across GPUs)
**Lab 9.3:** Use PyTorch distributed; create process group, reduce operation
**Lab 9.4:** Benchmark single-GPU vs 2-GPU matmul; measure communication cost
**Lab 9.5:** Measure scaling efficiency; plot compute time vs communication time

### Deliverables
- `nccl_allreduce.cu` — NCCL all-reduce implementation
- `pytorch_distributed.py` — PyTorch distributed training skeleton
- `scaling_analysis.md` — Single vs multi-GPU performance report
- `communication_overhead.txt` — Profiling data for all-reduce latency

**Pass Criteria:** Implement collective operation, explain scaling limitations

---

## Week 10: Capstone — GPU Inference Service and Multi-GPU Architecture

**Duration:** 8 hours | **Labs:** Integration project | **Status:** Capstone

### Project: GPU-Accelerated Inference Service

**Objective:** Build a production-like inference service:

1. **Backend:** Python Flask/FastAPI service serving LLM via vLLM
   - Endpoint: `POST /infer` with text prompt
   - Response: Generated text, tokens/second, peak VRAM
   - Load generator: Python requests at concurrency 1, 4, 8, 16

2. **Deployment Options:**
   - **Single GPU:** Baseline
   - **Multi-GPU (optional):** Tensor parallelism if available

3. **Metrics:**
   - Throughput (tokens/second)
   - Latency (p50, p95)
   - Time-to-first-token (TTFT)
   - Peak GPU memory
   - GPU utilization (%)

4. **Benchmarking:**
   - Test with model size, batch size, context length variations
   - Report bottleneck (compute/memory/communication/PCIe)
   - Propose one optimization (batch size, precision, context reuse)
   - Compare baseline vs optimized

### Deliverables

```
capstone/
├── inference_service.py          # Flask/FastAPI server + vLLM
├── load_generator.py             # Concurrency sweep
├── requirements.txt              # Python dependencies
├── docker-compose.yml            # (Optional) Containerization
├── CAPSTONE-REPORT.md            # Architecture, results, analysis
├── PERFORMANCE-DATA.csv          # Latency, throughput table
└── PROFILE-RESULTS/
    ├── baseline_profile.txt      # Nsight/nvidia-smi data
    ├── optimization_profile.txt  # After tuning
    └── comparison.md             # Baseline vs optimized
```

### Example Capstone Report Structure

```markdown
# Capstone: GPU Inference Service

## Architecture
- Model: Llama 2 7B (or smaller compatible model)
- Framework: vLLM for batching/optimization
- Hardware: NVIDIA RTX A2000 (8 GB VRAM)
- Precision: FP16 (mixed)

## Methodology
1. Served model endpoint on localhost:5000
2. Load generator: requests at concurrency 1, 4, 8, 16
3. Each request: 50-token prompt, generate 100 tokens
4. Profiled with nvidia-smi and Nsight Systems

## Results

### Baseline (default vLLM config)
| Concurrency | Throughput (tok/s) | p50 Latency (ms) | p95 Latency (ms) | Peak VRAM (GB) |
|---|---|---|---|---|
| 1 | 85 | 120 | 125 | 6.8 |
| 4 | 310 | 130 | 155 | 7.2 |
| 8 | 420 | 190 | 280 | 7.5 |
| 16 | 450 | 450 | 850 | 7.8 |

### Bottleneck Analysis
- Compute: 45% (matrix multiplications on Tensor Cores)
- Memory: 35% (KV cache fetches)
- Communication: 20% (PCIe, attention communication)

### Optimization: Increase batch size to 32
- Result: Throughput +15%, latency +40%
- Trade-off: Higher throughput, acceptable latency for batch workload

## Conclusion
- Single GPU limits throughput at ~500 tok/s due to memory bandwidth
- Multi-GPU (tensor parallel) would improve by 2x with communication cost
- For <100 req/s, single GPU is cost-effective
```

### Labs (Integration)

**Lab 10.1-10.3:** Build and deploy inference service
**Lab 10.4:** Run load generator at different concurrency levels
**Lab 10.5:** Profile, analyze bottleneck, optimize, re-benchmark

### Pass Criteria

- [ ] Service runs correctly and serves valid inference
- [ ] Latency and throughput measured at multiple concurrency levels
- [ ] Bottleneck identified with profiling evidence
- [ ] One optimization attempted and benchmarked
- [ ] Report documents findings clearly (data, analysis, conclusions)
- [ ] Can explain why GPU helps and what limits scalability

---

## Cross-Week Integration Notes

**Weeks 1-5 progression:**
- Weeks 1-2: GPU fundamentals and basic CUDA
- Week 3: Parallel algorithms (reduction)
- Week 4: Optimization techniques (tiling)
- Week 5: Numerical precision and frameworks

**Weeks 6-10 progression:**
- Week 6: AI frameworks (PyTorch, models)
- Week 7: Profiling and tuning
- Week 8: Kubernetes deployment
- Week 9: Multi-GPU (optional deep dive)
- Week 10: Capstone integration

---

## Study Strategy for Weeks 6-10

**Time allocation (8 hours/week):**
- 2 hours: Reading documentation + watching tutorials
- 4 hours: Hands-on labs (coding, running, measuring)
- 1.5 hours: Profiling and optimization
- 0.5 hours: Documentation and review

**Key tools to master:**
- PyTorch (tensors, models, training/inference)
- vLLM (batch inference, optimization)
- Nsight Systems (profiling)
- nvidia-smi (monitoring)
- Kubernetes (GPU resources, monitoring)

---

## Resources for Weeks 6-10

- [PyTorch Tutorials](https://pytorch.org/tutorials/)
- [vLLM Documentation](https://docs.vllm.ai/)
- [Nsight Systems Guide](https://docs.nvidia.com/nsight-systems/UserGuide/)
- [NVIDIA GPU Operator](https://docs.nvidia.com/datacenter/cloud-native/gpu-operator/)
- [NCCL User Guide](https://docs.nvidia.com/deeplearning/nccl/user-guide/)
- [Kubernetes GPU Resources](https://kubernetes.io/docs/tasks/manage-gpus/scheduling-gpus/)

---

## Expected Learning Outcomes by Week 10

By the end of Week 10, you should be able to:

1. **Deploy:** Run AI inference workloads on GPUs (local or cloud)
2. **Optimize:** Identify bottlenecks and tune for throughput/latency
3. **Monitor:** Understand GPU metrics and resource usage
4. **Scale:** Reason about single vs multi-GPU trade-offs
5. **Debug:** Troubleshoot common GPU issues (OOM, driver, resource contention)
6. **Measure:** Benchmark and compare performance across configurations

The capstone project validates all these skills in a real end-to-end scenario.

---

## Next Steps After Week 10

Congratulations on completing the 80-hour GPU/CUDA course! You now have:

- **Foundation:** GPU architecture, CUDA programming, optimization techniques
- **AI Skills:** PyTorch, inference frameworks, profiling, Kubernetes deployment
- **Production Experience:** Performance analysis, bottleneck identification, real workload benchmarking

**Recommended next paths:**

1. **Deepen CUDA:** Advanced kernels (dynamic parallelism, graphics interop), custom layers
2. **Scale Up:** Multi-node distributed training (Horovod, DDP, DeepSpeed)
3. **Specialize:** LLM optimization (quantization, sparsity, attention kernels), vision models
4. **Operate:** MLOps on GPUs, model serving at scale, cost optimization

---

## Final Notes

This course emphasized hands-on learning and real measurement over theory. Every concept is paired with a lab where you observe actual behavior on your GPU. The capstone project integrates all skills into a realistic system.

**Key principle:** "Measure, don't guess." Profiling reveals where time is actually spent. Optimization is systematic: profile → identify bottleneck → improve → measure again.

Good luck with your GPU/CUDA journey!
