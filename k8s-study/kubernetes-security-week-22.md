# Kubernetes Study Guide — Week 22: Timed Mixed Administration Labs

**Audience:** Kubernetes administrator candidate · **Time:** 1 hour/day · **Plan:** Month 6, Week 2

## Goal

Complete mixed CKA-style tasks under a timer while protecting correctness, verification, and safe context selection.

| Day | Timed practice block |
|---|---|
| 1 | Workload creation and configuration |
| 2 | Scaling, rollout, and rollback |
| 3 | Services, DNS, and connectivity |
| 4 | Storage and scheduling |
| 5 | Cluster administration and access |
| 6 | Mixed troubleshooting |
| 7 | Review errors and repeat the slowest task |

## Rules for this week

Use a disposable cluster/VM. Set a 30-minute task timer and reserve remaining time to verify and record. Use only allowed documentation and tools for your personal practice; confirm actual exam reference rules on the official exam page before the exam. Start each session with `kubectl config current-context`. Never run destructive commands on an unfamiliar context.

## Daily task cards

For each task, write the target state, perform it, verify it, and clean up only lab-created resources:

1. Create a namespaced Deployment with two replicas, labels, resource requests, and a readiness probe.
2. Scale a Deployment, update its image, check rollout status/history, then roll back.
3. Create a ClusterIP Service, check selector/endpoints, and test with a temporary client or port-forward.
4. Create a PVC only if the disposable cluster has a suitable StorageClass; otherwise explain the binding failure from evidence. Add a node selector only after inspecting node labels.
5. Practice a scoped Role/RoleBinding and `kubectl auth can-i`; inspect kubeconfig context without revealing credential data.
6. Diagnose a provided Pending or crashing Pod using `describe`, events, logs, and node state.
7. Repeat the task with the lowest accuracy or slowest verified completion.

## Scoring yourself

Score each task: 0 = not completed; 1 = completed with major hint; 2 = independent but not fully verified; 3 = independent and verified. Record time and exact failure. Do not reward speed if the final resource is wrong.

## Check yourself

1. What should you do before applying or deleting resources?
2. Why is verification part of the task?
3. When should you stop and read rather than continue guessing?

**Answers:** Confirm context and target namespace. It proves the requested state was achieved. Stop when evidence contradicts assumptions or a command could damage data/availability.

## References

- [CKA curriculum](https://training.linuxfoundation.org/certification/certified-kubernetes-administrator-cka/)
- [kubectl cheat sheet](https://kubernetes.io/docs/reference/kubectl/cheatsheet/)
