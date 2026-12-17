# Kubernetes Study Guide — Week 9: Pod Networking, Services, Endpoints, and DNS

**Audience:** Kubernetes beginner · **Time:** 1 hour/day · **Plan:** Month 3, Week 1

## Goal and daily outcomes

Review the Kubernetes networking model and systematically troubleshoot Pod-to-Pod and Service connectivity, EndpointSlices, and DNS.

| Day | Focus |
|---|---|
| 1 | Pod IP and cluster networking concepts |
| 2 | Service and EndpointSlice path |
| 3 | DNS names and namespaces |
| 4 | Test connectivity from a debug Pod |
| 5 | Diagnose broken Service selection |
| 6 | Layered network troubleshooting |
| 7 | Review challenge |

## Lab setup

Use a disposable kind cluster named `week09`; check `kind get clusters`, creating it with `kind create cluster --name week09` only if absent. Check the current context and proceed only with `kind-week09`; otherwise stop and inspect contexts. Create namespace `week09`. Some kind network behavior depends on the CNI and cluster configuration; do not infer universal addresses from local output.

```bash
mkdir -p ~/k8s-study/week09
cd ~/k8s-study/week09
kubectl config current-context
kubectl create namespace week09
```

Continue only when the context is `kind-week09`.

## Core concepts

Kubernetes expects Pods to be able to communicate across nodes without application-level NAT in the basic model, but the networking plugin implements that model. A Pod IP is assigned to a Pod and can change when it is replaced. A Service gives a stable virtual address and selects backends. EndpointSlices represent Service backends.

Cluster DNS provides records for Services and Pods according to cluster DNS configuration. A short Service name generally resolves within the same namespace. A Service in another namespace can be addressed as `service.namespace`; the full form commonly includes `.svc.cluster.local`, although the cluster domain can differ.

## Day 1 — Inspect Pod and node addresses

Create `app.yaml`:

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: web
  namespace: week09
spec:
  replicas: 2
  selector:
    matchLabels:
      app: week09-web
  template:
    metadata:
      labels:
        app: week09-web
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
  namespace: week09
spec:
  type: ClusterIP
  selector:
    app: week09-web
  ports:
    - port: 80
      targetPort: 80
      protocol: TCP
```

Apply it and inspect:

```bash
kubectl apply -f app.yaml
kubectl -n week09 rollout status deployment/web --timeout=120s
kubectl -n week09 get pods -o wide
kubectl get nodes -o wide
kubectl -n week09 get service
```

Record addresses for learning only. Do not hard-code Pod IPs in clients.

## Day 2 — Service backend mapping

```bash
kubectl -n week09 describe service web
kubectl -n week09 get endpointslices -l kubernetes.io/service-name=web -o wide
kubectl -n week09 get pods -l app=week09-web --show-labels
```

Trace: Service selector → matching ready Pods → EndpointSlice addresses and ports → Service port/targetPort.

## Day 3 — Resolve Service DNS

Create a temporary client:

```bash
kubectl -n week09 run net-client --image=busybox:1.36 --restart=Never -- sleep 3600
kubectl -n week09 wait --for=condition=Ready pod/net-client --timeout=120s
kubectl -n week09 exec net-client -- nslookup web
kubectl -n week09 exec net-client -- nslookup web.week09.svc.cluster.local
```

The cluster domain may differ; use `kubectl exec ... -- cat /etc/resolv.conf` to inspect the Pod resolver search list if needed.

## Day 4 — Test service connectivity

```bash
kubectl -n week09 exec net-client -- wget -S -O- -T 5 http://web
```

Compare with local port-forward:

```bash
kubectl -n week09 port-forward service/web 8092:80
```

From another terminal use `curl http://127.0.0.1:8092/`. Port-forward accesses the Pod through the Kubernetes API and is not equivalent to ordinary in-cluster routing.

## Day 5 — Break and repair the selector

Create `bad-service.yaml` with this Service definition, which deliberately uses a selector that matches no Pods:

```yaml
apiVersion: v1
kind: Service
metadata:
  name: web
  namespace: week09
spec:
  type: ClusterIP
  selector:
    app: wrong-label
  ports:
    - port: 80
      targetPort: 80
      protocol: TCP
```

Apply it, inspect the endpoints, and restore the correct Service by reapplying `app.yaml`. A missing endpoint means the Service has no matching backend; it is distinct from DNS resolution failure.

```bash
kubectl apply -f bad-service.yaml
kubectl -n week09 get endpointslices -l kubernetes.io/service-name=web
kubectl -n week09 describe service web
kubectl apply -f app.yaml
kubectl -n week09 get endpointslices -l kubernetes.io/service-name=web
```

## Day 6 — Troubleshoot in order

For a failed request, collect evidence:

1. Pod readiness and events: `kubectl -n week09 get pods` / `describe`.
2. Service selector and ports: `kubectl -n week09 describe service web`.
3. Backends: `kubectl -n week09 get endpointslices`.
4. Name resolution: `kubectl -n week09 exec net-client -- nslookup web`.
5. TCP/HTTP request: `kubectl -n week09 exec net-client -- wget -S -O- -T 5 http://web`.
6. NetworkPolicy and CNI enforcement, if policies exist.

Avoid changing multiple components at once; compare the exact error and layer.

## Day 7 — Challenge and cleanup

Explain how DNS, Service, EndpointSlice, Pod readiness, and container port relate. Demonstrate a working request and a selector failure. Confirm context, then remove only namespace `week09`; optionally remove the verified disposable cluster.

```bash
kubectl config current-context
kubectl delete namespace week09
```

## Check yourself

1. Why should clients avoid depending on Pod IPs?
2. What does an empty EndpointSlice suggest?
3. Does successful DNS resolution prove a TCP connection succeeds?

**Answers:** Pod replacement can change IP. The selector/readiness may yield no backends. No—DNS, routing, port, and application behavior are separate.

## Troubleshooting

| Symptom | Likely area |
|---|---|
| Name fails, direct Service IP works | DNS configuration/name/namespace |
| Name resolves, request times out | network path/policy/backend |
| Service has no EndpointSlice endpoints | selector, labels, readiness |
| Connection refused | target port or process listener |
| Pod cannot resolve any names | DNS Pod/service and Pod resolver configuration |

## References

- [Cluster networking](https://kubernetes.io/docs/concepts/cluster-administration/networking/)
- [Services](https://kubernetes.io/docs/concepts/services-networking/service/)
- [DNS for Services and Pods](https://kubernetes.io/docs/concepts/services-networking/dns-pod-service/)
- [EndpointSlices](https://kubernetes.io/docs/concepts/services-networking/endpoint-slices/)
