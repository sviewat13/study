# QUICK-REFERENCE-CHEATSHEET — GPU/CUDA Commands and Syntax

A quick lookup guide for all commands and code snippets throughout the course.

---

## 🔍 GPU Information & Monitoring

### Device Queries
```bash
# Check driver and CUDA version
nvidia-smi

# More detailed query
nvidia-smi --query-gpu=index,name,driver_version,memory.total,compute_cap --format=csv

# Real-time monitoring (1-second updates)
watch -n 1 nvidia-smi

# GPU topology (multi-GPU)
nvidia-smi topo -m
```

### Memory Usage
```bash
# Allocated vs reserved
nvidia-smi --query-gpu=memory.allocated,memory.reserved,memory.free --format=csv

# Processes using GPU
nvidia-smi pmon -c 10  # Monitor for 10 seconds
```

### Power and Temperature
```bash
# Power consumption and temps
nvidia-smi --query-gpu=power.draw,temperature.gpu --format=csv

# Persistent monitoring (CSV output)
nvidia-smi dmon > gpu_mon.csv
```

---

## 🔧 CUDA Compilation

### Basic Compilation
```bash
# Simple compilation
nvcc vector_add.cu -o vector_add

# With optimization
nvcc -O3 vector_add.cu -o vector_add

# With debugging symbols
nvcc -g -G vector_add.cu -o vector_add

# Specify GPU architecture
nvcc -arch=sm_86 vector_add.cu -o vector_add  # Ampere (RTX A2000, RTX 3080, etc.)
nvcc -arch=sm_75 vector_add.cu -o vector_add  # Turing (RTX 2080, Quadro RTX, etc.)
nvcc -arch=sm_80 vector_add.cu -o vector_add  # Ampere-A100

# Link with libraries
nvcc vector_add.cu -lcublas -lcudnn -o vector_add

# Verbose compilation (see optimization flags)
nvcc -v vector_add.cu -o vector_add

# Profiling-enabled build
nvcc --resource-usage vector_add.cu
```

### Common Flags
| Flag | Purpose |
|------|---------|
| `-O3` | Maximum optimization |
| `-G` | Full debugging symbols |
| `-g` | Minimal debugging |
| `-arch=sm_XX` | Target GPU architecture |
| `-std=c++14` | C++ standard |
| `--expt-relaxed-constexpr` | Allow constexpr in device code |
| `-Xcompiler -fopenmp` | OpenMP in host code |

---

## 📝 CUDA C/C++ Essentials

### Memory Allocation
```cpp
// Allocate GPU memory
float* d_array;
cudaMalloc(&d_array, size * sizeof(float));

// Allocate host memory
float* h_array = (float*)malloc(size * sizeof(float));

// Free GPU memory
cudaFree(d_array);

// Free host memory
free(h_array);

// Allocate unified memory (accessible from both host and device)
float* um_array;
cudaMallocManaged(&um_array, size * sizeof(float));
cudaFree(um_array);
```

### Memory Copies
```cpp
// Host to Device
cudaMemcpy(d_dest, h_src, bytes, cudaMemcpyHostToDevice);

// Device to Host
cudaMemcpy(h_dest, d_src, bytes, cudaMemcpyDeviceToHost);

// Device to Device
cudaMemcpy(d_dest, d_src, bytes, cudaMemcpyDeviceToDevice);

// Asynchronous copy (non-blocking)
cudaMemcpyAsync(d_dest, h_src, bytes, cudaMemcpyHostToDevice, stream);

// Copy from pinned (page-locked) host memory (faster)
cudaHostRegister(h_array, bytes, cudaHostRegisterDefault);
cudaMemcpy(d_array, h_array, bytes, cudaMemcpyHostToDevice);
cudaHostUnregister(h_array);
```

### Synchronization
```cpp
// Wait for all GPU operations to finish
cudaDeviceSynchronize();

// Wait for specific stream
cudaStreamSynchronize(stream);

// In-kernel thread synchronization
__syncthreads();  // Block-level (all threads in block wait)
```

### Error Checking Macro
```cpp
#define CHECK_CUDA(call) do { \
    cudaError_t err = call; \
    if (err != cudaSuccess) { \
        fprintf(stderr, "CUDA error at %s:%d - %s\n", \
                __FILE__, __LINE__, cudaGetErrorString(err)); \
        exit(1); \
    } \
} while(0)

// Usage
CHECK_CUDA(cudaMalloc(&d_array, size));
CHECK_CUDA(cudaMemcpy(d_array, h_array, size, cudaMemcpyHostToDevice));
```

---

## 🎯 Kernel Basics

### Kernel Function
```cpp
// Simple kernel
__global__ void my_kernel(float* data, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {
        data[idx] = data[idx] * 2.0f;
    }
}

// Kernel with multiple dimensions
__global__ void my_kernel_2d(float* data, int rows, int cols) {
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;
    
    if (row < rows && col < cols) {
        int idx = row * cols + col;
        data[idx] = data[idx] * 2.0f;
    }
}
```

