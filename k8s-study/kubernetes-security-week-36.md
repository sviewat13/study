# Kubernetes Security Study Guide — Week 36: CKS Weak Areas and Readiness Decision

**Audience:** CKS candidate · **Time:** 1 hour/day · **Plan:** Month 9, Week 4

## Goal

Target remaining weaknesses, take a second mock or focused assessment, and decide whether to attempt CKS or extend preparation.

| Day | Focus |
|---|---|
| 1 | Recheck official objectives and prerequisites |
| 2 | Review mock error log |
| 3 | Repeat highest-risk weak topic |
| 4 | Repeat second weak topic |
| 5 | Timed mixed security assessment |
| 6 | Readiness and logistics |
| 7 | Rest, light review, or continue preparation |

## Day 1 — Confirm prerequisites and curriculum

CKS requires passing CKA. Verify your credential status and check the current official CKS curriculum and FAQ for exam environment, allowed resources, duration, and registration rules. Do not rely on old notes for exam policy.

## Day 2 — Review the error log

Group mock misses by root cause: context selection, RBAC, Linux hardening, networking, image trust, or verification. Choose two recurring gaps rather than trying to study everything again.

## Day 3 — Repeat the highest-risk weak topic

For the first gap, write: expected control, current behavior, evidence, minimum change, positive test, negative test, and rollback. Repeat the task from a clean lab without a walkthrough.

## Day 4 — Repeat the second weak topic

Apply the same process to the second gap. Prioritize skills that affect multiple objectives, such as context safety, Linux permissions, RBAC, or NetworkPolicy reasoning.

## Day 5 — Timed assessment

Complete a mixed set using official curriculum domains. Keep a timer, verify every result, and record any unsupported environment assumptions. Do not equate command completion with security validation.

## Day 6 — Decision

Attempt CKS only if you meet the prerequisite and can consistently complete representative tasks under time constraints, verify permitted and denied behavior, and troubleshoot without step-by-step guidance. Otherwise, defer and use another targeted study block.

## Day 7 — Next steps

If ready, follow official exam instructions. If deferring, choose the two weakest objectives and schedule focused repetitions. After the exam, regardless of outcome, record lessons learned without retaining protected exam content.

## Check yourself

1. Is CKA required before CKS?
2. What is better evidence than a single mock score?
3. What should a security-control test include?

**Answers:** Yes. Repeated independent performance and verification. Both an allowed and denied/blocked case, plus application-function validation.

## References

- [CKS certification](https://training.linuxfoundation.org/certification/certified-kubernetes-security-specialist/)
- [CKA/CKAD/CKS FAQ](https://docs.linuxfoundation.org/tc-docs/certification/faq-cka-ckad-cks)
