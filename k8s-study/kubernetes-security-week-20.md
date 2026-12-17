# Kubernetes Study Guide — Week 20: Storage, Permissions, and Resource Troubleshooting

**Audience:** Kubernetes learner · **Time:** 1 hour/day · **Plan:** Month 5, Week 4

## Goal

Diagnose storage binding and mount failures, filesystem permission errors, and CPU/memory pressure by inspecting Kubernetes state and events before changing configuration.

| Day | Focus |
|---|---|
| 1 | PVC and mount lifecycle |
| 2 | PVC Pending and mount errors |
| 3 | Linux ownership and Pod security context |
| 4 | CPU throttling and memory OOM |
| 5 | Node pressure and eviction |
| 6 | Combined diagnosis case |
| 7 | Review and safe cleanup |

## Safety and lab setup

Use Linux, Docker, `kubectl`, and a disposable kind cluster `week20`; create it only if absent. Verify context `kind-week20` before proceeding and stop if it differs. Do not run memory or disk exhaustion tests. Storage deletion may permanently remove data depending on the reclaim policy. Use dummy data and inspect PV policy before deleting claims.

```bash
mkdir -p ~/k8s-study/week20
cd ~/k8s-study/week20
kubectl config current-context
kubectl create namespace week20
```

Create a small Deployment with explicit resource requests and limits and use its Pod for read-only investigation. If storage is available, use a claim containing only dummy data. If the cluster has no dynamic StorageClass, treat storage as a documentation/diagnosis exercise; do not install a provisioner for this week.

Create `resource-demo.yaml`:

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: resource-demo
  namespace: week20
spec:
  replicas: 1
  selector:
    matchLabels:
      app: resource-demo
  template:
    metadata:
      labels:
        app: resource-demo
    spec:
      containers:
        - name: app
          image: nginx:stable-alpine
          resources:
            requests:
              cpu: 50m
              memory: 64Mi
            limits:
              cpu: 250m
              memory: 128Mi
```

Apply and inspect:

```bash
kubectl apply -f resource-demo.yaml
kubectl -n week20 rollout status deployment/resource-demo --timeout=120s
kubectl -n week20 get pods -o wide
```

## Day 1 — Storage evidence

```bash
kubectl -n week20 get pvc
kubectl get pv
kubectl get storageclass
kubectl -n week20 describe pvc CLAIM_NAME
```

Replace `CLAIM_NAME`. Check claim status, requested size/class/access mode, provisioner events, PV binding, and reclaim policy. A Pod can wait for a PVC to bind or mount.

## Day 2 — Mount and volume errors

Inspect the Pod and claim:

```bash
kubectl -n week20 describe pod POD_NAME
kubectl -n week20 get pvc
kubectl -n week20 get events --sort-by=.metadata.creationTimestamp
```

Distinguish scheduling delay, unbound claim, attach/mount failure, and application-level file error. Confirm `claimName`, volume name, mount path, and storage-driver events. Do not delete the claim as a first diagnostic step.

## Day 3 — Permissions and security context

Linux file access depends on UID, GID, mode bits, and filesystem behavior. A volume may be mounted correctly while the process cannot write to it. Inspect the container’s effective user and Pod `securityContext`/`volumeMounts`.

Example non-root configuration to study (filesystem ownership behavior is driver-dependent):

```yaml
securityContext:
  runAsNonRoot: true
  runAsUser: 1000
  runAsGroup: 1000
  fsGroup: 2000
