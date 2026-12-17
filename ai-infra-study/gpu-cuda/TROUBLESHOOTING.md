# TROUBLESHOOTING — Common GPU/CUDA Issues and Solutions

Stuck on a problem? Find it here.

---

## 🔴 GPU Detection Issues

### "nvidia-smi: command not found"

**Problem:** NVIDIA driver not installed or not in PATH

**Solutions:**

1. **Check if driver is installed:**
   ```bash
   # Linux
   lspci | grep -i nvidia
   
   # Windows
   Get-WmiObject Win32_VideoController
   ```

2. **Install driver:**
   - **Linux:** Download from https://www.nvidia.com/Download/driverDetails.aspx
     ```bash
     sudo apt update
     sudo apt install nvidia-driver-535  # Version may vary
     sudo reboot
     ```
   - **Windows:** Run installer from nvidia.com; download by GPU model
   - **WSL2:** Use Windows driver; install CUDA toolkit inside WSL

3. **Add to PATH (if already installed):**
   - **Linux:** Add to `~/.bashrc`
     ```bash
     export PATH=/usr/local/cuda/bin:$PATH
     export LD_LIBRARY_PATH=/usr/local/cuda/lib64:$LD_LIBRARY_PATH
     ```
   - **Windows:** Installer usually adds automatically; check System → Environment Variables

4. **Verify:**
   ```bash
   nvidia-smi
   ```

---

### "No CUDA capable device"

**Problem:** GPU exists but isn't recognized

**Solutions:**

1. **Check BIOS:** Some laptops disable GPU by default
   - Restart, enter BIOS (Del/F2/F10), enable GPU/discrete graphics
   
2. **Update driver:** Outdated driver may not detect new hardware
   ```bash
   nvidia-smi  # Check current version
   # Download newer from nvidia.com
   ```

3. **Check device manager (Windows):**
   - Right-click GPU → Update driver
   - If yellow !, reinstall

4. **Linux: Check permissions:**
   ```bash
   # GPU might not be readable
   ls -la /dev/nvidia*
   # If you can't read, add user to video group:
   sudo usermod -aG video $USER
   # Log out and back in
   ```

5. **Last resort: Reset GPU (dangerous!)**
   ```bash
   nvidia-smi -r  # Resets all GPUs (may freeze system)
   ```

---

## 🔴 CUDA Toolkit Issues

### "nvcc: command not found"

**Problem:** CUDA toolkit installed but not in PATH

**Solutions:**

1. **Check installation:**
   ```bash
   # Linux
   ls /usr/local/cuda/bin/nvcc
   
   # Windows
   ls "C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.2\bin\nvcc.exe"
   ```

2. **Add to PATH (Linux):**
   ```bash
   export PATH=/usr/local/cuda/bin:$PATH
   export LD_LIBRARY_PATH=/usr/local/cuda/lib64:$LD_LIBRARY_PATH
   # Add these lines to ~/.bashrc permanently
   ```

3. **Windows:** Check System Properties → Environment Variables
   - `CUDA_PATH` should be set
   - Add `%CUDA_PATH%\bin` to `PATH`

4. **Verify:**
   ```bash
   nvcc --version
   ```

---

### "Cuda Compilation Tools, release X.Y" mismatch

**Problem:** CUDA toolkit version doesn't match driver capability

**Solution Table:**

| Driver Version | Max CUDA Version |
|---|---|
| 550+ | CUDA 12.4 |
| 535+ | CUDA 12.2 |
| 520+ | CUDA 12.0 |
| 510+ | CUDA 11.8 |

**Fix:**
- **Option 1:** Update driver to support newer CUDA
  ```bash
  # Download newer driver from nvidia.com
  ```
- **Option 2:** Downgrade CUDA toolkit
  ```bash
  # Uninstall CUDA 12.2, install CUDA 11.8
  ```

**Check compatibility:**
```bash
nvidia-smi  # Shows max CUDA version supported
nvcc --version  # Shows installed CUDA version
```

---

## 🔴 Compilation Errors

