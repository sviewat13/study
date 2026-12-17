# Week 3: CUDA Programming — Warps, Synchronization, and Reduction

**Duration:** 8 hours | **Labs:** 6 hands-on exercises | **Status:** Core Programming

---

## Learning Objectives

By the end of this week, you will:
- Understand warp execution and SIMT (Single Instruction, Multiple Threads)
- Identify and avoid branch divergence
- Use `__syncthreads()` for block-level synchronization
- Implement efficient reduction algorithms
- Measure and optimize warp efficiency
- Understand register pressure and occupancy

---

## Concept Explanations

### What: Warps and SIMT Execution

A **warp** is a group of 32 threads executing the same instruction in lockstep.

```
Warp (32 threads executing together)
┌────────────────────────────────────┐
│ Instruction pointer: same for all  │
│ Registers: separate for each thread│
│                                     │
│ Thread 0:  T0.r1 ← T0.r2 + T0.r3  │
│ Thread 1:  T1.r1 ← T1.r2 + T1.r3  │
│ ...                                 │
│ Thread 31: T31.r1 ← T31.r2 + T31.r3│
│                                     │
│ (All 32 threads do add simultaneously)
└────────────────────────────────────┘
```

**Key invariant:** All 32 threads execute the same instruction on their own data.

### Why: Why Warps?

Managing 1000s of independent threads is expensive. Warps share:
- **Control logic:** One instruction decoder per warp
- **Instruction cache:** One copy per warp
- **Synchronization:** All threads in a warp arrive at the same instruction

This makes GPUs scalable: one SM runs many warps, all efficiently.

### What: Branch Divergence

When threads in a warp take different code paths, performance suffers:

```cpp
// BAD: Branch divergence
__global__ void bad_kernel(int* data, int n) {
    int idx = threadIdx.x;
    if (data[idx] > 100) {  // Some threads take this path
        data[idx] *= 2;      // Some threads skip it
    } else {
        data[idx] += 10;
    }
}

// In one warp (32 threads):
// - Threads 0-15: data[idx] > 100 (execute *2)
// - Threads 16-31: data[idx] <= 100 (execute +10)
// 
// GPU executes BOTH paths sequentially:
// 1. Execute *2 for threads 0-15 (threads 16-31 stalled)
// 2. Execute +10 for threads 16-31 (threads 0-15 stalled)
// 
// Total time ≈ 2x compared to no branching!
```

**Why this happens:** GPU hardware requires all threads in a warp to follow the same instruction. If they diverge, it serializes the paths.

### How: Avoiding Branch Divergence

**Strategy 1: Align branches with warp boundaries**
```cpp
// BETTER: Branches are "warp-aligned"
int warp_id = threadIdx.x / 32;
if (warp_id % 2 == 0) {  // Even warps do one thing
    result = a * b;
} else {                   // Odd warps do another
    result = a + b;
}
// No divergence within a warp! Each warp takes only one path.
```

**Strategy 2: Use conditional compilation or predication**
```cpp
// GPU-level predication (some CPUs also support this)
__global__ void better_kernel(int* data, int n) {
    int idx = threadIdx.x;
    // No explicit if; just conditional operations
    int temp = data[idx];
    int result = (temp > 100) ? temp * 2 : temp + 10;
    data[idx] = result;
}
// GPU can still optimize this better than explicit branching
```

**Strategy 3: Reorganize data so branches align**
```cpp
// Sort data so all "large" values are processed by same warps
// Then no divergence!
```

### What: Block Synchronization

Threads in a block can synchronize using `__syncthreads()`:

```cpp
__global__ void synchronized_kernel(int* data, int n) {
    int idx = threadIdx.x;
    
    // Phase 1: Load data
    int my_data = data[idx];
    
    __syncthreads();  // ALL threads in block wait here
                      // No thread proceeds until all reach this point
    
    // Phase 2: Shared computation (now we know all data is loaded)
    int neighbor_data = data[(idx + 1) % blockDim.x];
    
    __syncthreads();  // Synchronize again
    
    // Phase 3: Write results
    data[idx] = my_data + neighbor_data;
}
```

**Cost of `__syncthreads()`:**
- Negligible if all threads need to synchronize
- Expensive if only a few threads need to wait (others idle)

### How: Reduction Algorithm

**Reduction** = combining many values into one (e.g., sum all elements).

