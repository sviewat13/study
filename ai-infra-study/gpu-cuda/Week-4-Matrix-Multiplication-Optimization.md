# Week 4: Matrix Multiplication and Shared Memory Optimization

**Duration:** 8 hours | **Labs:** 5 hands-on exercises | **Status:** Core Optimization

---

## Learning Objectives

By the end of this week, you will:
- Implement naive matrix multiplication
- Understand shared memory tiling for performance
- Measure memory coalescing and bandwidth utilization
- Optimize matrix operations using shared memory
- Compare naive vs optimized kernels with cuBLAS
- Predict performance bottlenecks

---

## Concept Explanations

### What: Matrix Multiplication Fundamentals

Matrix multiplication: `C[i][j] = sum(A[i][k] * B[k][j])` for all k

```
Example: 2x3 matrix × 3x2 matrix = 2x2 matrix

A (2x3)      B (3x2)        C (2x2)
[1 2 3]      [1 2]          [1*1+2*3+3*5  1*2+2*4+3*6]
[4 5 6]  ×   [3 4]  =       [4*1+5*3+6*5  4*2+5*4+6*6]
             [5 6]
```

**GPU advantage:** Each element of C requires dot product (data-parallel) across all k.

### Why: Why Matrix Multiplication is a Great GPU Problem

1. **Arithmetic intensity:** High (many operations per byte loaded)
2. **Data reuse:** Each element of A and B used multiple times
3. **Parallelism:** Independent computation per output element
4. **Optimization opportunities:** Memory hierarchy (shared memory, caches)

### How: Naive Matrix Multiplication

```cpp
__global__ void matmul_naive(float* A, float* B, float* C, 
                              int M, int N, int K) {
    // C is M x N, A is M x K, B is K x N
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;
    
    if (row < M && col < N) {
        float sum = 0;
        for (int k = 0; k < K; k++) {
            sum += A[row * K + k] * B[k * N + col];
        }
        C[row * N + col] = sum;
    }
}
```

**Problem:** Each element of A and B is loaded from global memory (slow). Zero data reuse between threads.

### What: Shared Memory Tiling

**Shared memory** is fast (10x faster than global) but small (96 KB per SM). Use it to cache sub-matrices:

```
Tiled matrix multiplication:
1. Load a tile of A (e.g., 32x32) from global to shared
2. Load a tile of B (32x32) from global to shared
3. Compute partial results using shared tiles
4. Move to next tile, repeat
5. Accumulate all partial results

Benefit: Each global load is reused 32x (instead of 1x)!
```

### How: Tiled Matrix Multiplication

```cpp
#define TILE_SIZE 32

__global__ void matmul_tiled(float* A, float* B, float* C,
                              int M, int N, int K) {
    __shared__ float A_tile[TILE_SIZE][TILE_SIZE];
    __shared__ float B_tile[TILE_SIZE][TILE_SIZE];
    
    int row = blockIdx.y * TILE_SIZE + threadIdx.y;
    int col = blockIdx.x * TILE_SIZE + threadIdx.x;
    
    float C_val = 0;
    
    // Loop over tiles
    for (int t = 0; t < (K + TILE_SIZE - 1) / TILE_SIZE; t++) {
        // Load A tile
        int a_col = t * TILE_SIZE + threadIdx.x;
        A_tile[threadIdx.y][threadIdx.x] = 
            (row < M && a_col < K) ? A[row * K + a_col] : 0;
        
        // Load B tile
        int b_row = t * TILE_SIZE + threadIdx.y;
        B_tile[threadIdx.y][threadIdx.x] = 
            (b_row < K && col < N) ? B[b_row * N + col] : 0;
        
        __syncthreads();  // Wait for tile loads
        
        // Compute partial result using tile
        for (int k = 0; k < TILE_SIZE; k++) {
            C_val += A_tile[threadIdx.y][k] * B_tile[k][threadIdx.x];
        }
        
        __syncthreads();  // Wait for computation
    }
    
    if (row < M && col < N) {
        C[row * N + col] = C_val;
    }
}
```