### "undefined reference to `cudaMemcpy'"

**Problem:** Not linking CUDA runtime library

**Solution:**
```bash
# Wrong:
g++ vector_add.cu -o vector_add

# Right:
nvcc vector_add.cu -o vector_add  # Use nvcc, not g++
```

---

### "undefined reference to `__global__'"

**Problem:** Trying to compile with C/C++ compiler instead of nvcc

**Solution:**
```bash
# Wrong:
gcc kernel.cu -o kernel

# Right:
nvcc kernel.cu -o kernel
```

---

### "error: a __global__ function call cannot be configured"

**Problem:** Missing kernel launch configuration `<<<gridDim, blockDim>>>`

**Solution:**
```cpp
// Wrong:
result = my_kernel(d_array, n);

// Right:
my_kernel<<<grid_size, block_size>>>(d_array, n);
```

---

### "error: a __device__ function call cannot be configured"

**Problem:** Trying to call device function from host code (or vice versa)

**Solution:**
```cpp
// Wrong:
__device__ void device_func() {}
int main() {
    device_func();  // ERROR: can't call from host
}

// Right:
__global__ void kernel_func() {}  // Use __global__ for host-callable
int main() {
    kernel_func<<<1, 1>>>();
}
```

---

## 🔴 Runtime Errors

### "cudaErrorOutOfMemory" / CUDA Out of Memory

**Problem:** GPU memory exhausted

**Solutions:**

1. **Check available memory:**
   ```bash
   nvidia-smi  # Look at "Free" column
   ```

2. **Reduce memory usage:**
   ```cpp
   // Option A: Reduce problem size
   int n = 1000000;  // Was 100000000
   
   // Option B: Reduce batch size
   int batch = 32;  // Was 256
   
   // Option C: Use lower precision
   half* d_array;  // FP16 instead of FP32
   ```

3. **Clear GPU cache (Python):**
   ```python
   import torch
   torch.cuda.empty_cache()
   ```

4. **Multiple kernels fighting for memory:**
   ```cpp
   cudaDeviceSynchronize();  // Finish current kernel
   cudaFree(d_array);         // Free immediately
   ```

---

### "cudaErrorInvalidDeviceFunction"

**Problem:** Kernel architecture mismatch or not compiled for your GPU

**Solutions:**

1. **Specify GPU architecture at compile time:**
   ```bash
   # Find your compute capability:
   nvidia-smi --query-gpu=compute_cap --format=csv,noheader
   # Result: 8.6 (Ampere)
   
   # Compile for it:
   nvcc -arch=sm_86 kernel.cu -o kernel
   # For RTX A2000: sm_86
   # For RTX 2080: sm_75
   # For A100: sm_80
   ```

2. **Use auto-detection:**
   ```bash
   nvcc -arch=native kernel.cu -o kernel  # Detect current GPU
   ```

---

### "cudaErrorMissingConfiguration"

**Problem:** Kernel launched without grid/block configuration

**Solution:**
```cpp
// Wrong:
kernel<<<0, 0>>>(args);  // Invalid configuration

// Right:
kernel<<<grid_size, block_size>>>(args);  // grid_size ≥ 1, block_size ≥ 1
```

---

### "cudaErrorIllegalAddress"

**Problem:** Accessing memory outside allocated bounds

**Solutions:**

1. **Add bounds checking:**
   ```cpp
   __global__ void kernel(float* data, int n) {
       int idx = blockIdx.x * blockDim.x + threadIdx.x;
       if (idx < n) {  // Bounds check
           data[idx] = 0;  // Safe
       }
   }
   ```

2. **Verify array size:**
   ```cpp
   // Make sure n matches allocated size
   cudaMalloc(&d_array, n * sizeof(float));
   kernel<<<grid, block>>>(d_array, n);  // Pass correct n
   ```

3. **Check for off-by-one errors:**
   ```cpp
   // Wrong: accesses data[n] which is out of bounds
   for (int i = 0; i <= n; i++) { ... }
   
   // Right: accesses data[0] to data[n-1]
   for (int i = 0; i < n; i++) { ... }
   ```