**Naive approach (slow):**
```cpp
__global__ void naive_sum(float* data, int n) {
    int idx = threadIdx.x;
    float sum = 0;
    for (int i = idx; i < n; i += blockDim.x) {
        sum += data[i];  // Thread 0 does all work (no parallelism!)
    }
}
```

**Efficient approach (hierarchical):**
```
Input: [1, 2, 3, 4, 5, 6, 7, 8]

Level 1 (pairwise sum):
Threads 0, 1, 2, 3 add: [1+5, 2+6, 3+7, 4+8] = [6, 8, 10, 12]
__syncthreads()

Level 2 (pairwise sum of results):
Threads 0, 1 add: [6+10, 8+12] = [16, 20]
__syncthreads()

Level 3 (final sum):
Thread 0 adds: 16 + 20 = 36 ✓
```

This is **log(n) synchronizations** instead of n, much faster!

---

## Hands-On Labs

### Lab 3.1: Measure Warp Efficiency

**Goal:** Demonstrate that all threads in a warp should do useful work.

**Steps:**

1. **Create `warp_efficiency.cu`:**

```cpp
#include <stdio.h>
#include <cuda_runtime.h>
#include <time.h>

#define CHECK_CUDA(call) do { \
    cudaError_t err = call; \
    if (err != cudaSuccess) { \
        fprintf(stderr, "CUDA error: %s\n", cudaGetErrorString(err)); \
        exit(1); \
    } \
} while(0)

// All threads do work: 100% efficiency
__global__ void full_warp_work(float* data, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {
        float temp = data[idx];
        for (int i = 0; i < 100; i++) {
            temp = temp * 1.001f + 0.001f;
        }
        data[idx] = temp;
    }
}

// Half of threads do work: 50% efficiency (branch divergence)
__global__ void half_warp_work(float* data, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {
        if (idx % 2 == 0) {  // Even threads only
            float temp = data[idx];
            for (int i = 0; i < 100; i++) {
                temp = temp * 1.001f + 0.001f;
            }
            data[idx] = temp;
        }
    }
}

int main() {
    int n = 10000000;
    float* d_data, *h_data;
    
    h_data = (float*)malloc(n * sizeof(float));
    CHECK_CUDA(cudaMalloc(&d_data, n * sizeof(float)));
    
    for (int i = 0; i < n; i++) h_data[i] = 1.0f;
    CHECK_CUDA(cudaMemcpy(d_data, h_data, n * sizeof(float), cudaMemcpyHostToDevice));
    
    int block_size = 256;
    int grid_size = (n + block_size - 1) / block_size;
    
    cudaEvent_t start, stop;
    CHECK_CUDA(cudaEventCreate(&start));
    CHECK_CUDA(cudaEventCreate(&stop));
    
    // Test 1: Full warp work
    CHECK_CUDA(cudaEventRecord(start));
    full_warp_work<<<grid_size, block_size>>>(d_data, n);
    CHECK_CUDA(cudaEventRecord(stop));
    CHECK_CUDA(cudaEventSynchronize(stop));
    
    float full_time;
    CHECK_CUDA(cudaEventElapsedTime(&full_time, start, stop));
    printf("Full warp work:  %.3f ms\n", full_time);
    
    // Reset data
    for (int i = 0; i < n; i++) h_data[i] = 1.0f;
    CHECK_CUDA(cudaMemcpy(d_data, h_data, n * sizeof(float), cudaMemcpyHostToDevice));
    
    // Test 2: Half warp work
    CHECK_CUDA(cudaEventRecord(start));
    half_warp_work<<<grid_size, block_size>>>(d_data, n);
    CHECK_CUDA(cudaEventRecord(stop));
    CHECK_CUDA(cudaEventSynchronize(stop));
    
    float half_time;
    CHECK_CUDA(cudaEventElapsedTime(&half_time, start, stop));
    printf("Half warp work:  %.3f ms (%.1f%% slower)\n", 
           half_time, (half_time / full_time - 1.0f) * 100.0f);
    
    cudaEventDestroy(start);
    cudaEventDestroy(stop);
    CHECK_CUDA(cudaFree(d_data));
    free(h_data);
    
    return 0;
}
```

2. **Compile and run:**

```bash
nvcc warp_efficiency.cu -o warp_efficiency
./warp_efficiency
```

**Expected output:**
```
Full warp work:  45.321 ms
Half warp work:  52.147 ms (15.0% slower)
```

**Analysis:** Even with ideal branching, some overhead. With complex branching, slowdown can be 2-3x.

