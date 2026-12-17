# Kubernetes Mid-Term Hands-on Exam: Weeks 1–12

**Audience:** Kubernetes beginner completing Week 12  
**Suggested time:** 2–3 hours  
**Questions:** 20 · **Score:** 2 points each (40 total)

## Purpose

This practical assessment checks whether you can apply the foundations from Weeks 1–12: Linux and networking basics, containers, YAML, `kubectl`, Pods, namespaces, labels, Deployments, Services, configuration, probes, storage, Ingress, and scheduling.

Try each question before opening its answer. For every task, record the command or manifest you used, the evidence that it worked, and one sentence explaining what that evidence proves. A command completing successfully is not always proof that the application works.

Suggested scoring for each question:

- **0:** Not completed, or the result is incorrect.
- **1:** Mostly completed, but required a hint or the verification is incomplete.
- **2:** Completed independently and verified; you can explain the result.

Use your score to choose what to repeat, not as a certification readiness prediction.

## Lab setup

### Requirements and safety

Run commands in Bash on Linux or WSL2, not PowerShell. You need Docker with a working daemon, `kind`, `kubectl`, `curl`, and internet access to pull the example images. This assessment creates a dedicated, disposable kind cluster named `midterm12` and uses the `midterm` namespace. Do not use a shared, work, or production cluster.

If a kind cluster named `midterm12` already exists, stop and inspect it before proceeding. Do not delete or reuse a cluster unless you know it is disposable and contains nothing you need. If you choose another cluster name, replace `midterm12` and `kind-midterm12` consistently below and throughout the answers.

### Create the cluster

```bash
command -v docker kind kubectl curl
docker info
kind get clusters
```

Continue only if Docker responds and `midterm12` is not already listed.

```bash
kind create cluster --name midterm12 --wait 120s
kubectl config use-context kind-midterm12
kubectl config current-context
kubectl wait --for=condition=Ready nodes --all --timeout=120s
kubectl create namespace midterm
mkdir -p ~/k8s-study/midterm-till-week12
cd ~/k8s-study/midterm-till-week12
```

Confirm the active context prints exactly `kind-midterm12` before any task that changes cluster resources. Keep using `-n midterm` for namespaced commands.

Preload the images used by the tasks so the hands-on portion does not depend on repeated image pulls:

```bash
docker pull nginx:stable-alpine
docker pull nginx:1.27-alpine
docker pull busybox:1.36
kind load docker-image nginx:stable-alpine --name midterm12
kind load docker-image nginx:1.27-alpine --name midterm12
kind load docker-image busybox:1.36 --name midterm12
```

### Exam rules

1. Work through Questions 1–20 in order. Later tasks may inspect or reuse earlier resources.
2. Use only the dedicated `kind-midterm12` context and `midterm` namespace, except where a question explicitly asks you to inspect or label the disposable cluster's node.
3. For each task, verify with an observable result such as `get`, `describe`, events, endpoints, a functional request, or `kubectl auth`/status output.
4. Do not look at the answer until you have attempted the question. Answers are in expandable sections after each task.
5. If a task depends on an optional feature in your cluster, record what is installed and what the observed result means; do not claim a feature works without evidence.

---

## Questions

### 1. Confirm your target cluster

Before creating anything, prove that `kubectl` is pointed at the exam cluster, that its node is Ready, and that the `midterm` namespace exists. What evidence would make you stop before proceeding?

<details>
<summary>Answer and verification</summary>

```bash
kubectl config current-context
kubectl get nodes
kubectl get namespace midterm
```

Proceed only when the context is `kind-midterm12`, the node is `Ready`, and the namespace exists. Stop if the context differs or the node/namespace is not the expected one; inspect the cluster rather than guessing.

</details>

### 2. Create and inspect a Pod

Create a Pod named `web-manual` in `midterm` using `nginx:stable-alpine`. Add labels `app=web` and `purpose=exam`, declare container port 80, wait for it to become Ready, and inspect its IP and node.

<details>
<summary>Answer and verification</summary>

Save as `web-manual.yaml`:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: web-manual
  namespace: midterm
  labels:
    app: web
    purpose: exam
spec:
  containers:
    - name: nginx
      image: nginx:stable-alpine
      imagePullPolicy: IfNotPresent
      ports:
        - containerPort: 80