---

### "cudaErrorInvalidResourceHandle"

**Problem:** Trying to free already-freed memory

**Solution:**
```cpp
// Wrong: double free
cudaFree(d_array);
cudaFree(d_array);  // ERROR

// Right:
cudaFree(d_array);
d_array = NULL;  // Clear pointer
```

---

## 🔴 Performance Issues

### "Kernel takes way too long (or hangs)"

**Problem:** Infinite loop, dead lock, or very slow algorithm

**Solutions:**

1. **Add debugging prints:**
   ```cpp
   __global__ void kernel(int* data) {
       printf("Thread %d\n", threadIdx.x);  // Print per thread (use with care!)
       // ...
   }
   ```

2. **Check for deadlock:**
   - `__syncthreads()` requires ALL threads to reach it
   - If some threads skip (due to `if`), others wait forever
   ```cpp
   // Wrong: may deadlock
   if (threadIdx.x < 16) {
       __syncthreads();  // Other threads never reach here!
   }
   
   // Right:
   __syncthreads();  // All threads participate
   if (threadIdx.x < 16) {
       // ...
   }
   ```

3. **Reduce problem size for testing:**
   ```cpp
   int n = 100;  // Test with small n first
   // If works, increase to 1000, 10000, etc.
   ```

4. **Timeout (if running long):**
   ```bash
   # Kernel stuck for >5 seconds? GPU watchdog may reset
   # Solution: optimize kernel, or disable watchdog (dangerous)
   ```

---

### "Very low GFLOPS/bandwidth despite big GPU"

**Problem:** Not utilizing GPU effectively

**Solutions:**

1. **Check utilization:**
   ```bash
   watch -n 1 nvidia-smi  # Look at "Utilization" column
   # If <80%, something is wrong
   ```

2. **Profile with Nsight:**
   ```bash
   nsys profile -o profile.nsys-rep ./my_kernel
   # Open in Nsight Systems to see timeline
   ```

3. **Common causes:**
   - **Too small problem:** Increase n so kernel doesn't finish instantly
   - **Too few blocks:** Grid size too small; increase
   - **Low occupancy:** Kernel uses too many registers
   - **Memory bandwidth limited:** Data transfer dominates

---

## 🔴 Memory Issues

### "Segmentation fault" (host side)

**Problem:** Accessing invalid host memory (not GPU-related usually)

**Solution:** Use standard C++ debugging
```bash
gdb ./my_program
# Or add address sanitizer:
g++ -fsanitize=address my_program.c -o my_program
./my_program
```

---

### "cudaMemcpy hangs forever"

**Problem:** GPU kernel didn't finish before memcpy

**Solution:**
```cpp
// Wrong: kernel still running when we copy
kernel<<<grid, block>>>(d_array, n);
cudaMemcpy(h_array, d_array, bytes, cudaMemcpyDeviceToHost);  // Hangs!

// Right: synchronize first
kernel<<<grid, block>>>(d_array, n);
cudaDeviceSynchronize();  // Wait for kernel to finish
cudaMemcpy(h_array, d_array, bytes, cudaMemcpyDeviceToHost);  // OK
```

---

### "Host-to-Device copy is slow"

**Problem:** PCIe bandwidth limited (~10-20 GB/s)

**Solution:**
```cpp
// Option 1: Use pinned memory (page-locked)
float* h_array;
cudaHostAlloc(&h_array, bytes, cudaHostAllocDefault);
cudaMemcpy(d_array, h_array, bytes, cudaMemcpyHostToDevice);  // Faster
cudaFreeHost(h_array);

// Option 2: Reduce data transfers
// Keep data on GPU as much as possible

// Option 3: Overlap compute with copy
// Use streams (advanced)
```

---

## 🔴 Profiling Issues

### "nvidia-smi shows 0% utilization"

**Problem:** GPU idle while kernel should be running

**Solutions:**

1. **Is kernel launched?**
   ```cpp
   CHECK_CUDA(cudaGetLastError());  // Check for launch errors
   ```