```

Do not use privileged mode or world-writable permissions as a shortcut. `fsGroup` support and effects depend on volume type and driver.

## Day 4 — CPU and memory

Inspect configured requests/limits and, when metrics are available:

```bash
kubectl -n week20 describe pod POD_NAME
kubectl top pod POD_NAME -n week20
kubectl describe node NODE_NAME
```

CPU limits can cause throttling; memory limit breaches commonly cause OOM termination. `kubectl top` needs a metrics provider and is not a historical record. Check container last state, restart count, events, and application logs.

## Day 5 — Node pressure

Node conditions such as MemoryPressure and DiskPressure can lead to scheduling constraints or eviction. Inspect node conditions, allocatable resources, events, and Pod QoS/request configuration. Do not create resource-exhaustion conditions intentionally.

## Day 6 — Combined diagnosis

Given a synthetic report (“Pod Pending; PVC unbound; app uses 1000 UID”), make separate hypotheses and test each with the least invasive read-only check. Do not change identity, claims, or limits until evidence identifies the failure layer. Record the fix and verification criteria.

## Day 7 — Review and cleanup

Explain storage provision/bind/mount, UID/GID permission effects, CPU throttling, and OOM events. Verify context. Remove only your practice resources; before PVC deletion, inspect PV reclaim policy and confirm all test data may be discarded.

## Check yourself

1. Can a volume be mounted but unwritable?
2. What is a typical effect of exceeding CPU versus memory limits?
3. Why inspect reclaim policy before deleting a PVC?

**Answers:** Yes, filesystem ownership/mode may deny writes. CPU is throttled; memory can terminate the container. Reclaim behavior may retain or delete backing data.

## Troubleshooting

| Symptom | Inspect |
|---|---|
| PVC Pending | StorageClass, provisioner, capacity/access mode, events |
| FailedMount | Pod events, claim binding, driver/volume details |
| Permission denied | Effective UID/GID, mode, mount, `fsGroup` support |
| OOMKilled | Last state, memory limit/use, application logs |
| CPU slow with no restart | CPU limit/throttling and requests |
| Evicted | Node conditions, ephemeral storage and memory pressure |

## References

- [Persistent Volumes](https://kubernetes.io/docs/concepts/storage/persistent-volumes/)
- [Security context](https://kubernetes.io/docs/tasks/configure-pod-container/security-context/)
- [Resource management](https://kubernetes.io/docs/concepts/configuration/manage-resources-containers/)
- [Node-pressure eviction](https://kubernetes.io/docs/concepts/scheduling-eviction/node-pressure-eviction/)

## Appendix — 15 Must-Know Questions for Each Day

Answer a day's questions before opening its key. Inspect resource state and Events before deleting claims, changing security contexts, or generating pressure.

### Day 1 — PVC and Mount Lifecycle
1. What does a PVC represent?
2. What does a PV represent?
3. What role does a StorageClass play?
4. What does Pending PVC status mean?
5. What does Bound mean?
6. Which field does a Pod use to request a claim?
7. Does a claim itself mount storage into a container?
8. What does `mountPath` specify?
9. Why check access mode and size?
10. What is a reclaim policy?
11. Why inspect StorageClass?
12. What is dynamic provisioning?
13. Can a Bound PVC still fail to mount?
14. Why inspect Pod and PVC Events together?
15. Why use dummy data?

<details><summary>Day 1 answers</summary>

1. A namespaced storage request.
2. A cluster resource representing provisioned storage.
3. Describes provisioner and storage parameters.
4. No PV is yet bound/provisioned.
5. A PV is associated with the claim.
6. `spec.volumes[].persistentVolumeClaim.claimName`.
7. No; the Pod references and mounts it.
8. Container path where the volume appears.
9. They must match provisioner capacity/capabilities.
10. What happens to backing PV/data after claim release.
11. It determines provisioner, binding, expansion and defaults.
12. Automatic PV creation to satisfy a PVC.
13. Yes; attach/mount/node/filesystem errors may remain.
14. Together they show Pod symptom and storage state.
15. Deletion may permanently remove data.

</details>

### Day 2 — PVC Pending and Mount Errors
1. Which command lists claims and status?
2. Which command details claim Events?
3. What might an unbound claim do to a Pod?
4. What is FailedMount?
5. Why check `claimName`?
6. Why verify volume and mount names?
7. How can StorageClass mismatch cause Pending?
8. What is `WaitForFirstConsumer`?
9. Why not delete Pending claim first?
10. What might provisioner error mean?
11. Does Bound mean app can write?
12. What can block writes after mounting?
13. Why inspect Events, not just status?
14. How can node constraints affect storage?
15. What to record before changing storage?

<details><summary>Day 2 answers</summary>

1. `kubectl -n week20 get pvc`.
2. `kubectl -n week20 describe pvc CLAIM_NAME`.
3. Pod waits for claim setup.
4. Kubelet/driver failed to mount.
5. Typo/wrong namespace means wrong claim reference.
6. Pod volume must correctly reference claim and container mount.
7. Class may be absent, unsupported, or lack a provisioner.
8. Binding/provision waits until a consumer's scheduling context is known.
9. Deletion can destroy data or diagnostic state.
10. StorageClass/controller/backend issue.
11. No; permissions or mount flags can block writes.
12. UID/GID/mode or read-only mount.
13. Events contain causes/transitions.
14. Local storage/zone/node constraints can limit binding/mounting.
15. Claim/PV/class/events, settings, reclaim policy, and data importance.

</details>

### Day 3 — Linux Ownership and Pod Security Context
1. What determines file access for a process?
2. What is UID?
3. What is GID?
4. What do mode bits control?
5. What does `runAsUser` set?
6. What does `runAsGroup` set?
7. What does `runAsNonRoot` require?
8. What is `fsGroup` intended to affect?
9. Does every driver handle `fsGroup` alike?
10. Can mounted volume still be unwritable?
11. Why is chmod 777 unsafe?
12. Why not use privileged mode as fix?
13. Which Pod fields inspect identity and mounts?
14. What to inspect inside container if allowed?
15. What is a least-privilege fix?

<details><summary>Day 3 answers</summary>

1. Ownership, UID/GID, mode, ACLs, mount flags, filesystem/driver.
2. Numeric user identity.
3. Numeric group identity.
4. Read/write/execute rights.
5. Container process user ID.
6. Primary group ID.
7. Process must not be UID 0.
8. Group access behavior for supported volumes.
9. No; driver/type matters.
10. Yes, due to ownership/mode/read-only settings.
11. Grants broad access to everyone.
12. Grants unrelated host privileges.
13. Pod/container `securityContext`, `volumes`, `volumeMounts`.
14. Effective UID/GID, owner/mode, path, read-only status.
15. Align needed UID/GID/group and ownership while preserving least privilege.

</details>

### Day 4 — CPU Throttling and Memory OOM
1. What is CPU request for?
2. What is CPU limit for?
3. What can throttling look like?
4. What is memory request for?
5. What happens beyond memory limit?
6. What does OOMKilled mean?
7. Why inspect last state/restarts?
8. What does `kubectl top` show?
9. What does it require?
10. Is it historical?
11. Why compare actual use with requests/limits?
12. Does CPU limit typically cause OOM restart?
13. Why not raise limits blindly?
14. What command describes resources and Events?
15. How distinguish throttling from OOM?

<details><summary>Day 4 answers</summary>

1. Scheduling/reservation.
2. Runtime ceiling; CPU is throttled.
3. Slow response while process remains running.
4. Scheduling reservation.
5. Kernel/runtime may terminate the process.
6. Process was killed due to memory exhaustion/limit.
7. They reveal exit reason and repeats.
8. Current usage sample.
9. Metrics API/provider.
10. No.
11. Compare settings to observed needs/capacity.
12. Usually throttles rather than OOM-killing.
13. Can overcommit nodes and create pressure.
14. `kubectl -n week20 describe pod POD_NAME`.
15. Throttling/CPU usage versus memory, OOM status, exits, Events.

</details>

### Day 5 — Node Pressure and Eviction
1. What is node pressure?
2. What does MemoryPressure mean?
3. What does DiskPressure mean?
4. What consumes ephemeral storage?
5. What is eviction?
6. How do requests relate to eviction?
7. What does Pod QoS describe?
8. Which QoS class is generally most protected?
9. Can Ready node have pressure risk?
10. Why avoid exhaustion tests?
11. Which command shows conditions/Events?
12. What happens to an evicted Pod?
13. Why inspect usage/allocatable before changing requests?
14. Can logs/images consume node storage?
15. What to do when pressure is reported?

<details><summary>Day 5 answers</summary>

1. Node has low resources needed to operate.
2. Available memory is pressured.
3. Disk/inodes/ephemeral storage is low.
4. Writable layers, logs, images, emptyDir.
5. Kubelet terminates selected Pods to reclaim resources.
6. Usage relative to requests helps determine priority.
7. Resource class based on requests/limits affecting behavior/eviction.
8. Guaranteed, when request/limit conditions match.
9. Yes.
10. It may destabilize VM/cluster and destroy data.
11. `kubectl describe node NODE_NAME`.
12. A controller may recreate elsewhere if constraints/capacity allow.
13. Arbitrary changes hide cause or cause overcommit.
14. Yes.
15. Gather conditions, Events, usage/workload evidence, then plan safe remediation.

</details>

### Day 6 — Combined Diagnosis Case
1. What are the case's two clues?
2. Why separate PVC and UID/GID hypotheses?
3. What does unbound PVC indicate?
4. What doesn't a successful mount prove?
5. Which command describes Pod?
6. Which command checks PVC?
7. Why inspect provisioner Events?
8. What does UID 1000 identify?
9. Why might UID 1000 be unable to write?
10. Why test hypotheses separately?
11. Why not change claim/identity/permissions together?
12. What evidence to capture?
13. What makes a fix least invasive?
14. What verifies storage recovery?
15. Why avoid changing a real claim with needed data?

<details><summary>Day 6 answers</summary>

1. Pod Pending, PVC unbound, process configured as UID 1000.
2. Different layers: provisioning/binding versus filesystem access.
3. No PV bound/provisioned.
4. It doesn't prove process can write.
5. `kubectl -n week20 describe pod POD_NAME`.
6. `kubectl -n week20 get pvc`/`describe pvc`.
7. They expose class/capacity/provisioner issues.
8. Linux user ID.
9. Files may be owned by another user/group or mode denies writing.
10. Isolate the failure layer.
11. It confounds cause and risks data/security.
12. Pod/PVC state, Events, owner, security context, file ownership.
13. Fix only the evidence-supported cause while preserving data and security.
14. Claim binds, Pod mounts, access and app function succeed.
15. Reclaim/deletion may irreversibly remove data.

</details>

### Day 7 — Review and Safe Cleanup
1. Explain PVC-to-PV-to-Pod relationship.
2. What does StorageClass contribute?
3. Name two causes of Pending PVC.
4. Can mounted volume still reject writes?
5. Which fields set process identity?
6. CPU throttle versus OOM?
7. How find OOMKilled?
8. Why check reclaim policy?
9. What can PVC deletion do?
10. Why verify context before cleanup?
11. What is safe to remove?
12. Why not delete all PVs/StorageClasses?
13. What if claim contains needed data?
14. What verifies demo cleanup?
15. What evidence belongs in study notes?

<details><summary>Day 7 answers</summary>

1. PVC requests storage; PV represents it; Pod references claim and mounts it.
2. Defines dynamic provisioner and parameters.
3. Missing class/provisioner, incompatible capacity/access, waiting consumer.
4. Yes, due to UID/GID/mode/mount behavior.
5. `runAsUser`, `runAsGroup`, `runAsNonRoot`, `fsGroup`.
6. CPU is throttled; memory can terminate container.
7. Describe Pod or inspect `lastState.terminated.reason`.
8. It determines whether backing data is retained or deleted.
9. Releases PV and may delete backing data.
10. Avoid removing resources in wrong cluster.
11. Only named dummy resources in week20.
12. They may serve other namespaces/workloads and are cluster-scoped.
13. Preserve it and follow its backup/retention plan.
14. Namespace-scoped resources are gone and unrelated resources remain.
15. Symptom, evidence, cause, fix, verification, residual risk.

</details>
