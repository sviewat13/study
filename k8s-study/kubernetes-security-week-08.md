# Kubernetes Study Guide — Week 8: ConfigMaps, Secrets, Probes, and Resources

**Audience:** Kubernetes beginner · **Time:** 1 hour/day · **Plan:** Month 2, Week 4

## Goal and daily outcomes

Configure workloads without rebuilding images, understand Kubernetes Secrets’ limits, add health probes, and set resource requests and limits.

| Day | Focus |
|---|---|
| 1 | ConfigMaps |
| 2 | Secrets and safe handling |
| 3 | Liveness, readiness, and startup probes |
| 4 | CPU/memory requests and limits |
| 5 | Inspect configuration and Pod status |
| 6 | Diagnose a probe/resource failure |
| 7 | Review challenge |

## Lab setup

Use a disposable cluster `week08`; check `kind get clusters`, creating it with `kind create cluster --name week08` only if absent. Verify `kubectl config current-context` is `kind-week08`; otherwise stop and inspect contexts. Create namespace `week08`, and use `-n week08` in commands. Keep real credentials out of manifests, shell history, and source control. This week’s Secret uses a harmless dummy value only.

```bash
mkdir -p ~/k8s-study/week08
cd ~/k8s-study/week08
kubectl config current-context
kubectl create namespace week08
```

Continue only when the context is `kind-week08`.

## Core concepts

A **ConfigMap** stores non-confidential configuration. A **Secret** is intended for sensitive values, but base64 encoding is not encryption. Secret access should be restricted with RBAC; cluster encryption at rest depends on cluster configuration. Avoid exposing Secret values in terminal output or committing them to Git.

**Readiness** says whether a container should receive traffic. **Liveness** detects a container that should be restarted. **Startup** gives slow-starting applications time before liveness/readiness checks begin. A bad liveness probe can create restart loops.

Resource **requests** are used for scheduling and represent resources the container is expected to need. **Limits** cap consumption; CPU is throttled at its limit, while memory over limit can result in termination (OOM kill).

## Day 1 — Create and consume a ConfigMap

```bash
kubectl -n week08 create configmap web-settings --from-literal=GREETING='Hello from ConfigMap'
kubectl -n week08 get configmap web-settings
```

Create `config-pod.yaml` using the ConfigMap as an environment variable:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: config-demo
  namespace: week08
spec:
  containers:
    - name: app
      image: busybox:1.36
      command: ["sh", "-c", "echo \"$GREETING\"; sleep 3600"]
      env:
        - name: GREETING
          valueFrom:
            configMapKeyRef:
              name: web-settings
              key: GREETING
```

Apply and inspect logs:

```bash
kubectl apply -f config-pod.yaml
kubectl -n week08 wait --for=condition=Ready pod/config-demo --timeout=120s
kubectl -n week08 logs config-demo
```

Environment values are read when a container starts; changing the ConfigMap does not automatically update an existing process environment.

## Day 2 — Secret handling

Create a dummy Secret without putting a real credential into the manifest:

```bash
kubectl -n week08 create secret generic demo-token --from-literal=token=not-a-real-credential
kubectl -n week08 describe secret demo-token
```

`describe` reports key names and metadata, not the value. Do not run `kubectl get secret -o yaml` in shared or recorded terminals because values can be decoded. A Secret’s API representation may be base64-encoded, not encrypted by that fact alone.

## Day 3 — Add probes

Use an NGINX Pod with HTTP probes:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: probe-web
  namespace: week08
spec:
  containers:
    - name: nginx
      image: nginx:stable-alpine
      ports:
        - containerPort: 80
      startupProbe:
        httpGet:
          path: /
          port: 80
        periodSeconds: 5
        failureThreshold: 12
      readinessProbe:
        httpGet:
          path: /
          port: 80
        periodSeconds: 5
      livenessProbe:
        httpGet:
          path: /
          port: 80
        periodSeconds: 10
```

Save as `probe-pod.yaml`, apply, and inspect:

```bash
kubectl apply -f probe-pod.yaml
kubectl -n week08 describe pod probe-web
```

A startup probe delays the other probes until startup succeeds.

## Day 4 — Requests and limits

Add this under the container in `probe-pod.yaml`:

```yaml
      resources:
        requests:
          cpu: 50m
          memory: 64Mi
        limits:
          cpu: 250m
          memory: 128Mi
```

