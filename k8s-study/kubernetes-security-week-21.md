# Kubernetes Study Guide — Week 21: CKA Curriculum Review and Gap Analysis

**Audience:** Kubernetes administrator candidate · **Time:** 1 hour/day · **Plan:** Month 6, Week 1

## Goal

Use the current official CKA curriculum as a checklist, identify gaps, and build a focused practice plan. Exam objectives can change; use the current curriculum and exam FAQ, not old percentage breakdowns.

| Day | One-hour task |
|---|---|
| 1 | Review current CKA requirements and curriculum |
| 2 | Inventory workload and scheduling skills |
| 3 | Inventory networking and storage skills |
| 4 | Inventory cluster administration skills |
| 5 | Inventory troubleshooting and configuration skills |
| 6 | Revisit the two weakest areas |
| 7 | Write a prioritized gap plan |

## Setup and safety

Use the lab environments established in earlier weeks. Use a disposable kind/minikube cluster for API-object practice and disposable Linux VMs for node, kubeadm, etcd, and host tasks. Never practice destructive administration against a shared or production cluster. Record environment limitations rather than changing shared infrastructure.

## Day 1 — Curriculum map

Read the current [CKA certification curriculum](https://training.linuxfoundation.org/certification/certified-kubernetes-administrator-cka/) and [exam FAQ](https://docs.linuxfoundation.org/tc-docs/certification/faq-cka-ckad-cks). Make a list of objectives under each current domain. For each, mark:

- **Green:** perform and verify without notes.
- **Yellow:** understand, but need a reference or extra time.
- **Red:** cannot yet complete or explain.

Do not assume the exam format, allowed resources, or time limits remain unchanged; recheck the official pages before booking.

## Days 2–5 — Evidence-based self-assessment

Choose tasks from the official objective list and attempt them in a clean disposable lab without a walkthrough. Suggested areas:

- **Day 2:** Pods, Deployments, configuration, scheduling, and resources.
- **Day 3:** Services, DNS, ingress/networking, storage, and policies.
- **Day 4:** Cluster maintenance, versions, certificates, kubeconfig, RBAC, and etcd concepts.
- **Day 5:** Troubleshooting Pods, nodes, control-plane components, networking, and storage.

For every attempt, record: task, start/end time, result, verification command, and error or missing knowledge. Avoid treating “I watched a lesson” as evidence of proficiency.

## Day 6 — Target the weakest skills

Pick two red/yellow objectives. Repeat a focused lab, then repeat it from a clean state without notes. Confirm the result, not merely command success.

## Day 7 — Build your gap plan

Rank gaps by: safety/importance, frequency in the current curriculum, and how often you failed. Schedule Weeks 22–24 around those gaps. Keep an error log with concise fixes and verification steps.

## Check yourself

1. What evidence shows that you can perform an objective?
2. Why recheck official exam information?
3. What should a gap note contain?

**Answers:** Successful independent completion and verification. Curricula and exam rules can change. Record the objective, failure evidence, root cause, fix, and a repeat date.

## References

- [CKA certification](https://training.linuxfoundation.org/certification/certified-kubernetes-administrator-cka/)
- [CKA/CKAD/CKS FAQ](https://docs.linuxfoundation.org/tc-docs/certification/faq-cka-ckad-cks)
