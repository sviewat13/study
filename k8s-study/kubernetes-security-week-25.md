# Kubernetes Security Study Guide — Week 25: Threat Modeling and CIS Benchmark Checks

**Audience:** Kubernetes learner · **Time:** 1 hour/day · **Plan:** Month 7, Week 1

## Goal

Build a simple Kubernetes threat model and learn how to use CIS benchmark guidance as an assessment reference without treating a checklist as a substitute for context.

| Day | Focus |
|---|---|
| 1 | Assets, trust boundaries, and threats |
| 2 | Cluster attack surface |
| 3 | Workload threat model |
| 4 | CIS benchmark structure and scope |
| 5 | Safe configuration assessment |
| 6 | Prioritize and document findings |
| 7 | Review |

## Lab setup

Use a disposable cluster for read-only inspection and a local document for notes. Do not run hardening or remediation against production. CIS recommendations vary by distribution, managed service, and benchmark version; use the benchmark matching your environment.

## Day 1 — Identify assets and trust boundaries

List assets: API credentials, cluster state, application data, images, nodes, control-plane services, and workloads. Draw boundaries among user, CI/CD, API server, control plane, nodes, Pods, registries, and cloud provider. Mark which identities cross each boundary.

## Day 2 — Threat surfaces

For each boundary, ask: who can authenticate, what can they do, what data can they access, and what happens if a component is compromised? Consider exposed API endpoints, kubelet access, etcd, container runtime, registry trust, privileged Pods, and network paths. Keep the exercise defensive and scoped to your own lab.

## Day 3 — Workload threat model

For a sample web application, record:

- Data and secrets it handles.
- Required service account permissions.
- Needed ingress/egress flows.
- Image source and update process.
- Runtime privileges, filesystem writes, and host access.
- Detection and recovery requirements.

Prioritize controls by risk and operational impact, not by blindly maximizing restrictions.

## Day 4 — CIS benchmark

Read the official [CIS Kubernetes Benchmark](https://www.cisecurity.org/benchmark/kubernetes) and identify its version, scope, and assessment sections. A kubeadm benchmark may not map directly to a managed Kubernetes service, which owns some control-plane settings.

## Day 5 — Inspect, do not blindly remediate

Inspect effective settings using supported tooling for your distribution. `kube-bench` is one commonly used assessment tool; use a trusted release and verify its documentation and scope. A finding may be not applicable, managed by provider, or require change approval. Do not paste secrets or full cluster configuration into public issues.

## Day 6 — Prioritize findings

Create a table with finding, affected asset, threat, evidence, applicability, severity, owner, compensating control, proposed fix, and verification. Separate “not configured” from “not applicable” and “unknown.” Do not mark a control fixed until re-tested.

## Day 7 — Review

Explain the top three trust boundaries in your model and select one high-impact risk with a measurable mitigation. Document what evidence would demonstrate improvement.

## Check yourself

1. Why is benchmark applicability important?
2. Does a benchmark score prove a cluster is secure?
3. What should a useful finding record?

**Answers:** Environments differ and some controls are provider-managed. No; it is one configuration assessment. Finding, evidence, scope, risk, owner, remediation, and verification.

## References

- [CIS Kubernetes Benchmark](https://www.cisecurity.org/benchmark/kubernetes)
- [Kubernetes security checklist](https://kubernetes.io/docs/concepts/security/security-checklist/)
