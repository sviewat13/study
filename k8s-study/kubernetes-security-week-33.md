# Kubernetes Security Study Guide — Week 33: Audit Logging and Runtime Detection

**Audience:** Kubernetes security learner · **Time:** 1 hour/day · **Plan:** Month 9, Week 1

## Goal

Understand Kubernetes API audit events and runtime detection sources, and design useful, privacy-conscious detection and retention.

| Day | Focus |
|---|---|
| 1 | Audit event structure |
| 2 | Audit policy levels |
| 3 | Managed versus self-managed audit configuration |
| 4 | Runtime detection signals |
| 5 | Log integrity and retention |
| 6 | Detection use cases |
| 7 | Review |

## Safety

Audit policies can capture sensitive request bodies, including Secret data. Use metadata-level logging where possible, restrict access, define retention, and test in a lab. Do not enable broad request/response body logging on a production cluster without data-protection approval.

## Day 1 — Audit records

Audit events can describe who requested what, when, against which object, from which source, and with what result. Review fields such as user, verb, resource, namespace, response status, stage, and audit ID. Exact availability depends on audit policy and API server configuration.

## Day 2 — Policy levels

Kubernetes audit levels include `None`, `Metadata`, `Request`, and `RequestResponse`. Higher detail can expose sensitive content and increase storage volume. Choose rules based on investigation need and data classification.

## Day 3 — Platform configuration

Self-managed kube-apiserver audit configuration usually involves a policy file and log backend flags. Managed services expose provider-specific audit settings. Do not edit control-plane flags on a shared cluster; consult the platform’s official guide.

## Day 4 — Runtime detection

Runtime signals can include process execution, unexpected shells, writes to sensitive paths, privilege changes, and unusual network behavior. Combine signals with workload identity and expected behavior to reduce false positives. Runtime tools may need kernel/eBPF privileges; install only in a disposable authorized environment.

## Day 5 — Retention and integrity

Define access control, centralized collection, time synchronization, retention, integrity protection, alert routing, and sensitive-field redaction. A log that cannot be searched or retained long enough may be operationally useless.

## Day 6 — Use-case design

Write three detections: unexpected exec into a production Pod, creation of a privileged Pod, and repeated authorization failures. For each, define source, event fields, threshold/context, false-positive handling, escalation, and response evidence.

## Day 7 — Review

Explain what audit logs can and cannot tell you, and why runtime events need context. Document a safe retention and access policy.

## Check yourself

1. Why might RequestResponse logging be risky?
2. Can audit logs prove what happened inside every container process?
3. Why correlate runtime events with workload identity?

**Answers:** It can record secrets/request bodies and grow rapidly. No; it records API activity, not all process behavior. Identity/context help distinguish expected operations from suspicious ones.

## References

- [Kubernetes auditing](https://kubernetes.io/docs/tasks/debug/debug-cluster/audit/)
- [API server audit configuration](https://kubernetes.io/docs/reference/config-api/apiserver-audit.v1/)