```

```bash
kubectl apply -f web-manual.yaml
kubectl -n midterm wait --for=condition=Ready pod/web-manual --timeout=120s
kubectl -n midterm get pod web-manual -o wide
kubectl -n midterm describe pod web-manual
```

The Pod should be Ready and show a node and Pod IP. `containerPort` documents the port; it does not expose the Pod outside the cluster.

</details>

### 3. Demonstrate namespace scope

Create a second namespace named `midterm-alt`. Create a Pod named `scope-demo` in both `midterm` and `midterm-alt`. Show that the same name can exist in both namespaces.

<details>
<summary>Answer and verification</summary>

```bash
kubectl create namespace midterm-alt
kubectl -n midterm run scope-demo --image=busybox:1.36 --restart=Never -- sleep 3600
kubectl -n midterm-alt run scope-demo --image=busybox:1.36 --restart=Never -- sleep 3600
kubectl -n midterm get pod scope-demo
kubectl -n midterm-alt get pod scope-demo
```

Both Pods can have the same name because their names are scoped to different namespaces. A namespace organizes namespaced resources; it is not, by itself, a strong security boundary.

</details>

### 4. Select resources by label

List the Pods in `midterm` that have `purpose=exam`. Add `reviewed=yes` to `web-manual` and show only Pods with that new label.

<details>
<summary>Answer and verification</summary>

```bash
kubectl -n midterm get pods -l purpose=exam --show-labels
kubectl -n midterm label pod web-manual reviewed=yes
kubectl -n midterm get pods -l reviewed=yes --show-labels
```

The first command should select `web-manual`; the second should show it with `reviewed=yes`. Labels are identifying metadata, not a place to store secrets or enforce access control.

</details>

### 5. Create a two-replica Deployment

Create a Deployment named `web` in `midterm` with two replicas of `nginx:stable-alpine`, using `app=web` for both its selector and Pod template label. Wait for rollout completion and inspect its Pods.

<details>
<summary>Answer and verification</summary>

Save as `web-deployment.yaml`:

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: web
  namespace: midterm
spec:
  replicas: 2
  selector:
    matchLabels:
      app: web
  template:
    metadata:
      labels:
        app: web
    spec:
      containers:
        - name: nginx
          image: nginx:stable-alpine
          imagePullPolicy: IfNotPresent
          ports:
            - containerPort: 80
```

```bash
kubectl apply -f web-deployment.yaml
kubectl -n midterm rollout status deployment/web --timeout=120s
kubectl -n midterm get deployment,replicaset,pods -l app=web
```

The Deployment should report two available replicas. Its selector must match the Pod template labels.

</details>

### 6. Scale, update, and roll back

Scale `web` to three replicas. Update its image to `nginx:1.27-alpine`, verify the rollout, then roll back to the previous revision and confirm the restored image.

<details>
<summary>Answer and verification</summary>

```bash
kubectl -n midterm scale deployment/web --replicas=3
kubectl -n midterm rollout status deployment/web --timeout=120s
kubectl -n midterm set image deployment/web nginx=nginx:1.27-alpine
kubectl -n midterm rollout status deployment/web --timeout=180s
kubectl -n midterm rollout history deployment/web
kubectl -n midterm rollout undo deployment/web
kubectl -n midterm rollout status deployment/web --timeout=180s
kubectl -n midterm get deployment web -o jsonpath='{.spec.replicas}{" replicas; image="}{.spec.template.spec.containers[0].image}{"\n"}'
```

Expect three replicas and the earlier image after rollback. A rollback restores a previous Pod template; it does not undo external side effects.

</details>

### 7. Expose the Deployment with a Service

Create a ClusterIP Service named `web-svc` that selects `app=web` Pods on port 80. Verify that it has backends.

<details>
<summary>Answer and verification</summary>

```bash
kubectl -n midterm expose deployment web --name=web-svc --type=ClusterIP --port=80 --target-port=80
kubectl -n midterm describe service web-svc
kubectl -n midterm get endpointslices -l kubernetes.io/service-name=web-svc
```

The Service should select the Deployment Pods and its EndpointSlice should contain ready Pod addresses. A Service gives a stable way to reach changing Pod instances.

</details>

### 8. Configure a workload with a ConfigMap

Create a ConfigMap named `web-settings` with `APP_MODE=practice`. Create a `busybox` Pod named `config-check` that consumes this value as an environment variable, then verify the value inside the container.

<details>
<summary>Answer and verification</summary>

```bash
kubectl -n midterm create configmap web-settings --from-literal=APP_MODE=practice
```

