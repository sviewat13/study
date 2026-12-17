# Kubernetes Security Study Guide — Week 35: Timed Security Labs and CKS Mock

**Audience:** CKS candidate · **Time:** 1 hour/day · **Plan:** Month 9, Week 3

## Goal

Practice switching between security objectives under time pressure, complete a mock, and analyze errors with a repeatable method.

| Day | Focus |
|---|---|
| 1 | Review current CKS curriculum |
| 2 | Timed workload hardening |
| 3 | Timed RBAC and network controls |
| 4 | Timed supply-chain and runtime checks |
| 5 | Mock exam block |
| 6 | Score and repair misses |
| 7 | Reattempt weak tasks |

## Safety and exam rules

Pass CKA before attempting CKS. Recheck the current [CKS curriculum](https://training.linuxfoundation.org/certification/certified-kubernetes-security-specialist/) and official exam FAQ; objectives, format, and allowed resources can change. Use an authorized simulator or disposable cluster. Do not scan or attack targets outside the mock environment.

## Daily timed format

Set 20–30 minutes per task and reserve time for verification. Before changes, identify context, namespace, scope, and rollback. Verify both the intended restriction and required application function.

Suggested task mix:

- Harden a Pod: non-root, seccomp, dropped capabilities, read-only root filesystem.
- Create least-privilege RBAC and prove an allowed and denied verb.
- Restrict workload traffic and confirm CNI enforcement.
- Identify image digest and assess scan/SBOM/signature evidence.
- Inspect audit/runtime evidence and produce a concise finding.

## Mock analysis

Classify misses as security concept, YAML, RBAC scope, context error, tool syntax, verification gap, or time management. Record the smallest correct fix and a negative test proving the control. A secure manifest that prevents the application from starting is not a complete solution.

## Readiness check

Use the official objective list and ask whether you can complete common tasks independently, under time, with validation. If not, schedule targeted practice rather than treating a mock score as a guarantee.

## Check yourself

1. Why test both allowed and denied behavior?
2. Why verify the app after hardening?
3. Where do you confirm current CKS rules?

**Answers:** To validate boundary behavior. Controls can break functionality. Official certification curriculum and FAQ.

## References

- [CKS certification](https://training.linuxfoundation.org/certification/certified-kubernetes-security-specialist/)
- [Certification FAQ](https://docs.linuxfoundation.org/tc-docs/certification/faq-cka-ckad-cks)