**Deliverable:** `warp_efficiency.cu` and performance comparison

---

### Lab 3.2: Avoid Branch Divergence

**Goal:** Refactor code to minimize divergence and measure the speedup.

**Steps:**

1. **Create `branch_divergence.cu`:**

```cpp
#include <stdio.h>
#include <cuda_runtime.h>

#define CHECK_CUDA(call) do { \
    cudaError_t err = call; \
    if (err != cudaSuccess) { \
        fprintf(stderr, "CUDA error: %s\n", cudaGetErrorString(err)); \
        exit(1); \
    } \
} while(0)

// BAD: Branch divergence within warp
__global__ void divergent_branch(float* data, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {
        if (data[idx] > 0.5f) {        // Threads diverge here
            for (int i = 0; i < 50; i++) {
                data[idx] *= 1.1f;
            }
        } else {
            for (int i = 0; i < 50; i++) {
                data[idx] *= 0.9f;
            }
        }
    }
}

// GOOD: Warp-aligned branching (threads in same warp take same path)
__global__ void warp_aligned_branch(float* data, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {
        // Align branch with warp boundaries
        int warp_id = idx / 32;
        if (warp_id % 2 == 0) {
            for (int i = 0; i < 50; i++) {
                data[idx] *= 1.1f;
            }
        } else {
            for (int i = 0; i < 50; i++) {
                data[idx] *= 0.9f;
            }
        }
    }
}

// BEST: Branchless (use ternary or conditional ops)
__global__ void branchless(float* data, int n) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx < n) {
        float factor = (warp_id % 2 == 0) ? 1.1f : 0.9f;
        for (int i = 0; i < 50; i++) {
            data[idx] *= factor;
        }
    }
}

int main() {
    // ... similar benchmark setup ...
    printf("See Lab 3.1 pattern for timing benchmark\n");
    return 0;
}
```

2. **Measure performance of each version.**

**Key takeaway:** Branchless code is fastest; warp-aligned is good; arbitrary branching is slow.

**Deliverable:** Performance comparison of branch strategies

---

### Lab 3.3: Block Synchronization with `__syncthreads()`

**Goal:** Understand synchronization and implement a simple example.

**Steps:**

1. **Create `block_sync.cu`:**

```cpp
#include <stdio.h>
#include <cuda_runtime.h>

#define CHECK_CUDA(call) do { \
    cudaError_t err = call; \
    if (err != cudaSuccess) { \
        fprintf(stderr, "CUDA error: %s\n", cudaGetErrorString(err)); \
        exit(1); \
    } \
} while(0)

__global__ void sync_demo(int* data, int n) {
    int idx = threadIdx.x;  // Single block kernel
    
    // Phase 1: Load data into shared memory
    __shared__ int shared_data[256];
    if (idx < n) {
        shared_data[idx] = data[idx];
    }
    
    __syncthreads();  // Wait for all threads to load
    
    // Phase 2: Each thread sums with its neighbor (safe now)
    int result = shared_data[idx];
    if (idx + 1 < n) {
        result += shared_data[idx + 1];
    }
    
    __syncthreads();  // Wait for all to compute
    
    // Phase 3: Write back
    data[idx] = result;
}

int main() {
    int n = 256;  // One block, 256 threads
    int* d_data, *h_data;
    
    h_data = (int*)malloc(n * sizeof(int));
    CHECK_CUDA(cudaMalloc(&d_data, n * sizeof(int)));
    
    for (int i = 0; i < n; i++) h_data[i] = i;
    CHECK_CUDA(cudaMemcpy(d_data, h_data, n * sizeof(int), cudaMemcpyHostToDevice));
    
    sync_demo<<<1, n>>>(d_data, n);  // 1 block, 256 threads
    
    CHECK_CUDA(cudaMemcpy(h_data, d_data, n * sizeof(int), cudaMemcpyDeviceToHost));
    
    printf("Results (thread_id + thread_id+1):\n");
    for (int i = 0; i < 10; i++) {
        printf("  [%d] = %d\n", i, h_data[i]);
    }
    
    CHECK_CUDA(cudaFree(d_data));
    free(h_data);
    
    return 0;
}
```

**Deliverable:** `block_sync.cu` demonstrating `__syncthreads()`

---

### Lab 3.4: Implement Tree Reduction (Efficient)

**Goal:** Write a production-quality sum reduction using hierarchical tree pattern.

**Steps:**

