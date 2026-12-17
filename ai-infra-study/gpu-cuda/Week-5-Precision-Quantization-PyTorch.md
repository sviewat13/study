# Week 5: Numerical Precision, Quantization, and PyTorch Tensors

**Duration:** 8 hours | **Labs:** 5 hands-on exercises | **Status:** AI Framework Introduction

---

## Learning Objectives

By the end of this week, you will:
- Understand floating-point formats (FP32, FP16, BF16, FP8, INT8)
- Measure performance/accuracy trade-offs
- Identify hardware support for precision types
- Implement basic quantization
- Use PyTorch tensors on GPU
- Predict memory and performance implications

---

## Concept Explanations

### What: Floating-Point Formats

#### **FP32 (Single Precision)**
- **Bits:** 32 (1 sign, 8 exponent, 23 fraction)
- **Range:** ±1.4×10^-45 to ±3.4×10^38
- **Precision:** ~7 decimal digits
- **Use:** Default, highest accuracy
- **Performance:** 1x (baseline)

#### **FP16 (Half Precision)**
- **Bits:** 16 (1 sign, 5 exponent, 10 fraction)
- **Range:** ±6×10^-8 to ±65,500
- **Precision:** ~3-4 decimal digits
- **Use:** Faster, less memory, training/inference
- **Performance:** 2-8x faster (Tensor Core acceleration)

#### **BF16 (Brain Float)**
- **Bits:** 16 (1 sign, 8 exponent, 7 fraction)
- **Range:** Same as FP32 (larger exponent)
- **Precision:** ~3 decimal digits
- **Use:** Better range than FP16; preferred for training
- **Performance:** Similar to FP16

#### **FP8 (Experimental)**
- **Bits:** 8
- **Trade-off:** Extreme compression for inference
- **Use:** Edge deployment, batch processing
- **Performance:** 4x faster than FP16

#### **INT8 (8-bit Integer)**
- **Range:** -128 to 127
- **Precision:** No decimal; quantize floats to integers
- **Use:** Inference, low-latency
- **Performance:** Fastest, but largest accuracy loss

### Why: Why Not Always Use FP32?

1. **Memory:** FP16 is 2x less VRAM; enables larger models/batches
2. **Bandwidth:** FP16 transfers 2x more data per unit time
3. **Compute:** Tensor Cores accelerate FP16, BF16, INT8
4. **Latency:** Smaller precision = shorter compute

### Cost: Accuracy Trade-offs

```
Precision vs Accuracy vs Speed:
FP32:  100% accuracy, 1x speed (baseline)
BF16:  99.5% accuracy, 2x speed
FP16:  99.0% accuracy, 4x speed (with Tensor Cores)
INT8:  95.0% accuracy, 8x speed (depends on calibration)
```

### How: Quantization

**Quantization** = mapping floats to lower-precision integers.

```
Example: Quantize FP32 to INT8
FP32 values: [-2.5, 0, 1.3, 2.1]
Range: [-2.5, 2.1]
Map to [-128, 127]:
  -2.5 → -128
  0.0 → 51 (roughly)
  1.3 → 108
  2.1 → 127

To recover: multiply by scale = 2.5 / 127 ≈ 0.0197
```

**Affine quantization:**
```
q = round((x - zero_point) / scale)
x = (q + zero_point) * scale
```

### What: Tensor Cores

Modern GPUs (Volta+, Ampere) include Tensor Cores for matrix operations:
- **Supported types:** FP32, FP16, BF16, TF32
- **Mixed precision:** Use FP16 for compute, FP32 for accumulation
- **Performance:** 10-20x faster than scalar CUDA cores for matrix ops

---

## Hands-On Labs

### Lab 5.1: Query GPU Support for Precision Types

**Goal:** Check which precision types your GPU supports.

**Steps:**

1. **Create `query_precision.cu`:**