**Performance gain:** 10-50x for large matrices due to memory reuse.

### What: Memory Coalescing

**Coalescing:** When consecutive threads access consecutive memory addresses, the GPU merges requests into fewer memory transactions.

```
GOOD coalescing:
Thread 0 → address 0x0000
Thread 1 → address 0x0004
Thread 2 → address 0x0008
...
Thread 31 → address 0x007C

GPU merges 32 requests into 1-2 transactions ✓

BAD coalescing:
Thread 0 → address 0x0000
Thread 1 → address 0x1000 (far away)
Thread 2 → address 0x2000
...
Each thread needs separate transaction ✗
```

**Row-major vs column-major:** C uses row-major storage (A[i][j] = A[i*N + j]). Thread coalescing works best with row-major access patterns.

---

## Hands-On Labs

### Lab 4.1: Implement Naive Matrix Multiplication

**Goal:** Write and benchmark basic matrix-matrix multiplication.

**Steps:**

1. **Create `matmul_naive.cu`:**

```cpp
#include <stdio.h>
#include <cuda_runtime.h>
#include <math.h>

#define CHECK_CUDA(call) do { \
    cudaError_t err = call; \
    if (err != cudaSuccess) { \
        fprintf(stderr, "CUDA error: %s\n", cudaGetErrorString(err)); \
        exit(1); \
    } \
} while(0)

__global__ void matmul_naive(float* A, float* B, float* C, 
                              int M, int N, int K) {
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;
    
    if (row < M && col < N) {
        float sum = 0;
        for (int k = 0; k < K; k++) {
            sum += A[row * K + k] * B[k * N + col];
        }
        C[row * N + col] = sum;
    }
}

// CPU reference implementation
void matmul_cpu(float* A, float* B, float* C, int M, int N, int K) {
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < N; j++) {
            float sum = 0;
            for (int k = 0; k < K; k++) {
                sum += A[i * K + k] * B[k * N + j];
            }
            C[i * N + j] = sum;
        }
    }
}

int main() {
    int M = 1024, N = 1024, K = 1024;  // 1K x 1K matrices
    
    float* h_A = (float*)malloc(M * K * sizeof(float));
    float* h_B = (float*)malloc(K * N * sizeof(float));
    float* h_C = (float*)malloc(M * N * sizeof(float));
    float* h_C_ref = (float*)malloc(M * N * sizeof(float));
    
    // Initialize with random values
    for (int i = 0; i < M * K; i++) h_A[i] = (float)rand() / RAND_MAX;
    for (int i = 0; i < K * N; i++) h_B[i] = (float)rand() / RAND_MAX;
    
    float* d_A, *d_B, *d_C;
    CHECK_CUDA(cudaMalloc(&d_A, M * K * sizeof(float)));
    CHECK_CUDA(cudaMalloc(&d_B, K * N * sizeof(float)));
    CHECK_CUDA(cudaMalloc(&d_C, M * N * sizeof(float)));
    
    CHECK_CUDA(cudaMemcpy(d_A, h_A, M * K * sizeof(float), cudaMemcpyHostToDevice));
    CHECK_CUDA(cudaMemcpy(d_B, h_B, K * N * sizeof(float), cudaMemcpyHostToDevice));
    
    // Launch GPU kernel
    dim3 block(16, 16);  // 16x16 = 256 threads
    dim3 grid((N + block.x - 1) / block.x, (M + block.y - 1) / block.y);
    
    cudaEvent_t start, stop;
    CHECK_CUDA(cudaEventCreate(&start));
    CHECK_CUDA(cudaEventCreate(&stop));
    
    CHECK_CUDA(cudaEventRecord(start));
    matmul_naive<<<grid, block>>>(d_A, d_B, d_C, M, N, K);
    CHECK_CUDA(cudaEventRecord(stop));
    CHECK_CUDA(cudaEventSynchronize(stop));
    
    float gpu_time;
    CHECK_CUDA(cudaEventElapsedTime(&gpu_time, start, stop));
    
    CHECK_CUDA(cudaMemcpy(h_C, d_C, M * N * sizeof(float), cudaMemcpyDeviceToHost));
    
    // CPU reference (for small matrices only)
    printf("Computing CPU reference (this may take a moment)...\n");
    matmul_cpu(h_A, h_B, h_C_ref, M, N, K);
    
    // Verify correctness
    int errors = 0;
    float max_error = 0;
    for (int i = 0; i < M * N; i++) {
        float diff = fabs(h_C[i] - h_C_ref[i]);
        if (diff > 1e-5) {
            errors++;
            max_error = fmax(max_error, diff);
        }
    }
    
    printf("Matrix dimensions: %d x %d x %d\n", M, N, K);
    printf("GPU time: %.3f ms\n", gpu_time);
    printf("Peak performance: %.1f GFLOPS (theoretical)\n", 
           2.0f * M * N * K / gpu_time / 1e9);
    printf("Errors: %d, Max error: %e\n", errors, max_error);
    
    CHECK_CUDA(cudaFree(d_A));
    CHECK_CUDA(cudaFree(d_B));
    CHECK_CUDA(cudaFree(d_C));
    free(h_A); free(h_B); free(h_C); free(h_C_ref);
    
    return 0;
}
```

