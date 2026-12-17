# Kubernetes Security Study Guide — Week 29: Pod Security Standards and Admission

**Audience:** Kubernetes security learner · **Time:** 1 hour/day · **Plan:** Month 8, Week 1

## Goal

Apply Pod Security Standards (PSS) to a namespace, understand admission behavior, and distinguish policy enforcement from workload runtime behavior.

| Day | Focus |
|---|---|
| 1 | Admission and PSS levels |
| 2 | Audit, warn, and enforce modes |
| 3 | Test a restricted workload |
| 4 | Diagnose a rejected Pod |
| 5 | Admission webhooks and policy engines |
| 6 | Policy rollout plan |
| 7 | Review and cleanup |

## Setup and safety

Use a disposable cluster `week29`; verify the current context before creating namespace `week29`. Pod Security Admission is built into supported Kubernetes releases, but behavior depends on version and cluster policy. Do not modify cluster-wide admission configuration on a shared cluster.

```bash
kind get clusters
kubectl config current-context
kubectl create namespace week29
```

Continue only in context `kind-week29`.

## Day 1 — PSS levels

PSS defines **Privileged**, **Baseline**, and **Restricted** profiles with increasing restrictions. Privileged allows broad behavior; Baseline blocks known privilege escalations; Restricted applies stronger hardening. PSS is enforced at namespace scope through Pod Security Admission labels.

## Day 2 — Namespace modes

Namespaces can label separate modes and versions:

- `pod-security.kubernetes.io/enforce`: reject violating Pods.
- `.../audit`: record violations in audit events/logs.
- `.../warn`: return warnings to clients.

Use the Kubernetes version-specific PSS profile version, not a copied old version. For a lab namespace:

```bash
kubectl label namespace week29 pod-security.kubernetes.io/warn=restricted --overwrite
kubectl label namespace week29 pod-security.kubernetes.io/audit=restricted --overwrite
```

Start with warn/audit before enforce in real rollouts.

## Day 3 — Restricted Pod example

Study a hardened Pod pattern:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: hardened
  namespace: week29
spec:
  securityContext:
    seccompProfile:
      type: RuntimeDefault
  containers:
    - name: app
      image: nginxinc/nginx-unprivileged:stable-alpine
      securityContext:
        allowPrivilegeEscalation: false
        capabilities:
          drop: ["ALL"]
        runAsNonRoot: true
        seccompProfile:
          type: RuntimeDefault
```

Review actual PSS requirements and image behavior before applying. A Pod may need explicit resource limits and read-only filesystem options depending on profile/version and app.

## Day 4 — Enforcement and feedback

Label the disposable namespace to enforce the selected PSS level, then attempt a deliberately noncompliant Pod in the lab. Inspect the admission rejection. Restore labels or workload only in the lab. Admission rejection occurs before the Pod is stored; it will not appear as a running Pod.

## Day 5 — Other admission controls

Admission controllers validate or mutate API requests. Webhooks and policy engines can enforce rules beyond PSS but add dependencies and failure modes. Review webhook scope, timeout/failure policy, RBAC, version compatibility, and how to recover from a webhook outage before adoption.

## Day 6 — Rollout plan

Inventory current Pod specs, use warn/audit to identify violations, group exceptions by owner, fix workloads, then enforce progressively. Define emergency and rollback procedures. Do not disable all admission controls as a shortcut.

## Day 7 — Review and cleanup

Explain the PSS levels and namespace modes. Verify context and remove only namespace `week29`.

## Check yourself

1. What is the difference between warn and enforce?
2. At what stage is a rejected Pod blocked?
3. Why roll out enforcement gradually?

**Answers:** Warn reports but permits; enforce rejects. Admission rejects the API request before persistence. Gradual rollout reveals incompatible workloads and reduces outages.

## References

- [Pod Security Standards](https://kubernetes.io/docs/concepts/security/pod-security-standards/)
- [Pod Security Admission](https://kubernetes.io/docs/concepts/security/pod-security-admission/)
- [Admission controllers](https://kubernetes.io/docs/reference/access-authn-authz/admission-controllers/)
