# Kubernetes Study Guide — Week 5: Pods, Namespaces, Labels, and Selectors

**Audience:** Kubernetes beginner · **Time:** 1 hour/day · **Plan:** Month 2, Week 1

## Goal and daily outcomes

By the end of the week, create and inspect Pods, isolate resources in a namespace, and use labels and selectors to find related objects.

| Day | Focus |
|---|---|
| 1 | Pod anatomy and lifecycle |
| 2 | Create and inspect a Pod |
| 3 | Namespaces and resource scope |
| 4 | Labels and selectors |
| 5 | Pod logs, exec, and events |
| 6 | Diagnose a deliberately invalid Pod |
| 7 | Review challenge |

## Lab setup

Use a Linux terminal, Docker, `kubectl`, and a disposable kind cluster. Check before creating or changing anything:

```bash
kind get clusters
kubectl config current-context
```

If `week05` is not listed, create it with `kind create cluster --name week05`. Continue only when the active context is `kind-week05`; if not, stop and inspect contexts. Create a workspace and namespace:

```bash
mkdir -p ~/k8s-study/week05
cd ~/k8s-study/week05
kubectl config current-context
kubectl create namespace week05
```

Continue only if the current context is `kind-week05`. Commands below specify the namespace explicitly to avoid changing your kubeconfig defaults.

## Core concepts

A **Pod** is Kubernetes’ smallest deployable unit. It contains one or more closely coupled containers that share a network identity and can share volumes. Most application Pods contain one container. Containers in a Pod are placed and scheduled together; a Pod is not a general-purpose VM.

A Pod’s lifecycle is managed by Kubernetes. `Pending` can include time waiting for scheduling or image download; `Running` means the containers have started, not necessarily that the app is healthy. Pods are replaceable objects. In later weeks, use a Deployment rather than managing replicated application Pods by hand.

A **namespace** provides a scope for namespaced objects and helps organize a cluster. It is not, by itself, a strong security boundary. **Labels** are key/value metadata. **Selectors** match labels and are used by commands and controllers to find objects.

## Day 1 — Read a Pod manifest

Create `pod.yaml`:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: web
  namespace: week05
  labels:
    app: week05
    tier: frontend
spec:
  containers:
    - name: nginx
      image: nginx:stable-alpine
      ports:
        - containerPort: 80
```

Identify `metadata`, the labels mapping, the `containers` sequence, and the declared port. `containerPort` documents the container port; it does not expose the Pod externally.

## Day 2 — Create and inspect a Pod

```bash
kubectl config current-context
kubectl apply -f pod.yaml
kubectl -n week05 get pods
kubectl -n week05 get pod web -o wide
kubectl -n week05 describe pod web
kubectl -n week05 wait --for=condition=Ready pod/web --timeout=120s
```

Use `get` for a concise summary and `describe` for details and events. The wait command succeeds only once the Pod becomes Ready or times out.

## Day 3 — Namespaces

```bash
kubectl get namespaces
kubectl get pods -n week05
kubectl get pods -A
kubectl get pod web -n week05 -o yaml
```

The manifest’s Pod is namespaced. `-n week05` selects the namespace for a command; `-A` lists across namespaces. Namespaced resource names need only be unique within their namespace.

## Day 4 — Labels and selectors

```bash
kubectl -n week05 get pods --show-labels
kubectl -n week05 get pods -l app=week05
kubectl -n week05 get pods -l 'tier in (frontend,backend)'
kubectl -n week05 label pod web purpose=practice
kubectl -n week05 get pods -l purpose=practice --show-labels
```

Selectors can match exact labels or use set-based expressions. Label keys/values are metadata, not access-control rules; do not put secrets in labels.

## Day 5 — Logs, exec, and events

```bash
kubectl -n week05 logs pod/web
kubectl -n week05 exec pod/web -- nginx -v
kubectl -n week05 get events --sort-by=.metadata.creationTimestamp
```

`logs` reads container output. `exec` starts a process in a running container; use it for targeted inspection, not as a substitute for logs or a persistent management method. If a Pod has multiple containers, specify one with `-c`.

## Day 6 — Troubleshoot safely

Create `bad-pod.yaml` with an intentionally nonexistent image:

```bash
cat > bad-pod.yaml <<'EOF'
apiVersion: v1
kind: Pod
metadata:
  name: web-broken
  namespace: week05
spec:
  containers:
    - name: nginx
      image: example.invalid/week05:missing
EOF
kubectl apply -f bad-pod.yaml
kubectl -n week05 get pods
kubectl -n week05 describe pod web-broken
```

Observe image-pull status and events; do not wait indefinitely. Remove only the deliberately broken Pod:

```bash
kubectl -n week05 delete pod web-broken
```

Typical causes to distinguish: invalid manifest, scheduling delay, image-pull failure, and container crash. `describe` events provide evidence.

## Day 7 — Challenge and cleanup

Without copying the steps above, create a labeled Pod, wait for Ready, list it by label, inspect its logs, and explain its namespace and lifecycle. Then verify the context and remove only the lab namespace:

```bash
kubectl config current-context
kubectl delete namespace week05
```

Optionally delete the disposable cluster only after confirming its exact name and that it contains nothing needed: `kind delete cluster --name week05`.

## Check yourself

1. What does a Pod provide to its containers?
2. Does `Running` guarantee that the application is healthy?
3. What do labels and selectors do?
4. Is a namespace alone a security boundary?

**Answers:** Pods group co-scheduled containers with shared network identity and possible shared storage. `Running` is not equivalent to application health. Labels identify; selectors match. Namespaces organize and scope names, but need policy/RBAC for isolation.

## Quick troubleshooting

| Symptom | Inspect |
|---|---|
| `Pending` | `kubectl describe pod web` and events |
| `ImagePullBackOff` | Image spelling, registry access, Pod events |
| No matches for a selector | `--show-labels`; compare exact key/value |
| Pod not found | Context, namespace, and exact name |
| `kubectl` targets an unexpected cluster | Stop; inspect `kubectl config current-context` |

## References

- [Pods](https://kubernetes.io/docs/concepts/workloads/pods/)
- [Namespaces](https://kubernetes.io/docs/concepts/overview/working-with-objects/namespaces/)
- [Labels and selectors](https://kubernetes.io/docs/concepts/overview/working-with-objects/labels/)
- [kubectl cheat sheet](https://kubernetes.io/docs/reference/kubectl/cheatsheet/)