### Kernel Launch
```cpp
// 1D launch
kernel<<<gridDim, blockDim>>>(args);

// 2D launch
dim3 block(16, 16);  // 16x16 = 256 threads
dim3 grid((width + block.x - 1) / block.x, 
          (height + block.y - 1) / block.y);
kernel<<<grid, block>>>(args);

// With shared memory
kernel<<<grid, block, shared_mem_bytes>>>(args);

// With stream
kernel<<<grid, block, 0, stream>>>(args);
```

### Thread Organization
```cpp
// 1D indexing
int idx = blockIdx.x * blockDim.x + threadIdx.x;

// 2D indexing
int row = blockIdx.y * blockDim.y + threadIdx.y;
int col = blockIdx.x * blockDim.x + threadIdx.x;
int idx = row * cols + col;

// 3D indexing
int x = blockIdx.x * blockDim.x + threadIdx.x;
int y = blockIdx.y * blockDim.y + threadIdx.y;
int z = blockIdx.z * blockDim.z + threadIdx.z;
```

---

## ⏱️ Timing and Events

### CUDA Events
```cpp
cudaEvent_t start, stop;
cudaEventCreate(&start);
cudaEventCreate(&stop);

cudaEventRecord(start);
my_kernel<<<grid, block>>>(args);
cudaEventRecord(stop);
cudaEventSynchronize(stop);

float ms;
cudaEventElapsedTime(&ms, start, stop);
printf("Kernel time: %.3f ms\n", ms);

cudaEventDestroy(start);
cudaEventDestroy(stop);
```

### Measuring Throughput
```cpp
// FLOPS (floating-point operations per second)
double flops = 2.0 * M * N * K;  // For matmul: 2*M*N*K multiplies+adds
double gflops = flops / ms / 1e9;
printf("Performance: %.1f GFLOPS\n", gflops);

// Bandwidth (bytes per second)
double bytes = data_size;
double gb_per_sec = bytes / ms / 1e9;
printf("Bandwidth: %.1f GB/s\n", gb_per_sec);
```

---

## 🧠 Shared Memory

### Shared Memory Allocation
```cpp
// Static allocation
__global__ void kernel(float* data) {
    __shared__ float smem[256];  // 256 floats = 1 KB
    // ...
}

// Dynamic allocation
kernel<<<grid, block, smem_bytes>>>(args);

// In kernel
extern __shared__ float smem[];  // Size determined at launch time
```

### Shared Memory Patterns
```cpp
// All threads load to shared memory
__shared__ float tile[32][32];
tile[threadIdx.y][threadIdx.x] = data[idx];
__syncthreads();  // Wait for all loads

// Use data from shared memory
float result = tile[threadIdx.y][threadIdx.x] 
             + tile[threadIdx.y][(threadIdx.x + 1) % 32];
```

---

## 🔄 Atomic Operations

```cpp
// Atomic add (sum values from multiple threads)
atomicAdd(&result, value);

// Atomic compare-and-swap
int old_value = atomicCAS(&data[idx], expect, new_val);

// Other atomics
atomicMax(&result, value);
atomicMin(&result, value);
```

---

## 🐍 PyTorch on GPU

### Tensor Operations
```python
import torch

# Check CUDA availability
print(torch.cuda.is_available())
print(torch.cuda.get_device_name(0))

# Create tensors on GPU
device = "cuda" if torch.cuda.is_available() else "cpu"
A = torch.randn(1024, 1024, device=device, dtype=torch.float32)
B = torch.randn(1024, 1024, device=device, dtype=torch.float32)

# Move to GPU
A = A.to("cuda")
A = A.to(torch.float16)

# Matrix operations
C = torch.matmul(A, B)

# Element-wise operations
D = A + B
E = torch.sin(A)
```

### GPU Memory Management
```python
# Check memory usage
print(f"Allocated: {torch.cuda.memory_allocated() / 1e9:.2f} GB")
print(f"Reserved: {torch.cuda.memory_reserved() / 1e9:.2f} GB")

# Clear cache
torch.cuda.empty_cache()

# Reset peak memory stats
torch.cuda.reset_peak_memory_stats()
```

### Timing
```python
# Method 1: Time on GPU
start = torch.cuda.Event(enable_timing=True)
end = torch.cuda.Event(enable_timing=True)

start.record()
result = torch.matmul(A, B)
end.record()

torch.cuda.synchronize()
elapsed_ms = start.elapsed_time(end)
```

---

## 🔍 Profiling Tools

### nvidia-smi Profiling
```bash
# Record metrics
nvidia-smi dmon -s pucvmet > gpu_metrics.csv

# Specific GPU
nvidia-smi -i 0 dmon

# Custom query format
nvidia-smi --query-gpu=timestamp,utilization.gpu,utilization.memory,memory.used --format=csv -l 1 > metrics.csv
```

### Nsight Systems
```bash
# Profile application
nsys profile -o profile.nsys-rep python inference.py

# View timeline
nsys-ui profile.nsys-rep

# Generate report
nsys-ui -b profile.nsys-rep
```

### Nsight Compute (Detailed Kernel Analysis)
```bash
# Profile kernels
ncu -o profile.ncu-rep python training.py

# Specific set of metrics
ncu --set full python training.py

# View report
ncu-ui profile.ncu-rep
```