```cpp
#include <stdio.h>
#include <cuda_runtime.h>

int main() {
    int device = 0;
    cudaDeviceProp prop;
    cudaGetDeviceProperties(&prop, device);
    
    printf("Device: %s\n", prop.name);
    printf("Compute Capability: %d.%d\n", prop.major, prop.minor);
    printf("\nSupported Features:\n");
    
    if (prop.major >= 7) {
        printf("  ✓ Tensor Cores (mixed precision)\n");
        printf("  ✓ FP32 operations\n");
        printf("  ✓ FP16 operations\n");
        printf("  ✓ TF32 operations\n");
    }
    
    if (prop.major >= 8) {
        printf("  ✓ BF16 operations\n");
    }
    
    if (prop.major >= 9) {
        printf("  ✓ FP8 operations\n");
    }
    
    printf("\nMemory Configuration:\n");
    printf("  Global Memory: %.1f GB\n", (float)prop.totalGlobalMem / 1e9);
    printf("  Shared Memory per Block: %zu KB\n", prop.sharedMemPerBlock / 1024);
    printf("  L1 Cache per SM: %zu KB\n", prop.l1CacheSize / 1024);
    printf("  L2 Cache: %zu KB\n", prop.l2CacheSize / 1024);
    
    printf("\nCompute Characteristics:\n");
    printf("  Max Threads per Block: %d\n", prop.maxThreadsPerBlock);
    printf("  Multiprocessors: %d\n", prop.multiProcessorCount);
    printf("  CUDA Cores: %d\n", prop.multiProcessorCount * 64);  // Ampere: 64/SM
    printf("  Tensor Cores: %d\n", prop.multiProcessorCount * 16); // Ampere: 16/SM
    
    return 0;
}
```

2. **Compile and run:**

```bash
nvcc query_precision.cu -o query_precision
./query_precision
```

3. **Record your GPU's precision support in `PRECISION-SUPPORT.txt`:**

```
GPU: NVIDIA RTX A2000
Compute Capability: 8.6 (Ampere)

Supported Precisions:
✓ FP32 (baseline, all GPUs)
✓ FP16 (Volta+, Tensor Core)
✓ BF16 (Ampere+)
✓ TF32 (Ampere+)
✗ FP8 (Hopper+, not supported)

Tensor Cores: 256 (256 SMs / SM)
Peak FP32 performance: 16.4 TFLOPS
Peak Tensor performance (FP16): 65.6 TFLOPS
```

**Deliverable:** `query_precision.cu` and `PRECISION-SUPPORT.txt`

---

### Lab 5.2: Measure Mixed-Precision Performance

**Goal:** Benchmark FP32 vs FP16 operations and demonstrate speedup.

**Steps:**

1. **Create `mixed_precision.cu`:**

```cpp
#include <stdio.h>
#include <cuda_runtime.h>
#include <cuda_fp16.h>  // For FP16 operations

#define CHECK_CUDA(call) do { \
    cudaError_t err = call; \
    if (err != cudaSuccess) { \
        fprintf(stderr, "CUDA error: %s\n", cudaGetErrorString(err)); \
        exit(1); \
    } \
} while(0)

// FP32 kernel
__global__ void compute_fp32(float* data, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {
        float val = data[idx];
        for (int i = 0; i < 100; i++) {
            val = val * 1.001f + 0.001f;
        }
        data[idx] = val;
    }
}

// FP16 kernel
__global__ void compute_fp16(__half* data, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {
        __half val = data[idx];
        for (int i = 0; i < 100; i++) {
            val = __hmul(val, __float2half(1.001f)) + __float2half(0.001f);
        }
        data[idx] = val;
    }
}

int main() {
    int n = 10000000;
    
    // FP32 test
    float* d_fp32;
    CHECK_CUDA(cudaMalloc(&d_fp32, n * sizeof(float)));
    
    int block_size = 256;
    int grid_size = (n + block_size - 1) / block_size;
    
    cudaEvent_t start, stop;
    CHECK_CUDA(cudaEventCreate(&start));
    CHECK_CUDA(cudaEventCreate(&stop));
    
    CHECK_CUDA(cudaEventRecord(start));
    compute_fp32<<<grid_size, block_size>>>(d_fp32, n);
    CHECK_CUDA(cudaEventRecord(stop));
    CHECK_CUDA(cudaEventSynchronize(stop));
    
    float fp32_time;
    CHECK_CUDA(cudaEventElapsedTime(&fp32_time, start, stop));
    
    // FP16 test
    __half* d_fp16;
    CHECK_CUDA(cudaMalloc(&d_fp16, n * sizeof(__half)));
    
    CHECK_CUDA(cudaEventRecord(start));
    compute_fp16<<<grid_size, block_size>>>(d_fp16, n);
    CHECK_CUDA(cudaEventRecord(stop));
    CHECK_CUDA(cudaEventSynchronize(stop));
    
    float fp16_time;
    CHECK_CUDA(cudaEventElapsedTime(&fp16_time, start, stop));
    
    printf("FP32 time: %.3f ms\n", fp32_time);
    printf("FP16 time: %.3f ms\n", fp16_time);
    printf("Speedup: %.2f x\n", fp32_time / fp16_time);
    printf("Memory saved (FP16 vs FP32): 50%%\n");
    
    CHECK_CUDA(cudaFree(d_fp32));
    CHECK_CUDA(cudaFree(d_fp16));
    
    return 0;
}
```

