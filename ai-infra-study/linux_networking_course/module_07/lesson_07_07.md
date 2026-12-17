# Lesson 7.7 — Safe filtering and XDP_DROP

**Module 7: XDP programming** · Guided study (suggested 45–90 minutes including experiments)

## 1. Intuition and motivation

Think of **reject an invalid parcel early**. The analogy is a starting point: the computer uses precise rules rather than human judgment. The problem in this lesson is to understand safe filtering and xdp_drop well enough to predict behavior, identify an observable result and avoid optimizing the wrong layer.

## 2. Terminology

| Term | Meaning |
|---|---|
| policy | decision rules |
| XDP_DROP | discard frame |
| allowlist | permitted set |

## 3. Mechanism

Early drop avoids later processing in native mode; indiscriminate drops disrupt ARP and management. Use isolated namespace and explicit default PASS.

Conceptual diagram (steps or related constraints, not an exhaustive kernel call graph):

```text
[Early drop avoids later processing in native mode]
    |
    v
[indiscriminate drops disrupt ARP and management]
    |
    v
[Use isolated namespace and explicit default PASS]
```

**Why it matters:** May cut management connectivity. This distinction matters when interpreting a diagnostic result or deciding where to implement a feature.

## 4. Linux laboratory

Read [shared lab setup](../LAB_SETUP.md). Use a disposable VM. `eth0` is an example interface; substitute the actual name from `ip -br link`. `MAP_ID` is a placeholder for a numeric map identifier. Run capture commands in a separate terminal and generate traffic as instructed; stop with Ctrl+C if the capture waits for more packets. Tools and privileges vary.

```bash
sudo ip netns exec l11client ping -c 3 10.203.11.2
```

**Exercise:** First establish baseline; then use appendix isolated ICMP drop example; detach and verify recovery.

Record the exact command, actual output, and one explanation of what it does and does not establish. For cumulative measurements take two snapshots over a known interval; record unsupported operations rather than disabling security. Do not treat a virtual interface as physical hardware performance evidence.

## 5. Practical C example

Use only the isolated namespace; establish baseline, attach, observe failed ping and detach. The shared example is deliberately small and may illustrate a prerequisite rather than implement the entire lesson topic.

Source: [examples/xdp_drop_icmp.c](../examples/xdp_drop_icmp.c)

```c
/* ONLY for the isolated l11server veth lab. Non-VLAN IPv4 ICMP only. */
#include <linux/bpf.h>
#include <linux/if_ether.h>
#include <linux/ip.h>
#include <linux/in.h>
#include <bpf/bpf_helpers.h>
#include <bpf/bpf_endian.h>
SEC("xdp") int drop_icmp(struct xdp_md *ctx) {
    void *end=(void *)(long)ctx->data_end;
    struct ethhdr *eth=(void *)(long)ctx->data;
    if((void *)(eth+1)>end || eth->h_proto!=bpf_htons(ETH_P_IP)) return XDP_PASS;
    struct iphdr *ip=(void *)(eth+1);
    if((void *)(ip+1)>end || ip->version!=4 || ip->ihl<5) return XDP_PASS;
    return ip->protocol==IPPROTO_ICMP ? XDP_DROP : XDP_PASS;
}
char LICENSE[] SEC("license")="GPL";
```

Compile from the course root:

```bash
clang -O2 -g -target bpf -I/usr/include/$(gcc -dumpmachine) -c examples/xdp_drop_icmp.c -o xdp_drop_icmp.o
```

`gcc` compiles ordinary C; `clang -target bpf` creates BPF instructions rather than a runnable user-space executable. `-O2` enables optimization, `-g` includes debug/type information, `-c` produces an object file, and `-o` chooses the output name. BPF examples need the setup and attachment instructions in the shared lab. Ordinary C models are not implementations of kernel internals.

## 6. Application to .NET, Docker, Kubernetes, AKS and industrial networking

Keep Kestrel, Modbus and OPC UA on their ordinary sockets for accepted traffic. In Kubernetes, never overwrite CNI-owned hooks; develop on dedicated virtual interfaces first.

Apply today's concept specifically to a client communicating with a simulator: identify which component owns the relevant resource or decision, which observable signal would indicate a problem, and whether a change to the C# application would affect that signal.

## 7. Review and practical assessment

1. Why avoid testing on SSH interface?
2. Explain two terms from section 2 in your own words, then sketch the mechanism without referring to section 3.
3. What did the laboratory output actually establish? Name one limitation or alternative explanation.
4. Predict how the result would change if the relevant workload, interface or configuration changed. Write down a safe way to test the prediction.

**Answer key:** 1. May cut management connectivity. 2. Compare your definitions and diagram to sections 2–3. 3. Use the exercise's observations, not assumed output. 4. A valid test holds unrelated conditions constant and records before/after evidence.

## 8. References and further reading

- [Topic reference](https://docs.ebpf.io/linux/program-type/BPF_PROG_TYPE_XDP/)
- [Linux kernel networking documentation](https://docs.kernel.org/networking/)
- [Høiland-Jørgensen et al., The eXpress Data Path, ACM CoNEXT 2018](https://doi.org/10.1145/3281411.3281443) — course research foundation; not a source for all modern details.
- [Course reference guide](../reference_ebpf_xdp_study_guide.md)

## 9. Completion criteria

- [ ] I can explain the mechanism and terminology.
- [ ] I attempted the exercise and recorded output or the reason it could not run.
- [ ] I understand what the C example demonstrates and its limitations.
- [ ] I answered the review questions.

**Validation note:** New examples and labs are teaching material; unless explicitly stated in the course validation report, they have not been execution-tested. External links are reading pointers, not independently verified citations for every statement.
