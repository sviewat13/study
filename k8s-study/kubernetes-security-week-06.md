# Kubernetes Study Guide — Week 6: Deployments, Replicas, Updates, and Rollbacks

**Audience:** Kubernetes beginner · **Time:** 1 hour/day · **Plan:** Month 2, Week 2

## Goal and daily outcomes

Learn to manage application Pods declaratively with Deployments, scale replicas, update an image, and recover from a bad rollout.

| Day | Focus |
|---|---|
| 1 | Why use a Deployment |
| 2 | Create a Deployment and inspect ReplicaSets |
| 3 | Scale replicas |
| 4 | Perform a rolling update |
| 5 | Roll back a revision |
| 6 | Diagnose rollout status |
| 7 | Review challenge |

## Lab setup

Use Linux, `kubectl`, Docker, and kind. Check `kind get clusters` and `kubectl config current-context`; if `week06` is absent, create it with `kind create cluster --name week06`. Continue only in context `kind-week06`; otherwise stop and inspect contexts. Create the namespace and workspace:

```bash
mkdir -p ~/k8s-study/week06
cd ~/k8s-study/week06
kubectl config current-context
kubectl create namespace week06
```

Continue only when the context is `kind-week06`.

Use `-n week06` on every lab command. Do not change or delete resources in another context.

## Core concepts

A **Deployment** declares the desired number of interchangeable Pod replicas and manages a ReplicaSet to create/replace them. The controller reconciles actual state toward the requested state. A **rolling update** replaces Pods gradually according to the update strategy. A **rollback** returns the Pod template to an earlier recorded revision.

Use stable labels to connect a Deployment’s selector to its Pod template. These labels must match. A Deployment manages Pods; do not edit its generated Pods directly because the controller can replace them.

## Day 1 — Write a Deployment

Create `web.yaml`:

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: web
  namespace: week06
spec:
  replicas: 2
  selector:
    matchLabels:
      app: week06-web
  template:
    metadata:
      labels:
        app: week06-web
    spec:
      containers:
        - name: nginx
          image: nginx:stable-alpine
          ports:
            - containerPort: 80
```

The selector and Pod template labels must match. A selector identifies which Pods the Deployment manages; it is not a network endpoint.

## Day 2 — Apply and inspect

```bash
kubectl config current-context
kubectl apply -f web.yaml
kubectl -n week06 rollout status deployment/web --timeout=120s
kubectl -n week06 get deployments,replicasets,pods -o wide
kubectl -n week06 describe deployment web
```

Expect two ready replicas. ReplicaSet names are generated and may change. `rollout status` waits for the Deployment’s desired replicas to become available.

## Day 3 — Scale replicas

```bash
kubectl -n week06 scale deployment/web --replicas=3
kubectl -n week06 get deployment web
kubectl -n week06 get pods -l app=week06-web
```

The Deployment’s declared replica count is now three. This imperative change is useful for learning; durable configuration should also be reflected in the manifest to avoid later applying the old value.

## Day 4 — Update the Pod template

Update the image:

```bash
kubectl -n week06 set image deployment/web nginx=nginx:1.27-alpine
kubectl -n week06 rollout status deployment/web --timeout=180s
kubectl -n week06 get pods -l app=week06-web
kubectl -n week06 rollout history deployment/web
```

The precise image availability depends on registry access. An update changes the Pod template and typically creates a new ReplicaSet. A successful rollout means the Deployment observed the updated replicas as available; still verify the image field and app behavior.

## Day 5 — Roll back

```bash
kubectl -n week06 rollout history deployment/web
kubectl -n week06 rollout undo deployment/web
kubectl -n week06 rollout status deployment/web --timeout=180s
kubectl -n week06 get deployment web -o jsonpath='{.spec.template.spec.containers[0].image}{"\n"}'
```

Rollback restores a previous Deployment revision. It does not undo external side effects such as database changes.

## Day 6 — Examine a failed rollout

Set a deliberately invalid image and inspect promptly:

```bash
kubectl -n week06 set image deployment/web nginx=example.invalid/week06:missing
kubectl -n week06 rollout status deployment/web --timeout=60s
kubectl -n week06 get pods
kubectl -n week06 describe deployment web
kubectl -n week06 rollout undo deployment/web
kubectl -n week06 rollout status deployment/web --timeout=180s
```

The rollout should fail to make the desired Pods available. Use Pod events to find the image-pull error, then undo the change. Avoid leaving the practice Deployment in a broken state.

## Day 7 — Challenge and cleanup

Create a Deployment with two replicas, scale to three, update its image, inspect rollout history, and roll back. Confirm context and delete only the practice namespace:

```bash
kubectl config current-context
kubectl delete namespace week06
```

Optionally remove only your verified disposable cluster with `kind delete cluster --name week06`.

## Check yourself

1. What does a Deployment control?
2. Why should you change a Deployment rather than edit one of its Pods?
3. What does a rollback restore, and what does it not reverse?

**Answers:** It manages desired replicas through ReplicaSets. Pods are replaceable and controller-managed. Rollback restores a Pod template revision, not external data or side effects.

## Quick troubleshooting

| Symptom | Inspect |
|---|---|
| No Pods created | Deployment events, selector/template labels |
| `ImagePullBackOff` | Pod events and image reference |
| Rollout does not complete | `rollout status`, Deployment conditions, Pod readiness |
| Selector mismatch | `spec.selector.matchLabels` versus template labels |
| Wrong version after rollback | `rollout history` and live Pod template image |

## References

- [Deployments](https://kubernetes.io/docs/concepts/workloads/controllers/deployment/)
- [Rolling updates](https://kubernetes.io/docs/tutorials/kubernetes-basics/update/update-intro/)
- [kubectl rollout](https://kubernetes.io/docs/reference/kubectl/generated/kubectl_rollout/)