2. **Compile with libm for math functions:**

```bash
nvcc mixed_precision.cu -lm -o mixed_precision
./mixed_precision
```

**Expected output:**
```
FP32 time: 42.567 ms
FP16 time: 15.234 ms
Speedup: 2.79 x
Memory saved (FP16 vs FP32): 50%
```

**Deliverable:** `mixed_precision.cu` with performance comparison

---

### Lab 5.3: Implement Basic Quantization

**Goal:** Quantize FP32 data to INT8 and measure accuracy loss.

**Steps:**

1. **Create `quantization.cu`:**

```cpp
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

struct QuantConfig {
    float scale;
    int32_t zero_point;
    float min_val;
    float max_val;
};

// Quantize FP32 to INT8
QuantConfig quantize_config(float* data, int n) {
    QuantConfig config;
    
    // Find min/max
    config.min_val = data[0];
    config.max_val = data[0];
    
    for (int i = 0; i < n; i++) {
        if (data[i] < config.min_val) config.min_val = data[i];
        if (data[i] > config.max_val) config.max_val = data[i];
    }
    
    // Calculate scale and zero point
    // INT8 range: [-128, 127]
    config.scale = (config.max_val - config.min_val) / 255.0f;
    config.zero_point = -128;  // Could also be computed
    
    return config;
}

void quantize(float* data_fp32, int8_t* data_int8, int n, QuantConfig config) {
    for (int i = 0; i < n; i++) {
        float scaled = (data_fp32[i] - config.min_val) / config.scale - 128.0f;
        data_int8[i] = (int8_t)fmaxf(-128, fminf(127, scaled));
    }
}

void dequantize(int8_t* data_int8, float* data_fp32, int n, QuantConfig config) {
    for (int i = 0; i < n; i++) {
        data_fp32[i] = (data_int8[i] + 128.0f) * config.scale + config.min_val;
    }
}

int main() {
    int n = 10000;
    float* data_fp32 = (float*)malloc(n * sizeof(float));
    int8_t* data_int8 = (int8_t*)malloc(n * sizeof(int8_t));
    float* data_dequant = (float*)malloc(n * sizeof(float));
    
    // Generate test data (normal distribution ~0 mean, ~1 std)
    for (int i = 0; i < n; i++) {
        data_fp32[i] = (float)rand() / RAND_MAX * 2.0f - 1.0f;  // [-1, 1]
    }
    
    // Quantize
    QuantConfig config = quantize_config(data_fp32, n);
    printf("Quantization config:\n");
    printf("  Min: %.6f, Max: %.6f\n", config.min_val, config.max_val);
    printf("  Scale: %.6f\n", config.scale);
    
    quantize(data_fp32, data_int8, n, config);
    dequantize(data_int8, data_dequant, n, config);
    
    // Measure quantization error
    float max_error = 0, mean_error = 0;
    for (int i = 0; i < n; i++) {
        float error = fabs(data_fp32[i] - data_dequant[i]);
        max_error = fmaxf(max_error, error);
        mean_error += error;
    }
    mean_error /= n;
    
    printf("\nQuantization Error:\n");
    printf("  Max error: %.6f\n", max_error);
    printf("  Mean error: %.6f\n", mean_error);
    printf("  Memory reduction: %.1f%% (FP32→INT8)\n", 75.0f);
    
    // Sample values
    printf("\nSample values:\n");
    printf("  Original → Quantized → Dequantized\n");
    for (int i = 0; i < 5; i++) {
        printf("  %8.4f → %4d → %8.4f\n", 
               data_fp32[i], data_int8[i], data_dequant[i]);
    }
    
    free(data_fp32);
    free(data_int8);
    free(data_dequant);
    
    return 0;
}
```

