# Week 2: GPU Architecture Part 2 and CUDA Programming Fundamentals

**Duration:** 8 hours | **Labs:** 6 hands-on exercises | **Status:** Foundational + Introduction

---

## Learning Objectives

By the end of this week, you will:
- Explain device capabilities and memory constraints for your GPU
- Understand CUDA kernel launches: grids, blocks, threads, and indexing
- Write your first CUDA kernel (vector addition)
- Master `cudaMalloc` and `cudaMemcpy` for memory management
- Perform error checking in CUDA programs
- Create GPU execution diagrams

---

## Concept Explanations

### What: Device Capabilities and Launch Configuration

Every CUDA kernel launch requires you to specify:
- **Grid dimensions:** Number and shape of thread blocks
- **Block dimensions:** Number and shape of threads per block
- **Shared memory per block:** Optional fast memory
- **Stream:** Which execution queue to use (more later)

**Constraint table (depends on compute capability):**

```
Compute Capability 8.0+ (Ampere/newer):
- Max threads per block:        1024
- Max block dimensions:         (1024, 1024, 64)
- Max grid dimensions:          (2^31-1, 65535, 65535)
- Max shared memory per block:  96 KB (or 192 KB with settings)
- Max threads per SM:           2048
```

**Memory capacity matters:**
- If your dataset is 8 GB and GPU has 8 GB, only ~6 GB is usable after OS/driver overhead
- Batch size is limited by VRAM: larger models need smaller batches

### How: Grid and Block Organization

```
Kernel launch: kernel<<<gridDim, blockDim>>>(args)

           Grid (all thread blocks)
         ┌───────────────────────────┐
         │  ┌──────────┐ ┌──────────┐│
         │  │ Block(0) │ │ Block(1) ││
         │  └──────────┘ └──────────┘│
         │  ┌──────────┐ ┌──────────┐│
         │  │ Block(2) │ │ Block(3) ││
         │  └──────────┘ └──────────┘│
         └───────────────────────────┘

Each Block contains threads (e.g., 256 threads per block):
         Block (256 threads in a 2D arrangement)
         ┌─────────────────────────┐
         │ T0  T1  T2  ... T15    │
         │ T16 T17 T18 ... T31    │
         │ ...                     │
         │ T240 T241 ... T255     │
         └─────────────────────────┘

Thread index calculation:
  threadIdx.x, threadIdx.y, threadIdx.z (0 to blockDim.x-1)
  blockIdx.x, blockIdx.y, blockIdx.z   (0 to gridDim.x-1)
  
  Global thread ID = blockIdx.x * blockDim.x + threadIdx.x  (1D example)
```

**Key insight:** Each thread has a unique index. Your kernel uses this index to determine which data element to process.

### Why: Why This Organization?

1. **Hierarchical parallelism:** Thousands of threads grouped into blocks enable efficient scheduling
2. **Shared memory:** Threads in a block share fast memory and can synchronize
3. **Scalability:** New GPUs with more SMs run your same code faster; just assign more blocks

### What: C++ Pointers and Arrays (Quick Refresher)

CUDA programming requires C++ knowledge:

```cpp
// Pointer basics
int x = 5;
int* ptr = &x;        // ptr points to x's address
*ptr = 10;            // dereference: change x to 10

// Arrays
int arr[10];          // stack-allocated array
int* arr_ptr = arr;   // arrays decay to pointers
arr_ptr[0] = 5;       // equivalent to arr[0] = 5

// Dynamic allocation
int* heap_arr = (int*)malloc(10 * sizeof(int));
heap_arr[0] = 5;
free(heap_arr);
```

**CUDA addition:** `cudaMalloc` allocates on GPU, `free` becomes `cudaFree`

### How: Kernel Functions

A CUDA kernel is a C++ function marked `__global__` that runs on the GPU.

