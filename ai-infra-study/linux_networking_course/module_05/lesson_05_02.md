# Lesson 5.2 — BPF instruction set and registers

**Module 5: eBPF architecture and execution** · Guided study (suggested 45–90 minutes including experiments)

## 1. Intuition and motivation

Think of **small calculator with registers**. The analogy is a starting point: the computer uses precise rules rather than human judgment. The problem in this lesson is to understand bpf instruction set and registers well enough to predict behavior, identify an observable result and avoid optimizing the wrong layer.

## 2. Terminology

| Term | Meaning |
|---|---|
| ISA | instruction set architecture |
| register | small CPU-like storage |
| bytecode | encoded instructions |

## 3. Mechanism

BPF has registers and instruction operations; compiler translates restricted C into BPF instructions; kernel may compile to native code.

Conceptual diagram (steps or related constraints, not an exhaustive kernel call graph):

```text
[BPF has registers and instruction operations]
    |
    v
[compiler translates restricted C into BPF instructions]
    |
    v
[kernel may compile to native code]
```

**Why it matters:** No. This distinction matters when interpreting a diagnostic result or deciding where to implement a feature.

## 4. Linux laboratory

Read [shared lab setup](../LAB_SETUP.md). Use a disposable VM. `eth0` is an example interface; substitute the actual name from `ip -br link`. `MAP_ID` is a placeholder for a numeric map identifier. Run capture commands in a separate terminal and generate traffic as instructed; stop with Ctrl+C if the capture waits for more packets. Tools and privileges vary.

```bash
llvm-objdump -d xdp_count.o
```

**Exercise:** Compile the supplied XDP example first; identify return instruction and map-related operations.

Record the exact command, actual output, and one explanation of what it does and does not establish. For cumulative measurements take two snapshots over a known interval; record unsupported operations rather than disabling security. Do not treat a virtual interface as physical hardware performance evidence.

## 5. Practical C example

Read and compile the shared count program. Inspect the object file before attaching. The shared example is deliberately small and may illustrate a prerequisite rather than implement the entire lesson topic.

Source: [examples/xdp_count.c](../examples/xdp_count.c)

```c
#include <linux/bpf.h>
#include <bpf/bpf_helpers.h>
struct { __uint(type,BPF_MAP_TYPE_PERCPU_ARRAY); __uint(max_entries,1); __type(key,__u32); __type(value,__u64); } packets SEC(".maps");
SEC("xdp") int count_packets(struct xdp_md *ctx) {
    (void)ctx; __u32 key=0; __u64 *v=bpf_map_lookup_elem(&packets,&key);
    if(v) (*v)++; return XDP_PASS;
}
char LICENSE[] SEC("license")="GPL";
```

Compile from the course root:

```bash
clang -O2 -g -target bpf -I/usr/include/$(gcc -dumpmachine) -c examples/xdp_count.c -o xdp_count.o
```

`gcc` compiles ordinary C; `clang -target bpf` creates BPF instructions rather than a runnable user-space executable. `-O2` enables optimization, `-g` includes debug/type information, `-c` produces an object file, and `-o` chooses the output name. BPF examples need the setup and attachment instructions in the shared lab. Ordinary C models are not implementations of kernel internals.

## 6. Application to .NET, Docker, Kubernetes, AKS and industrial networking

Use BPF to observe the kernel beneath .NET and industrial workloads. In Docker or AKS, loading host programs requires appropriate privileges and coordination with the networking implementation.

Apply today's concept specifically to a client communicating with a simulator: identify which component owns the relevant resource or decision, which observable signal would indicate a problem, and whether a change to the C# application would affect that signal.

## 7. Review and practical assessment

1. Is BPF bytecode x86 machine code?
2. Explain two terms from section 2 in your own words, then sketch the mechanism without referring to section 3.
3. What did the laboratory output actually establish? Name one limitation or alternative explanation.
4. Predict how the result would change if the relevant workload, interface or configuration changed. Write down a safe way to test the prediction.

**Answer key:** 1. No. 2. Compare your definitions and diagram to sections 2–3. 3. Use the exercise's observations, not assumed output. 4. A valid test holds unrelated conditions constant and records before/after evidence.

## 8. References and further reading

- [Topic reference](https://docs.kernel.org/bpf/standardization/instruction-set.html)
- [Linux kernel networking documentation](https://docs.kernel.org/networking/)
- [Høiland-Jørgensen et al., The eXpress Data Path, ACM CoNEXT 2018](https://doi.org/10.1145/3281411.3281443) — course research foundation; not a source for all modern details.
- [Course reference guide](../reference_ebpf_xdp_study_guide.md)

## 9. Completion criteria

- [ ] I can explain the mechanism and terminology.
- [ ] I attempted the exercise and recorded output or the reason it could not run.
- [ ] I understand what the C example demonstrates and its limitations.
- [ ] I answered the review questions.

**Validation note:** New examples and labs are teaching material; unless explicitly stated in the course validation report, they have not been execution-tested. External links are reading pointers, not independently verified citations for every statement.