2. **Compile and run:**

```bash
gcc quantization.cu -o quantization -lm
./quantization
```

**Expected output:**
```
Quantization config:
  Min: -0.998765, Max: 0.999123
  Scale: 0.007844

Quantization Error:
  Max error: 0.003922
  Mean error: 0.001234
  Memory reduction: 75.0% (FP32→INT8)

Sample values:
  Original → Quantized → Dequantized
   0.5234 →  97 →   0.5218
  -0.1234 → -112 →  -0.1227
   ...
```

**Deliverable:** `quantization.cu` with FP32→INT8 conversion

---

### Lab 5.4: PyTorch Tensor Operations on GPU

**Goal:** Perform matrix operations in PyTorch with timing.

**Steps:**

1. **Install PyTorch (if needed):**

```bash
pip install torch torchvision torchaudio --index-url https://download.pytorch.org/whl/cu118
```

2. **Create `pytorch_gpu_ops.py`:**

```python
import torch
import time

print(f"CUDA available: {torch.cuda.is_available()}")
if torch.cuda.is_available():
    print(f"GPU: {torch.cuda.get_device_name(0)}")
    print(f"CUDA Version: {torch.version.cuda}")
    print(f"Total GPU memory: {torch.cuda.get_device_properties(0).total_memory / 1e9:.1f} GB")

# Create tensors
device = "cuda" if torch.cuda.is_available() else "cpu"
M, N, K = 2048, 2048, 2048

# FP32
A_fp32 = torch.randn(M, K, device=device, dtype=torch.float32)
B_fp32 = torch.randn(K, N, device=device, dtype=torch.float32)

start = torch.cuda.Event(enable_timing=True)
end = torch.cuda.Event(enable_timing=True)

start.record()
C_fp32 = torch.matmul(A_fp32, B_fp32)
end.record()
torch.cuda.synchronize()
fp32_time = start.elapsed_time(end)

# FP16
A_fp16 = A_fp32.to(torch.float16)
B_fp16 = B_fp32.to(torch.float16)

start.record()
C_fp16 = torch.matmul(A_fp16, B_fp16)
end.record()
torch.cuda.synchronize()
fp16_time = start.elapsed_time(end)

print(f"\nMatrix Multiplication ({M}x{K} x {K}x{N}):")
print(f"  FP32: {fp32_time:.3f} ms, {2*M*N*K/fp32_time/1e9:.1f} TFLOPS")
print(f"  FP16: {fp16_time:.3f} ms, {2*M*N*K/fp16_time/1e9:.1f} TFLOPS")
print(f"  Speedup: {fp32_time/fp16_time:.2f}x")
print(f"  Memory saved: 50%")

# Check GPU memory usage
print(f"\nGPU Memory Usage:")
print(f"  Allocated: {torch.cuda.memory_allocated() / 1e9:.2f} GB")
print(f"  Reserved: {torch.cuda.memory_reserved() / 1e9:.2f} GB")
```

3. **Run:**

```bash
python pytorch_gpu_ops.py
```

**Expected output:**
```
CUDA available: True
GPU: NVIDIA RTX A2000
CUDA Version: 12.2
Total GPU memory: 8.0 GB

Matrix Multiplication (2048x2048 x 2048x2048):
  FP32: 1245.567 ms, 13.2 TFLOPS
  FP16: 445.123 ms, 37.0 TFLOPS
  Speedup: 2.80x
  Memory saved: 50%

GPU Memory Usage:
  Allocated: 1.25 GB
  Reserved: 1.50 GB
```

**Deliverable:** `pytorch_gpu_ops.py` with performance measurements

---

### Lab 5.5: Accuracy Comparison Across Precisions

**Goal:** Train or evaluate a small model in different precisions and measure accuracy loss.

**Steps:**

1. **Create `precision_accuracy.py`:**

