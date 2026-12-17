# Kubernetes Study Guide — Week 17: Pending Pods, Crashes, and Image Failures

**Audience:** Kubernetes learner · **Time:** 1 hour/day · **Plan:** Month 5, Week 1

## Goal

Troubleshoot common workload failures using evidence from status, events, logs, resource configuration, and image references.

| Day | Focus |
|---|---|
| 1 | A consistent investigation sequence |
| 2 | Pending Pods |
| 3 | Image pull failures |
| 4 | CrashLoopBackOff |
| 5 | Readiness and liveness failures |
| 6 | Timed diagnosis lab |
| 7 | Review challenge |

## Lab setup

Use Linux, Docker, `kubectl`, and a disposable kind cluster `week17`; create it with `kind create cluster --name week17` only if absent. Verify `kubectl config current-context` is `kind-week17`; stop if it differs. Create namespace `week17`. Do not use real secrets or large resource-stress tests.

```bash
mkdir -p ~/k8s-study/week17
cd ~/k8s-study/week17
kubectl config current-context
kubectl create namespace week17
```

Continue only in context `kind-week17`.

## Day 1 — Investigation sequence

Start broad, then narrow:

```bash
kubectl -n week17 get pods -o wide
kubectl -n week17 describe pod POD_NAME
kubectl -n week17 get events --sort-by=.metadata.creationTimestamp
kubectl -n week17 logs POD_NAME --previous
```

Replace `POD_NAME`. `--previous` is useful after a container restart; it may have no output if there is no prior container instance. Record exact messages before changing anything.

### Hands-on: Investigate a healthy Pod

**1. Create a practice Pod.** Run `kubectl config current-context` and continue only if it prints `kind-week17`. This example uses the `week17` namespace from Lab setup. The container prints one line and then sleeps so it stays available for inspection.

```bash
kubectl --context kind-week17 -n week17 run day1-demo --image=busybox:1.36 --restart=Never --command -- sh -c 'echo "Day 1: container started"; sleep 3600'
kubectl --context kind-week17 -n week17 wait --for=condition=Ready pod/day1-demo --timeout=120s
```

Expected: `pod/day1-demo created`, then `pod/day1-demo condition met`. If the wait times out, run `describe` below and read the Events before continuing.

**2. List the Pod, then inspect it by name.**

```bash
kubectl --context kind-week17 -n week17 get pod day1-demo -o wide
kubectl --context kind-week17 -n week17 describe pod day1-demo
kubectl --context kind-week17 -n week17 get events --field-selector involvedObject.kind=Pod,involvedObject.name=day1-demo --sort-by=.metadata.creationTimestamp
```

Look for `READY 1/1`, `STATUS Running`, `RESTARTS 0`, and a node name. The Events may include `Scheduled`, `Pulled`, and `Started`: Kubernetes chose a node, made the image available, and started the container. The exact messages can vary, especially if the image was already cached.

**3. Compare current and previous logs.**

```bash
kubectl --context kind-week17 -n week17 logs day1-demo
kubectl --context kind-week17 -n week17 logs day1-demo --previous
```

The first command prints `Day 1: container started`. The second reports that there is no previous terminated container because this Pod's container has not restarted. That's expected, not a new failure. Events describe what Kubernetes did; logs show what the container printed.

**4. Create a Pod that restarts once, then runs without being Ready.** Keep `day1-demo` as your healthy comparison. Paste this block into the same Linux/WSL shell:

```bash
kubectl --context kind-week17 -n week17 create -f - <<'YAML'
apiVersion: v1
kind: Pod
metadata:
   name: day1-restart
spec:
   restartPolicy: OnFailure
   containers:
      - name: app
         image: busybox:1.36
         command: [sh, -c]
         args:
            - |
               if [ ! -f /state/started ]; then
                  touch /state/started || exit 1
                  echo 'Day 1: simulated first-run failure' >&2
                  exit 1
               fi
               echo 'Day 1: restarted; waiting for readiness'
               sleep 3600
         readinessProbe:
            exec:
               command: [test, -f, /state/ready]
            periodSeconds: 2
         volumeMounts:
            - name: state
               mountPath: /state
   volumes:
      - name: state
         emptyDir: {}
YAML
```

Expected: `pod/day1-restart created`. The first run writes `/state/started` and exits with code `1`. The `emptyDir` volume preserves this marker across container restarts within the same Pod, so the second run skips the simulated failure. Its readiness check still fails until you create `/state/ready`.

```bash
kubectl --context kind-week17 -n week17 get pod day1-demo day1-restart -o wide
kubectl --context kind-week17 -n week17 describe pod day1-restart
kubectl --context kind-week17 -n week17 logs day1-restart -c app
kubectl --context kind-week17 -n week17 logs day1-restart -c app --previous
```

Repeat `get` until `day1-restart` shows `0/1 Running` and `RESTARTS` is `1`. The current log should say `Day 1: restarted; waiting for readiness`; the previous log should say `Day 1: simulated first-run failure`. If the second run does not start, inspect Events instead of proceeding.

**5. Change only readiness, then repeat the same check.** Save the `get pod` result and the exact previous log line first. Then create the one file that the readiness probe checks:

```bash
kubectl --context kind-week17 -n week17 exec day1-restart -c app -- touch /state/ready
kubectl --context kind-week17 -n week17 wait --for=condition=Ready pod/day1-restart --timeout=30s
kubectl --context kind-week17 -n week17 get pod day1-demo day1-restart -o wide
```

Expected: `day1-restart` changes to `1/1 Running`, and the restart count stays at `1`. The readiness change did not restart the container or erase the earlier failure.

#### Practice checklist for the 15 Day 1 questions

| Question | What to do and what to look for |
| --- | --- |
| 1. Confirm the target | Run `kubectl config current-context` and `kubectl --context kind-week17 get namespace week17`. Expect `kind-week17` and an `Active` namespace. |
| 2. Compare list views | Run `kubectl --context kind-week17 -n week17 get pod day1-demo` with and without `-o wide`. Find the extra `IP` and `NODE` columns. |
| 3. Read the Pod details | In `describe pod day1-restart`, find `Last State: Terminated` and `Exit Code: 1` for the first run. |
| 4. Read Events | In `describe pod day1-restart`, look for `Started` and a readiness-related `Unhealthy` Event. Events may repeat or expire. |
| 5. Read current logs | Run the `logs day1-restart -c app` command from step 4. The message comes from the current shell, not the scheduler. |
| 6. Read previous logs | Repeat that command with `--previous`. Expect the first run's failure message. |
| 7. Check when there is no previous log | Try `--previous` with `day1-demo` as in step 3. The missing previous container is expected when `RESTARTS` is `0`. |
| 8. Record exact evidence | Copy `Day 1: simulated first-run failure` and `Exit Code: 1` before changing anything. They are more useful than just writing "the Pod broke." |
| 9. Check namespace scope | Run `kubectl --context kind-week17 -n default get pod day1-demo`. Expect `NotFound` if there is no same-named Pod there; the practice Pod is in `week17`. |
| 10. Interpret the `READY` count | Before step 5, compare `1/1` for `day1-demo` with `0/1` for `day1-restart`: one ready container versus none, out of one in each Pod. |
| 11. Compare `Running` with `Ready` | Before step 5, find `0/1 Running` on the same row. The process is running, but the readiness probe is not passing. |
| 12. Compare Pod IP and node | Use the two-Pod `-o wide` output from step 4. Find each Pod's IP and assigned node; a single-node kind cluster will normally show the same node for both. |
| 13. Start with read-only checks | Run `get`, `describe`, and `logs` before step 5. Run `get` again; these commands did not make `day1-restart` Ready. |
| 14. Change one thing | In step 5, create only `/state/ready`, then compare both `READY` and `RESTARTS` with the earlier output. |
| 15. Write a troubleshooting note | Record context, namespace, Pod, exact log, change, and result. Example: `kind-week17/week17/day1-restart: 0/1 Running, 1 restart; prior log said 'Day 1: simulated first-run failure'; created /state/ready; now 1/1 Running, still 1 restart`. |

**6. Clean up just the two practice Pods.** Keep the namespace for the remaining exercises.

```bash
kubectl --context kind-week17 -n week17 delete pod day1-demo day1-restart
kubectl --context kind-week17 -n week17 get pod day1-demo day1-restart
```

Expected: both names report `NotFound` after deletion.

## Day 2 — Pending Pods

Pending can mean unscheduled, waiting for volumes, or image pull/preparation. Inspect:

```bash
kubectl -n week17 describe pod POD_NAME
kubectl get nodes
kubectl describe nodes
kubectl -n week17 get pvc
```

Look for insufficient CPU/memory, unsatisfied node selectors/affinity, taints, unbound claims, and events. Do not reduce requests blindly; verify actual need and capacity.

## Day 3 — Image failures

Create and apply this intentionally invalid practice Pod:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: bad-image
  namespace: week17
spec:
  containers:
    - name: app
      image: example.invalid/week17:missing
```

Inspect image pull events, repository/tag spelling, registry reachability, and any `imagePullSecrets` reference. Do not put registry credentials in a public manifest or output.

Typical states include `ErrImagePull` and `ImagePullBackOff`. The backoff is a retry delay, not the root cause.

## Day 4 — CrashLoopBackOff

Inspect current and previous logs, exit code, command/args, config mounts, and events:

```bash
kubectl -n week17 logs POD_NAME
kubectl -n week17 logs POD_NAME --previous
kubectl -n week17 describe pod POD_NAME
```

CrashLoopBackOff is a restart/backoff condition following repeated exits; it is not itself an explanation. Check whether the app exits normally, fails startup, or lacks required config.

## Day 5 — Probe failures

Use `describe` to identify which probe failed and the response/event. Confirm the endpoint, port, startup allowance, and whether the app binds where Kubernetes expects. Readiness failure removes a Pod from ready endpoints; liveness failure restarts the container after configured thresholds.

## Day 6 — Timed diagnosis lab

Create two additional practice Pods, one with a nonexistent command and one with an impossible node selector:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: bad-command
  namespace: week17
spec:
  containers:
    - name: app
      image: busybox:1.36
      command: ["sh", "-c", "command-that-does-not-exist"]
---
apiVersion: v1
kind: Pod
metadata:
  name: unschedulable
  namespace: week17
spec:
  nodeSelector:
    training.example.invalid/zone: nowhere
  containers:
    - name: app
      image: busybox:1.36
      command: ["sh", "-c", "sleep 3600"]
```

Apply these in the disposable namespace, then inspect each with `get`, `describe`, events, and logs where available. For each, spend 10 minutes gathering evidence and 5 minutes writing the root cause and smallest safe fix. Delete only the named lab Pods afterward.

## Day 7 — Challenge and cleanup

Given a Pod status and events, state the next command, likely category, evidence needed, and safe remediation.

### Remove the Week 17 lab resources

1. Check the current context with `kubectl config current-context`. Continue only if it prints `kind-week17`. Use `kubectl --context kind-week17 -n week17 get pods` to confirm you are looking at the practice Pods. Save any logs or Events you still need before cleanup.
2. If `week17` contains only disposable lab resources, delete the namespace with `kubectl --context kind-week17 delete namespace week17`. This removes the namespace and all resources inside it, including `bad-image`, `bad-command`, and `unschedulable` if they are still present. It does not delete other namespaces or the kind cluster.
3. Verify with `kubectl --context kind-week17 get namespace week17`. The expected result after cleanup is `Error from server (NotFound): namespaces "week17" not found`. If the namespace still shows `Terminating`, wait and check again rather than forcing deletion.

**Optional: remove the disposable cluster too.** If you created the kind cluster `week17` solely for this lab and no longer need anything in it, run `kind delete cluster --name week17`. This removes the entire cluster, including resources outside the `week17` namespace. Run `kind get clusters` afterward and verify `week17` is no longer listed. Neither cleanup command removes your local lab files.

## Check yourself

