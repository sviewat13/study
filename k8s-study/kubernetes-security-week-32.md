# Kubernetes Security Study Guide — Week 32: Isolation and Pod-to-Pod Encryption

**Audience:** Kubernetes security learner · **Time:** 1 hour/day · **Plan:** Month 8, Week 4

## Goal

Compare Kubernetes workload isolation mechanisms and understand what is required to encrypt traffic between Pods.

| Day | Focus |
|---|---|
| 1 | Namespace and node isolation limits |
| 2 | Pod security and network segmentation |
| 3 | Runtime isolation choices |
| 4 | Encryption in transit |
| 5 | Service mesh/mTLS concepts |
| 6 | Verify claims and trust boundaries |
| 7 | Review |

## Setup and safety

Use a disposable environment. Namespaces alone do not provide complete isolation. Runtime classes, alternate runtimes, service meshes, and CNI features may require cluster-wide installation; do not install or change them on shared clusters.

## Day 1 — Isolation layers

Map namespace RBAC, Pod Security Admission, NetworkPolicy, node placement, kernel/container runtime boundary, and storage boundaries. Identify which control is preventative, which is detective, and which depends on the platform.

## Day 2 — Workload segmentation

Design separate namespaces and service identities for frontend/backend. Specify required network flows and least-privilege RBAC. Use labels that are controlled by trusted deployment processes; labels are not a secret or identity mechanism by themselves.

## Day 3 — Runtime isolation

Standard containers share the host kernel. Stronger isolation may use sandboxed runtimes or dedicated nodes, depending on platform support. Compare threat model, compatibility, operational complexity, and performance. RuntimeClass selects a configured runtime; it does not install one.

## Day 4 — Pod-to-Pod encryption

NetworkPolicy controls which traffic is allowed; it does not encrypt traffic. Encryption may be provided by application TLS, a service mesh, or a CNI/network layer. Identify encryption endpoints, certificate identity, key rotation, plaintext segments, and failure behavior.

## Day 5 — mTLS concepts

Mutual TLS authenticates both peers and encrypts the connection when configured and validated correctly. Determine how identities are issued, rotated, authorized, and revoked. A “mesh enabled” label is not evidence every flow is encrypted.

## Day 6 — Validation matrix

For each flow, record source/destination identity, policy decision, encryption mechanism, certificate validation, test evidence, and expected failure when identity is wrong. Validate both allowed and denied paths in an isolated lab.

## Day 7 — Review

Explain the difference between network segmentation and encryption. State which controls require CNI, runtime, or mesh support and how to prove their operation.

## Check yourself

1. Does NetworkPolicy encrypt traffic?
2. Does RuntimeClass create an isolated runtime automatically?
3. What evidence demonstrates mTLS?

**Answers:** No. No; runtime must be installed/configured. Verified identities/certificates, successful authorized flow, and denial on an invalid peer.

## References

- [Network Policies](https://kubernetes.io/docs/concepts/services-networking/network-policies/)
- [RuntimeClass](https://kubernetes.io/docs/concepts/containers/runtime-class/)
- [Kubernetes security checklist](https://kubernetes.io/docs/concepts/security/security-checklist/)