`m` means one-thousandth of a CPU core. `Mi` is mebibytes. Values that are too small can cause throttling, scheduling failures, or memory termination. These are practice values, not production recommendations.

Keep the existing ports and probes. `resources` belongs inside the container definition, at the same indentation level as `image` and the probes. For this standalone practice Pod, delete and recreate it to apply resource changes; a normal `apply` to an existing Pod may reject them as immutable. This briefly stops the Pod:

```bash
kubectl -n week08 delete pod probe-web
kubectl apply -f probe-pod.yaml
kubectl -n week08 wait --for=condition=Ready pod/probe-web --timeout=120s
kubectl -n week08 describe pod probe-web
kubectl -n week08 get pod probe-web
```

## Day 5 — Verify configuration and health

```bash
kubectl -n week08 get configmaps
kubectl -n week08 get pods
kubectl -n week08 describe pod config-demo
kubectl -n week08 logs config-demo
kubectl -n week08 describe pod probe-web
```

Use events and probe status to distinguish application failure from scheduling or image-pull issues.

## Day 6 — Safe failure investigation

**Goal:** Deliberately break readiness, compare it with a liveness failure, and recover. Allow about 10 minutes for setup, 15 minutes for readiness, 15 minutes for liveness, and 20 minutes for recovery and resource diagnosis.

### 1. Confirm a healthy baseline

Run these commands from `~/k8s-study/week08` in your Linux/WSL terminal:

```bash
kubectl config current-context
kubectl -n week08 get pod probe-web
kubectl -n week08 describe pod probe-web
```

Continue only in context `kind-week08`, with `probe-web` showing `1/1 Running`. Keep `probe-pod.yaml` as the healthy baseline: all three probe paths should be `/`, and the resource settings from Day 4 should remain present.

If you see `ImagePullBackOff`, resolve that first; probes cannot run before the container starts. For the certificate issue encountered in this lab, if Docker can pull the image:

```bash
docker pull nginx:stable-alpine
kind load docker-image nginx:stable-alpine --name week08
```

Ensure the container in the baseline manifest has `imagePullPolicy: IfNotPresent`. If Docker also reports a certificate error, configure your organization's approved CA trust rather than disabling TLS verification.

### 2. Break only the readiness probe

Make a separate experiment manifest:

```bash
cp probe-pod.yaml probe-failure.yaml
```

In `probe-failure.yaml`, change `metadata.name` to `probe-failure`. Change **only** `readinessProbe.httpGet.path` to `/not-a-real-health-path`. Keep the startup and liveness paths at `/`. Use this readiness block:

```yaml
      readinessProbe:
        httpGet:
          path: /not-a-real-health-path
          port: 80
        periodSeconds: 5
        failureThreshold: 3
```

Create and observe the experiment Pod:

```bash
kubectl apply -f probe-failure.yaml
kubectl -n week08 get pod probe-failure -w
```

After approximately 20-30 seconds, press `Ctrl+C` to stop watching; this does not stop the Pod. Then inspect:

```bash
kubectl -n week08 describe pod probe-failure
kubectl -n week08 logs probe-failure
kubectl -n week08 exec probe-failure -- wget -S -O - http://127.0.0.1/
```

Expected evidence:

- The Pod stays `0/1 Running`: the container runs, but it is not ready.
- Events report `Readiness probe failed` with an HTTP `404` response.
- `RESTARTS` remains `0` in this isolated experiment because startup and liveness still succeed.
- The direct HTTP request to `/` succeeds. Uppercase `-O -` prints the response body.

**Meaning:** A wrong readiness path can mark a working application unready. A normal Service selecting this Pod would exclude it from ready traffic endpoints; readiness does not restart the container. This lab does not create a Service, so the direct request above bypasses Service routing.

### 3. Compare with a liveness failure

In the experiment manifest, restore the readiness path to `/`, and change **only** the liveness path to `/not-a-real-health-path`. Keep startup at `/`:

```yaml
      livenessProbe:
        httpGet:
          path: /not-a-real-health-path
          port: 80
        periodSeconds: 10
        failureThreshold: 3
```

Probe fields on an existing standalone Pod cannot normally be edited in place. Recreate only the experiment Pod:

```bash
kubectl -n week08 delete pod probe-failure
kubectl apply -f probe-failure.yaml
kubectl -n week08 get pod probe-failure -w
```

Observe for about 60-90 seconds, then press `Ctrl+C` and inspect:

```bash
kubectl -n week08 describe pod probe-failure
kubectl -n week08 logs probe-failure --previous
```

