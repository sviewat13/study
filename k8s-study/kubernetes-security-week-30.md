# Kubernetes Security Study Guide — Week 30: Secrets, Non-Root, Read-Only Filesystems, and Capabilities

**Audience:** Kubernetes security learner · **Time:** 1 hour/day · **Plan:** Month 8, Week 2

## Goal

Harden a workload by minimizing credentials and Linux privileges, then verify the resulting configuration and application behavior.

| Day | Focus |
|---|---|
| 1 | Secret risks and handling |
| 2 | Non-root identity |
| 3 | Read-only root filesystem |
| 4 | Linux capabilities |
| 5 | Combine hardening controls |
| 6 | Validate failure modes safely |
| 7 | Review and cleanup |

## Setup and safety

Use disposable cluster `week30`, namespace `week30`, and verify context `kind-week30`. Use only dummy credentials. Secret base64 encoding is not encryption; do not display or commit Secret values. Test application write paths before making filesystems read-only.

## Day 1 — Secret hygiene

Use a Secret only for data intended to be secret; restrict access with RBAC, enable encryption at rest where supported, rotate values, and avoid command-line/history leakage. Prefer a secret-management integration approved for your environment for production.

Create a harmless lab secret:

```bash
kubectl -n week30 create secret generic demo --from-literal=token=not-a-real-secret
kubectl -n week30 describe secret demo
```

Do not retrieve decoded contents for this exercise.

## Day 2 — Non-root

Add to a Pod:

```yaml
securityContext:
  runAsNonRoot: true
  runAsUser: 10001
  runAsGroup: 10001
```

Use an image that supports this UID. Verify the effective identity with an appropriate image utility or process inspection; a manifest setting alone is not runtime proof.

## Day 3 — Read-only root filesystem

Example container setting:

```yaml
securityContext:
  readOnlyRootFilesystem: true
```

Applications may still need writable temporary/cache paths. Mount explicitly scoped `emptyDir` volumes at those locations after identifying requirements. Do not mount broad host paths to compensate.

## Day 4 — Linux capabilities

Capabilities divide some root privileges into smaller units. Drop capabilities by default and add only a documented requirement:

```yaml
securityContext:
  allowPrivilegeEscalation: false
  capabilities:
    drop: ["ALL"]
```

Do not add `privileged: true` or `CAP_SYS_ADMIN` to bypass errors.

## Day 5 — Combined manifest

Create a disposable Pod combining non-root, no privilege escalation, dropped capabilities, RuntimeDefault seccomp, and read-only root filesystem. Select a compatible non-root image and add only the writable temporary mounts it needs. Apply, inspect the Pod, and test the app’s normal function.

## Day 6 — Failure validation

If the application fails, inspect events and logs, then identify the exact write path or permission requirement. Revert one control at a time in the disposable lab and document the smallest exception. Do not weaken unrelated controls.

## Day 7 — Review and cleanup

Document each control, risk reduced, runtime evidence, and exceptions. Verify context and remove namespace `week30`.

## Check yourself

1. Is base64 encoding encryption?
2. Why can read-only filesystems break an app?
3. Why drop unnecessary capabilities?

**Answers:** No. Apps may write to root filesystem paths. Fewer privileges reduce impact if compromised.

## References

- [Secrets](https://kubernetes.io/docs/concepts/configuration/secret/)
- [Security context](https://kubernetes.io/docs/tasks/configure-pod-container/security-context/)
- [Linux kernel security constraints](https://kubernetes.io/docs/concepts/security/linux-kernel-security-constraints/)
