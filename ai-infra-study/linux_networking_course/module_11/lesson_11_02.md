# Lesson 11.2 — Services, routing and network policy

**Module 11: Kubernetes and Cilium** · Guided study (suggested 45–90 minutes including experiments)

## 1. Intuition and motivation

Think of **stable reception desk for changing staff**. The analogy is a starting point: the computer uses precise rules rather than human judgment. The problem in this lesson is to understand services, routing and network policy well enough to predict behavior, identify an observable result and avoid optimizing the wrong layer.

## 2. Terminology

| Term | Meaning |
|---|---|
| Service | stable logical endpoint |
| endpoint | backend address |
| NetworkPolicy | allowed traffic specification |

## 3. Mechanism

Service implementation distributes flows to backends; policies depend on CNI enforcement; neither requires XDP universally.

Conceptual diagram (steps or related constraints, not an exhaustive kernel call graph):

```text
[Service implementation distributes flows to backends]
    |
    v
[policies depend on CNI enforcement]
    |
    v
[neither requires XDP universally]
```

**Why it matters:** Only with supporting implementation. This distinction matters when interpreting a diagnostic result or deciding where to implement a feature.

## 4. Linux laboratory

Read [shared lab setup](../LAB_SETUP.md). Use a disposable VM. `eth0` is an example interface; substitute the actual name from `ip -br link`. `MAP_ID` is a placeholder for a numeric map identifier. Run capture commands in a separate terminal and generate traffic as instructed; stop with Ctrl+C if the capture waits for more packets. Tools and privileges vary.

```bash
kubectl get svc -A; kubectl get endpointslices -A; kubectl get networkpolicy -A
```

**Exercise:** Compare selector-backed service with endpoints; inspect only.

Record the exact command, actual output, and one explanation of what it does and does not establish. For cumulative measurements take two snapshots over a known interval; record unsupported operations rather than disabling security. Do not treat a virtual interface as physical hardware performance evidence.

## 5. Practical C example

Run the byte-order example as a reminder that pods use the same wire formats. It does not configure Kubernetes. The shared example is deliberately small and may illustrate a prerequisite rather than implement the entire lesson topic.

Source: [examples/bytes.c](../examples/bytes.c)

```c
#include <stdio.h>
#include <stdint.h>
#include <arpa/inet.h>
int main(void) {
    const unsigned char msg[] = "Hello";
    for (size_t i=0; i<sizeof msg-1; ++i) printf("%02x ", (unsigned)msg[i]);
    uint16_t port = htons(502);
    const unsigned char *p = (const unsigned char *)&port;
    printf("\nport bytes: %02x %02x\n", (unsigned)p[0], (unsigned)p[1]);
    return 0;
}
```

Compile from the course root:

```bash
gcc -Wall -Wextra -std=c11 examples/bytes.c -o demo && ./demo
```

`gcc` compiles ordinary C; `clang -target bpf` creates BPF instructions rather than a runnable user-space executable. `-O2` enables optimization, `-g` includes debug/type information, `-c` produces an object file, and `-o` chooses the output name. BPF examples need the setup and attachment instructions in the shared lab. Ordinary C models are not implementations of kernel internals.

## 6. Application to .NET, Docker, Kubernetes, AKS and industrial networking

An adapter pod and simulator pod communicate through cluster networking; .NET normally sees sockets, not CNI internals. AKS configurations vary, so inspect before drawing conclusions.

Apply today's concept specifically to a client communicating with a simulator: identify which component owns the relevant resource or decision, which observable signal would indicate a problem, and whether a change to the C# application would affect that signal.

## 7. Review and practical assessment

1. Does creating NetworkPolicy guarantee enforcement?
2. Explain two terms from section 2 in your own words, then sketch the mechanism without referring to section 3.
3. What did the laboratory output actually establish? Name one limitation or alternative explanation.
4. Predict how the result would change if the relevant workload, interface or configuration changed. Write down a safe way to test the prediction.

**Answer key:** 1. Only with supporting implementation. 2. Compare your definitions and diagram to sections 2–3. 3. Use the exercise's observations, not assumed output. 4. A valid test holds unrelated conditions constant and records before/after evidence.

## 8. References and further reading

- [Topic reference](https://kubernetes.io/docs/concepts/services-networking/network-policies/)
- [Linux kernel networking documentation](https://docs.kernel.org/networking/)
- [Høiland-Jørgensen et al., The eXpress Data Path, ACM CoNEXT 2018](https://doi.org/10.1145/3281411.3281443) — course research foundation; not a source for all modern details.
- [Course reference guide](../reference_ebpf_xdp_study_guide.md)

## 9. Completion criteria

- [ ] I can explain the mechanism and terminology.
- [ ] I attempted the exercise and recorded output or the reason it could not run.
- [ ] I understand what the C example demonstrates and its limitations.
- [ ] I answered the review questions.

**Validation note:** New examples and labs are teaching material; unless explicitly stated in the course validation report, they have not been execution-tested. External links are reading pointers, not independently verified citations for every statement.
