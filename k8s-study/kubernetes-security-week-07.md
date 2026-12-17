# Kubernetes Study Guide — Week 7: Services, DNS, and Application Connectivity

**Audience:** Kubernetes beginner · **Time:** 1 hour/day · **Plan:** Month 2, Week 3

## Goal and daily outcomes

Give a changing set of Pods a stable in-cluster address with a Service, then test connectivity and troubleshoot selectors and ports.

| Day | Focus |
|---|---|
| 1 | Service purpose and types |
| 2 | Create a Deployment and ClusterIP Service |
| 3 | Selectors and EndpointSlices |
| 4 | Service DNS |
| 5 | Port-forward and connectivity |
| 6 | Diagnose a selector mismatch |
| 7 | Review challenge |

## Lab setup

Use a disposable kind cluster named `week07`; check `kind get clusters` and create it with `kind create cluster --name week07` only if absent. Check the active context and proceed only in `kind-week07`; otherwise stop and inspect contexts. Create namespace `week07` and use `-n week07` explicitly. A cluster Service is internal; do not use `NodePort` or `LoadBalancer` for this exercise.

```bash
mkdir -p ~/k8s-study/week07
cd ~/k8s-study/week07
kubectl config current-context
kubectl create namespace week07
```

Continue only when the context is `kind-week07`.

## Core concepts

A **Service** provides a stable virtual address and port for a set of Pods. Pods can be replaced and receive new IPs; clients should normally use the Service name rather than a Pod IP. A Service’s selector finds matching Pods. An **EndpointSlice** records the backend addresses and ports for a Service.

Common Service types: `ClusterIP` (cluster-internal default), `NodePort` (exposes a port on nodes), and `LoadBalancer` (requests an external load balancer from a supporting environment). A Service port maps to a `targetPort` on selected Pods.

## Day 1 — Observe changing Pod addresses

Create `app.yaml` with a Deployment and Service:

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: web
  namespace: week07
spec:
  replicas: 2
  selector:
    matchLabels:
      app: week07-web
  template:
    metadata:
      labels:
        app: week07-web
    spec:
      containers:
        - name: nginx
          image: nginx:stable-alpine
          ports:
            - containerPort: 80
---
apiVersion: v1
kind: Service
metadata:
  name: web
  namespace: week07
spec:
  type: ClusterIP
  selector:
    app: week07-web
  ports:
    - name: http
      port: 80
      targetPort: 80
      protocol: TCP
```

The `---` separates two YAML documents. The Service name is `web`.

## Day 2 — Apply and inspect the Service

```bash
kubectl config current-context
kubectl apply -f app.yaml
kubectl -n week07 rollout status deployment/web --timeout=120s
kubectl -n week07 get service web
kubectl -n week07 get pods -o wide
```

Note the ClusterIP and Pod IPs, but do not build clients that depend on Pod IPs.

## Day 3 — Selectors and endpoints

```bash
kubectl -n week07 describe service web
kubectl -n week07 get endpointslices -l kubernetes.io/service-name=web
kubectl -n week07 get pods -l app=week07-web --show-labels
```

The Service selector must match the Pod template label. If no matching ready Pods exist, the Service has no usable backends.

## Day 4 — DNS inside the cluster

Start a temporary client Pod:

```bash
kubectl -n week07 run dns-client --image=busybox:1.36 --restart=Never -- sleep 3600
kubectl -n week07 wait --for=condition=Ready pod/dns-client --timeout=120s
kubectl -n week07 exec dns-client -- nslookup web
kubectl -n week07 exec dns-client -- wget -qO- http://web
```

Within the same namespace, `web` normally resolves to the Service. A fully qualified name typically has the form `web.week07.svc.cluster.local`; cluster domain configuration can vary.

## Day 5 — Test from your machine

Use port-forwarding to access the Service locally:

```bash
kubectl -n week07 port-forward service/web 8091:80
```

In another terminal:

```bash
curl --max-time 3 http://127.0.0.1:8091/
```

Port-forward is a learning/debugging path, not a production exposure mechanism.

## Day 6 — Troubleshoot no backends

Create `bad-service.yaml` containing a Service named `web` in namespace `week07`, but set its selector to `app: wrong-label` and port 80→80. Apply it, inspect the endpoints, then restore the correct Service by reapplying `app.yaml`.

```yaml
apiVersion: v1
kind: Service
metadata:
  name: web
  namespace: week07
spec:
  type: ClusterIP
  selector:
    app: wrong-label
  ports:
    - name: http
      port: 80
      targetPort: 80
      protocol: TCP
```

```bash
kubectl apply -f bad-service.yaml
kubectl -n week07 describe service web
kubectl -n week07 get endpointslices -l kubernetes.io/service-name=web
```

The Service now selects no Pods. Restore the correct manifest:

```bash
kubectl apply -f app.yaml
kubectl -n week07 get endpointslices -l kubernetes.io/service-name=web
```

Never troubleshoot by manually editing generated EndpointSlices; fix the Service selector or Pod labels.

## Day 7 — Challenge and cleanup

Without notes, explain the Service-to-Pod flow, resolve its DNS name from a client Pod, request it, and diagnose what would happen if the labels do not match. Remove only your namespace after checking the context:

```bash
kubectl config current-context
kubectl delete namespace week07
```

Optionally delete the verified lab cluster: `kind delete cluster --name week07`.

## Check yourself

1. Why use a Service instead of a Pod IP?
2. What is the role of `targetPort`?
3. What do EndpointSlices help you inspect?
4. Does a ClusterIP Service normally expose an app publicly?

**Answers:** Service address remains stable as Pods change. `targetPort` is the destination port on selected Pods. EndpointSlices show backend addresses/ports. ClusterIP is internal to the cluster.

## Troubleshooting

| Symptom | Inspect |
|---|---|
| Service has no endpoints | Selector, Pod labels/readiness, EndpointSlices |
| DNS lookup fails | Namespace, Service name, DNS Pod/events |
| Connection refused | Target port and container listener |
| Timeout | Network path, Pod readiness, policies, cluster plugin |
| Port-forward fails | Correct Service/port and local port availability |

## References

- [Services](https://kubernetes.io/docs/concepts/services-networking/service/)
- [DNS for Services and Pods](https://kubernetes.io/docs/concepts/services-networking/dns-pod-service/)
- [EndpointSlices](https://kubernetes.io/docs/concepts/services-networking/endpoint-slices/)