```cpp
// Kernel: each thread executes this function independently
__global__ void vector_add(float* a, float* b, float* c, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {
        c[idx] = a[idx] + b[idx];
    }
}

// Host code: launch the kernel
int main() {
    int n = 1000;
    float* d_a, *d_b, *d_c;  // device pointers
    
    // Allocate GPU memory
    cudaMalloc(&d_a, n * sizeof(float));
    cudaMalloc(&d_b, n * sizeof(float));
    cudaMalloc(&d_c, n * sizeof(float));
    
    // ... copy data, fill d_a and d_b ...
    
    // Launch kernel: 32 blocks, 32 threads per block = 1024 threads total
    vector_add<<<32, 32>>>(d_a, d_b, d_c, n);
    
    // ... copy results back ...
    
    cudaFree(d_a);
    cudaFree(d_b);
    cudaFree(d_c);
    return 0;
}
```

**Key functions:**
- `cudaMalloc(ptr, bytes)` — Allocate GPU memory
- `cudaMemcpy(dst, src, bytes, kind)` — Copy data (host↔device or device↔device)
- `cudaFree(ptr)` — Free GPU memory
- `cudaDeviceSynchronize()` — Wait for all kernels to complete

### What: Error Checking

CUDA API calls return error codes. Always check!

```cpp
cudaError_t err = cudaMalloc(&d_array, size);
if (err != cudaSuccess) {
    printf("CUDA error: %s\n", cudaGetErrorString(err));
    return -1;
}

// Or use a macro:
#define CHECK_CUDA(call) do { \
    cudaError_t err = call; \
    if (err != cudaSuccess) { \
        printf("CUDA error at %s:%d - %s\n", __FILE__, __LINE__, \
               cudaGetErrorString(err)); \
        exit(1); \
    } \
} while(0)

// Usage:
CHECK_CUDA(cudaMalloc(&d_array, size));
```

**Without error checking, failures are silent and results are garbage.**

---

## Hands-On Labs

### Lab 2.1: Understand Compute Capability and Memory Limits

**Goal:** Query your GPU's constraints and calculate safe launch parameters.

**Steps:**

1. **Write a small program to query device properties:**

```cpp
// query_device.cu
#include <stdio.h>
#include <cuda_runtime.h>

int main() {
    int device = 0;
    cudaDeviceProp prop;
    cudaGetDeviceProperties(&prop, device);
    
    printf("Device: %s\n", prop.name);
    printf("Compute Capability: %d.%d\n", prop.major, prop.minor);
    printf("Max Threads per Block: %d\n", prop.maxThreadsPerBlock);
    printf("Max Grid Size: %d x %d x %d\n", 
           prop.maxGridSize[0], prop.maxGridSize[1], prop.maxGridSize[2]);
    printf("Max Block Size: %d x %d x %d\n",
           prop.maxBlockSize[0], prop.maxBlockSize[1], prop.maxBlockSize[2]);
    printf("Shared Memory per Block: %zu bytes\n", prop.sharedMemPerBlock);
    printf("Global Memory: %zu bytes (%.1f GB)\n", 
           prop.totalGlobalMem, (float)prop.totalGlobalMem / 1e9);
    printf("Registers per Block: %d\n", prop.regsPerBlock);
    
    return 0;
}
```

2. **Compile and run:**

```bash
nvcc query_device.cu -o query_device
./query_device
```

3. **Record your GPU's limits in a file `GPU-LIMITS.txt`:**

```
Max threads per block: 1024
Max block shape: (1024, 1024, 64)
Shared memory per block: 96 KB
Total global memory: 8 GB
Register file size: 256 KB per SM
```

**Deliverable:** `query_device.cu` source and `GPU-LIMITS.txt` with your GPU's specifications

---

### Lab 2.2: Calculate Safe Launch Parameters

**Goal:** Given a problem size (n elements), determine safe grid/block dimensions.

**Steps:**

1. **Create `launch_config.cu`:**