1. Is `ImagePullBackOff` the root cause?

   **Answer:** No. It describes the retry delay. Look for the original pull error in `kubectl describe pod`; for example, `unauthorized` points to access, while `manifest unknown` points to the image reference.

   **Study note:** An image is the package a container starts from. A failed download happens before the app runs, so look for the pull error in Events rather than expecting an app log.

   **Simple example:** `bad-image` shows `ImagePullBackOff`, but its Event says `example.invalid` could not be resolved. The failed hostname lookup is the clue to fix.

   **Command:** `kubectl -n week17 describe pod bad-image` → **Expected output:** `Events can show a lookup error for example.invalid before the backoff message`

   **Key terms:** [Image pull error and backoff](#term-image-pull-error-and-backoff), [Symptom and root cause](#term-symptom-and-root-cause)

2. Why check previous logs?

   **Answer:** The current container may have just started and not yet logged the failure. `kubectl logs --previous` shows the last terminated instance of the same container in the same Pod, if those logs are available.

   **Study note:** Think of each restart as a new run of the same program. The new run may log only startup; the previous run may explain why it stopped.

   **Key terms:** [Logs and previous instance](#term-logs-and-previous-instance)

   **Worked example:** The current logs say `Starting server`, but the previous logs say `missing config key PORT`. The restart explains why the messages differ: you are reading two runs of the same container, not two different Pods. Use `-c CONTAINER` when the Pod has more than one container.

   **Command:** `kubectl -n week17 logs bad-command -c app --previous` → **Expected output:** `command-that-does-not-exist: not found (illustrative shell output)`

3. What can cause a Pod to remain Pending?

   **Answer:** The scheduler may not have found a node that meets the Pod's resource or placement requirements. A Pod can also be assigned to a node but still be waiting on storage or image setup. Check node assignment and Pod Events to distinguish those cases.

   **Study note:** First locate the Pod's `NODE` column. An empty value points you toward placement; an assigned node means you should look at startup work such as mounting storage.

   **Simple example:** A Pod with no node may be waiting for resources; a Pod already assigned to a node may still be waiting for a volume to mount. Both can show `Pending`.

   **Command:** `kubectl -n week17 get pods -o wide` → **Expected output:** `unschedulable shows Pending with NODE <none>`

   **Key terms:** [Pod](#term-pod), [Pending](#term-pending)

## Troubleshooting table

| State | First evidence |
|---|---|
| Pending | Pod events, scheduler message, PVC, node capacity |
| ErrImagePull / ImagePullBackOff | Image reference and pull event |
| CrashLoopBackOff | Current/previous logs, exit code, command, probes |
| Running but not Ready | Readiness probe, container status, endpoint membership |

## References

- [Debug Pods](https://kubernetes.io/docs/tasks/debug/debug-application/debug-pods/)
- [Pod lifecycle](https://kubernetes.io/docs/concepts/workloads/pods/pod-lifecycle/)

## Appendix — 15 Must-Know Questions for Each Day

Try each question before reading the answer below it. Base diagnoses on evidence; don't change a resource just to make a symptom disappear.

### Day 1 — Investigation Sequence

1. What should you confirm before troubleshooting?

   **Answer:** Confirm the current cluster context, namespace, and exact resource name before collecting evidence. Record what you actually observe, such as `Pending` or `Running` with `0/1` ready, so you start from the symptom rather than a guessed cause.

   **Simple example:** If you expected the lab but `kubectl config current-context` shows a shared cluster, stop even if it also has a namespace named `week17`.

   **Command:** `kubectl config current-context` → **Expected output:** `kind-week17`.

   **Study note:** Check `kubectl config current-context` first, then use `-n week17` to name the lab namespace. The same Pod name could exist in another cluster or namespace.

2. What extra information does `get pods -o wide` show?

   **Answer:** For troubleshooting, the key extra columns are `IP` and `NODE`. `NODE` tells you where the Pod was assigned, and `IP` helps you identify it in network or endpoint checks once it has an address.

   **Study note:** An IP is the Pod's network address. `NODE` tells you which machine hosts it, so comparing several failing Pods can show whether failures cluster on one machine.

   **Simple example:** The wide listing shows `web-a` on `worker-1` with Pod IP `10.244.1.7`; the regular listing might show only that the Pod is running.

   **Command:** `kubectl -n week17 get pods -o wide` → **Expected output:** `adds columns such as IP and NODE`

   **Key terms:** [Pod](#term-pod), [Expanded output and object details](#term-expanded-output-and-object-details)

3. What does `describe pod` provide?

   **Answer:** `kubectl describe pod` summarizes the Pod's conditions, container states, configuration, and recent Events. Use it to see whether the Pod was scheduled, why a container is waiting, or what reason was recorded for its last termination.

   **Study note:** Read `Conditions` for high-level state and `Events` for what Kubernetes tried. A missing mount can appear in Events even when the app never ran.

   **Simple example:** `kubectl -n week17 describe pod bad-image` can show the image in the container spec and the failed pull message under Events in one place.

   **Command:** `kubectl -n week17 describe pod bad-image` → **Expected output:** `container image, current state, and the Events list`

   **Key terms:** [Pod](#term-pod), [Expanded output and object details](#term-expanded-output-and-object-details)

4. Why inspect Events?

   **Answer:** Events explain what Kubernetes components tried and why it failed. For example, `Pending` is only a symptom; a `FailedScheduling` event can tell you that no eligible node had enough memory.

   **Study note:** An Event is Kubernetes' account of an action, not the app's own output. For example, the scheduler reports that it could not find a node with enough memory.

   **Key terms:** [Events](#term-events)

   **Worked example:** An older `FailedScheduling` event followed by `Scheduled` and a new `FailedMount` event tells a story: placement eventually succeeded, and storage is the current blocker. Compare event times and the current Pod conditions before acting on an error that may already be resolved.

   **Command:** `kubectl -n week17 describe pod unschedulable` → **Expected output:** `Events: FailedScheduling, with the selector mismatch in the message`

5. What does `kubectl logs` show?

   **Answer:** By default, `kubectl logs` reads captured standard output and standard error from the current container instance. It does not read arbitrary files inside the container; use `-c CONTAINER` to select the container when the Pod has several.

   **Study note:** Logs capture what the application writes to standard output or standard error. They do not automatically include every file the application writes inside the container.

   **Simple example:** If an app prints `listening on :8080`, `kubectl logs` can show that message. It will not automatically read `/var/log/app.log` inside the container.

   **Command:** `kubectl -n week17 logs bad-command -c app --previous` → **Expected output:** `the terminated shell's not-found message`

   **Key terms:** [kubectl](#term-kubectl), [Logs and previous instance](#term-logs-and-previous-instance)

6. When is `logs --previous` useful?

   **Answer:** Use it when the current log has only a fresh startup message but the restart count indicates an earlier run ended. The previous output may capture the failure just before that run stopped.

   **Study note:** Imagine a Pod logs `starting` after every restart. The previous run might also contain `missing configuration`, which gives you a reason to inspect the app's settings.

   **Simple example:** The current log says `starting`; the previous log ends with `missing setting APP_PORT`. Use that error to guide the next check.

   **Command:** `kubectl -n week17 logs bad-command -c app --previous` → **Expected output:** `output from the terminated run, not a new startup attempt`

   **Key terms:** [Logs and previous instance](#term-logs-and-previous-instance), [Previous container instance](#term-previous-container-instance)

7. Why might `--previous` return no logs?

   **Answer:** A previous instance may not exist, or its logs may no longer be available. The flag does not search older, replaced Pods, so also check the container's last termination state and Pod Events.

   **Study note:** Verify you selected the intended container with `-c`. If it never restarted or the original Pod was replaced, the current Pod may have no previous logs.

   **Simple example:** A newly created container with `RESTARTS=0` has no earlier run for `--previous` to retrieve.

   **Command:** `kubectl -n week17 logs POD -c app --previous` → **Expected output:** `previous terminated container not found if app has never had a prior run (replace POD)`

   **Key terms:** [Logs and previous instance](#term-logs-and-previous-instance), [Previous container instance](#term-previous-container-instance)

8. Why record the exact message before changing anything?

   **Answer:** Record the exact error, resource, and time before making a change. Replacing a Pod can remove access to its local logs, and the original message gives you a baseline for checking whether the same failure recurs.

   **Simple example:** Before editing, save `FailedMount: configmap "app-settings" not found`; that tells you exactly which object to check later.

   **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `FailedMount: configmap "app-settings" not found (illustrative Event; replace POD)`

   **Study note:** Save the actual message, not just your interpretation. `FailedMount` and `FailedScheduling` can both accompany `Pending`, but lead to very different checks.

9. Why check namespace and context?

   **Answer:** A resource name is not enough to identify a workload across clusters or namespaces. Checking both prevents you from reading the wrong Pod's evidence or changing a different environment by mistake.

   **Study note:** A context chooses the cluster and credentials; a namespace groups the objects inside that cluster. Confirm both before reading evidence or applying changes.

   **Simple example:** `web` in `week17` and `web` in `default` are different Pods; the selected context also determines which cluster you query.

   **Command:** `kubectl -n week17 get pods` → **Expected output:** `lists only Pods in the week17 namespace on the current cluster`

   **Key terms:** [Namespace](#term-namespace), [Context](#term-context)

10. What does Pod `READY` count?

    **Answer:** The `READY` column counts ready containers out of the total counted for the Pod, for example `1/2`. It is not the Pod's `Ready` condition; a readiness gate can keep the Pod unready even when its containers are ready.

    **Study note:** `1/2` means one of the two counted containers is ready. Also check the Pod's own `Ready` condition, which can account for additional readiness requirements.

    **Simple example:** `READY 1/2` could mean the web container is ready but its sidecar still fails its readiness check.

    **Command:** `kubectl -n week17 get pod POD` → **Expected output:** `READY 1/2 means one of two counted containers is ready (replace POD)`

    **Key terms:** [Pod](#term-pod), [Readiness](#term-readiness)

11. Does `Running` guarantee readiness?

    **Answer:** No. `Running` is a Pod phase, not a guarantee that the application can serve traffic. A web server can be running while it loads configuration and fails its readiness probe, so `kubectl get pods` can show `Running` and `0/1` at the same time. Check the Pod's `Ready` condition and probe Events to see why it is not ready.

    **Study note:** `Running` describes a lifecycle phase, not an application test. A server can have started but still return `503` from its readiness endpoint while loading configuration.

    **Simple example:** A process starts and the Pod shows `Running`, but `READY 0/1` tells you it has not yet passed its checks for receiving traffic.

    **Command:** `kubectl -n week17 get pod POD` → **Expected output:** `READY 0/1 and STATUS Running can appear together (replace POD)`

    **Key terms:** [Running](#term-running), [Readiness](#term-readiness)

12. What can Pod IP and node placement help diagnose?

    **Answer:** Node placement can reveal whether failures cluster on one node. The Pod IP helps correlate the affected Pod with an EndpointSlice or network logs; neither value alone proves the application is reachable.

    **Study note:** Pod IP helps you identify the network endpoint; the node tells you where to look for machine-specific problems. Neither value by itself proves the app responds.

    **Simple example:** If every failing Pod is on `worker-2` but the same app works on `worker-1`, investigate that node before changing the app on every Pod.

    **Command:** `kubectl -n week17 get pods -o wide` → **Expected output:** `compare IP and NODE for failing and working Pods`

    **Key terms:** [Pod](#term-pod), [Node](#term-node), [Scheduling](#term-scheduling), [Pod IP and ClusterIP](#term-pod-ip-and-clusterip)

13. Why start with read-only checks?

    **Answer:** Read-only checks such as `get`, `describe`, and `logs` let you distinguish scheduling, image, and application problems without changing the workload or losing evidence through an unnecessary restart.

    **Simple example:** Describe `bad-command` and read its previous logs before deleting it; replacement could remove the best evidence of the first failure.

    **Command:** `kubectl -n week17 describe pod bad-command` → **Expected output:** `read termination details and Events without replacing the Pod`

    **Study note:** `get`, `describe`, and `logs` are read-only checks. They let you learn what happened without losing evidence by restarting or replacing the workload.

14. Why change one thing at a time?

    **Answer:** If you change one setting and repeat the same check, you can tell whether that setting addressed the failure. Changing several things at once makes it harder to identify the effective fix or roll back a regression.

    **Simple example:** Fix the image tag first and check whether the pull succeeds. Only then investigate the startup command if it still fails.

    **Command:** `kubectl -n week17 get pods -w` → **Expected output:** `after correcting the image only, watch whether the Pod progresses beyond the pull error`

    **Study note:** If you fix the image and the command together, you cannot tell which changed the result. Change one thing and repeat the same check to isolate its effect.

15. What belongs in a useful troubleshooting note?

    **Answer:** Include the cluster, namespace, workload, time, and observed status, then quote the relevant logs or Events. Record what you inferred, what you changed, and what check confirmed or disproved the fix so someone else can follow your reasoning.

    **Simple example:** Write: `bad-command, week17: previous log said 'not found'; corrected the command; the replacement Pod became Ready and stayed at 0 restarts.`

    **Command:** `kubectl -n week17 get pod POD` → **Expected output:** `READY 1/1 and RESTARTS 0 are useful after-fix evidence for the replacement (replace POD)`

    **Study note:** Record the target, time, symptom, exact evidence, suspected cause, and result of one change. Separate what you observed from what you inferred.

### Day 2 — Pending Pods

1. What does `Pending` tell you?

   **Answer:** A **Pod** is the unit Kubernetes places on a **node**, a machine that runs the Pod's containers. `Pending` means Kubernetes accepted the Pod but at least one container is not yet set up to run. The **scheduler** chooses a node; the **kubelet**, the Kubernetes agent on that node, prepares the containers. If `kubectl get pods -o wide` shows no node, read scheduling Events (Kubernetes' diagnostic messages). If a node is assigned, check for setup problems such as downloading the container image or attaching storage.

   **Study note:** The scheduler chooses a machine; the kubelet is the Kubernetes agent on that machine that prepares the containers. `Pending` can cover work at either step.

   **Simple example:** `Pending` plus an assigned node and `FailedMount` means scheduling happened, but startup setup has not finished.

   **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `Node: worker-1 and FailedMount can occur while the Pod is Pending (replace POD)`

   **Key terms:** [Pending](#term-pending)

2. Does `Pending` always mean unscheduled?

   **Answer:** No. A Pod can already have a node while the kubelet waits for a volume to mount or an image to download. Node assignment and the `PodScheduled` condition distinguish placement from startup.

   **Study note:** For example, a Pod can have a node assigned while waiting for a volume to mount. Look at `PodScheduled` and Events instead of assuming a scheduling failure.

   **Key terms:** [Scheduling](#term-scheduling), [Pending](#term-pending), [Image pull policy](#term-image-pull-policy)

   **Worked example:** If `kubectl -n week17 get pods -o wide` shows `NODE: <none>` and `describe` reports `FailedScheduling`, investigate selectors, taints, requests, or claims. If it shows a node name and `describe` reports `FailedMount`, investigate the volume instead. The same `Pending` phase can point to two different owners of the problem.

   **Command:** `kubectl -n week17 get pods -o wide` → **Expected output:** `a Pending Pod can show a real node name instead of <none>`

3. Which output column shows node assignment?

   **Answer:** Use the `NODE` column in `kubectl get pods -o wide`. `<none>` means the Pod does not yet have a node; a node name means you should investigate what happens after assignment.

   **Study note:** Run `kubectl -n week17 get pods -o wide`. A node name in `NODE` means placement happened; it does not mean the container already started.

   **Simple example:** If `kubectl -n week17 get pods -o wide` shows `worker-1` under `NODE`, stop treating the Pod as unassigned.

   **Command:** `kubectl -n week17 get pod unschedulable -o wide` → **Expected output:** `NODE <none> shows that no node was assigned`

   **Key terms:** [Node](#term-node), [Scheduling](#term-scheduling)

4. Where do you find the scheduler's reason?

   **Answer:** Run `kubectl describe pod POD_NAME` in the Pod's namespace and look for `FailedScheduling` under Events. The message identifies failed requirements, such as insufficient CPU or a selector mismatch.

   **Study note:** Read the Pod's `FailedScheduling` Event. The reason is often concrete, such as an unmatched label or insufficient CPU on all eligible nodes.

   **Simple example:** `kubectl -n week17 describe pod unschedulable` might show `0/2 nodes are available: 2 node(s) didn't match Pod's node affinity/selector`.

   **Command:** `kubectl -n week17 describe pod unschedulable` → **Expected output:** `FailedScheduling: node(s) did not match Pod node affinity/selector`

   **Key terms:** [Scheduling](#term-scheduling)

5. Name two resource-related scheduling causes.

   **Answer:** Insufficient CPU and insufficient memory are two common causes. Either can block placement when the Pod's request exceeds what remains after accounting for requests already assigned to each eligible node.

   **Study note:** The scheduler budgets requested CPU and memory, not just live usage. A node can look idle but have its available capacity already committed to other Pods.

   **Simple example:** A Pod may fail to schedule because no eligible node has enough requested CPU capacity, or because none has enough requested memory capacity.

   **Expected output:** `FailedScheduling: Insufficient cpu; or FailedScheduling: Insufficient memory (illustrative Event reasons)`

   **Key terms:** [Scheduling](#term-scheduling), [Requests and allocatable capacity](#term-requests-and-allocatable-capacity)

6. How can `nodeSelector` block scheduling?

   **Answer:** A `nodeSelector` requires every specified label key and value to match. For example, if the selector requires `disk=ssd` and no otherwise eligible node has that label, the scheduler cannot place the Pod.

   **Study note:** A node label is a key-value tag. A selector such as `disk=ssd` requires a matching tag; it does not create the label or fall back automatically.

   **Simple example:** If the Pod requires `disk=ssd` and all eligible nodes are labeled `disk=hdd`, none satisfies the selector.

   **Command:** `kubectl -n week17 get pod unschedulable -o jsonpath='{.spec.nodeSelector}'` → **Expected output:** `the exact key/value required by the lab Pod`

   **Key terms:** [Scheduling](#term-scheduling), [Node selector and affinity](#term-node-selector-and-affinity)

7. How can required affinity block scheduling?

   **Answer:** Required node affinity is a hard scheduling constraint. If no eligible node satisfies its expressions, the Pod stays unscheduled; unlike preferred affinity, the scheduler cannot simply pick a node that does not match.

   **Study note:** Required affinity is a placement rule that must match. Preferred affinity only influences which eligible node the scheduler favors, so failure to match is not fatal.

   **Simple example:** If required affinity asks for `zone=east` but all nodes are in `west`, the scheduler cannot choose one just because it has spare memory.

   **Command:** `kubectl get nodes -l zone=east` → **Expected output:** `no matching nodes when the required zone label is absent (illustrative label)`

   **Key terms:** [Scheduling](#term-scheduling), [Node selector and affinity](#term-node-selector-and-affinity)

8. How can a taint prevent scheduling?

   **Answer:** A **taint** is a restriction on a node, and a **toleration** is a Pod setting that lets it run despite a matching restriction. For example, a node with `dedicated=training:NoSchedule` is not eligible for a new Pod unless the Pod tolerates that taint. `NoExecute` can also evict existing Pods that do not tolerate it. `PreferNoSchedule` is a preference, not a hard rule. Compare the node's `Taints` with the Pod's `Tolerations` in `kubectl describe`; tolerating a taint does not require Kubernetes to choose that node.

   **Study note:** A taint is a restriction on a node. A matching toleration gives a Pod permission to be considered despite it; `NoSchedule` does not by itself evict existing Pods.

   **Simple example:** A node tainted `dedicated=lab:NoSchedule` does not accept a new Pod that lacks a matching toleration.

   **Command:** `kubectl describe node NODE` → **Expected output:** `Taints: dedicated=lab:NoSchedule (illustrative; replace NODE)`

   **Key terms:** [Scheduling](#term-scheduling), [Taint and toleration](#term-taint-and-toleration)

9. Does a toleration select a node?

   **Answer:** No. A toleration lets the scheduler consider a node despite a matching taint, but it does not target that node. Selectors, affinity, available resources, and other scheduling rules still apply.

   **Study note:** Think of a toleration as passing one eligibility check. The scheduler still checks selectors and capacity and may choose any other eligible node.

   **Simple example:** A Pod that tolerates that taint can still end up on an ordinary node if both nodes qualify and the scheduler prefers the ordinary one.

   **Command:** `kubectl -n week17 get pod POD -o wide` → **Expected output:** `NODE may show an ordinary worker even when the Pod tolerates a tainted worker (replace POD)`

   **Key terms:** [Node](#term-node), [Taint and toleration](#term-taint-and-toleration)

10. What PVC state should you check?

    **Answer:** Check whether the PVC is `Bound` or `Pending`, then inspect its StorageClass, requested size, and Events. A `Pending` PVC can indicate provisioning trouble, but with `WaitForFirstConsumer` it may legitimately wait for a Pod placement decision.

    **Study note:** A PersistentVolumeClaim requests storage. `Bound` means a volume has been assigned; a pending claim might be waiting for provisioning or for the Pod's first placement.

    **Simple example:** If `kubectl -n week17 get pvc` shows `Pending` for `app-data`, describe that claim next to see what it is waiting for.

    **Command:** `kubectl -n week17 get pvc` → **Expected output:** `STATUS Pending for an unbound claim such as app-data, if present`

    **Key terms:** [PVC](#term-pvc)

11. How does scheduling failure differ from image pulling?

    **Answer:** A scheduling failure leaves the Pod without a node and typically produces `FailedScheduling`. An image pull failure occurs after assignment, when the kubelet asks the runtime to obtain the image, and produces pull-related Events instead.

    **Study note:** Placement happens first. `FailedScheduling` means no node was chosen; an image pull failure occurs when a chosen node tries to fetch the container package.

    **Simple example:** `unschedulable` has no node and shows `FailedScheduling`; `bad-image` has a node and shows an image pull error.

    **Command:** `kubectl -n week17 get pod unschedulable bad-image -o wide` → **Expected output:** `unschedulable has no node; bad-image does`

    **Key terms:** [Scheduling](#term-scheduling), [Container image](#term-container-image), [Image pull error and backoff](#term-image-pull-error-and-backoff)

12. Why compare requests with allocatable capacity?

    **Answer:** A resource **request** is the CPU or memory amount Kubernetes uses to decide where a Pod fits. **Allocatable** is the amount a node makes available to Pods after accounting for system reservations. If a node has 4 GiB allocatable and existing Pods request 3 GiB, a new Pod requesting 2 GiB does not fit there even if actual memory use is low. Compare the incoming request with `Allocatable` and `Allocated resources` in `kubectl describe node` rather than relying on live usage alone.

    **Study note:** For example, if 4 GiB is allocatable and existing Pods request 3 GiB, a Pod requesting 2 GiB cannot fit there even if live memory use is below 2 GiB.

    **Simple example:** An eligible node has 2 CPU allocatable and 1.5 CPU already requested. A Pod requesting 1 CPU cannot fit there even if live usage is low.

    **Command:** `kubectl describe node NODE` → **Expected output:** `compare Allocatable cpu with Allocated resources CPU Requests (replace NODE)`

    **Key terms:** [Requests and allocatable capacity](#term-requests-and-allocatable-capacity)

13. Why not reduce requests blindly?

    **Answer:** Lower requests can make placement possible while understating what the application needs. Base changes on measured demand and headroom so the scheduler does not pack workloads onto a node that cannot support them under load.

    **Study note:** Smaller requests may make a Pod fit on paper but leave it contending for resources in practice. Compare expected demand with allocatable capacity before changing them.

    **Simple example:** A service regularly needs 1 CPU under load. Lowering its request to 0.1 CPU might make it schedule but can leave it competing for CPU when busy.

    **Command:** `kubectl -n week17 top pod POD` → **Expected output:** `example: 950m CPU in use during load, if Metrics Server is installed (replace POD)`

    **Key terms:** [Requests and allocatable capacity](#term-requests-and-allocatable-capacity)

14. Which command shows node labels, taints, and conditions?

    **Answer:** Run `kubectl describe node NODE_NAME`. Compare its `Labels` and `Taints` with the Pod's placement rules, and check `Conditions`, `Allocatable`, and allocated requests for other placement clues.

    **Study note:** Look for labels that match the Pod's rules, taints that might exclude it, and conditions such as `Ready`. These fields answer separate questions about eligibility.

    **Simple example:** `kubectl describe node worker-1` lets you check for `disk=ssd`, a `NoSchedule` taint, and the `Ready` condition together.

    **Command:** `kubectl describe node NODE` → **Expected output:** `Labels, Taints, Conditions, and Allocatable sections (replace NODE)`

    **Key terms:** [Labels](#term-labels), [Node](#term-node), [Taint and toleration](#term-taint-and-toleration), [Conditions](#term-conditions)

15. What evidence should precede changing a selector?

    **Answer:** Start with the scheduling Event, then compare the Pod's selector with labels, taints, and capacity on the intended nodes. Change the selector only after confirming that it is the mismatch and that the new placement is appropriate.

    **Study note:** Compare the exact selector with actual node labels and the scheduling Event. A missing or mistyped label calls for a different fix than insufficient capacity.

    **Simple example:** If Events say no node matches `disk=ssd`, compare that exact pair with node labels before deciding whether the Pod's selector is wrong.

    **Command:** `kubectl get nodes --show-labels` → **Expected output:** `compare these label pairs with the Pod's requested selector`

    **Key terms:** [Node selector and affinity](#term-node-selector-and-affinity)

### Day 3 — Image Pull Failures

1. What does `ErrImagePull` mean?

   **Answer:** An attempt to download the image failed. Open the Pod Events and read the error attached to that attempt; the result might be a missing manifest, denied registry access, or a DNS failure.

   **Study note:** This is a failure for a specific pull attempt. Go to that Event and distinguish an authentication error from a bad name or unreachable registry.

   **Simple example:** On its first failed pull, `bad-image` may show `ErrImagePull`; an Event can explain that the image registry hostname could not be resolved.

   **Command:** `kubectl -n week17 describe pod bad-image` → **Expected output:** `failed to pull image or failed to resolve registry host in Events`

   **Key terms:** [Image pull error and backoff](#term-image-pull-error-and-backoff)

2. What does `ImagePullBackOff` mean?

   **Answer:** Kubernetes is waiting before retrying a failed image download. The container cannot start from that image yet. Watch for the next pull attempt, but use the earlier failure message to decide what to fix.

   **Study note:** Backoff means Kubernetes waits before trying the same download again. Waiting does not make a nonexistent tag appear or fix a denied credential.

   **Simple example:** After several failures, the kubelet waits between retries; checking ten seconds later can still show `ImagePullBackOff` without another attempt yet.

   **Command:** `kubectl -n week17 get pod bad-image --watch` → **Expected output:** `ErrImagePull may alternate with ImagePullBackOff as retries are delayed`

   **Key terms:** [Image pull error and backoff](#term-image-pull-error-and-backoff)

3. Is `ImagePullBackOff` the root cause?

   **Answer:** The reason for the failure is in the pull error, not the backoff status. Compare the detailed Event with the image reference: if the registry cannot be resolved, changing the tag will not help; if it answers `manifest unknown`, check whether that repository and tag were published.

   **Study note:** Work backward to the first detailed error. If the hostname cannot be resolved, checking whether a tag exists is premature because the node has not reached the registry.

   **Key terms:** [Image pull error and backoff](#term-image-pull-error-and-backoff), [Symptom and root cause](#term-symptom-and-root-cause)

   **Worked example:** For `bad-image`, run `kubectl -n week17 describe pod bad-image` and read the detailed pull error. The lab uses the intentionally invalid registry `example.invalid`, so a name-resolution error points to the registry host, not a missing tag. In contrast, `manifest unknown` from a reachable registry points you toward the repository, tag, or digest. Neither case is fixed by waiting for the backoff alone.

   **Command:** `kubectl -n week17 describe pod bad-image` → **Expected output:** `lookup example.invalid indicates a DNS or registry-host issue, not proof of a missing tag`

4. Where do you see image-pull Events?

   **Answer:** Run `kubectl describe pod POD_NAME` in the Pod's namespace and read the Events at the bottom. Look for the detailed pull error rather than relying on a later backoff message.

   **Study note:** Read the Events section of `kubectl describe pod`. A line naming the registry error usually tells you more than the later `BackOff` line.

   **Simple example:** Look at Events at the end of `kubectl -n week17 describe pod bad-image` for the detailed pull message, not just `Back-off pulling image`.

   **Command:** `kubectl -n week17 describe pod bad-image` → **Expected output:** `read the detailed Warning Event under Events`

   **Key terms:** [Container image](#term-container-image), [Image pull error and backoff](#term-image-pull-error-and-backoff), [Events](#term-events)

5. Which parts of an image reference should you verify?

   **Answer:** Verify the registry host, repository path, image name, and tag or digest against the published artifact. A valid-looking reference can still point at the wrong registry or an unpublished tag.

   **Study note:** A registry is the server, a repository names the image, and a tag or digest identifies a version. A tag is a label; a digest identifies specific content.

   **Simple example:** In `registry.example.com/team/web:v2`, verify the registry `registry.example.com`, repository `team/web`, and tag `v2` separately.

   **Command:** `kubectl -n week17 get pod bad-image -o jsonpath='{.spec.containers[0].image}'` → **Expected output:** `example.invalid/week17:missing`

   **Key terms:** [Container image](#term-container-image), [Registry and image reference](#term-registry-and-image-reference)

6. Why can a valid image name still fail to pull?

   **Answer:** A valid name does not guarantee that the node can resolve, reach, or authenticate to the registry. The exact tag can also be absent, the request can be rate-limited, or the image may not support the node's architecture. Use the pull error to narrow the possibilities.

   **Study note:** A syntactically valid name does not prove the image exists or can be fetched. DNS, credentials, rate limits, and platform support can each fail independently.

   **Simple example:** `registry.example.com/team/web:v2` can be spelled correctly but still return `unauthorized` if the lab's account lacks access.

   **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `unauthorized: authentication required for an otherwise well-formed image reference (replace POD)`

   **Key terms:** [Container image](#term-container-image), [Registry and image reference](#term-registry-and-image-reference)

7. What is `imagePullSecret` for?

   **Answer:** A **registry** stores container images, the packages Kubernetes uses to start containers. A private registry asks for credentials before letting a node download an image. An **image pull Secret** is a Kubernetes object that provides those credentials. The Pod can name it in `spec.imagePullSecrets` or receive the reference from its **ServiceAccount**, its Kubernetes identity. The Secret must be in the same namespace as the Pod. If Events say `unauthorized`, verify the reference and registry permissions without printing the credentials.

   **Study note:** An image pull Secret supplies credentials to the node for the registry. Check the Pod references the correct Secret in its namespace without displaying credential values.

   **Simple example:** A Pod's `imagePullSecrets` can refer to `private-registry` in its own namespace so the kubelet can authenticate without passing credentials to the app.

   **Command:** `kubectl -n week17 get pod POD -o jsonpath='{.spec.imagePullSecrets[*].name}'` → **Expected output:** `private-registry if assigned to that Pod; no credentials are printed (replace POD)`

   **Key terms:** [Image pull Secret](#term-image-pull-secret)

8. Why keep registry credentials out of public manifests?

   **Answer:** Anyone who obtains the credentials can reuse the permissions they grant. Base64 in a Kubernetes Secret manifest does not encrypt the data, so keep real values out of public manifests and use your approved secret-management process.

   **Study note:** Putting a credential in a manifest can expose it through source history or shared output. Encoding a Secret value in base64 does not encrypt it.

   **Simple example:** A base64-encoded registry password committed in a public manifest is still readable by anyone who decodes it.

   **Command:** `kubectl -n week17 get secret private-registry -o custom-columns=NAME:.metadata.name,TYPE:.type` → **Expected output:** `shows the name and Secret type without printing credential data, if it exists`

   **Key terms:** [Manifest](#term-manifest), [Registry and image reference](#term-registry-and-image-reference)

9. What does `imagePullPolicy: Never` do?

   **Answer:** The kubelet will not pull the image from a registry. The exact reference must already be available to the assigned node's runtime, or the container will not start.

   **Study note:** With `Never`, the node must already have the image in the runtime it uses. If not, the container cannot start even if the registry is reachable.

   **Simple example:** With `Never`, a node lacking `web:dev` fails startup rather than downloading it.

   **Command:** `kubectl -n week17 get pod POD` → **Expected output:** `ErrImageNeverPull if policy is Never and the image is absent (replace POD)`

   **Key terms:** [Image pull policy](#term-image-pull-policy)

10. Why is an image in host Docker not necessarily in a VM's containerd?

    **Answer:** Loading or building an image in Docker on the host does not automatically add it to containerd inside the node VM. The kubelet consults the node runtime's image store, so use the lab's supported image import workflow or a registry the node can reach.

    **Study note:** Building an image on your host does not necessarily copy it into the Kubernetes node's runtime. Check or import it with the lab cluster's supported workflow.

    **Simple example:** `docker images` on your laptop may show `web:dev`, but a separate kind node can still lack it until you load it into that cluster.

    **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `image is not present with pull policy of Never, even if it appears in host Docker (replace POD)`

    **Key terms:** [Container image](#term-container-image), [Container runtime and VM](#term-container-runtime-and-vm)

11. What does `IfNotPresent` generally mean?

    **Answer:** The kubelet uses the local image if the node runtime already has it and pulls otherwise. Reusing the same mutable tag can therefore leave different nodes using different cached versions; a digest identifies a specific image.

    **Study note:** `IfNotPresent` reuses a local copy when available. If a mutable tag was republished, different nodes can otherwise use different cached copies.

    **Simple example:** With `IfNotPresent`, a node that already has `web:v1` can start it from cache, while another node may still need to pull it.

    **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `Container image already present on machine when the node reuses its local copy (replace POD)`

    **Key terms:** [Image pull policy](#term-image-pull-policy)

12. What does `Always` generally request?

    **Answer:** On each launch, the kubelet resolves the image reference through the registry. If the resolved digest already exists locally, the runtime can reuse it without downloading the layers again.

    **Study note:** `Always` resolves the image through the registry at launch. If the resolved content is already local it can be reused, so this does not always download all layers.

    **Simple example:** With `Always`, the runtime can resolve `web:v1` to the same digest as last time and reuse the already downloaded layers.

    **Command:** `kubectl -n week17 get pod POD -o jsonpath='{.status.containerStatuses[0].imageID}'` → **Expected output:** `compare the resolved digest between runs (replace POD)`

    **Key terms:** [Image pull policy](#term-image-pull-policy)

13. How can CPU architecture affect pulls?

    **Answer:** The runtime needs an image for the node's platform. For example, an image published only for `linux/amd64` may fail to pull on a `linux/arm64` node with a no-matching-manifest error.

    **Study note:** A node's CPU platform must match a variant in the published image. An image for `linux/amd64` alone may not supply what an `arm64` node needs.

    **Simple example:** A node running `arm64` needs a matching image variant; a tag that only provides `amd64` may report no matching manifest.

    **Command:** `kubectl get nodes -L kubernetes.io/arch` → **Expected output:** `the architecture column can show arm64 or amd64`

    **Key terms:** [CPU architecture](#term-cpu-architecture)

14. What Event may suggest bad credentials?

    **Answer:** A pull Event that says `unauthorized` or `denied` points toward authentication or permissions. Check whether the intended credentials were supplied and whether they grant pull access to the exact repository; the message alone does not prove the password is wrong.

    **Study note:** `unauthorized` or `denied` suggests authentication or access. Check the repository and granted permissions before concluding the credential itself is invalid.

    **Simple example:** `pull access denied` can mean the identity lacks access to that repository. Verify the repository and permissions before rotating credentials.

    **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `pull access denied or unauthorized (illustrative registry Event; replace POD)`

    **Key terms:** [Events](#term-events)

15. What is a safe fix for a wrong image reference?

    **Answer:** Correct the image reference in the owning workload's Pod template, such as the Deployment template. Verify that the rollout completes and that the new Pods use the intended image and become ready.

    **Study note:** Fix the template managing the Pod, not just a generated copy of it. After rollout, verify the replacement uses the expected image and becomes ready.

    **Simple example:** If a Deployment says `web:typo`, correct the tag in its Pod template and verify the replacement Pod reports the expected image and `Ready`.

    **Command:** `kubectl -n week17 rollout status deployment/APP` → **Expected output:** `deployment successfully rolled out after correcting the template image (replace APP)`

    **Key terms:** [Container image](#term-container-image), [Registry and image reference](#term-registry-and-image-reference)

### Day 4 — CrashLoopBackOff

1. What does `CrashLoopBackOff` describe?

   **Answer:** `CrashLoopBackOff` is a container waiting reason that can appear in the Pod's `STATUS` column. The **kubelet**, the Kubernetes agent on the assigned node, has been trying to restart a container that keeps terminating. **Backoff** means waiting between retries rather than restarting continuously. It does not tell you whether the program exited on its own or Kubernetes stopped it. Look for `Last State` in `kubectl describe pod` to see how the previous run ended, and check previous logs for what the program reported before it stopped.

   **Study note:** The application or container keeps stopping and Kubernetes increases the delay between restarts. Read `Last State` and the previous logs to find the reason.

   **Simple example:** A container exits on each attempt; soon the Pod listing shows `CrashLoopBackOff` because Kubernetes is delaying the next restart.

   **Command:** `kubectl -n week17 get pod bad-command -w` → **Expected output:** `repeated failures can show CrashLoopBackOff and a rising restart count`

   **Key terms:** [CrashLoopBackOff](#term-crashloopbackoff)

2. Is it a root-cause diagnosis?

   **Answer:** No. The same status can follow a bad command, invalid configuration, a memory kill, or a liveness failure. Use the last termination reason, previous logs, and Events to distinguish them.

   **Study note:** The status cannot distinguish a broken command, memory termination, or repeated liveness failure. Use an exit reason, Event, or prior log to support one explanation.

   **Key terms:** [Symptom and root cause](#term-symptom-and-root-cause)

   **Worked example:** For `bad-command`, `kubectl -n week17 logs bad-command -c app --previous` may show `command-that-does-not-exist: not found`. If `describe` shows exit code `127`, that supports the explanation that the shell started but could not find its command. `OOMKilled` would instead point toward memory, and a liveness failure followed by a `Killing` event would point toward the probe.

   **Command:** `kubectl -n week17 describe pod bad-command` → **Expected output:** `Last State: Terminated; Exit Code: 127 is a clue, not a diagnosis by itself`

3. How do you read current container logs?

   **Answer:** Run `kubectl logs POD -c CONTAINER` in the Pod's namespace. The `-c` flag selects the container, and omitting `--previous` asks for logs from its current instance.

   **Study note:** Use `-c CONTAINER` to select the application container if there are several. Without `--previous`, kubectl requests output from its current run.

   **Simple example:** For a Pod with containers `web` and `sidecar`, use `kubectl -n week17 logs POD -c web` to read the current web run only.

   **Command:** `kubectl -n week17 logs bad-command -c app` → **Expected output:** `attempts to read the latest app container's output`

   **Key terms:** [Container](#term-container), [Logs and previous instance](#term-logs-and-previous-instance)

4. What does `--previous` request?

   **Answer:** It changes which run you read: the last terminated instance of the selected container in this Pod instead of its current instance. It cannot fetch logs from a deleted or replaced Pod.

   **Study note:** The flag switches to the last terminated run in the same Pod. If the Pod itself was deleted, use a retained log system if your lab or environment has one.

   **Simple example:** If the last `web` run exited but a new run is active, `logs POD -c web --previous` asks for output from the terminated run.

   **Command:** `kubectl -n week17 logs bad-command -c app --previous` → **Expected output:** `retrieves the prior terminated app run, if available`

   **Key terms:** [Previous container instance](#term-previous-container-instance)

5. What does exit code 1 generally indicate?

   **Answer:** Exit code `1` usually signals a generic application or command error. It does not identify the cause by itself, so read the previous logs and inspect the configured command and arguments.

   **Study note:** Code `1` usually means a program signaled failure, but it is not a specific diagnosis. Read what it printed and compare the arguments it received.

   **Simple example:** An app exits `1` after printing `configuration file invalid`. The message identifies what to inspect; `1` alone does not.

   **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `Last State: Terminated; Exit Code: 1 (illustrative; use logs for the reason and replace POD)`

   **Key terms:** [Exit code](#term-exit-code)

6. Why inspect command and arguments?

   **Answer:** Kubernetes `command` and `args` can override the image's defaults. A missing executable may prevent startup altogether, while an invalid argument can cause the process to start and exit immediately.

   **Study note:** The command selects the program; arguments tell it what to do. A nonexistent executable may not start, while a valid program with a bad flag can start and exit.

   **Simple example:** The shell starts with `sh -c`, but the command string names a program that does not exist. Fix the command rather than changing the image by guesswork.

   **Command:** `kubectl -n week17 get pod bad-command -o jsonpath='{.spec.containers[0].command} {.spec.containers[0].args}'` → **Expected output:** `shows the configured shell command and arguments`

   **Key terms:** [Command and arguments](#term-command-and-arguments)

7. How can a missing ConfigMap or Secret break startup?

   **Answer:** A missing required ConfigMap, Secret, or key can prevent the kubelet from configuring the container or mounting a volume. In that case, Pod Events usually provide better evidence than application logs because the process may not have started.

   **Study note:** A ConfigMap stores ordinary settings; a Secret is for sensitive settings. Referencing a required missing object or key can block startup before there are app logs.

   **Simple example:** If the Pod requires ConfigMap `app-settings` and it is absent, Events may name the missing object before the app produces any logs.

   **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `configmap "app-settings" not found (illustrative; replace POD)`

   **Key terms:** [ConfigMap](#term-configmap), [Secret](#term-secret)

8. How can invalid mounted configuration cause a crash?

   **Answer:** A file can mount correctly but still contain invalid syntax or values. If the application validates the file at startup, it may exit every time it reads it; previous logs can point to the exact setting it rejected.

   **Study note:** A mount makes files available inside the container. A file may mount successfully but still fail validation when the app reads it during startup.

   **Simple example:** A volume can mount `config.yaml` successfully, then the app can exit because `port: banana` is not a number.

   **Command:** `kubectl -n week17 logs POD -c app --previous` → **Expected output:** `error parsing config.yaml: port must be a number (illustrative app output; replace POD)`

   **Key terms:** [Mount](#term-mount)

9. What does `Last State` show?

   **Answer:** `Last State` in `kubectl describe pod` records the container's previous state. If it terminated, inspect the reason, exit code, and timestamps; for example, `OOMKilled` points to a different investigation than a generic `Error`.

   **Study note:** `Last State` is about the previous run, not the currently waiting or running one. The reason and exit code can distinguish an application error from `OOMKilled`.

   **Simple example:** `Last State: Terminated, Reason: OOMKilled` means Kubernetes recorded a memory-related termination for the previous run.

   **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `Last State: Terminated; Reason: OOMKilled (illustrative; replace POD)`

   **Key terms:** [Last State and restart count](#term-last-state-and-restart-count)

10. What does restart count tell you?

    **Answer:** It counts restarts for a container in this Pod. Compare two observations: a rising number indicates the failure is still happening, whereas a stable number may be from an earlier incident. Read `Last State` and Events to identify the cause.

    **Study note:** Compare two readings of the restart count. A rising count indicates the issue is recurring; a stable nonzero count may be evidence of an earlier incident.

    **Simple example:** A restart count moving from 3 to 5 during observation shows the issue is ongoing; a stable count of 3 does not prove new restarts.

    **Command:** `kubectl -n week17 get pod bad-command --watch` → **Expected output:** `RESTARTS can increase from 3 to 4 while watching`

    **Key terms:** [Last State and restart count](#term-last-state-and-restart-count)

11. Why can a successful one-shot command be wrong in a Deployment?

    **Answer:** A Deployment uses `restartPolicy: Always`, so even a process that finishes successfully is restarted. A finite task usually belongs in a Job, which can record successful completion instead of running the task repeatedly.

    **Study note:** A Deployment expects its containers to keep running and restarts them on exit. A Job is a better fit for work that should run once and finish successfully.

    **Simple example:** A container that runs `echo done` exits successfully but will not keep a web Deployment serving. Use a Job for an intentional one-time task.

    **Expected output:** `Last State: Terminated; Reason: Completed; Exit Code: 0 (a one-shot command in a Deployment may still repeatedly restart)`

    **Key terms:** [Deployment](#term-deployment), [Command and arguments](#term-command-and-arguments)

12. Why inspect Events as well as logs?

    **Answer:** Logs describe what the application wrote; Events describe actions and failures Kubernetes observed. A probe-triggered restart or a failed mount may show up in Events even when the application wrote nothing useful.

    **Study note:** A process log can say why configuration parsing failed. Events can instead describe a failed mount or a probe-triggered restart, even with no useful app output.

    **Simple example:** The app log only says `starting`, but Events show a repeating liveness failure. That gives you another explanation to investigate.

    **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `a Killing Event can identify a liveness failure even when the logs are quiet (replace POD)`

    **Key terms:** [Events](#term-events), [Logs and previous instance](#term-logs-and-previous-instance)

13. When may previous logs be unavailable?

    **Answer:** Previous logs can be missing if the container never started, has not restarted, or its old log file is no longer retained. The flag cannot recover logs from a deleted Pod; check `Last State`, Events, or centralized logging instead.

    **Study note:** There may be no prior terminated run, or the old log can be unavailable. Use the termination reason and Events rather than assuming a missing log means no failure.

    **Simple example:** If a rollout replaced the old Pod, `--previous` on the replacement cannot retrieve the earlier Pod's logs.

    **Command:** `kubectl -n week17 logs POD -c app --previous` → **Expected output:** `no previous run for this new Pod, even if the Pod it replaced had logs (replace POD)`

    **Key terms:** [Logs and previous instance](#term-logs-and-previous-instance)

14. Why inspect the Pod's owner?

    **Answer:** A generated Pod gets its configuration from a controller's template. In a Deployment, follow the Pod's ReplicaSet owner to the Deployment and update the template there so replacement Pods inherit the fix.

    **Study note:** A Deployment's Pods come from a template through a ReplicaSet. If you delete a generated Pod, the owner can recreate it with the same broken configuration.

    **Simple example:** If a Pod is owned by a ReplicaSet from a Deployment, changing the Deployment template keeps the correction in future Pods too.

    **Command:** `kubectl -n week17 get pod POD -o jsonpath='{.metadata.ownerReferences[0].kind}/{.metadata.ownerReferences[0].name}'` → **Expected output:** `ReplicaSet/web-abc for a typical Deployment-managed Pod (replace POD)`

    **Key terms:** [Resource ownership](#term-resource-ownership), [Pod](#term-pod)

15. What is a safe first fix after identifying the cause?

    **Answer:** Change the setting identified by the evidence in its source, such as correcting an invalid argument in the owning workload's template. Then verify that the replacement becomes ready and that the restart count stops growing.

    **Simple example:** If logs say `unknown flag --prt`, correct just that argument in the template and observe the replacement before tuning probes.

    **Command:** `kubectl -n week17 rollout status deployment/APP` → **Expected output:** `check that the corrected app command rolled out successfully (replace APP)`

    **Study note:** Make one change tied to the evidence, such as correcting a bad argument in the owning template. Verify the new instance becomes ready and stops restarting.

### Day 5 — Probe Failures

1. What does readiness determine?

   **Answer:** **Readiness** says whether a Pod can accept requests now. A **Service** gives clients a stable way to reach a group of Pods and normally avoids Pods marked not ready. A **readiness probe** is a periodic check by the node's Kubernetes agent, such as an HTTP request to `/ready`. A web server can be running and answer `/ready` with `503` while it loads configuration. That keeps it out of normal Service routing without restarting the container.

   **Study note:** Readiness is about accepting traffic, not merely having a running process. An app can temporarily fail readiness while warming up without needing to restart.

   **Simple example:** A web process can be running while it loads data; readiness tells the Service to wait before sending it requests.

   **Command:** `kubectl -n week17 get pod POD` → **Expected output:** `READY 0/1 while the process is running but not ready for traffic (replace POD)`

   **Key terms:** [Readiness](#term-readiness)

2. What happens to Service traffic when readiness fails?

   **Answer:** After a readiness failure is recorded, the Pod's endpoint is marked not ready and is normally excluded from Service routing. The container keeps running and can become eligible again when readiness recovers.

   **Study note:** A Service is a stable front door to a group of Pods. An endpoint marked not ready is normally skipped when that Service sends traffic.

   **Simple example:** If a Service has two Ready backends and one fails readiness, normal new Service traffic can continue going to the other one.

   **Command:** `kubectl -n week17 get endpointslices -l kubernetes.io/service-name=web -o yaml` → **Expected output:** `one backend may show ready: false while a second one is still ready (if the example Service exists)`

   **Key terms:** [Readiness](#term-readiness), [Service](#term-service)

3. What does liveness determine?

   **Answer:** Liveness checks whether restarting a container is appropriate because it is unhealthy, for example when it is deadlocked. It should not fail just because a temporary external dependency makes the app unable to serve requests.

   **Study note:** Liveness asks whether Kubernetes should restart the container. An app can be alive but not ready, such as while it waits for a necessary dependency.

   **Simple example:** A liveness check can detect a web process that still exists but no longer answers its health endpoint, and trigger a restart after repeated failures.

   **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `Liveness probe failed under Events when the configured health check fails (replace POD)`

   **Key terms:** [Liveness](#term-liveness)

4. What happens after repeated liveness failures?

   **Answer:** A **liveness probe** is a periodic check used to decide whether a container should be restarted. `failureThreshold` is the number of consecutive failed checks required before acting. With a threshold of 3, two failures followed by a success do not trigger a restart. Three failures in a row cause the **kubelet** (the node's Kubernetes agent) to stop that container and apply its restart policy. Look for a liveness failure and a corresponding `Killing` Event; a rising restart count alone does not explain why it restarted.

   **Study note:** `failureThreshold` counts consecutive failures. A success interrupts the sequence; once the threshold is reached, the kubelet stops the container and applies its restart policy.

   **Simple example:** With `failureThreshold: 3`, three consecutive liveness failures cause the kubelet to stop the container; a successful check between failures resets the sequence.

   **Command:** `kubectl -n week17 get pod POD --watch` → **Expected output:** `a series of failed liveness probes can be followed by an increased restart count (replace POD)`

   **Key terms:** [Liveness](#term-liveness)

5. Does readiness failure normally restart the container?

   **Answer:** No. A readiness failure marks the Pod unready for normal Service traffic but leaves the container running so it can recover. Liveness or startup failures can trigger a restart instead.

   **Study note:** Readiness changes traffic eligibility. A readiness failure with zero restarts is expected if the app remains running and has not failed another restart-triggering check.

   **Key terms:** [Readiness](#term-readiness), [Container](#term-container)

   **Worked example:** Suppose `/ready` returns `503` while an app loads data. `kubectl get pods` can show `Running`, `0/1` ready, and a restart count of `0`. Now suppose the liveness endpoint repeatedly fails: after the failure threshold, look for a liveness-related `Killing` event and a rising restart count. The HTTP failure is similar, but the probe type determines what Kubernetes does.

   **Expected output:** `READY 0/1, STATUS Running, RESTARTS 0 when only readiness is failing (illustrative get pods output)`

6. What is a startup probe for?

   **Answer:** A startup probe gives the app time to initialize before liveness and readiness probes begin. Once it succeeds, the other configured probes take over; if it exhausts its failure threshold, the kubelet stops the container.

   **Study note:** A startup probe gives slow initialization its own window. Liveness and readiness probes wait until it succeeds, so they do not react too early.

   **Simple example:** A startup probe lets an app spend 40 seconds loading data before liveness checks begin.

   **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `Startup probe failed can appear during initial startup before liveness checks begin (replace POD)`

   **Key terms:** [Startup probe](#term-startup-probe), [Probe](#term-probe)

7. Why can it help a slow-starting app?

   **Answer:** A slow app may not expose its health endpoint immediately. A startup probe lets it finish initialization without relaxing liveness checks for the rest of the container's lifetime.

   **Study note:** A slow app might spend a minute loading data before it can answer any probe. A startup probe can accommodate that without making liveness checks slow forever.

   **Simple example:** Instead of delaying every later liveness decision, give a slowly starting app its own startup budget and use normal liveness checks afterward.

   **Expected output:** `Startup probe HTTP 503 while loading data, then HTTP 200; readiness and liveness can run after that success (illustrative output)`

   **Key terms:** [Startup probe](#term-startup-probe)

8. What should you verify about probe path and port?

   **Answer:** Check that the app listens on the configured container port and that the probe targets the intended path and scheme. A healthy app can still fail an HTTP probe if the path returns `404` or the port refuses connections.

   **Study note:** The path is the URL part such as `/ready`; the port identifies the app's listener. A wrong path can return `404` and a wrong port may refuse connections.

   **Simple example:** If the app serves `/ready` on 8080, a readiness probe pointed at `/health` on port 80 checks the wrong endpoint.

   **Command:** `kubectl -n week17 get pod POD -o jsonpath='{.spec.containers[0].readinessProbe.httpGet}'` → **Expected output:** `compare the printed path and port with the actual listener (replace POD)`

   **Key terms:** [Probe](#term-probe), [Port and listener](#term-port-and-listener), [HTTP and path](#term-http-and-path)

9. Where are probe failures reported?

   **Answer:** Look for `Unhealthy` Events in `kubectl describe pod POD_NAME`. The message can distinguish a timeout, connection refusal, or HTTP error; the readiness condition and restart count show the effect.

   **Study note:** Use `kubectl describe pod` and read the exact probe message. `connection refused` suggests a different check from an HTTP `503` response.

   **Simple example:** `kubectl describe pod` might list `Readiness probe failed: HTTP probe failed with statuscode: 503` under Events.

   **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `Readiness probe failed: HTTP probe failed with statuscode: 503 (illustrative Event; replace POD)`

   **Key terms:** [Probe](#term-probe)

10. Why can `/` be a poor readiness endpoint?

    **Answer:** A static homepage can return `200` even when the application cannot handle real requests. Prefer a dedicated readiness endpoint that checks what the app actually needs to serve its workload.

    **Study note:** A homepage can be cached or static even when the app cannot perform its main task. A readiness endpoint should reflect the ability to handle the requests that matter.

    **Simple example:** `/` can serve a static welcome page with `200 OK` while the database connection the app needs is unavailable.

    **Expected output:** `GET / -> HTTP 200; GET /ready -> HTTP 503 when the app cannot connect to its database (illustrative HTTP responses)`

    **Key terms:** [Readiness](#term-readiness), [EndpointSlice and endpoint](#term-endpointslice-and-endpoint)

11. What does `initialDelaySeconds` control?

    **Answer:** `initialDelaySeconds` sets how long to wait before starting the probe after the container starts. If a startup probe is configured, liveness and readiness probing also wait for it to succeed.

    **Study note:** This is how long Kubernetes waits before starting that probe after container start. An initial delay is not how often it checks or how long one check may take.

    **Simple example:** With an initial delay of 15 seconds, the kubelet waits before starting that probe instead of checking immediately at container start.

    **Command:** `kubectl -n week17 get pod POD -o jsonpath='{.spec.containers[0].livenessProbe.initialDelaySeconds}'` → **Expected output:** `15 for a configured 15-second initial delay (replace POD)`

    **Key terms:** [Probe timing](#term-probe-timing)

12. What does `periodSeconds` control?

    **Answer:** `periodSeconds` sets how often a probe normally runs; `timeoutSeconds` limits one attempt. A shorter period detects repeated failures sooner but runs the check more often.

    **Study note:** This controls the interval between checks. A shorter interval detects repeated failures faster, but also makes the app handle probe requests more frequently.

    **Simple example:** `periodSeconds: 10` sets the normal interval between probe attempts; it does not give one request ten seconds to answer.

    **Command:** `kubectl -n week17 get pod POD -o jsonpath='{.spec.containers[0].livenessProbe.periodSeconds}'` → **Expected output:** `10 when checks are scheduled at a 10-second interval (replace POD)`

    **Key terms:** [Probe timing](#term-probe-timing)

13. How can an aggressive liveness probe worsen an outage?

    **Answer:** A tight timeout or low failure threshold can restart a busy or recovering app before it stabilizes. That can reduce healthy capacity and push more load onto the remaining replicas, making the outage worse.

    **Study note:** If a busy app takes slightly longer than usual to answer, an aggressive check can restart it while it is recovering. That reduces healthy capacity during the outage.

    **Simple example:** Under load, slow health responses can cause a tight liveness probe to restart working replicas, leaving fewer replicas to handle the same traffic.

    **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `repeated Liveness probe failed and Killing Events during a spike warrant checking probe timing (replace POD)`

    **Key terms:** [Probe](#term-probe), [Liveness](#term-liveness)

14. What does a probe timeout mean?

    **Answer:** The check did not finish successfully within `timeoutSeconds`. It does not prove the process is dead; compare probe latency, application load, and Events before deciding whether the app or the threshold is at fault.

    **Study note:** The probe did not complete within its allowed time. Check app response times and load; a timeout alone does not establish that the process is dead.

    **Simple example:** A health endpoint that normally takes 2 seconds can time out with `timeoutSeconds: 1` even though the process is still running.

    **Expected output:** `Liveness probe failed: context deadline exceeded (illustrative Event; the process may still be alive)`

    **Key terms:** [Probe](#term-probe), [Probe timing](#term-probe-timing), [Refusal and timeout](#term-refusal-and-timeout)

15. How should thresholds be chosen?

    **Answer:** Measure startup and probe response times under realistic load, then pick settings that tolerate normal variation while still detecting real failures promptly. Tune startup, readiness, and liveness separately because their failures have different consequences.

    **Study note:** Measure startup and response times under realistic load. Allow normal slow starts and brief spikes without delaying detection of a genuine failure too long.

    **Simple example:** If measured startup usually takes 25 seconds and occasionally takes 40, give the startup probe room for the slower case and verify it under realistic load.

    **Command:** `kubectl -n week17 get pod POD -o jsonpath='{.spec.containers[0].startupProbe}'` → **Expected output:** `compare its timeout, period, and threshold with measured startup time (replace POD)`

    **Key terms:** [Probe timing](#term-probe-timing)

### Day 6 — Timed Diagnosis Lab

1. What should you verify before investigating each test Pod?

   **Answer:** Confirm that your context points to the practice cluster and that the namespace and Pod name match the test. Record status, readiness, and restarts so you can compare them after a change.

   **Study note:** Confirm `kind-week17` if using the lab's kind cluster, the `week17` namespace, and the exact Pod name. Record status and restarts before making a change.

   **Simple example:** Check the context and namespace, then select `bad-command` by name rather than interpreting Events from every Pod at once.

   **Command:** `kubectl -n week17 get pod bad-command -o wide` → **Expected output:** `confirm the exact practice Pod after checking the context`

   **Key terms:** [Pod](#term-pod)

2. Why investigate one broken Pod at a time?

   **Answer:** A Pending Pod and a crashing Pod need different evidence. Work on one at a time so each Event, log, and fix stays tied to the correct Pod and its observed failure.

   **Study note:** One Pod might not have a node; the other can start and immediately fail. Treat their Events and logs as separate evidence rather than combining them.

   **Simple example:** `bad-image` needs its registry pull investigated; `bad-command` needs its exit message. Checking one at a time keeps those clues separate.

   **Command:** `kubectl -n week17 describe pod bad-image` → **Expected output:** `focus first on this Pod's image-pull Event, not the other Pod's selector problem`

   **Key terms:** [Pod](#term-pod)

3. What evidence helps diagnose an impossible selector?

   **Answer:** Look for a selector mismatch in `FailedScheduling`, then compare the Pod's `nodeSelector` key and value with the labels on eligible nodes. That gives you direct evidence that the rule, rather than a container failure, is blocking placement.

   **Study note:** Read the requested `nodeSelector` and compare its exact label pair with eligible nodes. A matching `FailedScheduling` message tells you the rule prevented placement.

   **Simple example:** The Pod requests `disk=nonexistent`, no node has that label, and the Event says the selector did not match. Together those facts support the diagnosis.

   **Command:** `kubectl -n week17 describe pod unschedulable` → **Expected output:** `compare Node-Selectors with the FailedScheduling Events`

   **Key terms:** [Node selector and affinity](#term-node-selector-and-affinity)

4. Why may logs be absent for an unscheduled Pod?

   **Answer:** An unscheduled Pod has no node running its container, so there is no application output to read. Use the scheduling condition and Events instead of treating absent logs as a logging failure.

   **Study note:** No assigned node means no container process ran to produce output. The scheduler's Event is evidence even when the logging command has nothing to show.

   **Key terms:** [Pod](#term-pod), [Scheduling](#term-scheduling), [Logs and previous instance](#term-logs-and-previous-instance)

   **Worked example:** Compare the two timed-lab Pods before making changes. For `unschedulable`, record the unassigned node and selector mismatch. For `bad-command`, record that a node was assigned, then look at the prior container output and termination status. This gives you two different causes even though neither Pod becomes ready.

   **Command:** `kubectl -n week17 get pod unschedulable -o wide` → **Expected output:** `NODE <none> explains why no container has run to produce logs`

5. What evidence helps diagnose a nonexistent command?

   **Answer:** Check container state and Events for a runtime error such as an executable not being found, then compare the configured command and arguments with the image's expected entry point. Logs and exit status can help when a shell or process actually started.

   **Study note:** In `bad-command`, the shell can start and report `not found`. Exit code `127` is a clue in that shell scenario; if the executable itself cannot launch, inspect Events instead.

   **Simple example:** For the lab's `sh -c` case, a previous log can say `not found` and the terminated run can show exit code `127`.

   **Command:** `kubectl -n week17 logs bad-command -c app --previous` → **Expected output:** `command-that-does-not-exist: not found`

   **Key terms:** [Command and arguments](#term-command-and-arguments)

6. Why inspect current and previous logs?

   **Answer:** Current logs tell you what the latest start is doing. Previous logs can show the error immediately before the last termination, which may no longer be visible in the new instance's output.

   **Study note:** The current run can show only a new startup banner. Compare previous logs with `Last State` to see what happened before the restart.

   **Simple example:** Current output shows a fresh startup line; previous output shows the command that failed. Check both before assuming the restart solved it.

   **Command:** `kubectl -n week17 logs bad-command -c app --previous` → **Expected output:** `unlike current logs, this shows the end of the last terminated run when retained`

   **Key terms:** [Logs and previous instance](#term-logs-and-previous-instance)

7. What does `FailedScheduling` tell you?

   **Answer:** `FailedScheduling` reports why the scheduler could not place the Pod in that attempt. Read the message for specifics such as insufficient memory, an untolerated taint, or a selector mismatch.

   **Study note:** This Event reports why a scheduling attempt failed, such as no matching labels or insufficient resources. Read the message rather than inferring the cause from the name alone.

   **Simple example:** `FailedScheduling` with `Insufficient memory` points you toward requests and node capacity, not toward downloading a different image.

   **Command:** `kubectl -n week17 describe pod unschedulable` → **Expected output:** `FailedScheduling reports which placement constraints prevented a node from being selected`

   **Key terms:** [FailedScheduling](#term-failedscheduling)

8. Why record a root cause rather than a symptom?

   **Answer:** A symptom like `Pending` describes what you see, not what you should change. Recording the verified cause, such as a selector with no matching nodes, makes the remediation and follow-up check specific.

   **Study note:** `Pending` is what you observe; a selector with no matching nodes is an explanation backed by evidence. Fixing the latter addresses the cause instead of just replacing the Pod.

   **Simple example:** Write `the selector matched zero nodes`, supported by labels and Events, rather than `the Pod was Pending` as the cause.

   **Expected output:** `0/2 nodes are available: 2 node(s) didn't match Pod's node affinity/selector (the evidence behind a Pending symptom)`

   **Key terms:** [Symptom and root cause](#term-symptom-and-root-cause)

9. What does “smallest safe fix” mean?

   **Answer:** Change the setting that explains the failure, leaving unrelated settings alone. For example, correct a mistyped selector in the practice Pod specification rather than relabeling nodes to make it fit.

   **Simple example:** Correct just the practice Pod's mistaken selector; do not relabel every node or alter unrelated workloads.

   **Command:** `kubectl diff -f corrected-pod.yaml` → **Expected output:** `review that the proposed lab manifest only changes the offending selector before recreating the practice Pod`

   **Study note:** Change only the field that caused the error. In the selector exercise, correcting the practice Pod is narrower than editing labels used by other workloads.

10. Should you add the fictional label to a node to clear the test?

    **Answer:** No. A node label can affect other Pods' scheduling and would hide the intentionally invalid selector you are meant to diagnose. Correct the practice Pod's specification without changing shared node settings.

    **Study note:** Changing a node label can change placement for unrelated Pods. In this exercise the incorrect Pod rule is the object of the lesson, so leave shared node settings alone.

    **Simple example:** Adding the fictional label might make this test pass but could also make the node eligible for other Pods. Leave node labels alone in this exercise.

    **Command:** `kubectl get nodes --show-labels` → **Expected output:** `check labels without changing shared node settings`

    **Key terms:** [Labels](#term-labels), [Node](#term-node)

11. Why capture evidence before editing?

    **Answer:** A replacement Pod may not have the original container logs or the same Events. Save the Pod name, time, and exact error first so you can compare the repaired workload with the actual failure.

    **Simple example:** Copy the previous `not found` log before replacing the Pod so you can show which startup error the correction addressed.

    **Command:** `kubectl -n week17 logs bad-command -c app --previous` → **Expected output:** `save the exact not-found message before replacing the Pod`

    **Study note:** When a Pod is replaced, its local evidence can disappear from kubectl. Save exact messages first so your before-and-after comparison is meaningful.

12. What should you verify after a fix?

    **Answer:** Check that the original failure is no longer recurring, the workload reaches its expected status, and a simple functional check passes. A Pod that merely changes from `Pending` to `Running` is not necessarily ready.

    **Simple example:** After correcting the selector, verify a node was assigned, the Pod became Ready, and the application answers its expected request.

    **Command:** `kubectl -n week17 get pod POD -o wide` → **Expected output:** `after the fix, confirm NODE is assigned and READY reaches 1/1 (replace POD)`

    **Study note:** Verify both the original failure and actual behavior. A container without new restarts might still be unready or unable to serve a request.

13. Why use a disposable namespace and cluster?

    **Answer:** A practice namespace groups the test resources so you can investigate and clean them up without confusing them with real workloads. A disposable cluster adds isolation from shared nodes and cluster-wide settings that a namespace alone cannot provide.

    **Study note:** A practice namespace groups namespaced objects for cleanup. A disposable cluster also keeps the exercise off shared nodes and away from real cluster-wide settings.

    **Simple example:** If you accidentally remove a practice object, a dedicated lab cluster keeps the mistake away from shared workloads.

    **Command:** `kubectl config current-context` → **Expected output:** `verify kind-week17 rather than a shared cluster before the exercise`

    **Key terms:** [Namespace](#term-namespace), [Cluster](#term-cluster)

14. What skill does a diagnosis timer practice?

    **Answer:** The timer practices getting to useful evidence quickly: confirm the target, classify the symptom, then choose the next check. It is not a reason to skip verification or try several speculative fixes at once.

    **Simple example:** In five minutes, identify whether a Pod has a node and pick the next evidence source: scheduling Events or container startup details.

    **Command:** `kubectl -n week17 get pods -o wide` → **Expected output:** `use NODE to choose quickly between placement Events and startup evidence`

    **Study note:** The timer trains you to choose evidence quickly: confirm the target, classify the symptom, and pick the next check. It does not replace verification.

15. What should be cleaned up afterward?

    **Answer:** For the timed lab, remove only the named practice Pods from the verified lab namespace. Do not delete the whole namespace at this stage; namespace cleanup is a separate step in the Day 7 challenge.

    **Simple example:** Remove the deliberately broken practice Pods after the exercise; keep any other lab objects you still need until the final cleanup.

    **Command:** `kubectl -n week17 get pod bad-image bad-command unschedulable` → **Expected output:** `after scoped cleanup, NotFound for the practice Pods you removed`

    **Study note:** Remove only the named practice Pods after checking context and namespace. The guide treats deleting the entire lab namespace as a later cleanup step.

### Day 7 — Review Challenge

1. What are the first three read-only checks for a broken Pod?

   **Answer:** Verify the cluster context and namespace, list Pods to confirm the exact name and symptom, then describe that Pod. Its conditions and Events tell you whether to look next at scheduling, image setup, or container logs.

   **Study note:** First confirm the target, then list Pods, then describe the exact Pod. This narrows your investigation before you decide whether logs will be useful.

   **Key terms:** [Pod](#term-pod)

   **Worked example:** If a replacement Pod is `Running` but shows `0/1` ready and has no new restarts, inspect readiness before declaring the repair complete. If the original error is gone but a new readiness error appears, record both results: the original failure was addressed, but the workload is not healthy yet.

   **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `after checking context and listing Pods, read this specific Pod's Events (replace POD)`

2. How do you list Events in timestamp order?

   **Answer:** Run `kubectl -n week17 get events --sort-by=.metadata.creationTimestamp` to sort Event objects from oldest to newest by creation time. Repeated occurrences can update an existing Event, so creation order is not a complete history of every occurrence.

   **Study note:** Sorting by creation timestamp orders Event objects, not every repeated occurrence. Check the message, count, and latest observation when a problem repeats.

   **Simple example:** `kubectl -n week17 get events --sort-by=.metadata.creationTimestamp` lists Event objects by creation time; inspect the detailed occurrence information if an Event repeated.

   **Command:** `kubectl -n week17 get events --sort-by=.metadata.creationTimestamp` → **Expected output:** `Events ordered by creation time, oldest first`

   **Key terms:** [Events](#term-events)

3. What does `ImagePullBackOff` mean?

   **Answer:** Read it as "the image could not be pulled, and the next attempt is delayed." In a review scenario, distinguish this from `CrashLoopBackOff`: an image pull failure happens before the affected container starts, so Pod Events are a better first source than that container's logs.

   **Study note:** The retry delay follows a failed download, before that container starts. An earlier pull Event explains why; app logs may not exist yet.

   **Simple example:** A bad tag produces a pull Event and then a retry delay. The app has not started, so checking its own logs is not the next useful step.

   **Command:** `kubectl -n week17 describe pod bad-image` → **Expected output:** `original pull error followed by Back-off pulling image`

   **Key terms:** [Image pull error and backoff](#term-image-pull-error-and-backoff)

4. How does Pending differ from CrashLoopBackOff?

   **Answer:** `Pending` is a Pod phase: placement or setup may still be incomplete. `CrashLoopBackOff` indicates a container has repeatedly terminated and its restart is delayed. Compare node assignment and setup Events for the former with last termination state and previous logs for the latter.

   **Study note:** `Pending` points to incomplete scheduling or startup setup. `CrashLoopBackOff` points to repeated termination and delayed restarts. Node assignment and termination details tell you which to investigate.

   **Simple example:** An unassigned Pod is Pending while waiting for placement; a started container that keeps exiting can show CrashLoopBackOff.

   **Command:** `kubectl -n week17 get pod unschedulable bad-command -o wide` → **Expected output:** `compare Pending with NODE <none> against CrashLoopBackOff with a node`

   **Key terms:** [Pending](#term-pending), [CrashLoopBackOff](#term-crashloopbackoff)

5. How do readiness and liveness differ?

   **Answer:** Readiness asks whether the Pod should receive normal Service traffic now; a failure normally takes it out of routing without restarting it. Liveness asks whether the container should be restarted after repeated failures.

   **Study note:** Readiness decides whether requests should go to the Pod; liveness decides if the container needs a restart. A failing readiness check alone should not reset a running process.

   **Simple example:** If the app is warming up, failing readiness can keep it off the Service; if its process remains unresponsive, failing liveness can cause a restart.

   **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `Readiness probe failed affects traffic; Liveness probe failed can be followed by Killing (replace POD)`

   **Key terms:** [Readiness](#term-readiness), [Liveness](#term-liveness)

6. Where do you fix an image in a Deployment-managed Pod?

   **Answer:** Change the container image in the Deployment's Pod template, under `spec.template.spec.containers`. The Deployment rolls out new Pods from that template; verify the new Pods use the corrected image and become ready.

   **Study note:** The Deployment's Pod template is the source of the replacement Pods. After correcting its image, check rollout status and confirm the new Pods use it.

   **Simple example:** Change the image in the Deployment's `spec.template.spec.containers`, then wait for the replacement Pods to use it.

   **Command:** `kubectl -n week17 get deployment APP -o jsonpath='{.spec.template.spec.containers[*].image}'` → **Expected output:** `check the image set in the owning template (replace APP)`

   **Key terms:** [Deployment](#term-deployment), [Pod](#term-pod), [Container image](#term-container-image)

7. Why confirm context and namespace before deleting?

   **Answer:** The same namespace or resource name can exist in multiple clusters. Verify the context and explicitly target the intended namespace before deleting so a lab cleanup does not affect a different environment.

   **Study note:** Namespace names can be identical in two clusters. Confirm the context first, then explicitly scope cleanup to the intended lab namespace.

   **Simple example:** `week17` might also exist in a shared cluster. Check context before deleting even if your command already includes `-n week17`.

   **Command:** `kubectl config current-context` → **Expected output:** `check kind-week17 before deleting anything in week17`

   **Key terms:** [Namespace](#term-namespace), [Context](#term-context)

8. Why not delete a generated Pod as the first fix?

   **Answer:** The controller normally replaces a deleted Pod using the same template, so the same bad image or configuration can fail again. Deleting the Pod can also make its logs and Events harder to recover; collect evidence first.

   **Study note:** The controller can regenerate the same bad Pod from the unchanged template. Inspect it for evidence before deleting it, and fix the owning specification if needed.

   **Simple example:** Delete a Pod created from the same broken template and its replacement will likely fail for the same reason.

   **Command:** `kubectl -n week17 get pod POD -o jsonpath='{.metadata.ownerReferences}'` → **Expected output:** `a ReplicaSet owner can recreate that Pod from the unchanged template (replace POD)`

   **Key terms:** [Resource ownership](#term-resource-ownership), [Pod](#term-pod)

9. What belongs in a diagnosis note?

   **Answer:** Record the target, time, observed symptom, and exact supporting Event or log. Separate the confirmed cause from any hypothesis, and include the change and verification result so someone else can reproduce your reasoning.

   **Simple example:** Record `12:05, week17/bad-image, registry lookup failed`, then note the corrected image and the check that showed rollout success.

   **Expected output:** `12:05 week17/bad-image; Failed to pull image: lookup example.invalid; after correction replacement READY 1/1 (illustrative before/after evidence)`

   **Study note:** Write down the timeline, exact evidence, and what you changed. Say which check proved the fix so another learner can reproduce the diagnosis.

10. Why doesn't successful `kubectl apply` prove the app works?

    **Answer:** A successful `kubectl apply` means the API accepted the configuration. Scheduling, image pulls, startup, and readiness happen afterward, so check the rollout and exercise the app before declaring it healthy.

    **Study note:** `apply` submits a desired configuration. Pods still need a node, an image, and a working startup process afterward; verify those and test application behavior.

    **Simple example:** An API server can accept a valid manifest whose image tag does not exist. A Ready Pod and a working app request are separate checks.

    **Command:** `kubectl -n week17 get pod POD` → **Expected output:** `ImagePullBackOff can appear even after kubectl apply reported created (replace POD)`

    **Key terms:** [kubectl](#term-kubectl), [Apply](#term-apply)

11. When should `logs --previous` be used?

    **Answer:** Use it when a container has restarted and you need to explain the last termination. Compare it with `Last State` in `kubectl describe pod` to connect the previous log message with the exit reason or code.

    **Study note:** Use it when the last container run ended and the current output omits the failure. Compare it with the previous termination reason so you do not confuse two runs.

    **Simple example:** Use `--previous` when `RESTARTS=2` and the current run's output does not show why the last run stopped.

    **Command:** `kubectl -n week17 logs bad-command -c app --previous` → **Expected output:** `inspect the prior failure after the restart count rises`

    **Key terms:** [Logs and previous instance](#term-logs-and-previous-instance), [Previous container instance](#term-previous-container-instance)

12. Name causes of Pending even if nodes are Ready.

    **Answer:** Ready nodes can still lack available resources or fail the Pod's selectors, affinity, or toleration requirements. If a node is already assigned, check for delayed volume mounting or image setup instead.

    **Study note:** A Ready node can still be ineligible because of labels, taints, or resource requests. An assigned Pod can also be Pending while its image or storage is prepared.

    **Simple example:** All nodes can be Ready yet have no matching selector. Alternatively, a scheduled Pod can still be Pending while the kubelet prepares storage.

    **Command:** `kubectl -n week17 describe pod POD` → **Expected output:** `FailedScheduling or FailedMount can explain Pending even though the nodes are Ready (replace POD)`

    **Key terms:** [Node](#term-node), [Pending](#term-pending), [Readiness](#term-readiness)

13. Why preserve requests and security settings without evidence?

    **Answer:** Resource requests support scheduling and capacity planning, while security settings constrain what a workload can do. Changing either without evidence can create contention or weaken isolation without fixing the actual failure.

    **Study note:** Requests affect capacity planning, and security settings protect the workload. Removing either without evidence can hide the symptom while creating a different problem.

    **Simple example:** If Events show an invalid image tag, keep CPU requests and security settings unchanged; neither fixes that tag.

    **Command:** `kubectl -n week17 describe pod bad-image` → **Expected output:** `a registry lookup error does not implicate CPU requests or security settings`

    **Key terms:** [Requests and allocatable capacity](#term-requests-and-allocatable-capacity)

14. How do you know a remediation worked?

    **Answer:** Confirm the original error does not recur on the updated workload, the workload reaches its expected readiness, and a representative request or task succeeds. A successful rollout alone does not prove the user-facing symptom is fixed.

    **Simple example:** If readiness originally returned `503`, check that the same probe now succeeds and that a request through the Service works.

    **Command:** `kubectl -n week17 wait --for=condition=Ready pod/POD --timeout=60s` → **Expected output:** `condition met after remediation, before testing a user request (replace POD)`

    **Study note:** Repeat the check that originally failed, then test what a user actually needs. A successful rollout alone is not proof the original symptom disappeared.

15. What should you do when evidence is inconclusive?

    **Answer:** State what is known and identify the next read-only check that would distinguish the remaining explanations. For example, check node assignment and scheduling Events before changing placement settings for an unexplained Pending Pod.

    **Simple example:** If all you know is `Pending`, check `NODE` and Events before deciding whether to investigate scheduling or startup.

    **Command:** `kubectl -n week17 get pod POD -o wide` → **Expected output:** `NODE <none> directs you toward scheduling evidence; an assigned node directs you toward startup (replace POD)`

    **Study note:** Write a hypothesis and choose a read-only check that could disprove it. For example, check assigned node and Events before changing any scheduling rule.

## Glossary

<a id="term-apply"></a>

**Apply:** Submitting declarative settings to the API server. Successful application does not mean the workload has finished starting.

<a id="term-cluster"></a>

**Cluster:** A Kubernetes environment made up of the machines that run workloads and the components that control them.

<a id="term-command-and-arguments"></a>

**Command and arguments:** The command is the program a container starts; arguments are values passed to it. A one-shot program exits when its task is done.

<a id="term-conditions"></a>

**Conditions:** Named state checks reported by Kubernetes, such as whether a node is Ready or a Pod has been scheduled.

<a id="term-configmap"></a>

**ConfigMap:** A Kubernetes object for non-secret application settings, which a Pod can read as environment variables or files.

<a id="term-container"></a>

**Container:** An isolated environment that runs the application's process from a packaged image.

<a id="term-container-image"></a>

**Container image:** A packaged filesystem and startup defaults used to create a container. Downloading it is called pulling it.

<a id="term-container-runtime-and-vm"></a>

**Container runtime and VM:** A runtime such as containerd runs containers. A virtual machine is a separate computer environment; its image store can differ from the host's Docker store.

<a id="term-context"></a>

**Context:** A saved kubectl target that selects the cluster, credentials, and optionally a default namespace.

<a id="term-cpu-architecture"></a>

**CPU architecture:** The processor platform, such as `amd64` or `arm64`. The registry needs an image variant compatible with the node.

<a id="term-crashloopbackoff"></a>

**CrashLoopBackOff:** A container is repeatedly stopping and Kubernetes is waiting before its next restart. It does not identify why the container stopped.

<a id="term-deployment"></a>

**Deployment:** A Kubernetes object that declares how to run and update interchangeable copies of an application.

<a id="term-endpointslice-and-endpoint"></a>

**EndpointSlice and endpoint:** An EndpointSlice lists some of a Service's backend addresses, ports, and readiness. In a probe or URL question, an endpoint can instead mean an application path such as `/ready`.

<a id="term-events"></a>

**Events:** Diagnostic records written by Kubernetes components when they try to schedule, start, or otherwise manage an object. They are not the application's own logs.

<a id="term-exit-code"></a>

**Exit code:** A number reported when a process exits. Zero generally means success; a nonzero number usually indicates a failure or other abnormal outcome.

<a id="term-expanded-output-and-object-details"></a>

**Expanded output and object details:** `-o wide` adds columns to a resource list. `describe` summarizes one object's settings, current state, and available diagnostic details.

<a id="term-failedscheduling"></a>

**FailedScheduling:** An Event recorded when the scheduler could not assign a Pod to a node. Its message explains why that attempt failed.

<a id="term-http-and-path"></a>

**HTTP and path:** HTTP is the web request protocol. A path such as `/ready` names what to request. A `404` means an HTTP server or proxy responded that it could not find the requested resource.

<a id="term-image-pull-error-and-backoff"></a>

**Image pull error and backoff:** A pull error means Kubernetes could not download the image. Backoff is the delay before retrying, not the reason the download failed.

<a id="term-image-pull-policy"></a>

**Image pull policy:** The rule for whether to use a local image or contact the registry when starting a container.

<a id="term-image-pull-secret"></a>

**Image pull Secret:** A Kubernetes Secret that provides the credentials a node needs to pull from a private image registry.

<a id="term-kubectl"></a>

**kubectl:** The command-line client that reads or changes Kubernetes objects through the API server.

<a id="term-labels"></a>

**Labels:** Key-value tags on objects, such as `app=web`. Tools and controllers use them to identify related objects.

<a id="term-last-state-and-restart-count"></a>

**Last State and restart count:** Last State describes the previous container run. The restart count shows how often Kubernetes restarted it, not what caused each restart.

<a id="term-liveness"></a>

**Liveness:** A signal used to decide whether a container should be restarted after repeated failures. It is not the same as being ready to serve traffic.

<a id="term-logs-and-previous-instance"></a>

**Logs and previous instance:** Logs are captured process output. With `--previous`, kubectl asks for the last terminated run of the same container within the same Pod.

<a id="term-manifest"></a>

**Manifest:** A declaration of what Kubernetes should create or configure, usually written in YAML.

<a id="term-mount"></a>

**Mount:** Making storage or configuration available at a path inside the container, where the app can read it as files.

<a id="term-namespace"></a>

**Namespace:** A named grouping inside one cluster. Many objects have names that only need to be unique within their namespace.

<a id="term-node"></a>

**Node:** A machine, physical or virtual, on which Kubernetes can run Pods.

<a id="term-node-selector-and-affinity"></a>

**Node selector and affinity:** In scheduling, a node selector requires matching labels on a node; node affinity expresses more flexible required or preferred placement rules.

<a id="term-pending"></a>

**Pending:** A Pod phase meaning setup is incomplete. It may be unassigned or already assigned and waiting for startup work.

<a id="term-pod"></a>

**Pod:** The smallest unit Kubernetes places on a machine; it contains one or more containers that run together.

<a id="term-pod-ip-and-clusterip"></a>

**Pod IP and ClusterIP:** A Pod IP addresses one Pod. A ClusterIP is a stable internal address for a Service whose backends may change.

<a id="term-port-and-listener"></a>

**Port and listener:** A port is a numbered network destination. A listener is a program waiting for connections there. A Service exposes `port` and forwards to `targetPort` on a backend; `containerPort` declares the intended port but does not start a listener.

<a id="term-previous-container-instance"></a>

**Previous container instance:** The last terminated run of the same container in the current Pod, not a different or deleted Pod.

<a id="term-probe"></a>

**Probe:** A repeated check of a container, such as requesting an HTTP endpoint. Readiness checks traffic eligibility, liveness checks whether to restart, and startup checks whether initialization finished.

<a id="term-probe-timing"></a>

**Probe timing:** Initial delay is when checks can start, period is the check interval, timeout is how long one attempt may take, and a failure threshold counts consecutive failures.

<a id="term-pvc"></a>

**PVC:** A PersistentVolumeClaim is a workload's request for storage. A bound claim is associated with a volume it can use.

<a id="term-readiness"></a>

**Readiness:** Whether a Pod can receive traffic now. The `READY` count in Pod output shows ready containers; the Pod's `Ready` condition is a separate signal.

<a id="term-refusal-and-timeout"></a>

**Refusal and timeout:** A refusal is an explicit rejection of a connection. A timeout means no expected response arrived before the deadline and does not identify the blocker on its own.

<a id="term-registry-and-image-reference"></a>

**Registry and image reference:** A registry stores images. A reference names where to find one, usually using a repository plus a tag or a content digest.

<a id="term-requests-and-allocatable-capacity"></a>

**Requests and allocatable capacity:** A CPU or memory request is what the scheduler budgets for a Pod. Allocatable capacity is the total a node makes available to Pods after system reservations.

<a id="term-resource-ownership"></a>

**Resource ownership:** Which controller or tool manages an object. Change the owning configuration when a controller would otherwise recreate the same problem.

<a id="term-running"></a>

**Running:** A Pod phase indicating it is assigned and its containers have been created, with at least one running or starting or restarting. It does not guarantee readiness.

<a id="term-scheduling"></a>

**Scheduling:** The scheduler chooses a node that meets a Pod's placement rules and resource requirements. Startup happens after assignment.

<a id="term-secret"></a>

**Secret:** A Kubernetes object intended for sensitive settings such as credentials. Access to it still needs to be restricted.

<a id="term-service"></a>

**Service:** A Kubernetes object that gives clients a stable way to reach an application even when its backend Pods change.

<a id="term-startup-probe"></a>

**Startup probe:** A check that lets initialization finish before readiness and liveness checks take over.

<a id="term-symptom-and-root-cause"></a>

**Symptom and root cause:** A symptom is what you observe, such as a failing status. A root cause is the underlying problem that explains it.

<a id="term-taint-and-toleration"></a>

**Taint and toleration:** A taint restricts placement on a node. A matching toleration lets a Pod be considered; it does not assign the Pod to that node.
