# Kubernetes Security Study Guide — Week 34: Investigate Suspicious Activity and Repair Weaknesses

**Audience:** Kubernetes security learner · **Time:** 1 hour/day · **Plan:** Month 9, Week 2

## Goal

Practice a disciplined investigation workflow using synthetic events, preserve evidence, scope impact, and make a minimal verified correction.

| Day | Focus |
|---|---|
| 1 | Triage and evidence handling |
| 2 | Unexpected Pod or privilege change |
| 3 | Suspicious API activity |
| 4 | Network anomaly |
| 5 | Scope and containment decision |
| 6 | Remediation and validation |
| 7 | Incident report |

## Safety

Use synthetic scenarios and a disposable cluster. Do not access systems or accounts outside your authorization. Avoid deleting evidence or restarting workloads before recording state. For real incidents, follow organizational incident response procedures and preserve logs.

## Day 1 — Triage

Record alert time, affected cluster/namespace/workload, source identity, observed action, impact hypothesis, and known-good baseline. Capture read-only evidence: Pod/Deployment state, events, audit records, relevant logs, image digest, service account, and recent changes. Protect sensitive data.

## Day 2 — Unexpected privilege

Scenario: a Pod unexpectedly runs privileged or mounts a host path. Compare live Pod spec with approved manifest, Deployment/owner, admission events, RBAC actor, and audit history. Identify whether the Pod is managed and what controller would recreate it.

## Day 3 — Suspicious API identity

Scenario: an unexpected identity lists Secrets or creates a RoleBinding. Trace subject, binding, role rules, namespace/cluster scope, and audit event. Use read-only queries; do not test credentials that are not yours.

## Day 4 — Network anomaly

Scenario: an app connects to an unexpected peer. Check DNS, Service, EndpointSlice, NetworkPolicy, workload labels, and known egress paths. Distinguish observation from attribution; an IP alone does not establish actor identity.

## Day 5 — Containment plan

Before containment, assess availability and evidence impact. Possible actions include removing a bad binding, isolating a workload with verified policy, rotating a compromised credential, or scaling/pausing a controller—but each can disrupt service. Define approver, owner, rollback, and verification.

## Day 6 — Repair and verify

In a lab, remove only the deliberately created excessive permission or unsafe manifest. Verify the unauthorized action is denied and legitimate operation still works. Confirm controllers do not recreate the weakness.

## Day 7 — Incident report

Write timeline, evidence, impact, root cause (or unknowns), containment, remediation, validation, and follow-up actions. Never claim certainty unsupported by evidence.

## Check yourself

1. Why preserve state before remediation?
2. Why check the owning controller?
3. What proves a repair worked?

**Answers:** It preserves evidence and timeline. Controllers may recreate modified Pods. Negative test plus legitimate function and persistent corrected desired state.

## References

- [Kubernetes auditing](https://kubernetes.io/docs/tasks/debug/debug-cluster/audit/)
- [Security incident response guidance](https://kubernetes.io/docs/concepts/security/)