2. **Compile and run:**

```bash
nvcc matmul_naive.cu -o matmul_naive
./matmul_naive
```

**Expected output:**
```
Computing CPU reference...
Matrix dimensions: 1024 x 1024 x 1024
GPU time: 850.567 ms
Peak performance: 2.5 GFLOPS (theoretical)
Errors: 0, Max error: 0.000000e+00
```

**Analysis:** Only 2.5 GFLOPS for a GPU capable of 10+ TFLOPS! Naive algorithm is memory-bound.

**Deliverable:** `matmul_naive.cu` with correctness verification and timing

---

### Lab 4.2: Analyze Memory Access Patterns

**Goal:** Understand why naive matmul is slow (memory bandwidth bottleneck).

**Steps:**

1. **Calculate arithmetic intensity:**

```
Matrix multiply: C = A × B
- Floats read per output: K (from A row) + K (from B column) = 2K
- Floats written per output: 1
- Operations per output: 2K - 1 multiplies, K - 1 adds ≈ 2K ops
- Arithmetic intensity = 2K ops / (2K + 1 floats) ≈ 1 op/float

GPU memory bandwidth: ~200 GB/s
Peak performance: ~2 TFLOPS for RTX A2000
Time for one multiply-add: ~1 / 2000e9 seconds = 0.5 ns

Expected performance:
  time_per_matmul = bytes_transferred / bandwidth
                  = (2K + 1) * 4 bytes / 200 GB/s
  
  For K = 1024: (2048 + 1) * 4 / (200 * 1e9) ≈ 41 ns
  Time for 2K ops: 0.5 ns * 2K = 1000 ns
  
  Memory bandwidth is WAY slower! GPU sits idle waiting for data.
```

2. **Create `memory_analysis.md`:**

```markdown
# Memory Access Pattern Analysis

## Naive Matrix Multiply (1024x1024)
- Operations per output element: ~2048
- Bytes loaded per output: 2048 floats * 4 = 8192 bytes
- Bytes stored per output: 4 bytes
- Arithmetic intensity: 2048 ops / 8192 bytes = 0.25 ops/byte
- 
- GPU peak: 2 TFLOPS
- Memory peak: 200 GB/s
- 
- Compute-bound: 0.25 ops/byte * 200 GB/s = 50 GFLOPS possible
- Actual: 2.5 GFLOPS (20x worse!)
- 
- Conclusion: Memory coalescing issues, cache misses, global memory latency

## Expected with Tiling (32x32 tiles)
- Each global load reused 32x
- Effective arithmetic intensity: 0.25 * 32 = 8 ops/byte
- Expected performance: 8 * 200 = 1600 GFLOPS (640x faster!)
```