```cpp
#include <stdio.h>
#include <cuda_runtime.h>

void calculate_launch_params(int n, int* blocks, int* threads) {
    int device = 0;
    cudaDeviceProp prop;
    cudaGetDeviceProperties(&prop, device);
    
    *threads = 256;  // Reasonable default (256 to 512 often optimal)
    *blocks = (n + *threads - 1) / *threads;  // Ceiling division
    
    if (*blocks > prop.maxGridSize[0]) {
        printf("ERROR: Problem too large! Need %d blocks, max is %d\n",
               *blocks, prop.maxGridSize[0]);
        *blocks = prop.maxGridSize[0];
    }
    
    printf("Problem size: %d elements\n", n);
    printf("Block size: %d threads\n", *threads);
    printf("Grid size: %d blocks\n", *blocks);
    printf("Total threads: %d\n", *blocks * *threads);
}

int main() {
    // Test different problem sizes
    int sizes[] = {1000, 100000, 10000000, 100000000};
    
    for (int i = 0; i < 4; i++) {
        int blocks, threads;
        calculate_launch_params(sizes[i], &blocks, &threads);
        printf("\n");
    }
    
    return 0;
}
```

2. **Compile, run, and analyze:**

```bash
nvcc launch_config.cu -o launch_config
./launch_config
```

3. **Document the launch configurations for your GPU.**

**Key insight:** As problem size grows, you need more blocks, but grid size is limited. For very large problems (>2B elements), you need to process in multiple kernel calls.

**Deliverable:** `launch_config.cu` and printed output showing launch parameters for different problem sizes

---

### Lab 2.3: Write Vector Addition Kernel

**Goal:** Implement your first real CUDA kernel: vector addition.

**Steps:**

1. **Create `vector_add.cu`:**

```cpp
#include <stdio.h>
#include <cuda_runtime.h>

#define CHECK_CUDA(call) do { \
    cudaError_t err = call; \
    if (err != cudaSuccess) { \
        fprintf(stderr, "CUDA error at %s:%d - %s\n", __FILE__, __LINE__, \
                cudaGetErrorString(err)); \
        exit(1); \
    } \
} while(0)

// Kernel: add two vectors
__global__ void vector_add(float* a, float* b, float* c, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {
        c[idx] = a[idx] + b[idx];
    }
}

int main() {
    int n = 1000000;  // 1 million floats
    
    // Host arrays
    float* h_a = (float*)malloc(n * sizeof(float));
    float* h_b = (float*)malloc(n * sizeof(float));
    float* h_c = (float*)malloc(n * sizeof(float));
    
    // Initialize host arrays
    for (int i = 0; i < n; i++) {
        h_a[i] = 1.0f;
        h_b[i] = 2.0f;
    }
    
    // Device pointers
    float* d_a, *d_b, *d_c;
    
    // Allocate device memory
    CHECK_CUDA(cudaMalloc(&d_a, n * sizeof(float)));
    CHECK_CUDA(cudaMalloc(&d_b, n * sizeof(float)));
    CHECK_CUDA(cudaMalloc(&d_c, n * sizeof(float)));
    
    // Copy data to device
    CHECK_CUDA(cudaMemcpy(d_a, h_a, n * sizeof(float), cudaMemcpyHostToDevice));
    CHECK_CUDA(cudaMemcpy(d_b, h_b, n * sizeof(float), cudaMemcpyHostToDevice));
    
    // Launch kernel: 256 threads per block
    int block_size = 256;
    int grid_size = (n + block_size - 1) / block_size;
    printf("Launching kernel with grid %d blocks, block size %d\n", grid_size, block_size);
    
    vector_add<<<grid_size, block_size>>>(d_a, d_b, d_c, n);
    
    // Check for kernel launch errors
    CHECK_CUDA(cudaGetLastError());
    
    // Wait for kernel to finish
    CHECK_CUDA(cudaDeviceSynchronize());
    
    // Copy result back to host
    CHECK_CUDA(cudaMemcpy(h_c, d_c, n * sizeof(float), cudaMemcpyDeviceToHost));
    
    // Verify correctness (spot check)
    int errors = 0;
    for (int i = 0; i < n; i++) {
        if (h_c[i] != 3.0f) {
            if (errors < 10) {
                printf("Error at index %d: expected 3.0, got %f\n", i, h_c[i]);
            }
            errors++;
        }
    }
    
    if (errors == 0) {
        printf("✓ All elements correct! (1.0 + 2.0 = 3.0)\n");
    } else {
        printf("✗ Found %d errors out of %d elements\n", errors, n);
    }
    
    // Free device memory
    CHECK_CUDA(cudaFree(d_a));
    CHECK_CUDA(cudaFree(d_b));
    CHECK_CUDA(cudaFree(d_c));
    
    // Free host memory
    free(h_a);
    free(h_b);
    free(h_c);
    
    return 0;
}
```