Save as `config-check.yaml`:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: config-check
  namespace: midterm
spec:
  containers:
    - name: check
      image: busybox:1.36
      imagePullPolicy: IfNotPresent
      command: ["sh", "-c", "sleep 3600"]
      envFrom:
        - configMapRef:
            name: web-settings
```

```bash
kubectl apply -f config-check.yaml
kubectl -n midterm wait --for=condition=Ready pod/config-check --timeout=120s
kubectl -n midterm exec config-check -- printenv APP_MODE
```

The output should be `practice`. ConfigMaps are for non-confidential configuration, not passwords or tokens.

</details>

### 9. Use a Secret without exposing its value

Create a Secret named `exam-credentials` with a dummy key/value `username=student`. Create a Pod named `secret-check` that consumes it as an environment variable. Verify the key exists without printing its value.

<details>
<summary>Answer and verification</summary>

```bash
kubectl -n midterm create secret generic exam-credentials --from-literal=USERNAME=student
```

Save as `secret-check.yaml`:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: secret-check
  namespace: midterm
spec:
  containers:
    - name: check
      image: busybox:1.36
      imagePullPolicy: IfNotPresent
      command: ["sh", "-c", "sleep 3600"]
      envFrom:
        - secretRef:
            name: exam-credentials
```

```bash
kubectl apply -f secret-check.yaml
kubectl -n midterm wait --for=condition=Ready pod/secret-check --timeout=120s
kubectl -n midterm exec secret-check -- sh -c 'test -n "$USERNAME" && echo "USERNAME is set"'
```

The final command should print `USERNAME is set` without revealing the dummy value. Kubernetes Secret data is not automatically encrypted merely because it is represented as a Secret object; real credentials require appropriate access and storage protections.

</details>

### 10. Add a readiness probe and resource settings

Create an Nginx Pod named `probe-check` with a readiness probe on HTTP `/` port 80, CPU request `100m`, and memory request `64Mi`. Verify readiness and inspect the declared resources.

<details>
<summary>Answer and verification</summary>

Save as `probe-check.yaml`:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: probe-check
  namespace: midterm
spec:
  containers:
    - name: nginx
      image: nginx:stable-alpine
      imagePullPolicy: IfNotPresent
      ports:
        - containerPort: 80
      readinessProbe:
        httpGet:
          path: /
          port: 80
        initialDelaySeconds: 2
        periodSeconds: 5
      resources:
        requests:
          cpu: 100m
          memory: 64Mi
```

```bash
kubectl apply -f probe-check.yaml
kubectl -n midterm wait --for=condition=Ready pod/probe-check --timeout=120s
kubectl -n midterm describe pod probe-check
```

The Pod should become Ready after the probe succeeds. A readiness probe controls whether a Pod is considered ready for Service traffic; it does not restart a container when it fails.

</details>

### 11. Diagnose and repair a Service selector

Create a Service named `web-broken` with selector `app=missing`. Show that it has no backends, correct the selector to `app=web`, and verify endpoints appear.

<details>
<summary>Answer and verification</summary>

```bash
kubectl -n midterm expose deployment web --name=web-broken --type=ClusterIP --port=80 --target-port=80
kubectl -n midterm patch service web-broken -p '{"spec":{"selector":{"app":"missing"}}}'
kubectl -n midterm get endpointslices -l kubernetes.io/service-name=web-broken
kubectl -n midterm patch service web-broken -p '{"spec":{"selector":{"app":"web"}}}'
kubectl -n midterm get endpointslices -l kubernetes.io/service-name=web-broken
```

Initially, no usable backends should be listed. After the selector matches ready Pod labels, the EndpointSlice should contain addresses. Compare exact labels and selectors when diagnosing an empty backend list.

</details>

### 12. Test application access through a Service

Use `kubectl port-forward` to forward local port 8080 to `web-svc` port 80. From a second terminal, request the page with `curl` and identify the HTTP status.

<details>
<summary>Answer and verification</summary>

In Terminal A:

```bash
kubectl -n midterm port-forward service/web-svc 8080:80
```

In Terminal B:

```bash
curl -I --max-time 5 http://127.0.0.1:8080/
```

Expect an HTTP success response, commonly `200`. Stop port-forwarding with Ctrl+C. Port-forward confirms access through the Kubernetes API tunnel; it does not prove that the Service is externally exposed.

</details>

### 13. Validate an Ingress manifest

Write an Ingress object named `web-ingress` in `midterm`, routing host `midterm.test` and path `/` to `web-svc:80`. Validate it with a server-side dry run without persisting it. What additional component is needed for actual routing?

<details>
<summary>Answer and verification</summary>

Save as `web-ingress.yaml`:

```yaml
apiVersion: networking.k8s.io/v1
kind: Ingress
metadata:
  name: web-ingress
  namespace: midterm