Expected evidence:

- Events report `Liveness probe failed` and a container kill/restart.
- `RESTARTS` increases after three consecutive failed checks and container termination. Timing is approximate; shutdown and restart delays also apply.
- The default Pod restart policy, `Always`, restarts the container inside the same Pod.
- `--previous` reads logs from the preceding container instance. If no restart has completed, it reports that no previous instance exists.

The Pod can briefly show `1/1 Running` between restarts because readiness uses the healthy `/` path. Recreating the Pod resets its restart count; compare counts within this experiment, not against the deleted Pod.

**Startup contrast:** If you broke the startup path instead, readiness and liveness would not begin. Twelve failed startup checks at five-second intervals would allow roughly 60 seconds before Kubernetes kills the container.

### 4. Recover and verify

In `probe-failure.yaml`, restore **all three** HTTP paths to `/`, then recreate the experiment Pod:

```bash
kubectl -n week08 delete pod probe-failure
kubectl apply -f probe-failure.yaml
kubectl -n week08 wait --for=condition=Ready pod/probe-failure --timeout=120s
kubectl -n week08 get pods
```

Watch the recovered Pod for at least 60 seconds to confirm it remains ready without restarts:

```bash
kubectl -n week08 get pod probe-failure -w
```

Press `Ctrl+C`. Both the baseline and experiment Pods should be `1/1 Running`; the recreated experiment Pod should have `0` restarts. If not, inspect its current Events before continuing. Remove only the experiment Pod after recording your results:

```bash
kubectl -n week08 delete pod probe-failure
```

### 5. Recognize resource failures without forcing an OOM

Inspect the baseline Pod's resources and the node's available scheduling capacity:

```bash
kubectl -n week08 describe pod probe-web
kubectl describe node week08-control-plane
```

In the Pod output, find **Requests**, **Limits**, **State**, **Last State** (if present), and **Events**. In the node output, compare **Allocatable** with **Allocated resources**. These figures describe scheduling capacity and reservations, not live usage.

| Evidence | Interpretation |
|---|---|
| `Pending`, with `FailedScheduling` / `Insufficient cpu` or `Insufficient memory` | The request cannot fit the currently available scheduling capacity; the container has not started |
| Current or last termination reason `OOMKilled` | The container was killed for memory pressure; inspect its memory limit and node conditions to establish the cause |
| Application slows under load while running | CPU throttling is possible, but confirm with metrics; a probe failure alone does not prove throttling |
| `Unhealthy` Events mentioning a probe | Investigate the endpoint, timing, application health, and resource pressure |
| `ErrImagePull` / `ImagePullBackOff` | Image retrieval failed, not a probe failure |

Memory OOM and CPU stress experiments are intentionally omitted to avoid unnecessary host pressure. Do not lower limits blindly to reproduce a failure.

**Record your findings:** Which path failed, what HTTP status appeared, whether readiness changed, whether the restart count increased, and what restored health. Explain why readiness failure and liveness failure require different responses.

## Day 7 — Challenge and cleanup

Describe when to use ConfigMap vs Secret, explain all three probes, and add realistic resource requests/limits to a practice Pod. Check context and remove only namespace `week08`:

```bash
kubectl config current-context
kubectl delete namespace week08
```

Optionally delete only the verified disposable cluster `kind-week08`.

## Check yourself

1. Is base64 encoding a Secret the same as encryption?
2. Which probe controls whether a Pod should receive traffic?
3. What is a request used for? What can a memory limit breach cause?

**Answers:** No; base64 is encoding. Readiness gates traffic. Requests inform scheduling; exceeding a memory limit can result in OOM termination.

## Troubleshooting

| Symptom | Inspect |
|---|---|
| ConfigMap key missing | ConfigMap name/key and Pod events |
| Container does not see changed env | Restart/recreate container; environment is set at startup |
| Probe fails | Path, port, startup delay, app logs, events |
| Pod remains Pending | Requests versus node capacity, events |
| OOMKilled | Memory use, limit, application behavior |

## References

- [ConfigMaps](https://kubernetes.io/docs/concepts/configuration/configmap/)
- [Secrets](https://kubernetes.io/docs/concepts/configuration/secret/)
- [Liveness, readiness, and startup probes](https://kubernetes.io/docs/concepts/configuration/liveness-readiness-startup-probes/)
- [Resource management](https://kubernetes.io/docs/concepts/configuration/manage-resources-containers/)