2. **Compile and run:**

```bash
nvcc vector_add.cu -o vector_add
./vector_add
```

**Expected output:**
```
Launching kernel with grid 3907 blocks, block size 256
✓ All elements correct! (1.0 + 2.0 = 3.0)
```

**What happened:**
1. Allocated ~12 MB of host RAM (3 arrays × 1M floats)
2. Allocated same on GPU device
3. Copied data host→device (via PCIe)
4. Launched 3907 blocks × 256 threads = 1M threads (one per element)
5. GPU executed in parallel; result in d_c
6. Copied result device→host
7. Verified correctness

**Deliverable:** `vector_add.cu` source and successful run output

---

### Lab 2.4: Add Timing to Vector Addition

**Goal:** Measure how long the kernel takes using CUDA events.

**Steps:**

1. **Modify `vector_add.cu` to add timing:**

```cpp
// After copying data to device:
cudaEvent_t start, stop;
CHECK_CUDA(cudaEventCreate(&start));
CHECK_CUDA(cudaEventCreate(&stop));

// Record start time
CHECK_CUDA(cudaEventRecord(start));

// Launch kernel
vector_add<<<grid_size, block_size>>>(d_a, d_b, d_c, n);

// Record end time
CHECK_CUDA(cudaEventRecord(stop));

// Wait for kernel to complete
CHECK_CUDA(cudaEventSynchronize(stop));

// Get elapsed time
float ms;
CHECK_CUDA(cudaEventElapsedTime(&ms, start, stop));
printf("Kernel time: %.3f ms\n", ms);

// Also time memory copies
cudaEvent_t memstart, memstop;
CHECK_CUDA(cudaEventCreate(&memstart));
CHECK_CUDA(cudaEventCreate(&memstop));

CHECK_CUDA(cudaEventRecord(memstart));
CHECK_CUDA(cudaMemcpy(d_a, h_a, n * sizeof(float), cudaMemcpyHostToDevice));
CHECK_CUDA(cudaMemcpy(d_b, h_b, n * sizeof(float), cudaMemcpyHostToDevice));
CHECK_CUDA(cudaEventRecord(memstop));
CHECK_CUDA(cudaEventSynchronize(memstop));

float mem_ms;
CHECK_CUDA(cudaEventElapsedTime(&mem_ms, memstart, memstop));
printf("H2D copy time: %.3f ms\n", mem_ms);

// Cleanup events
cudaEventDestroy(start);
cudaEventDestroy(stop);
cudaEventDestroy(memstart);
cudaEventDestroy(memstop);
```

2. **Recompile and run:**

```bash
nvcc vector_add.cu -o vector_add
./vector_add
```

**Expected output (varies by GPU):**
```
H2D copy time: 7.234 ms
Kernel time: 0.123 ms
✓ All elements correct!
```

**Analysis:**
- **PCIe copy (7 ms):** Slower due to PCIe bandwidth
- **Kernel (0.1 ms):** Very fast; GPU can do 1M additions in 0.1 ms
- **Lesson:** PCIe is often the bottleneck, not GPU compute!