**Deliverable:** `memory_analysis.md` with arithmetic intensity calculations

---

### Lab 4.3: Implement Tiled Matrix Multiplication

**Goal:** Optimize using shared memory and demonstrate performance gain.

**Steps:**

1. **Create `matmul_tiled.cu`:**

```cpp
#include <stdio.h>
#include <cuda_runtime.h>
#include <math.h>

#define TILE_SIZE 32
#define CHECK_CUDA(call) do { \
    cudaError_t err = call; \
    if (err != cudaSuccess) { \
        fprintf(stderr, "CUDA error: %s\n", cudaGetErrorString(err)); \
        exit(1); \
    } \
} while(0)

__global__ void matmul_tiled(float* A, float* B, float* C,
                              int M, int N, int K) {
    __shared__ float A_tile[TILE_SIZE][TILE_SIZE];
    __shared__ float B_tile[TILE_SIZE][TILE_SIZE];
    
    int row = blockIdx.y * TILE_SIZE + threadIdx.y;
    int col = blockIdx.x * TILE_SIZE + threadIdx.x;
    
    float C_val = 0;
    
    // Loop over tiles of K dimension
    for (int t = 0; t < (K + TILE_SIZE - 1) / TILE_SIZE; t++) {
        // Load A tile (each thread loads one element)
        int a_col = t * TILE_SIZE + threadIdx.x;
        if (row < M && a_col < K) {
            A_tile[threadIdx.y][threadIdx.x] = A[row * K + a_col];
        } else {
            A_tile[threadIdx.y][threadIdx.x] = 0;
        }
        
        // Load B tile (each thread loads one element)
        int b_row = t * TILE_SIZE + threadIdx.y;
        if (b_row < K && col < N) {
            B_tile[threadIdx.y][threadIdx.x] = B[b_row * N + col];
        } else {
            B_tile[threadIdx.y][threadIdx.x] = 0;
        }
        
        __syncthreads();  // Wait for tiles to load
        
        // Compute partial C using tile
        for (int k = 0; k < TILE_SIZE; k++) {
            C_val += A_tile[threadIdx.y][k] * B_tile[k][threadIdx.x];
        }
        
        __syncthreads();  // Wait before next tile
    }
    
    // Write final result
    if (row < M && col < N) {
        C[row * N + col] = C_val;
    }
}

int main() {
    int M = 1024, N = 1024, K = 1024;
    
    float* h_A = (float*)malloc(M * K * sizeof(float));
    float* h_B = (float*)malloc(K * N * sizeof(float));
    float* h_C = (float*)malloc(M * N * sizeof(float));
    
    for (int i = 0; i < M * K; i++) h_A[i] = 1.0f;
    for (int i = 0; i < K * N; i++) h_B[i] = 1.0f;
    
    float* d_A, *d_B, *d_C;
    CHECK_CUDA(cudaMalloc(&d_A, M * K * sizeof(float)));
    CHECK_CUDA(cudaMalloc(&d_B, K * N * sizeof(float)));
    CHECK_CUDA(cudaMalloc(&d_C, M * N * sizeof(float)));
    
    CHECK_CUDA(cudaMemcpy(d_A, h_A, M * K * sizeof(float), cudaMemcpyHostToDevice));
    CHECK_CUDA(cudaMemcpy(d_B, h_B, K * N * sizeof(float), cudaMemcpyHostToDevice));
    
    // Launch with tile size blocks
    dim3 block(TILE_SIZE, TILE_SIZE);
    dim3 grid((N + TILE_SIZE - 1) / TILE_SIZE, 
              (M + TILE_SIZE - 1) / TILE_SIZE);
    
    cudaEvent_t start, stop;
    CHECK_CUDA(cudaEventCreate(&start));
    CHECK_CUDA(cudaEventCreate(&stop));
    
    CHECK_CUDA(cudaEventRecord(start));
    matmul_tiled<<<grid, block>>>(d_A, d_B, d_C, M, N, K);
    CHECK_CUDA(cudaEventRecord(stop));
    CHECK_CUDA(cudaEventSynchronize(stop));
    
    float gpu_time;
    CHECK_CUDA(cudaEventElapsedTime(&gpu_time, start, stop));
    
    CHECK_CUDA(cudaMemcpy(h_C, d_C, M * N * sizeof(float), cudaMemcpyDeviceToHost));
    
    printf("Tiled Matrix Multiply: %d x %d x %d\n", M, N, K);
    printf("GPU time: %.3f ms\n", gpu_time);
    printf("Performance: %.1f GFLOPS\n", 
           2.0f * M * N * K / gpu_time / 1e9);
    
    // Verify (all ones, so result should be K for each element)
    int errors = 0;
    for (int i = 0; i < M * N; i++) {
        if (h_C[i] != K) errors++;
    }
    printf("Errors: %d\n", errors);
    
    CHECK_CUDA(cudaFree(d_A));
    CHECK_CUDA(cudaFree(d_B));
    CHECK_CUDA(cudaFree(d_C));
    free(h_A); free(h_B); free(h_C);
    
    return 0;
}
```