spec:
  rules:
    - host: midterm.test
      http:
        paths:
          - path: /
            pathType: Prefix
            backend:
              service:
                name: web-svc
                port:
                  number: 80
```

```bash
kubectl apply --dry-run=server -f web-ingress.yaml
kubectl get ingressclass
kubectl -n midterm get ingress
```

The dry run should be accepted by the API, and the Ingress should not appear because it was not persisted. Actual traffic routing requires an Ingress controller configured for the cluster; creating the Ingress resource alone does not provide one.

</details>

### 14. Inspect storage provisioning

Inspect StorageClasses, then create a 1 GiB PVC named `exam-data`. Check whether it becomes Bound. If it remains Pending, use `describe` events to identify why rather than changing cluster storage configuration.

<details>
<summary>Answer and verification</summary>

```bash
kubectl get storageclass
```

Save as `exam-data.yaml`:

```yaml
apiVersion: v1
kind: PersistentVolumeClaim
metadata:
  name: exam-data
  namespace: midterm
spec:
  accessModes:
    - ReadWriteOnce
  resources:
    requests:
      storage: 1Gi
```

```bash
kubectl apply -f exam-data.yaml
kubectl -n midterm get pvc exam-data
kubectl -n midterm describe pvc exam-data
```

If a default StorageClass and working provisioner exist, the claim may bind immediately or after a Pod consumes it, depending on the class's binding mode. If it remains Pending, inspect Events and StorageClass availability. A PVC requests storage; it does not itself guarantee that the cluster can provision it.

</details>

### 15. Observe Deployment self-healing

Delete one Pod managed by Deployment `web`. Watch the Deployment and show that a replacement is created. Explain why the replacement has a different Pod name.

<details>
<summary>Answer and verification</summary>

```bash
kubectl -n midterm get pods -l app=web
kubectl -n midterm delete pod <one-web-pod-name>
kubectl -n midterm get pods -l app=web --watch
```

Stop the watch with Ctrl+C after the replacement appears, then verify:

```bash
kubectl -n midterm get deployment web
kubectl -n midterm get pods -l app=web
```

The Deployment's desired replica count remains three. Its controller replaces a deleted Pod to reconcile actual state; the replacement is a new Pod object with a new name.

</details>

### 16. Schedule a Pod using a node label

Inspect the kind node's labels. Add label `exam-node=ready` to that node, then create Pod `scheduled-check` with `nodeSelector: exam-node=ready`. Verify which node was assigned.

<details>
<summary>Answer and verification</summary>

```bash
kubectl get nodes --show-labels
NODE=$(kubectl get nodes -o jsonpath='{.items[0].metadata.name}')
kubectl label node "$NODE" exam-node=ready
```

Save as `scheduled-check.yaml`:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: scheduled-check
  namespace: midterm
spec:
  nodeSelector:
    exam-node: ready
  containers:
    - name: nginx
      image: nginx:stable-alpine
      imagePullPolicy: IfNotPresent
```

```bash
kubectl apply -f scheduled-check.yaml
kubectl -n midterm wait --for=condition=Ready pod/scheduled-check --timeout=120s
kubectl -n midterm get pod scheduled-check -o wide
```

The Pod should be assigned to the labeled node. `nodeSelector` is a hard constraint: a Pod cannot schedule onto a node that lacks the requested label.

</details>

### 17. Diagnose an unschedulable Pod

Create a Pod named `unschedulable-check` that requires the impossible node label `exam-node=not-present`. Inspect its status and Events to find the scheduling reason, then remove only this test Pod.

<details>
<summary>Answer and verification</summary>

Save as `unschedulable-check.yaml`:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: unschedulable-check
  namespace: midterm
spec:
  nodeSelector:
    exam-node: not-present
  containers:
    - name: nginx
      image: nginx:stable-alpine
      imagePullPolicy: IfNotPresent
