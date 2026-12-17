# Lesson 12.4 — Prometheus metrics and Grafana dashboards

**Module 12: Integration with .NET applications** · Guided study (suggested 45–90 minutes including experiments)

## 1. Intuition and motivation

Think of **scoreboard with historical graphs**. The analogy is a starting point: the computer uses precise rules rather than human judgment. The problem in this lesson is to understand prometheus metrics and grafana dashboards well enough to predict behavior, identify an observable result and avoid optimizing the wrong layer.

## 2. Terminology

| Term | Meaning |
|---|---|
| Prometheus | metric collection system |
| Grafana | visualization tool |
| scrape | periodic metric retrieval |
| label | metric dimension |

## 3. Mechanism

Expose cumulative counters, derive rates over windows; bound label cardinality; avoid per-source labels at arbitrary scale.

Conceptual diagram (steps or related constraints, not an exhaustive kernel call graph):

```text
[Expose cumulative counters, derive rates over windows]
    |
    v
[bound label cardinality]
    |
    v
[avoid per-source labels at arbitrary scale]
```

**Why it matters:** Memory and time-series cardinality growth. This distinction matters when interpreting a diagnostic result or deciding where to implement a feature.

## 4. Linux laboratory

Read [shared lab setup](../LAB_SETUP.md). Use a disposable VM. `eth0` is an example interface; substitute the actual name from `ip -br link`. `MAP_ID` is a placeholder for a numeric map identifier. Run capture commands in a separate terminal and generate traffic as instructed; stop with Ctrl+C if the capture waits for more packets. Tools and privileges vary.

```bash
curl -s http://127.0.0.1:18084/metrics
```

**Exercise:** Use appendix .NET metrics endpoint example; inspect exposition output.

Record the exact command, actual output, and one explanation of what it does and does not establish. For cumulative measurements take two snapshots over a known interval; record unsupported operations rather than disabling security. Do not treat a virtual interface as physical hardware performance evidence.

## 5. Practical C example

The C arithmetic wrapper is optional; the shared lab also contains a .NET metrics endpoint. The shared example is deliberately small and may illustrate a prerequisite rather than implement the entire lesson topic.

Source: [examples/counter.c](../examples/counter.c)

```c
#include <stdint.h>
uint64_t sum_two(uint64_t a, uint64_t b) { return a+b; }
```

Compile from the course root:

```bash
gcc -shared -fPIC -o libcounter.so examples/counter.c
```

`gcc` compiles ordinary C; `clang -target bpf` creates BPF instructions rather than a runnable user-space executable. `-O2` enables optimization, `-g` includes debug/type information, `-c` produces an object file, and `-o` chooses the output name. BPF examples need the setup and attachment instructions in the shared lab. Ordinary C models are not implementations of kernel internals.

## 6. Application to .NET, Docker, Kubernetes, AKS and industrial networking

Keep the industrial application and management API in .NET; put only simple per-packet logic in BPF. Use a narrow native interface, bounded metrics and explicit deployment/rollback in Docker or AKS.

Apply today's concept specifically to a client communicating with a simulator: identify which component owns the relevant resource or decision, which observable signal would indicate a problem, and whether a change to the C# application would affect that signal.

## 7. Review and practical assessment

1. Why avoid unlimited IP labels?
2. Explain two terms from section 2 in your own words, then sketch the mechanism without referring to section 3.
3. What did the laboratory output actually establish? Name one limitation or alternative explanation.
4. Predict how the result would change if the relevant workload, interface or configuration changed. Write down a safe way to test the prediction.

**Answer key:** 1. Memory and time-series cardinality growth. 2. Compare your definitions and diagram to sections 2–3. 3. Use the exercise's observations, not assumed output. 4. A valid test holds unrelated conditions constant and records before/after evidence.

## 8. References and further reading

- [Topic reference](https://prometheus.io/docs/concepts/metric_types/)
- [Linux kernel networking documentation](https://docs.kernel.org/networking/)
- [Høiland-Jørgensen et al., The eXpress Data Path, ACM CoNEXT 2018](https://doi.org/10.1145/3281411.3281443) — course research foundation; not a source for all modern details.
- [Course reference guide](../reference_ebpf_xdp_study_guide.md)

## 9. Completion criteria

- [ ] I can explain the mechanism and terminology.
- [ ] I attempted the exercise and recorded output or the reason it could not run.
- [ ] I understand what the C example demonstrates and its limitations.
- [ ] I answered the review questions.

**Validation note:** New examples and labs are teaching material; unless explicitly stated in the course validation report, they have not been execution-tested. External links are reading pointers, not independently verified citations for every statement.