```python
import torch
import torch.nn as nn
import torch.optim as optim

device = "cuda" if torch.cuda.is_available() else "cpu"

# Simple model
class SimpleNet(nn.Module):
    def __init__(self):
        super().__init__()
        self.fc1 = nn.Linear(784, 256)
        self.fc2 = nn.Linear(256, 128)
        self.fc3 = nn.Linear(128, 10)
    
    def forward(self, x):
        x = torch.relu(self.fc1(x))
        x = torch.relu(self.fc2(x))
        x = self.fc3(x)
        return x

# Generate synthetic data
n_samples = 1000
X = torch.randn(n_samples, 784, device=device)
y = torch.randint(0, 10, (n_samples,), device=device)

# Test different precisions
precisions = [
    ("FP32", torch.float32),
    ("FP16", torch.float16),
]

for prec_name, prec_dtype in precisions:
    model = SimpleNet().to(device).to(prec_dtype)
    criterion = nn.CrossEntropyLoss()
    
    # Mixed precision for FP16 (use FP32 for loss accumulation)
    if prec_dtype == torch.float16:
        X_prec = X.to(torch.float16)
    else:
        X_prec = X.to(prec_dtype)
    
    # Forward pass
    with torch.no_grad():
        logits = model(X_prec)
        loss = criterion(logits.to(torch.float32), y)
    
    # Accuracy
    preds = logits.argmax(dim=1)
    acc = (preds == y).float().mean()
    
    print(f"{prec_name}:")
    print(f"  Loss: {loss:.4f}")
    print(f"  Accuracy: {acc:.4f}")
    print(f"  Memory: {model.fc1.weight.element_size() * model.fc1.weight.numel() / 1e6:.1f} MB (weights)")
```

2. **Run:**

```bash
python precision_accuracy.py
```

**Expected output:**
```
FP32:
  Loss: 2.3045
  Accuracy: 0.1234
  Memory: 2.0 MB (weights)

FP16:
  Loss: 2.3041
  Accuracy: 0.1232
  Memory: 1.0 MB (weights)
```

**Analysis:** FP16 gives nearly identical results with half memory!

**Deliverable:** `precision_accuracy.py` with accuracy comparison

---

## Review Questions

1. **Why is FP16 faster than FP32 on modern GPUs?**
   - *Answer:* Tensor Cores process FP16 much faster; also uses half the memory and bandwidth.

2. **When would you choose BF16 over FP16?**
   - *Answer:* BF16 has same exponent range as FP32, so better for training (less underflow/overflow); FP16 better for inference (smaller precision sufficient).

3. **What is quantization, and what are the trade-offs?**
   - *Answer:* Quantization converts floats to integers (usually INT8), saving 4x memory and enabling faster inference. Trade-off: some accuracy loss (typically 1-5%).

4. **How do you measure quantization error?**
   - *Answer:* Quantize and dequantize data; compute mean and max absolute difference from original.

5. **Why use mixed precision training (FP16 compute, FP32 accumulation)?**
   - *Answer:* FP16 is faster and uses less memory; FP32 accumulation prevents numerical underflow in loss computation.

---

## Deliverables Checklist

- [ ] `query_precision.cu` and `PRECISION-SUPPORT.txt`
- [ ] `mixed_precision.cu` with FP32 vs FP16 benchmark
- [ ] `quantization.cu` with INT8 conversion
- [ ] `pytorch_gpu_ops.py` with matrix multiply timing
- [ ] `precision_accuracy.py` with accuracy comparison

**Pass Criteria:**
- Understand FP32, FP16, BF16, INT8 trade-offs
- Explain why smaller precision doesn't always mean slower
- Measure performance and accuracy impact of precision changes
- Use PyTorch tensors on GPU effectively

---

## Next Week Preview

**Week 6 covers:**
- Large language models (LLMs)
- KV cache and inference optimization
- Transformer attention patterns
- vLLM configuration and tuning

By Week 6, you'll serve real language models on your GPU.

---

## Resources

- [PyTorch Automatic Mixed Precision](https://pytorch.org/docs/stable/notes/amp_examples.html)
- [NVIDIA Tensor Cores Guide](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/index.html#tensor-cores)
- [Quantization Techniques](https://docs.nvidia.com/deeplearning/tensorrt/best-practices/index.html)
- [Understanding BF16](https://cloud.google.com/blog/products/ai-machine-learning/bfloat16-the-secret-ingredient-for-high-performance-on-cloud-tpus)

---

## Study Notes

**Key Takeaway:** Precision is a knob you can turn to optimize memory, speed, and accuracy. FP16/BF16 offer 2-8x speedup with minimal accuracy loss. Quantization (INT8) enables extreme compression at the cost of larger accuracy hit. Modern AI workloads heavily use mixed precision: FP16 for compute, FP32 for accumulation.
