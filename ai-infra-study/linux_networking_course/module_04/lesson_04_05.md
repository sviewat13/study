# Lesson 4.5 — Socket buffers and backpressure

**Module 4: Socket buffers and memory management** · Guided study (suggested 45–90 minutes including experiments)

## 1. Intuition and motivation

Think of **full mailbox slowing sender**. The analogy is a starting point: the computer uses precise rules rather than human judgment. The problem in this lesson is to understand socket buffers and backpressure well enough to predict behavior, identify an observable result and avoid optimizing the wrong layer.

## 2. Terminology

| Term | Meaning |
|---|---|
| backpressure | limiting upstream work |
| receive buffer | queued socket data |
| flow control | receiver-driven sending limit |

## 3. Mechanism

TCP receive window limits outstanding data; slow readers can fill buffers. UDP may drop instead of providing TCP-like flow control.

Conceptual diagram (steps or related constraints, not an exhaustive kernel call graph):

```text
[TCP receive window limits outstanding data]
    |
    v
[slow readers can fill buffers]
    |
    v
[UDP may drop instead of providing TCP-like flow control]
```

**Why it matters:** No, it may increase queueing. This distinction matters when interpreting a diagnostic result or deciding where to implement a feature.

## 4. Linux laboratory

Read [shared lab setup](../LAB_SETUP.md). Use a disposable VM. `eth0` is an example interface; substitute the actual name from `ip -br link`. `MAP_ID` is a placeholder for a numeric map identifier. Run capture commands in a separate terminal and generate traffic as instructed; stop with Ctrl+C if the capture waits for more packets. Tools and privileges vary.

```bash
ss -tm; sysctl net.core.rmem_max net.core.wmem_max
```

**Exercise:** Observe memory fields while a connection exists; do not tune defaults yet.

Record the exact command, actual output, and one explanation of what it does and does not establish. For cumulative measurements take two snapshots over a known interval; record unsupported operations rather than disabling security. Do not treat a virtual interface as physical hardware performance evidence.

## 5. Practical C example

Run the buffer-ownership model and explain when a slot becomes reusable. This models ownership, not an SKB allocator. The shared example is deliberately small and may illustrate a prerequisite rather than implement the entire lesson topic.

Source: [examples/ring_model.c](../examples/ring_model.c)

```c
/* Single-threaded conceptual model, not a DMA/AF_XDP implementation. */
#include <stdio.h>
#include <stddef.h>
#define N 4
int main(void) {
    unsigned ring[N] = {0}; size_t head=0, tail=0, count=0;
    for (unsigned i=0; i<6; ++i) {
        if (count==N) { puts("full: cannot overwrite owned slot"); break; }
        ring[tail]=i; tail=(tail+1)%N; ++count;
    }
    while(count) { printf("consume %u\n",ring[head]); head=(head+1)%N; --count; }
    return 0;
}
```

Compile from the course root:

```bash
gcc -Wall -Wextra -std=c11 examples/ring_model.c -o demo && ./demo
```

`gcc` compiles ordinary C; `clang -target bpf` creates BPF instructions rather than a runnable user-space executable. `-O2` enables optimization, `-g` includes debug/type information, `-c` produces an object file, and `-o` chooses the output name. BPF examples need the setup and attachment instructions in the shared lab. Ordinary C models are not implementations of kernel internals.

## 6. Application to .NET, Docker, Kubernetes, AKS and industrial networking

C# managed buffers and Linux kernel buffers are different allocations. Container memory limits and socket queues can influence adapter capacity; inspect both application GC and kernel networking metrics.

Apply today's concept specifically to a client communicating with a simulator: identify which component owns the relevant resource or decision, which observable signal would indicate a problem, and whether a change to the C# application would affect that signal.

## 7. Review and practical assessment

1. Does increasing buffers always reduce latency?
2. Explain two terms from section 2 in your own words, then sketch the mechanism without referring to section 3.
3. What did the laboratory output actually establish? Name one limitation or alternative explanation.
4. Predict how the result would change if the relevant workload, interface or configuration changed. Write down a safe way to test the prediction.

**Answer key:** 1. No, it may increase queueing. 2. Compare your definitions and diagram to sections 2–3. 3. Use the exercise's observations, not assumed output. 4. A valid test holds unrelated conditions constant and records before/after evidence.

## 8. References and further reading

- [Topic reference](https://man7.org/linux/man-pages/man7/tcp.7.html)
- [Linux kernel networking documentation](https://docs.kernel.org/networking/)
- [Høiland-Jørgensen et al., The eXpress Data Path, ACM CoNEXT 2018](https://doi.org/10.1145/3281411.3281443) — course research foundation; not a source for all modern details.
- [Course reference guide](../reference_ebpf_xdp_study_guide.md)

## 9. Completion criteria

- [ ] I can explain the mechanism and terminology.
- [ ] I attempted the exercise and recorded output or the reason it could not run.
- [ ] I understand what the C example demonstrates and its limitations.
- [ ] I answered the review questions.

**Validation note:** New examples and labs are teaching material; unless explicitly stated in the course validation report, they have not been execution-tested. External links are reading pointers, not independently verified citations for every statement.