2. **Did kernel finish too fast?**
   ```bash
   # nvidia-smi samples every second; short kernels may finish between samples
   # Solution: Run kernel multiple times or use Nsight Systems
   ```

3. **GPU in wrong power state?**
   ```bash
   # Check power settings (sometimes GPU is throttled)
   nvidia-smi -pm 1  # Enable persistent mode (requires root)
   ```

---

### "Nsight Systems profile is empty / no kernels shown"

**Problem:** Profiler not capturing GPU activity

**Solutions:**

1. **Ensure CUDA operations are visible:**
   ```bash
   # Linux: needs profiling permissions
   sudo nsys profile -o profile.nsys-rep ./my_kernel
   ```

2. **Explicitly flush GPU work:**
   ```cpp
   cudaDeviceSynchronize();  // Ensure kernel finishes before profiler stops
   ```

3. **Use correct Nsight version:**
   ```bash
   nsys --version
   # Must match CUDA version roughly
   ```

---

## 🔴 Kubernetes GPU Issues

### "Pod can't see GPU in Kubernetes"

**Problem:** GPU device plugin not installed

**Solution:**
```bash
# Check GPU Operator status
kubectl get pods -n gpu-operator-system

# If not running, install it:
helm repo add nvidia https://nvidia.github.io/gpu-operator
helm install gpu-operator nvidia/gpu-operator --namespace gpu-operator-system --create-namespace

# Check if pod can see GPU:
kubectl run gpu-test --image=nvidia/cuda:12.2.0-devel --restart=Never --limits nvidia.com/gpu=1 -- nvidia-smi
```

---

### "Pod evicted with OOMKilled"

**Problem:** GPU memory exhausted

**Solution:**
```yaml
# Adjust pod resource limits
resources:
  limits:
    nvidia.com/gpu: 1
    memory: 16Gi  # Host memory, not GPU
  requests:
    memory: 8Gi
```

---

## 🆘 Still Stuck?

**If your issue isn't here:**

1. **Search GitHub:** Likely someone else had it
2. **NVIDIA Forums:** https://forums.developer.nvidia.com/
3. **Stack Overflow:** Tag with `cuda`
4. **NVIDIA Discord:** Community is very helpful
5. **Post full error:**
   ```bash
   # Collect info
   nvidia-smi > gpu_info.txt
   nvcc --version >> gpu_info.txt
   # Paste error message, GPU info, code snippet
   ```

---

## 📋 Debugging Checklist

Before posting for help, verify:

- [ ] `nvidia-smi` works (GPU detected)
- [ ] `nvcc --version` works (CUDA installed)
- [ ] Compile: `nvcc my_kernel.cu -o my_kernel` (no errors)
- [ ] Run: `./my_kernel` (runs without crash)
- [ ] Check: `echo $?` (exit code 0 = success)
- [ ] Add: `CHECK_CUDA()` macro to all CUDA calls
- [ ] Verify: `cudaDeviceSynchronize()` before each profiling
- [ ] Test: Small input first (n=10), then scale up

---

## 💡 Prevention Tips

✅ **Always use `CHECK_CUDA()` macro**
```cpp
#define CHECK_CUDA(call) do { \
    cudaError_t err = call; \
    if (err != cudaSuccess) { \
        fprintf(stderr, "CUDA error: %s\n", cudaGetErrorString(err)); \
        exit(1); \
    } \
} while(0)

CHECK_CUDA(cudaMalloc(&d_array, bytes));
```

✅ **Always add bounds checking**
```cpp
if (idx < n) {
    data[idx] = ...;  // Safe
}
```

✅ **Always synchronize before measuring**
```cpp
cudaDeviceSynchronize();  // Then measure time
```

✅ **Always profile before optimizing**
```bash
nsys profile ./my_kernel  # First: understand current state
# Then: modify and re-profile to verify improvement
```

---

Good luck debugging! Most CUDA issues follow these patterns. Feel free to reference this document liberally. 🚀