**Deliverable:** Timing-instrumented `vector_add.cu` and performance report

---

### Lab 2.5: Bounds Checking and Thread Divergence

**Goal:** Understand why the `if (idx < n)` check is necessary and the cost of branch divergence.

**Steps:**

1. **Create two versions: with and without bounds check**

```cpp
// Version A: WITH bounds check (safe)
__global__ void vector_add_safe(float* a, float* b, float* c, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {  // This prevents out-of-bounds access
        c[idx] = a[idx] + b[idx];
    }
}

// Version B: WITHOUT bounds check (dangerous!)
__global__ void vector_add_unsafe(float* a, float* b, float* c, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    // No check! If grid/block doesn't divide evenly, we write past array
    c[idx] = a[idx] + b[idx];
}
```

2. **In your kernel launch, adjust grid size to NOT divide evenly:**

```cpp
int n = 1000000;
int block_size = 256;
int grid_size = (n + block_size - 1) / block_size;  // 3907 blocks

// But what if we launch with fewer blocks?
// This leaves some threads unused, requiring bounds check:
int safe_grid = (n + block_size - 1) / block_size;  // 3907
int unsafe_grid = n / block_size;                     // 3906 (truncate)
```

3. **Compare performance:**

```cpp
// Time safe version
cudaEventRecord(start);
vector_add_safe<<<safe_grid, block_size>>>(d_a, d_b, d_c, n);
cudaEventRecord(stop);
cudaEventSynchronize(stop);
float safe_time;
cudaEventElapsedTime(&safe_time, start, stop);

// Time unsafe version (with smaller grid that creates branch divergence)
cudaEventRecord(start);
vector_add_unsafe<<<unsafe_grid, block_size>>>(d_a, d_b, d_c, n);
cudaEventRecord(stop);
cudaEventSynchronize(stop);
float unsafe_time;
cudaEventElapsedTime(&unsafe_time, start, stop);

printf("Safe time: %.3f ms, Unsafe time: %.3f ms\n", safe_time, unsafe_time);
```

4. **Understand the trade-off:**
   - **Safe version:** All threads execute fully; some do useful work, others just exit
   - **Unsafe version:** Fewer threads launched; less branching but risk of crashes/corruption

**Key lesson:** Bounds checking is essential and usually costs negligible time.

**Deliverable:** Comparison showing safe vs unsafe timing

---

### Lab 2.6: Understand Kernel Launch Timing vs Execution Time

**Goal:** Grasp that kernel launches are asynchronous; the CPU doesn't wait by default.

**Steps:**

1. **Create a program showing asynchronous launch:**

```cpp
#include <stdio.h>
#include <cuda_runtime.h>
#include <time.h>

__global__ void slow_kernel(int* arr, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {
        // Simulate work: simple arithmetic
        for (int i = 0; i < 1000; i++) {
            arr[idx] = arr[idx] * 2 + 1;
        }
    }
}

int main() {
    int n = 10000000;
    int* d_arr;
    cudaMalloc(&d_arr, n * sizeof(int));
    
    // WITHOUT synchronization
    printf("Launch without sync:\n");
    
    auto t1 = clock();
    slow_kernel<<<4096, 256>>>(d_arr, n);  // Launch immediately returns
    auto t2 = clock();
    printf("  Time to launch kernel: %.3f ms\n", 
           (double)(t2 - t1) / CLOCKS_PER_SEC * 1000);
    
    // Kernel is still running! CPU is free
    printf("  CPU is now free while GPU works...\n");
    
    // WITH synchronization
    t1 = clock();
    cudaDeviceSynchronize();  // Wait for GPU to finish
    t2 = clock();
    printf("  Time to sync (wait for GPU): %.3f ms\n", 
           (double)(t2 - t1) / CLOCKS_PER_SEC * 1000);
    
    // Now kernel is done
    printf("  Kernel completed.\n");
    
    cudaFree(d_arr);
    return 0;
}
```

2. **Compile and run:**