1. **Create `reduction.cu`:**

```cpp
#include <stdio.h>
#include <cuda_runtime.h>

#define CHECK_CUDA(call) do { \
    cudaError_t err = call; \
    if (err != cudaSuccess) { \
        fprintf(stderr, "CUDA error: %s\n", cudaGetErrorString(err)); \
        exit(1); \
    } \
} while(0)

// Tree-based sum reduction (efficient O(log n))
__global__ void tree_reduce(float* input, float* output, int n) {
    __shared__ float shared[256];
    
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    int tid = threadIdx.x;
    
    // Load data into shared memory
    shared[tid] = (idx < n) ? input[idx] : 0.0f;
    __syncthreads();
    
    // Hierarchical reduction
    for (int stride = blockDim.x / 2; stride > 0; stride /= 2) {
        if (tid < stride) {
            shared[tid] += shared[tid + stride];
        }
        __syncthreads();
    }
    
    // Thread 0 writes final result
    if (tid == 0) {
        output[blockIdx.x] = shared[0];
    }
}

int main() {
    int n = 1000000;
    
    float* h_input = (float*)malloc(n * sizeof(float));
    float* h_output = (float*)malloc((n/256 + 1) * sizeof(float));
    
    // Initialize
    for (int i = 0; i < n; i++) h_input[i] = 1.0f;
    
    float* d_input, *d_output;
    CHECK_CUDA(cudaMalloc(&d_input, n * sizeof(float)));
    CHECK_CUDA(cudaMalloc(&d_output, (n/256 + 1) * sizeof(float)));
    
    CHECK_CUDA(cudaMemcpy(d_input, h_input, n * sizeof(float), cudaMemcpyHostToDevice));
    
    int block_size = 256;
    int grid_size = (n + block_size - 1) / block_size;
    
    tree_reduce<<<grid_size, block_size>>>(d_input, d_output, n);
    
    CHECK_CUDA(cudaMemcpy(h_output, d_output, grid_size * sizeof(float), cudaMemcpyDeviceToHost));
    
    // Final reduction on CPU (small)
    float final_sum = 0;
    for (int i = 0; i < grid_size; i++) {
        final_sum += h_output[i];
    }
    
    printf("Sum of %d elements (all 1.0): %.1f\n", n, final_sum);
    printf("Expected: %.1f\n", (float)n);
    printf("Correct: %s\n", (final_sum == n) ? "YES" : "NO");
    
    CHECK_CUDA(cudaFree(d_input));
    CHECK_CUDA(cudaFree(d_output));
    free(h_input);
    free(h_output);
    
    return 0;
}
```

2. **Compile and run:**

```bash
nvcc reduction.cu -o reduction
./reduction
```

**Expected output:**
```
Sum of 1000000 elements (all 1.0): 1000000.0
Expected: 1000000.0
Correct: YES
```

**Deliverable:** `reduction.cu` with working tree reduction

---

### Lab 3.5: Compare Naive vs Tree Reduction Performance

**Goal:** Benchmark naive vs efficient reduction to show the speedup.

**Steps:**

1. **Modify reduction.cu to include both algorithms:**

```cpp
// Naive reduction (O(n) per thread)
__global__ void naive_reduce(float* input, float* output, int n) {
    int idx = threadIdx.x;
    float sum = 0;
    for (int i = idx; i < n; i += blockDim.x) {
        sum += input[i];
    }
    output[idx] = sum;
}

// Time both
cudaEvent_t start, stop;
CHECK_CUDA(cudaEventCreate(&start));
CHECK_CUDA(cudaEventCreate(&stop));

// Naive
CHECK_CUDA(cudaEventRecord(start));
naive_reduce<<<1, 256>>>(d_input, d_output, n);
CHECK_CUDA(cudaEventRecord(stop));
CHECK_CUDA(cudaEventSynchronize(stop));
float naive_time;
CHECK_CUDA(cudaEventElapsedTime(&naive_time, start, stop));

// Tree
CHECK_CUDA(cudaEventRecord(start));
tree_reduce<<<grid_size, block_size>>>(d_input, d_output, n);
CHECK_CUDA(cudaEventRecord(stop));
CHECK_CUDA(cudaEventSynchronize(stop));
float tree_time;
CHECK_CUDA(cudaEventElapsedTime(&tree_time, start, stop));

printf("Naive: %.3f ms, Tree: %.3f ms (%.1f%% faster)\n",
       naive_time, tree_time, (naive_time / tree_time - 1.0f) * 100.0f);
```