---

## 🐳 Docker and GPU

### GPU in Docker
```bash
# Build with NVIDIA base
FROM nvidia/cuda:12.2.0-cudnn8-runtime-ubuntu22.04

# Run container with GPU
docker run --gpus all -it cuda-container

# Specific GPU
docker run --gpus '"device=0,1"' container_name
```

### Docker Compose with GPU
```yaml
version: "3.9"

services:
  gpu_app:
    image: cuda-app
    runtime: nvidia
    environment:
      - NVIDIA_VISIBLE_DEVICES=all
    volumes:
      - ./data:/data
```

---

## ☸️ Kubernetes GPU

### Request GPU in Pod
```yaml
apiVersion: v1
kind: Pod
metadata:
  name: gpu-pod
spec:
  containers:
  - name: gpu-container
    image: nvidia/cuda:12.2.0-devel-ubuntu22.04
    resources:
      limits:
        nvidia.com/gpu: 1
      requests:
        nvidia.com/gpu: 1
```

### GPU Operator Install
```bash
# Add Helm repo
helm repo add nvidia https://nvidia.github.io/gpu-operator
helm repo update

# Install GPU Operator
helm install gpu-operator nvidia/gpu-operator --namespace gpu-operator-system --create-namespace

# Check status
kubectl get pods -n gpu-operator-system
```

### Monitor GPU on K8s
```bash
# Check GPU availability
kubectl describe nodes | grep gpu

# Check pod GPU usage
kubectl top pod -n default --containers

# DCGM metrics
kubectl port-forward svc/dcgm-exporter 9400:9400 -n gpu-operator-system
# Access http://localhost:9400/metrics
```

---

## 📊 Data Type Cheat Sheet

| Type | Bits | Range | Use | Performance |
|------|------|-------|-----|-------------|
| FP32 | 32 | ±3.4e38 | Baseline, training | 1x |
| FP16 | 16 | ±65k | Inference, training | 2-8x |
| BF16 | 16 | ±3.4e38 | Training (better range) | 2x |
| TF32 | 32 | ±3.4e38 | Tensor ops | 10x |
| FP8 | 8 | ±240 | Extreme compression | 4x |
| INT8 | 8 | -128 to 127 | Quantized inference | 8x |

---

## 🛠️ Common Errors and Fixes

| Error | Cause | Fix |
|-------|-------|-----|
| `nvcc: command not found` | CUDA not in PATH | Add `/usr/local/cuda/bin` to PATH |
| `no CUDA capable device` | GPU not detected | Check `nvidia-smi`; may need driver update |
| `out of memory` | GPU memory exhausted | Reduce batch size, model size, or input size |
| `cudaErrorIllegalAddress` | Accessing invalid GPU memory | Check bounds, array size |
| `cudaErrorMissingConfiguration` | Missing kernel config | Use `<<<grid, block>>>` syntax |
| `CUDA error at X:Y` | CUDA API error | Check error message; use `CHECK_CUDA()` macro |

---

## 📚 Useful Constants and Formulas

### Launch Configuration
```cpp
// Max threads per block: 1024
// Max block dimensions: (1024, 1024, 64)
// Max grid dimensions: (2^31-1, 65535, 65535)

// Recommended: 256-512 threads per block
int block_size = 256;
int grid_size = (n + block_size - 1) / block_size;  // Ceiling division
```

### Memory Calculations
```cpp
// Total kernel execution time
time = (ops + memory_latency) / (throughput)

// KV cache size (inference)
cache_size = batch_size * seq_len * num_heads * hidden_per_head * 2 * sizeof(float)
// For Llama 7B: ~1.4 MB per token per batch item

// Matrix multiply FLOPs
flops = 2 * M * N * K  // 2 ops (multiply+add) per output element

// Arithmetic intensity
intensity = flops_per_kernel / bytes_transferred  // ops/byte
// If intensity < 1, memory-bound; if > 1, compute-bound (at peak bandwidth)
```

### Performance Metrics
```cpp
// GFLOPS (billions of floating-point ops per second)
gflops = flops / time_ms / 1e9

// GB/s (gigabytes per second)
gb_per_sec = bytes / time_ms / 1e9

// Tokens/second (inference)
tokens_per_sec = num_tokens / time_ms * 1000

// Time to First Token (TTFT)
ttft = time_to_first_generated_token (ms)
```

---

## 🚀 Performance Optimization Checklist

- [ ] **Measure first:** Profile with nvidia-smi, Nsight Systems
- [ ] **Identify bottleneck:** Compute, memory, or communication?
- [ ] **Check occupancy:** Use `--resource-usage`; target >50%
- [ ] **Optimize memory:** Use shared memory, coalesce global accesses
- [ ] **Avoid divergence:** Align branches with warps
- [ ] **Synchronize wisely:** Minimize `__syncthreads()` calls
- [ ] **Use appropriate precision:** FP16/BF16 for speed, FP32 for accuracy
- [ ] **Tune batch size:** Balance throughput and latency
- [ ] **Profile again:** Verify optimization worked

---

**Save this page as a bookmark during labs!**

For detailed examples, see corresponding week modules.