2. **Compile and run:**

```bash
nvcc matmul_tiled.cu -o matmul_tiled
./matmul_tiled
```

**Expected output:**
```
Tiled Matrix Multiply: 1024 x 1024 x 1024
GPU time: 15.234 ms
Performance: 140.5 GFLOPS
Errors: 0
```

**Analysis:** 56x faster than naive (from 2.5 to 140 GFLOPS)!

**Deliverable:** `matmul_tiled.cu` with optimized tiled implementation

---

### Lab 4.4: Compare Tiled vs Naive Performance

**Goal:** Benchmark different implementations and understand optimization trade-offs.

**Steps:**

1. **Create benchmark summary:**

```bash
./matmul_naive
./matmul_tiled
```

2. **Record in `MATMUL-BENCHMARK.txt`:**

```
Matrix Sizes Tested: 512x512x512, 1024x1024x1024, 2048x2048x2048

Performance (GFLOPS):
Size            Naive       Tiled       Speedup
512x512x512     1.2         85.3        71x
1024x1024x1024  2.5         140.5       56x
2048x2048x2048  3.1         165.2       53x

Memory Efficiency:
- Naive: 2048 elements/thread, all from global memory
- Tiled: 2048 elements/thread, but 32x reused from shared memory

Shared memory impact:
- Shared bandwidth: ~1.5 TB/s
- Global bandwidth: 200 GB/s
- Speedup factor: 7.5x due to memory hierarchy alone
```

**Deliverable:** Performance benchmark results

---

### Lab 4.5: Optional - Compare with cuBLAS

**Goal:** See how hand-optimized code compares to production library.

**Steps:**

1. **Install cuBLAS (usually comes with CUDA toolkit):**

```bash
# Check if available
ls /usr/local/cuda/lib*/libcublas*  # Linux
ls "C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.2\lib\*.lib"  # Windows
```

2. **Create `matmul_cublas.cu`:**