```

```bash
kubectl apply -f unschedulable-check.yaml
kubectl -n midterm get pod unschedulable-check
kubectl -n midterm describe pod unschedulable-check
kubectl -n midterm delete pod unschedulable-check
```

The Pod should remain Pending, and Events should report that no node matches the selector. Events are evidence of the scheduler's reason; do not guess based on Pending alone.

</details>

### 18. Create and inspect an HPA

Ensure Deployment `web` has a CPU request, then create an HPA targeting 50% average CPU utilization with a range of 2–5 replicas. Inspect the HPA and explain what missing metrics would look like.

<details>
<summary>Answer and verification</summary>

The Deployment from Question 10 is separate; add a CPU request to `web` using a patch:

```bash
kubectl -n midterm patch deployment web --type=strategic -p '{"spec":{"template":{"spec":{"containers":[{"name":"nginx","resources":{"requests":{"cpu":"100m","memory":"64Mi"}}}]}}}}'
kubectl -n midterm rollout status deployment/web --timeout=120s
kubectl -n midterm autoscale deployment web --cpu-percent=50 --min=2 --max=5
kubectl -n midterm get hpa
kubectl -n midterm describe hpa web
```

The HPA object should exist. If CPU metrics show `<unknown>` or Events report unavailable metrics, the cluster likely lacks a working metrics API such as metrics-server. Do not claim autoscaling is functioning until metrics become available and a scale response is observed.

</details>

### 19. Catch a manifest error before applying

Create a Pod manifest with an invalid field under the container, validate it without creating the Pod, then correct the field and validate again. Explain why valid YAML alone is not enough.

<details>
<summary>Answer and verification</summary>

Create `validation-check.yaml` with the deliberate error `imagee`:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: validation-check
  namespace: midterm
spec:
  containers:
    - name: nginx
      imagee: nginx:stable-alpine
```

```bash
kubectl apply --dry-run=server -f validation-check.yaml
```

The server-side validation should reject the unknown field. Correct `imagee` to `image`, then run the same dry-run again. The corrected manifest should be accepted without creating a Pod. YAML parsing checks structure; Kubernetes API validation checks whether fields are valid for that resource.

</details>

### 20. Troubleshoot a failing rollout

Create a Deployment named `web-failure` with one replica and an intentionally invalid image. Use status and Pod Events to identify the failure, fix the image, and verify recovery.

<details>
<summary>Answer and verification</summary>

Save as `web-failure.yaml`:

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: web-failure
  namespace: midterm
spec:
  replicas: 1
  selector:
    matchLabels:
      app: web-failure
  template:
    metadata:
      labels:
        app: web-failure
    spec:
      containers:
        - name: nginx
          image: example.invalid/midterm:missing
```

```bash
kubectl apply -f web-failure.yaml
kubectl -n midterm rollout status deployment/web-failure --timeout=30s
kubectl -n midterm get pods -l app=web-failure
kubectl -n midterm describe pods -l app=web-failure
kubectl -n midterm set image deployment/web-failure nginx=nginx:stable-alpine
kubectl -n midterm rollout status deployment/web-failure --timeout=120s
kubectl -n midterm get deployment web-failure
```

The initial Pod should show an image-pull failure in its status or Events. After correcting the image, the rollout should complete with one available replica. A deliberate failure is useful only in this isolated lab; remove or repair it before finishing.

</details>

## Review and cleanup

Write down your score, the three questions that took the longest, and the command or concept you need to repeat. Before cleanup, confirm the active context:

```bash
kubectl config current-context
```

Remove only the assessment namespaces:

```bash
kubectl delete namespace midterm midterm-alt
```

Question 16 adds a node label outside a namespace. If you completed it and are keeping the cluster, confirm the context is still `kind-midterm12`, then remove only the label created for this exam:

```bash
kubectl config current-context
NODE=$(kubectl get nodes -o jsonpath='{.items[0].metadata.name}')
kubectl label node "$NODE" exam-node-
```

Optionally delete the disposable cluster only after confirming its exact context and that it contains no resources you need:

```bash
kind delete cluster --name midterm12
```

## Skills checklist

After completing the exam, you should be able to:

- Create and inspect Kubernetes resources from manifests and `kubectl` commands.
- Explain the relationship between labels, selectors, Deployments, Pods, and Services.
- Verify application access separately from object creation.
- Troubleshoot common failures using status, Events, and resource relationships.
- Explain the limits of Ingress, storage provisioning, and HPA behavior when cluster components are absent.
- Keep practice isolated to a disposable cluster and clean up only resources created for the assessment.