```bash
nvcc kernel_timing.cu -o kernel_timing
./kernel_timing
```

**Expected output:**
```
Launch without sync:
  Time to launch kernel: 0.001 ms
  CPU is now free while GPU works...
  Time to sync (wait for GPU): 50.123 ms
```

**Key insight:**
- **Launch is fast (0.001 ms):** Just queues work
- **Sync is slow (50 ms):** Actual GPU execution
- **Never count launch time as kernel time; always synchronize before measuring!**

**Deliverable:** `kernel_timing.cu` showing launch vs sync timing

---

## Review Questions

1. **What is the relationship between grid, blocks, and threads?**
   - *Answer:* A grid contains blocks; each block contains threads. A kernel launch specifies gridDim and blockDim to define the total thread count.

2. **How do you calculate the global thread index from blockIdx and threadIdx?**
   - *Answer:* `idx = blockIdx.x * blockDim.x + threadIdx.x` (1D example)

3. **Why is bounds checking necessary even if your grid size is calculated correctly?**
   - *Answer:* To handle edge cases where n is not divisible by block size; some threads in the last block have no work.

4. **What's the difference between cudaMemcpyHostToDevice and cudaMemcpyDeviceToHost?**
   - *Answer:* First copies CPU→GPU; second copies GPU→CPU. Without cudaDeviceSynchronize, the CPU continues before the kernel finishes.

5. **Why does kernel launch return immediately while cudaDeviceSynchronize blocks?**
   - *Answer:* Launch queues work asynchronously. Sync waits for the GPU to finish. This enables CPU-GPU overlap.

---

## Deliverables Checklist

- [ ] `query_device.cu` and GPU device properties
- [ ] `GPU-LIMITS.txt` with constraints
- [ ] `launch_config.cu` with launch parameter calculations
- [ ] `vector_add.cu` with working vector addition kernel
- [ ] Timing measurements (H2D copy, kernel, D2H copy)
- [ ] Safe vs unsafe bounds checking comparison
- [ ] Kernel launch vs sync timing demonstration

**Pass Criteria:**
- Write and run a working vector addition kernel
- Explain how thread indices map to data elements
- Distinguish kernel launch time from GPU execution time
- Use error checking for CUDA calls

---

## Next Week Preview

**Week 3 continues CUDA programming:**
- Warps and branch divergence (why organization matters)
- Block synchronization (`__syncthreads()`)
- **Reduction algorithm** (sum all elements efficiently)
- More complex memory patterns

By Week 3, you'll implement data-parallel algorithms and understand GPU execution deeply.

---

## Tips and Troubleshooting

| Issue | Solution |
|-------|----------|
| Kernel doesn't execute | Missing `CHECK_CUDA(cudaDeviceSynchronize())` to wait for GPU |
| Wrong results | Bounds checking bug; verify `idx < n` |
| Out-of-memory error | Reduce `n` or check `cudaMalloc` failure |
| Compilation error | Ensure using `nvcc`, not `g++` or `clang` |
| Undefined reference to CUDA | Link with `-lcudart`: `nvcc -lcudart vector_add.cu` |

---

## Resources

- [CUDA C++ Programming Guide - Execution Model](https://docs.nvidia.com/cuda/cuda-c-programming-guide/index.html#execution-model)
- [CUDA Best Practices - Device Memory](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/index.html#device-memory)
- [NVIDIA CUDA Samples - vectorAdd](https://github.com/NVIDIA/cuda-samples/tree/master/Samples/1_Utilities/vectorAdd)
- [cudaMemcpy Documentation](https://docs.nvidia.com/cuda/cuda-runtime-api/group__CUDART__MEMORY.html)

---

## Study Notes

**Key Takeaway:** CUDA programming follows a host-device execution model. The CPU launches kernels (asynchronously), which execute in parallel on 1000s of GPU threads. The CPU must explicitly synchronize to wait for results, then copy data back. Understand this flow, and you understand CUDA.