```cpp
#include <stdio.h>
#include <cuda_runtime.h>
#include <cublas_v2.h>

int main() {
    int M = 1024, N = 1024, K = 1024;
    
    float* h_A = (float*)malloc(M * K * sizeof(float));
    float* h_B = (float*)malloc(K * N * sizeof(float));
    float* h_C = (float*)malloc(M * N * sizeof(float));
    
    for (int i = 0; i < M * K; i++) h_A[i] = 1.0f;
    for (int i = 0; i < K * N; i++) h_B[i] = 1.0f;
    
    float* d_A, *d_B, *d_C;
    cudaMalloc(&d_A, M * K * sizeof(float));
    cudaMalloc(&d_B, K * N * sizeof(float));
    cudaMalloc(&d_C, M * N * sizeof(float));
    
    cudaMemcpy(d_A, h_A, M * K * sizeof(float), cudaMemcpyHostToDevice);
    cudaMemcpy(d_B, h_B, K * N * sizeof(float), cudaMemcpyHostToDevice);
    
    cublasHandle_t handle;
    cublasCreate(&handle);
    
    float alpha = 1.0f, beta = 0.0f;
    
    cudaEvent_t start, stop;
    cudaEventCreate(&start);
    cudaEventCreate(&stop);
    
    cudaEventRecord(start);
    // C = A*B (note: col-major vs row-major matters!)
    cublasSgemm(handle, CUBLAS_OP_N, CUBLAS_OP_N,
                N, M, K,
                &alpha,
                d_B, N,
                d_A, K,
                &beta,
                d_C, N);
    cudaEventRecord(stop);
    cudaEventSynchronize(stop);
    
    float gpu_time;
    cudaEventElapsedTime(&gpu_time, start, stop);
    
    printf("cuBLAS Performance: %.1f GFLOPS\n", 
           2.0f * M * N * K / gpu_time / 1e9);
    
    cublasDestroy(handle);
    return 0;
}
```

3. **Compile with cublas linking:**

```bash
nvcc matmul_cublas.cu -lcublas -o matmul_cublas
./matmul_cublas
```

**Expected output:**
```
cuBLAS Performance: 850+ GFLOPS (5-6x our tiled implementation)
```

**Takeaway:** Production libraries use more advanced optimizations (better tiling, mixed precision, kernel fusion). But our ~200 GFLOPS is respectable and demonstrates the fundamentals!

**Deliverable:** `matmul_cublas.cu` and comparison with hand-optimized code

---

## Review Questions

1. **Why is matrix multiplication a good problem for GPUs?**
   - *Answer:* High arithmetic intensity (many ops per data element), data reuse opportunity, embarrassing parallelism.

2. **What is the main bottleneck in naive matrix multiplication?**
   - *Answer:* Memory bandwidth. Each element is loaded from global memory once; zero reuse between threads.

3. **How does tiling reduce global memory accesses?**
   - *Answer:* Load tile into shared memory once; reuse 32x within the block before fetching next tile.

4. **Why does tiled code require `__syncthreads()`?**
   - *Answer:* Ensure all threads load data into shared memory before computation starts; ensure computation finishes before next tile load.

5. **What is memory coalescing, and how does it impact performance?**
   - *Answer:* Coalescing merges memory requests from consecutive threads into fewer transactions. Poor coalescing causes multiple transactions per thread, reducing bandwidth.

---

## Deliverables Checklist

- [ ] `matmul_naive.cu` with correctness verification
- [ ] `memory_analysis.md` with arithmetic intensity calculations
- [ ] `matmul_tiled.cu` with shared memory optimization
- [ ] `MATMUL-BENCHMARK.txt` with naive vs tiled comparison
- [ ] Optional: `matmul_cublas.cu` and performance comparison

**Pass Criteria:**
- Write working naive and tiled matrix multiply kernels
- Explain arithmetic intensity and why naive is memory-bound
- Identify how tiling improves performance by 50x+
- Measure and report performance (GFLOPS)

---

## Next Week Preview

**Week 5 covers:**
- Precision and data types (FP32, FP16, BF16, INT8)
- Quantization trade-offs
- PyTorch tensor operations
- Numerical stability

By Week 5, you'll work with real AI frameworks and understand precision/performance trade-offs.

---

## Resources

- [CUDA Optimization Guide - Matrix Multiply](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/index.html#matrix-multiply)
- [NVIDIA cuBLAS Documentation](https://docs.nvidia.com/cuda/cublas/index.html)
- [Tiled Matrix Multiply Details](https://github.com/NVIDIA/cuda-samples/tree/master/Samples/2_Concepts_and_Techniques/matrixMul)

---

## Study Notes

**Key Takeaway:** Matrix multiplication is the core of AI computing. Understanding how to optimize it (naive → tiled → cuBLAS) teaches memory hierarchy, synchronization, and performance analysis. These skills transfer to all GPU programming.