2. **Record the speedup.**

**Expected:** Tree reduction is 5-10x faster due to parallelism.

**Deliverable:** Performance comparison output

---

### Lab 3.6: Measure Register Pressure and Occupancy

**Goal:** Understand how register usage affects how many threads can run on an SM.

**Steps:**

1. **Compile with profiling info:**

```bash
nvcc -Xcompiler -v -keep tree_reduce.cu -o tree_reduce 2>&1 | grep -i register
```

2. **Use `nvcc --resource-usage`:**

```bash
nvcc --resource-usage --gpu-architecture=sm_86 reduction.cu
```

3. **Expected output shows register per thread:**

```
reduction.cu
  --register_allocations=ptxas_allocate_registers
  registers_per_thread=10
  shared_memory_per_block=1024
  threads_per_block=256
```

4. **Calculate occupancy:**
   - Compute Capability 8.6: 256 registers per thread, up to 2048 threads per SM
   - If kernel uses 10 registers/thread: 2048 / 10 ≈ 204 threads can run
   - Occupancy = 204 / 2048 ≈ 10% (more warps can't fit)

5. **Record in `OCCUPANCY-ANALYSIS.md`:**

```markdown
# Occupancy Analysis

## Tree Reduce Kernel
- Registers per thread: 10
- Shared memory per block: 1024 bytes
- Max threads per SM: 2048
- Max threads with register constraint: 204
- Occupancy: 204 / 2048 = 10%

## Implications
- Only 10% of GPU resources are used
- Could increase parallelism by reducing registers (refactor code)
- Or use more blocks per SM to fill GPU
```

**Deliverable:** `OCCUPANCY-ANALYSIS.md` with register pressure analysis

---

## Review Questions

1. **What is a warp, and why do all threads in a warp execute the same instruction?**
   - *Answer:* A warp is 32 threads sharing control logic and instruction decoder for efficiency. SIMT architecture requires all threads to follow the same path.

2. **What is branch divergence, and how does it impact performance?**
   - *Answer:* Divergence occurs when threads in a warp take different code paths. GPU serializes both paths, causing 2-5x slowdown.

3. **Why is `__syncthreads()` necessary, and when should you use it?**
   - *Answer:* It synchronizes all threads in a block, ensuring all reach a checkpoint before proceeding. Use when phases depend on all threads' results.

4. **How does tree reduction achieve log(n) complexity vs linear?**
   - *Answer:* Hierarchical combining: at each level, half as many threads work on sum of pairs. Total work is O(n), iterations are O(log n).

5. **What is occupancy, and why does it matter for GPU performance?**
   - *Answer:* Occupancy is active warps vs total possible. Low occupancy (e.g., 10%) means hardware is underutilized; refactor to reduce register pressure.

---

## Deliverables Checklist

- [ ] `warp_efficiency.cu` with performance comparison
- [ ] `branch_divergence.cu` showing divergent vs aligned branches
- [ ] `block_sync.cu` demonstrating `__syncthreads()`
- [ ] `reduction.cu` with working tree reduction
- [ ] Naive vs tree reduction performance benchmark
- [ ] `OCCUPANCY-ANALYSIS.md` with register pressure analysis

**Pass Criteria:**
- Write working reduction kernel
- Explain warp execution and branch divergence
- Understand synchronization and register constraints
- Measure and report occupancy

---

## Next Week Preview

**Week 4 covers:**
- Matrix multiplication fundamentals
- Shared memory optimization
- Tiling algorithms
- Performance analysis

By Week 4, you'll implement optimized matrix operations with shared memory.

---

## Resources

- [CUDA Programming Guide - Warps and Warps](https://docs.nvidia.com/cuda/cuda-c-programming-guide/index.html#simt-architecture)
- [Understanding Occupancy](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/index.html#occupancy)
- [Branch Divergence Penalty](https://docs.nvidia.com/cuda/cuda-c-best-practices-guide/index.html#control-flow)
- [Reduction Optimization](https://github.com/NVIDIA/cuda-samples/tree/master/Samples/2_Concepts_and_Techniques/reduction)

---

## Study Notes

**Key Takeaway:** Warp efficiency determines GPU performance. Minimize branch divergence, understand synchronization overhead, and monitor occupancy. Tree reduction is a fundamental pattern for data-parallel algorithms; master it and apply it everywhere.
