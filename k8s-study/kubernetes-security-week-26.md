# Kubernetes Security Study Guide — Week 26: Least-Privilege RBAC and Service Accounts

**Audience:** Kubernetes learner · **Time:** 1 hour/day · **Plan:** Month 7, Week 2

## Goal

Grant a workload only the API permissions it needs and verify both allowed and denied actions.

| Day | Focus |
|---|---|
| 1 | Authentication, authorization, and RBAC |
| 2 | Role and RoleBinding |
| 3 | ServiceAccount identity |
| 4 | `kubectl auth can-i` verification |
| 5 | Reduce unnecessary API credentials |
| 6 | Diagnose an authorization denial |
| 7 | Review and cleanup |

## Lab safety and setup

Use a disposable kind cluster `week26`, namespace `week26`; create only if absent and confirm context `kind-week26`. Never test broad permissions on a shared cluster. Do not bind `cluster-admin` for convenience.

```bash
kind get clusters
kubectl config current-context
mkdir -p ~/k8s-study/week26
cd ~/k8s-study/week26
kubectl create namespace week26
```

## Day 1 — RBAC model

Kubernetes authorization checks an authenticated identity against permissions. A **Role** grants verbs on resources within one namespace; a **RoleBinding** grants that Role to users, groups, or ServiceAccounts in its namespace. ClusterRole and ClusterRoleBinding can grant broader cluster-level access.

## Day 2 — Create minimal permissions

Create `reader.yaml`:

```yaml
apiVersion: v1
kind: ServiceAccount
metadata:
  name: pod-reader
  namespace: week26
---
apiVersion: rbac.authorization.k8s.io/v1
kind: Role
metadata:
  name: pod-reader
  namespace: week26
rules:
  - apiGroups: [""]
    resources: ["pods"]
    verbs: ["get", "list", "watch"]
---
apiVersion: rbac.authorization.k8s.io/v1
kind: RoleBinding
metadata:
  name: pod-reader
  namespace: week26
subjects:
  - kind: ServiceAccount
    name: pod-reader
    namespace: week26
roleRef:
  apiGroup: rbac.authorization.k8s.io
  kind: Role
  name: pod-reader
```

Apply only in the lab context: `kubectl apply -f reader.yaml`.

## Day 3 — Attach identity to a Pod

Study this Pod field:

```yaml
spec:
  serviceAccountName: pod-reader
  automountServiceAccountToken: false
```

If the application does not call the Kubernetes API, disabling token automount reduces unnecessary credentials. If it does need API access, grant only required verbs/resources and consider projected, short-lived tokens. Do not copy tokens into files or logs.

## Day 4 — Test authorization

```bash
kubectl auth can-i list pods --as=system:serviceaccount:week26:pod-reader -n week26
kubectl auth can-i delete pods --as=system:serviceaccount:week26:pod-reader -n week26
kubectl auth can-i list secrets --as=system:serviceaccount:week26:pod-reader -n week26
```

Expected: list Pods allowed; delete Pods and list Secrets denied, assuming your own identity has impersonation permission. `can-i` tests authorization, not whether a Pod possesses a token.

## Day 5 — Audit permission scope

Inspect roles and bindings in the namespace:

```bash
kubectl -n week26 get role,rolebinding,serviceaccount
kubectl -n week26 describe role pod-reader
kubectl -n week26 describe rolebinding pod-reader
```

Look for wildcard verbs/resources and unnecessary Secret access. Prefer resourceNames constraints only when they correctly support the needed verbs.

## Day 6 — Authorization denial

Use `kubectl auth can-i` to test a denied action, then determine whether the workload truly needs it. If it does, add only the specific resource and verb in the Role and retest the prohibited actions. Never solve a denial by granting `cluster-admin`.

## Day 7 — Review and cleanup

Explain Role vs ClusterRole, RoleBinding vs ClusterRoleBinding, and identity vs authorization. Check context and remove only namespace `week26`.

## Check yourself

1. What does a RoleBinding do?
2. Why might a Pod set `automountServiceAccountToken: false`?
3. What does `can-i` not prove?

**Answers:** Associates a subject with a Role/ClusterRole. It avoids unnecessary API credentials. It does not prove the application has a token or that network/API calls succeed.

## References

- [RBAC authorization](https://kubernetes.io/docs/reference/access-authn-authz/rbac/)
- [ServiceAccounts](https://kubernetes.io/docs/concepts/security/service-accounts/)
- [Authorization overview](https://kubernetes.io/docs/reference/access-authn-authz/authorization/)
