# Kubernetes Study Guide — Week 19: Failed Nodes and Control-Plane Components

**Audience:** Kubernetes learner · **Time:** 1 hour/day · **Plan:** Month 5, Week 3

## Goal

Recognize node and control-plane failure signals and build a safe evidence-first investigation using Kubernetes status, events, and host logs.

| Day | Focus |
|---|---|
| 1 | Node conditions and heartbeats |
| 2 | Node NotReady investigation |
| 3 | Kubelet and runtime evidence |
| 4 | Static Pods and control-plane health |
| 5 | API server and etcd symptoms |
| 6 | Incident timeline exercise |
| 7 | Review and escalation |

## Safety

This week is primarily read-only. Do not restart kubelet, container runtime, API server, or etcd on a shared or production cluster. Do not edit static Pod manifests or certificates while troubleshooting. For a live incident, follow the approved escalation and change process.

Use the existing disposable kind cluster `week19`, with context `kind-week19` and node container `week19-control-plane`. This guide assumes your current single-node cluster. Never create a failure for this exercise.

```bash
kind get clusters
kubectl config current-context
docker ps --filter "name=week19-control-plane"
```

Continue only in the expected lab context and with the node container running. Run all command blocks from your WSL shell, one command at a time:

- `kubectl` contacts the cluster's API server.
- `docker exec week19-control-plane COMMAND` runs `COMMAND` inside the existing kind node container, where kubelet and containerd run. It does not create or restart a container.
- Do not use `docker run`: it creates a new container, not an inspection session in this node.
- Bare `systemctl`, `journalctl`, `ip`, or `df` in WSL inspect WSL, not the kind node. No `sudo` is needed inside these `docker exec` commands because the kind node's default execution user is root.
- `--no-pager` prints service/log output directly; it is not a `kubectl` option. `-n 100` bounds the journal sample.

If Docker access fails, the container is absent/stopped, or an inspection tool is missing, record the actual error. Do not install tools, start services, or recreate the cluster as a troubleshooting experiment.

Examples below are fictional and are meant to show how to reason from observations. They are not expected output, a diagnosis, or a recommendation to change a cluster. Names, log wording, and available commands can differ by Kubernetes version and distribution.

## Day 1 — Node conditions and heartbeats

**Purpose:** Learn how Kubernetes reports node health, and why a status such as `NotReady` is a starting point for investigation rather than an explanation of the failure.

Run these commands in the verified lab context:

```bash
kubectl get nodes -o wide
kubectl describe node week19-control-plane
kubectl get events -A --sort-by=.metadata.creationTimestamp
```

In the output, find the node's `Ready`, `MemoryPressure`, `DiskPressure`, and `PIDPressure` conditions. Read their status and transition times, then check taints, capacity versus allocatable resources, and recent Events for matching changes. A heartbeat or Lease renewal is a periodic signal from the node; if it becomes stale, Kubernetes may no longer be receiving timely updates. Conditions summarize what Kubernetes observed, while Events can add recent context. Neither proves the underlying cause.

**Record:** The node name, condition statuses and transition times, any relevant taints or resource pressure, and one question the evidence does not yet answer.

**Example:** Imagine `kubectl describe node week19-control-plane` shows `Ready: False`, with a transition time of `10:14 UTC`, while `DiskPressure`, `MemoryPressure`, and `PIDPressure` are all `False`. A recent Event says the node is not ready. You can conclude that Kubernetes reported a readiness problem at about 10:14 and did not report those three pressure conditions at the time checked. You cannot conclude that the disk, network, kubelet, or application is the cause. The next step is to compare timestamps and gather more evidence, not to pick a cause from this output alone.

## Day 2 — Investigating a NotReady node

**Purpose:** Practice narrowing down why a node stopped reporting healthy status by comparing the API's view with evidence from inside the kind node container. Do not try to reproduce a failure.

1. From the API, inspect the node with `kubectl describe node week19-control-plane` and review the chronological Events from Day 1. Note the last heartbeat/Lease renewal and when the `Ready` condition changed.
2. Read the node container's time, identity, addresses/routes, disk space, and service states:

   ```bash
   docker exec week19-control-plane date --iso-8601=seconds
   docker exec week19-control-plane hostname
   docker exec week19-control-plane ip -brief address
   docker exec week19-control-plane ip route
   docker exec week19-control-plane df -h
   docker exec week19-control-plane systemctl status kubelet containerd --no-pager
   ```

   `hostname` should identify the kind node, not your WSL host. The IP and route commands show the container's network, while `df` shows its mounted filesystems. Check kubelet logs for API connection errors; a failed ping alone would be inconclusive because ICMP may be blocked.
3. Compare current observations with earlier healthy observations from this same node, if you have them. There is no healthy peer in your single-node lab. Treat each possible cause as a hypothesis until evidence supports or rules it out.

If `docker exec` is unavailable, complete any accessible API-side review and mark node-container evidence as unavailable; do not substitute WSL service status or another cluster.

**Record:** A short timeline of observed changes, separating facts from hypotheses, plus the next read-only check that could distinguish between the leading explanations. Do not restart services or drain nodes.

### Worked example — Why did the kind node stop reporting?

**The situation:** Imagine your `week19-control-plane` node was healthy earlier. Now `kubectl get nodes` succeeds but shows it as `NotReady`. You are trying to answer: **Did kubelet stop, did its communication with the API server fail, or did the API server have a problem?** The node also hosts the control-plane components, so you cannot compare it with another node.

Before investigating, understand the normal communication:

```text
Inside week19-control-plane:
kubelet -- sends health updates --> Kubernetes API server
        -- renews Node Lease ----> Kubernetes API server
```

- **Kubelet** is the node's Kubernetes agent. It manages Pods on that node and reports their status and the node's health.
- **Node Lease** is a small heartbeat record that kubelet updates periodically through the API server. A renewal means that a heartbeat update was recorded successfully; it is not a promise that every Pod is healthy.
- **API endpoint** is the address and port used to contact the API server, commonly an HTTPS address such as `https://API_HOST:6443`. Kubelet must reach its configured endpoint to report successfully.
- **Client versus node view:** `kubectl` in WSL and kubelet inside the node container may reach the API through different addresses or paths. A successful WSL request does not prove kubelet's requests work.

**Step 1 — Read what Kubernetes observed.** These fictional observations are collected later, at 10:16 UTC:

| Evidence | Observation | Meaning |
|---|---|---|
| Node Lease | Last renewal recorded at 10:12 UTC | The last successful recorded heartbeat was around 10:12. It does not pinpoint when the problem began. |
| Detailed Node condition | `Ready` changed from `True` to `Unknown` at 10:14 UTC | The control plane no longer has sufficiently recent health reporting to determine readiness. `kubectl get nodes` summarizes this as `NotReady`. |
| WSL client | `kubectl get nodes` succeeds at 10:16 | The API served this client request. It does not prove kubelet can renew its Lease or that all API operations work. |

The two-minute gap is fictional, not a Kubernetes timeout you should expect in every cluster. `Ready=False` and `Ready=Unknown` also mean different things: `False` can reflect a reported readiness problem, whereas `Unknown` commonly reflects missing timely reporting.

**Step 2 — Check the node container itself.** `docker exec week19-control-plane systemctl status kubelet --no-pager` reports `active`. This means the service is running now. It does **not** mean its requests to the API server are succeeding, and it does not prove the service was running throughout the earlier interval.

The node-container journal command from Day 3 shows kubelet requests to its configured API endpoint timing out. This means those requests did not complete in time. It does not tell you whether the cause is a route, firewall, unavailable server, or another problem.

**Step 3 — Compare rather than guess.** Compare kubelet errors with the API-server Pod's status and bounded logs from Day 5 during the same interval. Also compare the container's route with any earlier healthy record. Do not use WSL's route as the node's route.

A **route** tells Linux where to send packets; `docker exec week19-control-plane ip route` shows the node container's choices. A changed route is a clue, not proof of an error. If the API is unreachable from WSL too, API-level Pod inspection may be unavailable; use Docker-level evidence and record the limitation.

| Possible explanation | Evidence that would support it | Evidence that would weaken it |
|---|---|---|
| The node has an incorrect route | Its selected route conflicts with the intended lab design or a verified healthy baseline. | Its route matches the design and kubelet requests succeed over that path. |
| Kubelet is using the wrong endpoint | Its logged destination differs from the verified intended endpoint. | Its requests use the intended endpoint. |
| The API server has a problem | API-server errors coincide with failed kubelet requests and WSL requests. | Successful requests during the interval weaken a complete outage, but do not rule out intermittent failures. |

**Step 4 — Write a conclusion that matches the evidence.**

> “At 10:16 UTC, week19-control-plane's Lease still showed a last renewal at 10:12; Ready changed to Unknown at 10:14. Kubelet is currently active inside the node container and its journal shows API timeouts. A WSL kubectl request succeeded. Kubelet-to-API communication needs investigation; the exact cause and workload impact are not confirmed.”

Do not write “the network is broken” or restart kubelet yet. The investigation has narrowed the possibilities, not established the root cause. Existing containers may still be running despite missing node reports; their actual state needs separate evidence.

**Try only the read-only inspection:** Your current node may be healthy; do not create the fictional failure. Inspect its actual status and Lease instead.

You can inspect the real node's status and Lease from your WSL shell:

```bash
kubectl describe node week19-control-plane
kubectl get lease week19-control-plane -n kube-node-lease \
  -o jsonpath='{.spec.renewTime}{"\n"}'
```

The first command shows detailed Node conditions, including heartbeat and transition times. The second prints the recorded Lease renewal time; `Z` at the end means UTC. Run it again later to see whether the value advances. An advancing renewal shows that Lease updates are being recorded, not that every component is healthy.

For kubelet status in this lab, inspect the node container rather than WSL's own services:

```bash
docker exec week19-control-plane systemctl status kubelet --no-pager
```

If you cannot access the node container, record “node-level service and network evidence unavailable.” WSL's own routes and service status are not substitutes for evidence from the Kubernetes node.

## Day 3 — Kubelet and container runtime evidence

**Purpose:** Understand which component is reporting node state and which component manages containers. Kubelet can be running while still unable to communicate with the API or use the runtime successfully.

From WSL, inspect services and a bounded sample of logs inside the kind node container:

```bash
docker exec week19-control-plane systemctl status kubelet --no-pager
docker exec week19-control-plane journalctl -u kubelet -b --no-pager -n 100
docker exec week19-control-plane systemctl status containerd --no-pager
docker exec week19-control-plane journalctl -u containerd -b --no-pager -n 100
```

Your kind node uses containerd. `-b` selects the node container's current journal boot; it is not a timestamp for the WSL host's boot. Relate log messages to the node transition time from Day 1. Look for evidence of API connection or certificate failures, cgroup configuration problems, image operations, or an unavailable runtime socket. A service being `active` only describes its service state at the time checked; it does not by itself prove the node is healthy.

**Record:** The time range checked, each service's reported state, relevant error messages, and how they line up with the node's reported status. Share only necessary, redacted excerpts; logs can contain credentials or internal details. Do not restart either service.

**Example:** Suppose the node-container journal contains repeated kubelet connection timeouts near the time the node became NotReady, while the two `docker exec` service checks report kubelet and containerd as active. This suggests the services are running but does not show that kubelet can communicate successfully with the API or that Pods are healthy. Record the timeout and timestamp, then compare the API-server status/logs with kubelet's errors. Your single-node cluster has no healthy peer. Do not treat `active` as proof that the whole node-to-control-plane path works.

**Diagram — Active services do not guarantee successful API communication**

```text
WSL shell
|
+-- docker exec ... systemctl status kubelet
|     Result: active -> kubelet service is running
|
+-- docker exec ... systemctl status containerd
|     Result: active -> containerd service is running
|
+-- docker exec ... journalctl -u kubelet ...
      Result: repeated API connection timeouts
                         |
                         v
+---------- kind node: week19-control-plane -----------+
|                                                      |
|  kubelet -- container requests --> containerd         |
|  [active]                         [active]            |
|      |                                               |
|      +-- node status / Lease renewal --> API server   |
|                       X                              |
|                    TIMEOUT                           |
|                                                      |
|  Running services != successful communication         |
+------------------------------------------------------+
                         |
                         v
           Node health reports become stale
                         |
                         v
       Control plane may set Ready = Unknown
       kubectl displays the node as NotReady
```

The abbreviated `docker exec ...` labels refer to the full commands above; they are not commands to copy. The timeout marks a failed request, not a proven network fault. Compare its timestamp with API-server status and logs. Existing containers may still run; their health requires a separate check.

## Day 4 — Static Pods

**Purpose:** Learn how kind's kubeadm-based control plane runs components as static Pods inside the node container. Kubelet reads their local manifests and manages them directly; the API shows mirror Pods as representations of that local state. This is different from a Deployment, whose Pods are managed through API controllers.

When the API is available, inspect the `kube-system` Pods:

```bash
kubectl get pods -n kube-system -o wide
kubectl describe pod POD_NAME -n kube-system
```

Replace `POD_NAME` with a component Pod shown by the first command. Review its node, readiness, restart count, container state, and Events. If the API is unavailable, `kubectl` cannot provide this view; use the Day 3 `docker exec` commands instead. Inspect only the static manifests' names and metadata inside the node container:

```bash
docker exec week19-control-plane ls -l /etc/kubernetes/manifests
```

Do not print or share sensitive configuration.

**Record:** Which components are visible, their node and status, relevant Events or local evidence, and whether the evidence came from the API or host. Never edit a manifest as an initial diagnostic step: kubelet may immediately apply the change to a critical component.

**Example:** Suppose `kubectl get pods -n kube-system` shows the API-server Pod as `0/1 Running` with several restarts, while the etcd Pod is `1/1 Running`. `Running` means a container is running; `0/1` means the Pod is not Ready. This points you toward the API-server Pod's Events and bounded logs for more evidence, but it does not yet explain the restarts. If the API becomes unavailable, switch to approved local kubelet/runtime evidence; do not edit the static Pod manifest to try to make the status green.

## Day 5 — API server and etcd symptoms

**Purpose:** Separate symptoms at the Kubernetes API boundary from possible problems in etcd, the datastore the API server uses for cluster state. An API request failing does not by itself tell you which component is responsible.

If the API is responding, check the control-plane Pod status and Events with `kubectl get pods -n kube-system -o wide` and `kubectl describe pod POD_NAME -n kube-system` for the API server and etcd Pods. Note the exact client error and time. Use the Day 3 `docker exec` service/log checks and the Day 2 node-container disk, time, and network checks. If the API is unavailable, record that limitation; do not infer etcd failure solely from `kubectl` being unreachable. If available in the node image, this read-only CRI command lists running component containers without depending on the Kubernetes API:

```bash
docker exec week19-control-plane crictl ps
```

Record an unavailable tool or runtime error explicitly rather than installing or restarting anything.

### What is `crictl`, and why use it here?

**`crictl` is a command-line tool that talks to a Kubernetes container runtime through the Container Runtime Interface (CRI).** CRI is the interface kubelet uses to request container operations. In your kind node, the runtime is containerd. `crictl` lets you inspect its containers without going through the Kubernetes API server.

There are two container layers in this lab:

```text
WSL shell
  |
  +-- Docker manages the outer container:
        week19-control-plane
          |
          +-- containerd manages Kubernetes containers inside it:
                kube-apiserver, etcd, CoreDNS, ...

kubectl --------------------> Kubernetes API server
docker exec --> crictl ------> containerd inside the kind node
```

If the only API server is stopped or unreachable, `kubectl describe pod` cannot retrieve Pod details. Docker and `crictl` may still work because they use a different inspection path, provided the node container and its runtime are accessible.

**Example command — include exited containers:**

```bash
docker exec week19-control-plane crictl ps -a
```

| Part | Meaning |
|---|---|
| `docker exec week19-control-plane` | Run the remaining command inside the existing kind node container. |
| `crictl` | Contact the node's container runtime through CRI. |
| `ps` | List containers known to that runtime. |
| `-a` | Include exited containers, not only running ones. |

Look for the API-server container's name, ID, state, and attempt number. An `Exited` entry means that container instance stopped; a newer instance may already be running. Old instances can be removed by runtime garbage collection, so this is not a complete historical record.

To inspect a selected container's bounded logs, replace `CONTAINER_ID` with its actual ID from the list:

```bash
docker exec week19-control-plane crictl logs --tail=100 CONTAINER_ID
```

The log command works only if those logs are still available. Record errors or missing evidence instead of assuming an empty result means the container was healthy. Redact sensitive content before sharing.

**Do not confuse `crictl ps` with Linux `ps`:**

| Command | What it inspects |
|---|---|
| `docker exec week19-control-plane crictl ps -a` | Running and exited Kubernetes containers known to containerd. |
| `docker exec week19-control-plane ps -ef` | Linux processes currently visible inside the node container, such as kubelet and containerd. |

Linux `ps -a` selects processes associated with terminals, excluding session leaders; it is not an all-process listing. The options belong to different tools and have different meanings. An exited container may appear in `crictl ps -a`, but its terminated process will not appear in Linux `ps`.

These commands inspect state and logs. Do not use `crictl` operations that stop or remove containers during this read-only exercise.

**Record:** The request that failed, when it failed, which API-server and etcd evidence is available, and what remains uncertain. Follow your distribution's incident runbook and escalation process. Do not run repair, restart, or restore commands; etcd recovery requires a verified backup and explicit change approval.

**Example:** A failed `kubectl` request by itself only establishes that this client request did not succeed. If the API-server Pod is also unhealthy and its bounded logs report difficulty connecting to etcd, while the etcd Pod has its own errors, that is stronger evidence of a control-plane/datastore problem—but still needs to be recorded and escalated, not repaired ad hoc. If you cannot reach the API and have no approved host-level evidence, write that the component health is unknown; do not label it an etcd outage based only on the client error.

## Day 6 — Incident timeline

**Purpose:** Combine the week's observations into a time-ordered account without claiming more than the evidence supports.

Use the synthetic scenario: “The kind node became NotReady after a reported node-container restart.” Do not restart or disrupt it to create the scenario. Build a table with columns for **time and time zone**, **source**, **observed fact**, **hypothesis**, and **next safe check**. Use Node conditions/Lease and Events, node-container service/log checks, and Docker container state. This read-only command shows the current container state, including its latest start time; it is not a complete restart history:

```bash
docker inspect --format '{{json .State}}' week19-control-plane
```

Put facts in the observed-fact column and possible explanations in the hypothesis column. For each hypothesis, name evidence that would support it and evidence that would weaken it.

**Record:** The timeline, at least two plausible hypotheses, one read-only check for each, and any evidence you could not access. If the cause remains unknown, say so rather than choosing the most likely explanation as fact.

**Example (fictional times):**

| Time (UTC) | Source | Observed fact | Hypothesis | Next safe check |
|---|---|---|---|---|
| 09:00 | Docker inspection and operator report | Current start time is 09:00; an operator reports a restart. | The restart may be related, but timing alone does not prove cause. | Compare service/log timestamps with the recorded start time. |
| 09:04 | Kubelet journal inside node container | Repeated timeout to the configured API endpoint. | Kubelet may not have a working path to the API, or the endpoint may be unavailable. | Compare node-container routes and API-server evidence with the errors. |
| 09:06 | Kubernetes Node status | The Lease is no longer renewing and `Ready` is `Unknown`. | Kubelet may not be reporting successfully. | Check API availability and compare the timestamps with kubelet evidence. |

This timeline supports investigating connectivity, but it does not prove the container restart caused the timeout. A good timeline keeps that distinction visible.

## Day 7 — Review

**Purpose:** Turn your observations into a concise handoff another operator can verify and continue safely.

Write an escalation note with these headings:

- **Impact:** What users or workloads are affected, and what is still working.
- **Scope and timeline:** Affected nodes/components, timestamps with time zone, and when symptoms began.
- **Evidence:** Relevant node conditions, Events, service status, and bounded log excerpts, with their sources.
- **Recent changes:** Reboots, configuration or package changes, and network changes you know about; label unknowns clearly.
- **Assessment:** Facts, hypotheses, and what evidence would confirm or reject each hypothesis.
- **Actions and request:** Checks completed, risky actions deliberately not taken, and the next safe check or help needed.

Redact credentials and sensitive details before sharing. Explain that speculative restarts can change state or remove useful evidence, while etcd changes can risk cluster data and require the approved recovery procedure.

**Record:** The completed note and one sentence describing the most important uncertainty that the next operator should resolve.

**Example (fictional handoff):**

> **Impact:** The single kind node is NotReady; workload impact has not been checked.  
> **Scope and timeline:** `week19-control-plane`; Lease stopped renewing around 09:04 UTC and `Ready` changed to `Unknown` around 09:06 UTC.  
> **Evidence:** Node-container kubelet journal shows API timeouts; kubelet and containerd were active when checked through Docker.  
> **Recent changes:** Docker shows a start time of 09:00 UTC and an operator reports a restart; no other change is confirmed.  
> **Assessment:** A kubelet-to-API communication problem is possible. The restart is temporally related, but causation is unconfirmed.  
> **Actions and request:** No services restarted and no manifests changed. Request comparison of API-server logs and node-container network evidence with the kubelet errors.

Notice the note says what is known, what is only suspected, and what is not yet checked. It does not claim that the restart caused the failure or that workloads are unaffected.

## Scenario practice

These are fictional case studies. Work from the supplied observations only; do not create an outage or change a service to match a scenario. Times are UTC. Sample output is abbreviated and simplified, so exact messages and columns may differ in your environment. For each case, write down **facts**, **hypotheses**, **one safe next check**, and **what you cannot conclude yet** before opening the suggested reasoning. When applying the commands to your lab, replace example names with actual lab names and use the safety guidance at the top of this guide.

### Scenario 1 — The kind node stops reporting after a container restart

**Situation:** Your single kind node becomes `NotReady` after a reported node-container restart. Your task is to decide what the evidence supports—not to prove that the restart caused the problem. Do not reproduce the restart.

**Evidence supplied:**

- Docker inspection: current container start time is 09:00 UTC; an operator reports a restart.
- Node Lease: last renewed at 09:03 UTC.
- Kubelet journal: repeated timeouts to the configured API endpoint begin at 09:04 UTC.
- Node condition: `Ready` changes to `Unknown` at 09:07 UTC.
- A WSL `kubectl get nodes` request succeeds at 09:08 UTC. There is no peer node.

For example, the Node and Lease observations might be collected from the lab's API with:

```bash
kubectl describe node week19-control-plane
kubectl get lease week19-control-plane -n kube-node-lease -o yaml
docker inspect --format '{{json .State}}' week19-control-plane
```

In the Lease output, `spec.renewTime` is the recorded renewal time, not necessarily the precise moment the problem began. A condition's `LastTransitionTime` records when its status changed, not the cause or the first failed request. Events may expire, so missing Events do not prove nothing happened.

The client and node-container checks then produce these **additional fictional observations**:

| Check | Node-container evidence | WSL client evidence |
|---|---|---|
| Kubelet service | `docker exec` reports active | WSL service status is not relevant |
| API request | Kubelet journal reports timeouts | `kubectl get nodes` succeeds |
| Route selected for endpoint | Differs from a saved healthy node-container baseline | WSL uses its own network; not a replacement baseline |

These are observations at the time checked. Client and kubelet requests may use different paths. A changed route is a clue, not proof it is incorrect. Collect the node route with `docker exec week19-control-plane ip route`, not bare `ip route` in WSL.

**Work through it:**

1. Put the observations in time order.
2. Which observations are facts? Which explanations are still hypotheses?
3. How would you compare kubelet errors with API-server logs and an earlier healthy node-container baseline?
4. Can you say the restart caused the failure? Why or why not?
5. What finding would weaken the idea that the node's route explains the timeout?

<details><summary>Suggested reasoning</summary>

The sequence shows a recorded container start, a last Lease renewal, kubelet API timeouts, and then `Ready: Unknown`. The WSL request proves only that this client request succeeded; it does not prove kubelet's communication worked. Inspect the API-server logs during the same interval and compare them with the kubelet journal using the kind commands in Days 3 and 5.

One hypothesis is an incorrect node-container route; another is an API-server or other communication problem. A changed route supports the route hypothesis only if it conflicts with the intended network design. Evidence that the route is correct and kubelet requests succeed over it weakens that hypothesis. API-server errors matching the kubelet timeouts support investigating the server. With one node, a healthy-peer comparison is unavailable; state that limitation.

**Handoff example:** “week19-control-plane's Lease last renewed 09:03 UTC; kubelet timeouts began 09:04; Ready became Unknown 09:07. WSL API read succeeded at 09:08. The node-container route differs from a saved healthy baseline. Request review of intended route and matching API-server logs. Cause and workload impact not confirmed.” Timing alone does not establish cause. Do not restart kubelet or change network settings as part of this exercise.

</details>

### Scenario 2 — Kubelet is active but the runtime is not

**Situation:** `week19-control-plane` reports `NotReady`. Its node container is running, and Docker lets you inspect service status and bounded logs.

**Evidence supplied:**

- The node-container `docker exec` service check reports kubelet as `active`.
- The node-container `docker exec` service check reports containerd as `inactive`.
- Recent kubelet journal entries say that the container runtime is not responding.
- The node condition message reports that the kubelet is not ready because the runtime is unavailable.

From WSL, these read-only commands inspect services inside the existing kind node:

```bash
docker exec week19-control-plane systemctl status kubelet --no-pager
docker exec week19-control-plane systemctl status containerd --no-pager
docker exec week19-control-plane journalctl -u kubelet -b --no-pager -n 100
docker exec week19-control-plane journalctl -u containerd -b --no-pager -n 100
```

Assume the bounded logs contain these **fictional, paraphrased** observations:

| Time | Source | Observation |
|---|---|---|
| 11:20 | containerd journal | Service stopped; no reason is visible in the selected log excerpt. |
| 11:21 | kubelet journal | Runtime endpoint did not respond. |
| 11:22 | Node condition | `Ready` changed to `False`; reason refers to runtime not ready. |

The excerpt is incomplete: “no reason visible” is not the same as “the service stopped for no reason.”

**Work through it:**

1. Why does an active kubelet not prove the node is healthy?
2. Which component's evidence most directly matches the condition message?
3. What read-only checks would you gather next?
4. What should you avoid doing in this exercise?
5. How would your hypothesis change if containerd were active but kubelet were configured for a different socket?

<details><summary>Suggested reasoning</summary>

Kubelet can be running as a service but unable to use the container runtime, so it cannot report the node as fully ready. The inactive containerd status and the matching kubelet message support a runtime-availability problem. They do not explain why containerd became inactive.

The observed sequence is consistent with the inactive service causing runtime requests to fail, but the selected evidence does not explain why it stopped. Possible explanations include an administrative stop or a service failure; inspect service details and an approved, time-bounded journal around 11:20 to distinguish them. A recorded service stop by an administrator would support the former; a relevant failure message would support further investigation of the latter. An absent message in a short log excerpt does not rule either out.

If containerd were active but kubelet pointed to a different socket, an endpoint mismatch would become a plausible alternative. Compare the configured runtime endpoint with the runtime's actual endpoint using the lab's approved read-only procedure; matching endpoints would weaken that hypothesis. Do not start or restart the service, edit configuration, or conclude that the runtime itself is faulty until the evidence is reviewed.

</details>

### Scenario 3 — API reads work, but updates fail

**Situation:** Operators can list some cluster objects, but an attempted update times out. The control-plane Pods are visible in the API.

**Evidence supplied:**

- `kubectl get nodes` returns successfully.
- A read-only description of the API-server Pod shows it as `Running`.
- A bounded API-server log excerpt reports errors committing updates to etcd.
- A bounded etcd log excerpt reports a backend-space alarm.
- No approved evidence yet shows whether the alert is isolated to one etcd member or affects the datastore as a whole.

The attempted update was already reported by an operator; do not issue a test update. If API access is available and the Pod names are known, an authorized observer could collect a bounded excerpt for each component:

```bash
kubectl get pods -n kube-system -o wide
kubectl describe pod API_SERVER_POD -n kube-system
kubectl describe pod ETCD_POD -n kube-system
kubectl logs -n kube-system API_SERVER_POD --tail=50 --timestamps
kubectl logs -n kube-system ETCD_POD --tail=50 --timestamps
```

Replace both placeholders with the actual names from the first command. If a Pod has multiple containers, specify the appropriate one with `-c CONTAINER_NAME`. Log access may be restricted or unavailable during an outage; record that rather than assuming an empty or inaccessible log proves health. Redact excerpts before sharing.

**Fictional observations in time order:**

| Time | Source | Observation |
|---|---|---|
| 13:00 | Operator report | An update request timed out. |
| 13:01 | API-server log | Storage update errors involving etcd. |
| 13:02 | etcd log | Backend-space alarm reported. |
| 13:03 | Operator check | `kubectl get nodes` succeeded. |

Read success and update failure are not contradictory: individual requests can follow different paths or fail differently. The timeout does not establish whether the attempted update was committed; ask an authorized operator to verify the resulting object state before considering a retry.

**Work through it:**

1. What does the successful `get nodes` request establish—and what does it not establish?
2. Which observations suggest the API server's storage path needs investigation?
3. What important fact is still unknown?
4. What is the safe next action?
5. Why should an operator verify object state before retrying the timed-out update?

<details><summary>Suggested reasoning</summary>

The successful read shows that this API request worked at that moment; it does not prove that writes work or that the control plane is healthy overall. The failed update, API-server errors while committing to etcd, and etcd backend-space alarm together provide stronger evidence of a datastore/write-path issue than a client timeout alone.

One hypothesis is that backend space is blocking writes; another is that a separate connectivity or timeout problem is occurring at the same time. The correlated alarm and storage errors support investigating the first, but their scope and causal relationship are not yet established. Evidence of a cleared or unrelated alarm with continuing write failures would weaken it; verified matching storage errors during failures would support it.

The scope and current health of etcd are still unknown, as is whether the timed-out update took effect. Preserve the timestamps and bounded, redacted evidence, then escalate through the approved distribution/on-call runbook. Do not attempt cleanup, compaction, defragmentation, restart, or restore commands as a diagnostic experiment; those actions require the proper recovery procedure and approval.

</details>

### Scenario 4 — A Ready node reports PID pressure

**Situation:** `week19-control-plane` remains `Ready`, but some new processes cannot start on it. PIDs are identifiers used for Linux processes and threads; if available PIDs or an applicable process limit are exhausted, new tasks can fail. This is fictional; do not generate processes to create pressure.

**Fictional evidence supplied:**

| Time | Source | Observation |
|---|---|---|
| 15:10 | Node conditions | `Ready=True`; `PIDPressure=True`. |
| 15:11 | Node Event | Kubelet reports insufficient available PIDs. |
| 15:12 | Host observation | A particular workload has many processes or threads compared with its normal baseline. |
| 15:13 | Application report | Some attempts to start new tasks fail. |

`Ready=True` and `PIDPressure=True` can coexist: one is a general node readiness condition, and the other is a separate resource-pressure signal. The workload with many processes is a lead, not automatically the cause; node-wide and per-workload limits are different, and other workloads may also contribute.

**Work through it:**

1. Why is it unsafe to conclude that the node is entirely healthy from `Ready=True`?
2. Which evidence points to PID pressure, and which observation still needs context?
3. What information would distinguish node-wide PID exhaustion from a workload-specific process limit?
4. What would you include in an escalation note without killing processes or changing limits?

<details><summary>Suggested reasoning</summary>

The Node condition and Event support the conclusion that kubelet is reporting PID pressure; the application report describes a possible impact. Neither identifies the process responsible. The workload's process/thread count is meaningful only with a baseline and an understanding of node-wide availability and any applicable workload limits.

Inspect the actual Node conditions with `kubectl describe node week19-control-plane`. Node-level PID and workload-cgroup evidence must come from inside the kind node via `docker exec week19-control-plane`, not WSL. The relevant cgroup paths depend on configuration; do not guess them. Container PID limits and the shared Linux host's limits may both matter. Node-wide exhaustion would support a shared capacity problem; a workload reaching its own cgroup limit while node-wide capacity remains would support a separate workload-specific limit. Both can occur, so collect timestamps and do not assume one rules out the other.

**Handoff example:** “At 15:10 UTC week19-control-plane reported Ready=True and PIDPressure=True; at 15:13 some task starts failed. Workload A has an elevated process/thread count, but its contribution and applicable limits are unverified. Please compare node-container PID availability and workload cgroup usage/limits. No processes killed or limits changed.”

</details>

## Check yourself

1. What does `NotReady` tell you—and not tell you?
2. Where can kubelet logs be inspected on a systemd node?
3. Why avoid editing static Pod manifests during initial diagnosis?

**Answers:** Node health reporting failed/conditioned, but it does not identify cause. `docker exec week19-control-plane journalctl -u kubelet -b --no-pager -n 100`. Manifest edits can immediately alter critical components and worsen outages.

## References

- [Nodes](https://kubernetes.io/docs/concepts/architecture/nodes/)
- [Troubleshooting clusters](https://kubernetes.io/docs/tasks/debug/)
- [kubeadm troubleshooting](https://kubernetes.io/docs/setup/production-environment/tools/kubeadm/troubleshooting-kubeadm/)

## Appendix — 15 Must-Know Questions for Each Day

Answer a day's questions using evidence. This week is read-only: do not restart components, edit static manifests, or create a node failure.

### Day 1 — Node Conditions and Heartbeats
1. What does the Node `Ready` condition report?

    **Answer:** `Ready=True` means the control plane currently considers the node healthy enough to run Pods. It does not mean every Pod is healthy or that the node is schedulable; for example, a cordoned node can be Ready but reject new Pods.

2. What can `MemoryPressure=True` indicate?

    **Answer:** `MemoryPressure=True` means kubelet sees memory availability below its pressure threshold, which can lead to eviction. For example, several memory-heavy Pods may push a node into pressure even while its CPU is mostly idle.

3. What can `DiskPressure=True` indicate?

    **Answer:** `DiskPressure=True` means a node filesystem or inode resource has crossed a pressure threshold. For example, exhausted image storage can trigger DiskPressure even when the main disk still appears to have some free bytes.

4. What can `PIDPressure=True` indicate?

    **Answer:** `PIDPressure=True` means the node is running short of process IDs. For example, a workload that repeatedly creates child processes can consume the available PID budget and affect other Pods.

5. What is a node heartbeat used for?

    **Answer:** A heartbeat is periodic evidence that kubelet is still reporting node status; Kubernetes tracks this through Node status and Lease updates. If Lease renewals stop arriving, the control plane may eventually mark the node unhealthy.

6. What can a stale Lease renewal suggest?

    **Answer:** A Lease that is not renewing suggests kubelet or its path to the API server may be impaired, but it does not identify which one. Compare the renewal time with kubelet logs and network evidence before drawing a conclusion.

7. Does `NotReady` identify root cause?

    **Answer:** No. `NotReady` reports a condition, not its cause. A stopped kubelet, API connectivity failure, certificate problem, or host resource issue can all produce the same signal.

8. What does `get nodes -o wide` add?

    **Answer:** `kubectl get nodes -o wide` adds fields such as node IP, operating system, kernel, and container runtime. For example, the runtime column can help distinguish a node using containerd from one using another runtime.

9. Why compare heartbeat and transition timestamps?

    **Answer:** The heartbeat time shows when kubelet last reported; the transition time shows when the condition changed. If the last heartbeat is recent but the transition is old, that tells a different story than both timestamps being stale.

10. What is a taint used for?

    **Answer:** A taint marks a node so Pods are not scheduled there unless they have a matching toleration. For example, a `NoSchedule` taint can keep ordinary application Pods off a node reserved for maintenance.

11. How do capacity and allocatable differ?

    **Answer:** Capacity is the node's total resource amount; allocatable is the amount Kubernetes makes available to Pods after system reservations. For example, an 8 GiB node may expose less than 8 GiB as allocatable because the OS and Kubernetes need memory too.

12. Why inspect Events with conditions?

    **Answer:** Conditions summarize the current state, while Events can show recent reasons or transitions. For example, a DiskPressure condition tells you the node is pressured, and a related event may indicate which filesystem threshold was crossed.

13. Can a Ready node host an unhealthy app Pod?

    **Answer:** Yes. Node Ready describes node-level health, not each workload's health. For example, a Pod can be `CrashLoopBackOff` because its application exits even while the node stays Ready.

14. Which command shows detailed node conditions?

    **Answer:** Run `kubectl describe node week19-control-plane` to inspect conditions, taints, capacity, and recent node events. For example, the Conditions section can show whether Ready or DiskPressure is currently true.

15. Why record timestamps?

    **Answer:** Timestamps let you order observations across Kubernetes, kubelet, and containerd logs. For example, matching a NotReady transition at 10:05 with a kubelet error at 10:04 is more useful than comparing untimed notes.


### Day 2 — Node NotReady Investigation
1. During a Node NotReady investigation, what Kubernetes-reported state should you compare with evidence from inside the kind node?

    **Answer:** Compare the Kubernetes view (node conditions, Lease, and Events) with read-only evidence inside the kind node (service state, logs, network, disk, and certificates). For example, a NotReady event plus a stopped kubelet is stronger evidence than either observation alone.

2. Why inspect heartbeat/transition times?

    **Answer:** Those times help establish when the node stopped reporting and when Kubernetes changed its condition. For example, a Lease last renewed at 09:58 and a Ready transition at 10:03 narrows the interval to investigate.

3. What does failed ping prove?

    **Answer:** A failed ping proves only that an ICMP reply was not received. Firewalls may block ping while HTTPS or API traffic still works, so test the relevant service path using approved read-only checks too.

4. How can the kind node's network evidence be inspected?

    **Answer:** Inspect addresses and routes from inside the node with `docker exec week19-control-plane ip -brief address` and `docker exec week19-control-plane ip route`. These show configured interfaces and routes, but a route entry alone does not prove a destination is reachable.

5. Which services matter inside the kind node?

    **Answer:** Check kubelet, which reports node status and manages Pods, and containerd, which runs containers. For example, kubelet can be active while containerd is unhealthy, so inspect both rather than assuming one service represents the whole node.

6. Why check disk space?

    **Answer:** Low space or exhausted inodes can prevent kubelet and the runtime from writing state, downloading images, or starting containers. A read-only `df -h` and `df -i` can distinguish byte exhaustion from inode exhaustion.

7. How can clock/certificate problems affect node health?

    **Answer:** TLS certificates have validity windows and rely on a reasonably correct clock. For example, a clock far behind can make a valid certificate appear not yet valid, causing kubelet-to-API authentication to fail.

8. Why inspect Events before restarting?

    **Answer:** Events may preserve the first reported symptom and its timing before later actions change the state. Read them with node and Pod status first; an event is evidence to investigate, not proof of a root cause by itself.

9. What does `docker exec week19-control-plane systemctl status kubelet --no-pager` show?

    **Answer:** It reports systemd's current kubelet state and recent status details. For example, it may show `active` plus a recent restart count or failure message, so still check the journal and node condition.

10. Why is speculative restart risky?

    **Answer:** A restart changes the system and can erase useful evidence or interrupt workloads without addressing the cause. For example, restarting kubelet will not fix a full disk or a blocked API route.

11. What may API connection errors in kubelet logs mean?

    **Answer:** It suggests kubelet could not complete communication with the API server, but the reason could be routing, API availability, DNS, TLS, or credentials. Correlate the exact error and timestamp with API and network evidence.

12. What can you compare when this lab has no healthy peer?

    **Answer:** Use a saved healthy baseline for the same node and compare it with current API-server evidence and kubelet errors. There is no healthy peer in this single-node lab, so do not imply that peer-to-peer comparison was performed.

13. Fact vs hypothesis?

    **Answer:** A fact is directly observed; a hypothesis is a possible explanation that still needs a test. For example, 'Lease is stale' is a fact, while 'the firewall caused it' is a hypothesis until relevant network evidence supports it.

14. May the single node be drained in this exercise?

    **Answer:** No. This exercise is read-only and the only node is the control plane. Draining `week19-control-plane` would change cluster state and could disrupt the lab.

15. What if evidence points to shared network failure?

    **Answer:** Pause node-level changes and gather authorized evidence about the shared route, switch, firewall, or host path. For example, preserve timestamps and escalate the suspected network segment rather than changing node configuration speculatively.


### Day 3 — Kubelet and Runtime Evidence
1. What does `docker exec week19-control-plane systemctl is-active kubelet` tell you?

    **Answer:** It reports whether systemd currently considers kubelet active. For example, `active` is a useful status fact, but it does not prove kubelet can reach the API server or register a Ready node.

2. Can active kubelet still have node trouble?

    **Answer:** Yes. A running process can still have API, certificate, runtime, CNI, resource, or registration errors. For example, kubelet may be active while repeatedly logging TLS failures to the API server.

3. What does `docker exec week19-control-plane journalctl -u kubelet -b --no-pager -n 100` show?

    **Answer:** It prints kubelet journal entries from the current boot, which can show recent errors and their order. For example, look for API connection or certificate errors around the node's Ready transition.

4. What does `-n 100` limit?

    **Answer:** `-n 100` limits the output to the 100 most recent matching log lines; it is a line count, not a time window. If the relevant error is older, choose an appropriate read-only time filter or inspect a wider range.

5. What does containerd do?

    **Answer:** containerd is the container runtime service that manages container lifecycle and implements the CRI kubelet uses. For example, kubelet asks the runtime to start a Pod's containers rather than starting them directly.

6. Which runtime service does this lab use?

    **Answer:** This kind node uses `containerd`; check its service status and logs alongside kubelet. If kubelet reports a CRI connection error, containerd's state can help determine whether the runtime is available.

7. What can a missing CRI socket mean?

    **Answer:** It may mean the configured socket path is wrong, the socket was not created, or the runtime is not ready. For example, a kubelet configured for a missing socket cannot ask containerd to start Pods.

8. When investigating Pod startup or resource-management problems, why verify that kubelet and containerd use compatible cgroup drivers?

    **Answer:** Cgroups organize processes and enforce resource limits. Kubelet and containerd must manage Pods' cgroups compatibly; a mismatch can cause errors creating or managing Pods and inconsistent resource accounting or limits. Check both components' actual configuration when the symptoms point to these areas. A mismatch is a clue, not proof of root cause, and this read-only exercise does not change configuration.

9. How might image-pull failures appear?

    **Answer:** They may appear as Pod Events or kubelet/runtime messages such as image pull failures. For example, `ErrImagePull` points to a failed pull attempt, but the exact log or event is needed to distinguish a bad image name from registry access trouble.

10. Why redact logs?

    **Answer:** Logs can contain tokens, private keys, internal addresses, or workload details. Before sharing an excerpt, remove secrets and identifiers while retaining the timestamp and error text needed for diagnosis.

11. What can kubelet certificate errors indicate?

    **Answer:** It can indicate expiry, an untrusted CA, an identity mismatch, or clock skew. For example, check certificate validity and time-related errors before concluding that the certificate itself must be replaced.

12. Why inspect both service logs?

    **Answer:** Kubelet logs show orchestration requests and node management; containerd logs show runtime/container operations. If kubelet reports a failed container start, the matching containerd log can add the lower-level failure reason.

13. Should you restart services in this exercise?

    **Answer:** No. The task is read-only, so inspect status and logs but do not restart kubelet or containerd. A restart is a state change and could hide the original symptom.

14. Where should node-level commands be typed?

    **Answer:** Run node-level commands from WSL through `docker exec week19-control-plane ...`, which executes them inside the kind node container. Without that prefix, a command such as `systemctl` would inspect the WSL environment instead.

15. What should log notes record?

    **Answer:** Record the timestamp, service, exact relevant error, affected component, and the next safe check. For example, note '10:04 UTC, kubelet, API TLS handshake failed' rather than writing only 'node broken'.


### Day 4 — Static Pods and Control-Plane Health
1. What is a static Pod?

    **Answer:** A static Pod is defined by a manifest on the node and launched directly by kubelet, rather than being created by a Deployment controller. For example, kubeadm commonly runs the API server as a static Pod from a local manifest.

2. How does kubelet find kind's control-plane static Pods?

    **Answer:** Kubelet watches a configured static-Pod manifest directory and reconciles the files it finds there. In this kind node, inspect the kubelet configuration or the known manifest path rather than assuming every cluster uses the same setting.

3. Where are their manifests commonly stored?

    **Answer:** In a kubeadm-style kind control-plane node, the manifests are commonly under `/etc/kubernetes/manifests`. Read-only inspection can confirm the files; do not edit them during this exercise.

4. Can kubelet run them if API is unavailable?

    **Answer:** Kubelet can read a local manifest and start its static Pod without asking the API server to create it. For example, the local etcd process can be launched from its manifest even if `kubectl` cannot reach the API.

5. Which command lists control-plane Pods?

    **Answer:** Use `kubectl get pods -n kube-system -o wide` while the API is available to list system Pods and their node placement. For example, it can show which control-plane Pod is pending or restarting.

6. What does describe reveal?

    **Answer:** `kubectl describe pod` shows current status, container state, recent Events, and image details when the API is responsive. A `Failed` or repeated restart state is a clue to correlate with logs, not a complete diagnosis.

7. Why not edit manifests first?

    **Answer:** Kubelet watches that directory and applies changes immediately, so an incorrect edit can restart or break a critical control-plane component. Start with read-only status, events, and logs to preserve evidence.

8. What happens when a static Pod manifest changes?

    **Answer:** Kubelet detects the changed file and attempts to make the static Pod match it, often by terminating and recreating the Pod. A typo in the API-server manifest, for example, could make API access unavailable.

9. Why might `kubectl get pods` fail during API outage?

    **Answer:** `kubectl` sends requests to the API server. If that server is down or unreachable, even a request to list Pods cannot return the cluster's current API state.

10. What local evidence remains?

    **Answer:** Read-only local evidence remains, including kubelet/containerd service status and journals, plus inspection of static manifests. For example, kubelet logs may show repeated attempts to start the API-server container.

11. Which node is this lab's control plane?

    **Answer:** The control-plane node in this lab is `week19-control-plane`. Confirm the target context and node name before any command that could change state; for example, check `kubectl config current-context` and verify the node with `kubectl get nodes` first.

12. Static Pod vs Deployment Pod?

    **Answer:** Static Pods are launched by the local kubelet from files; Deployment Pods are created and replaced by API controllers. If the API is unavailable, that difference explains why local control-plane processes may still run while ordinary reconciliation is impaired.

13. What is a mirror Pod?

    **Answer:** A mirror Pod is the API-visible representation of a static Pod. It lets tools display the Pod, but it is not the controller that starts or repairs the local static Pod.

14. Why keep credentials/manifests private?

    **Answer:** Manifests and credentials can reveal cluster topology or grant access. For example, a kubeconfig may contain a client credential, so do not paste it into notes or commit it to source control.

15. What before any static-Pod repair?

    **Answer:** Preserve evidence, consult the runbook for this Kubernetes distribution/version, and confirm backup and approval requirements. For example, record the current manifest and relevant logs before an authorized repair; do not improvise edits in this exercise.


### Day 5 — API Server and etcd Symptoms
1. What is API server's relationship to etcd?

    **Answer:** The API server is the Kubernetes control-plane API and reads/writes persistent cluster state in etcd. For example, creating a Deployment is an API request whose resulting object must be stored in etcd.

2. What symptoms indicate API unavailability?

    **Answer:** If the API server is unavailable, `kubectl` requests may fail or time out and controllers cannot make normal progress. Existing containers may still run, so API failure is not proof that every workload stopped.

3. What symptoms may indicate etcd issues?

    **Answer:** Possible signs include API read/write errors, an unhealthy etcd Pod, failed client connections, or storage problems. For example, an etcd health error in API logs should be correlated with etcd's own status and logs.

4. Why does etcd failure affect scheduling?

    **Answer:** The scheduler and controllers rely on API state, which the API server persists in etcd. If that state cannot be read or written, Kubernetes cannot reliably record scheduling decisions or desired-state changes.

5. Can existing containers continue during control-plane trouble?

    **Answer:** Often, already-running containers continue for a time because they are running on the nodes, but management, scheduling, and replacement are impaired. A crashed Pod may not be recreated until control-plane communication recovers.

6. Why inspect API and etcd separately?

    **Answer:** API-server evidence describes the request/control-plane layer; etcd evidence describes the backing datastore. Checking both helps distinguish an API process problem from an inability to read or persist state.

7. What ports do API and etcd commonly use?

    **Answer:** The Kubernetes API server commonly listens on TCP 6443; etcd client traffic commonly uses TCP 2379 and etcd peer traffic TCP 2380. Confirm the actual configuration before assuming these defaults apply to a different cluster.

8. Why check disk pressure?

    **Answer:** etcd needs reliable disk space and I/O to persist cluster state. A full filesystem can prevent writes or make etcd unhealthy, so check both free space and filesystem/inode pressure using read-only commands.

9. How can clock skew affect TLS?

    **Answer:** TLS validation depends on valid certificate times, trusted issuers, identities, and a sufficiently accurate clock. For example, a large time skew can make an otherwise valid client certificate appear expired or not yet valid.

10. Why is etcd sensitive?

    **Answer:** etcd stores cluster objects, including Secrets and authorization configuration, and can enable broad control over the cluster. Treat backups and access to etcd data as highly sensitive, just like administrative credentials.

11. Should restore be a first diagnostic action?

    **Answer:** No. Restoring etcd overwrites or replaces cluster state and is a recovery action, not an initial diagnostic. First preserve evidence and follow an approved procedure with a verified backup and explicit authorization.

12. Why is this lab not HA?

    **Answer:** This lab has one control-plane node and one etcd member, so there is no second control plane or etcd quorum to take over. If that node fails, API access is unavailable until it is recovered.

13. What starts kind's static etcd Pod?

    **Answer:** The node's local kubelet reads the static-Pod manifest and launches the etcd container. That is why local kubelet/runtime evidence may still be available when the API server is not.

14. What evidence to gather before escalation?

    **Answer:** Collect a timestamped record of API health, node conditions, Pod states/Events, relevant API and etcd logs, disk status, and recent changes. For example, include the exact error and the command/source that produced it, but redact credentials.

15. What if cause is unknown?

    **Answer:** Keep the cause marked unknown until evidence supports a conclusion. Preserve observations, avoid speculative restarts or restores, and escalate with the next safe checks needed.


### Day 6 — Incident Timeline Exercise
1. What is the synthetic incident?

    **Answer:** The exercise describes a kind node becoming NotReady after a reported node-container restart. Treat the restart as a reported event to verify, not automatically as the cause of NotReady.

2. Why build a timeline?

    **Answer:** A timeline shows which observations happened first and helps test causal order. For example, if the kubelet error predates the container restart, the restart alone may not explain the original failure.

3. What Kubernetes evidence timestamps node health?

    **Answer:** Use Node condition transition times, heartbeat/Lease renewal times, and Kubernetes Events. For example, compare the Ready transition timestamp with the last Lease renewal to bound when reporting stopped.

4. What host evidence shows kubelet behavior?

    **Answer:** Kubelet's journal and systemd status can show service behavior; use the read-only `docker exec week19-control-plane journalctl -u kubelet -b --no-pager -n 100` for recent logs. Record timestamps and exact errors rather than paraphrasing them.

5. What shows runtime behavior?

    **Answer:** Containerd's journal and service status show runtime behavior; inspect with `docker exec week19-control-plane journalctl -u containerd -b --no-pager -n 100`. A container start failure near the kubelet error can help connect the two layers.

6. Why include node-container/network state?

    **Answer:** The node container's address, routes, or availability may change during a restart and affect reporting. For example, compare the current address/route with a saved baseline, but do not treat configuration alone as proof of connectivity.

7. Fact vs hypothesis?

    **Answer:** A fact is an observation with a source, such as a recorded container start time; a hypothesis is an explanation, such as 'the restart caused the API connection failure.' Keep them separate until a safe check supports the explanation.

8. How test a hypothesis safely?

    **Answer:** Choose a read-only check that could either support or weaken the idea. For example, compare kubelet error timestamps with API availability and network evidence instead of restarting a service to see what happens.

9. Why record recent changes?

    **Answer:** Recent package, configuration, host, or network changes may align with the start of symptoms. For example, a VPN or firewall change at 10:00 is a timeline item to investigate, not proof that it caused the incident.

10. What does the container start time help correlate?

    **Answer:** The current container start time helps anchor when that container instance began. It is not necessarily a complete restart history and does not by itself show why it restarted; corroborate it with host/container logs.

11. Why isn't NotReady a root cause?

    **Answer:** NotReady is a status with several possible causes, including kubelet, runtime, network, certificates, or resource pressure. One event cannot distinguish those causes, so use corroborating evidence.

12. What belongs in a timeline entry?

    **Answer:** Include the timestamp and time zone, evidence source, exact observation, and confidence. For example: '10:04 UTC, kubelet journal, API TLS handshake failed' is more useful than 'network seems broken'.

13. Why avoid kubelet restart?

    **Answer:** Restarting kubelet changes system state and can remove clues about the original failure; it is also outside this read-only exercise. Capture status and logs first and leave remediation to an approved procedure.

14. What comparison is available without a healthy peer?

    **Answer:** Compare a saved healthy record of this same node with current service, network, and API-server evidence. Because there is no healthy peer, clearly note that the comparison is historical rather than peer-based.

15. What if root cause remains unknown?

    **Answer:** Escalate with the verified timeline, facts, hypotheses tested, remaining uncertainty, and safe next checks. An evidence-backed 'cause not yet known' is better than presenting a guess as a conclusion.


### Day 7 — Review and Escalation
1. What does NotReady tell you?

    **Answer:** `NotReady` means Kubernetes is not currently receiving or accepting normal Ready health for the node. It identifies a problem signal; it does not say whether the cause is kubelet, network, runtime, or something else.

2. What does it not tell you?

    **Answer:** It does not identify root cause or prove every process on the node stopped. For example, a NotReady node may still have containers running even though the API cannot manage them normally.

3. How can you inspect kubelet logs in this kind lab?

    **Answer:** From WSL, inspect the node's kubelet journal with `docker exec week19-control-plane journalctl -u kubelet -b --no-pager -n 100`. The command runs inside the kind node and can be correlated with Kubernetes Events.

4. Why not edit static manifests initially?

    **Answer:** Kubelet watches static-Pod manifests and acts on changes immediately; a typo can restart a critical control-plane Pod. For example, changing the API-server manifest during diagnosis could make the API unavailable, so inspect it read-only first.

5. What belongs in escalation note?

    **Answer:** Include impact, affected nodes/components, a timestamped timeline, status/Events/log evidence, recent changes, checks performed, and a safe next request. This lets the next responder continue without repeating risky checks.

6. Why include time zone?

    **Answer:** Logs and events from different machines may use different local times. Including a time zone, such as `10:04 UTC`, makes it possible to correlate them accurately with another system's `02:04 PDT` entry.

7. Why separate user impact and technical symptoms?

    **Answer:** User impact describes what people experience; technical symptoms describe what systems report. For example, 'users cannot load the service' is impact, while 'the node condition is NotReady' is a technical signal.

8. What recent changes matter?

    **Answer:** Record relevant deployments, package updates, configuration edits, host reboots, or network/VPN changes with approximate times and sources. A change is a lead to investigate, not automatically the cause.

9. Why list actions not taken?

    **Answer:** Listing actions not taken shows that the investigation remained read-only and prevents another responder from repeating an assumed restart or restore. For example, state explicitly that kubelet was inspected but not restarted.

10. What is safe if etcd is suspected unhealthy?

    **Answer:** Preserve logs and state, verify backup and recovery prerequisites, and follow the approved on-call/vendor runbook. Do not restore etcd just because it is suspected; restoration is destructive and needs an authorized recovery plan.

11. Why redact logs?

    **Answer:** Logs and kubeconfigs may contain tokens, private keys, internal hostnames, or sensitive topology. Share only a redacted excerpt; for example, retain the error and timestamp but remove credential values.

12. How can CP failure affect workers?

    **Answer:** Existing Pods on workers may continue running, but API access, scheduling, and reconciliation can fail if the control plane is unavailable. A worker can therefore keep serving an existing Pod while being unable to receive new desired state.

13. Does kubectl failure prove all containers stopped?

    **Answer:** No. `kubectl` failure means the client could not get a response from the API; it does not show what each node's runtime is doing. Check local or application health through approved evidence before claiming workloads stopped.

14. What makes a hypothesis testable?

    **Answer:** A testable hypothesis names observations that would support it and observations that would weaken it. For example, 'API routing is broken' can be checked against kubelet connection errors and read-only route/API reachability evidence.

15. What is evidence-first response trying to achieve?

    **Answer:** Evidence-first response aims to understand impact and likely cause while minimizing additional risk. A clear timeline and safe next step help the authorized owner repair the issue without guessing.


## Appendix — 15 Must-Know Questions for Each Day

Answer from the guide and your evidence. This week is read-only: do not restart components, edit manifests, or create a node failure to answer a question.

### Day 1 — Node Conditions and Heartbeats

1. What does the Node `Ready` condition report?

    **Answer:** `Ready=True` means the control plane currently considers the node healthy enough to run Pods. It does not mean every Pod is healthy or that the node is schedulable; for example, a cordoned node can be Ready but reject new Pods.

2. What can `MemoryPressure` indicate?

    **Answer:** `MemoryPressure=True` means kubelet sees memory availability below its pressure threshold, which can lead to eviction. For example, several memory-heavy Pods may push a node into pressure even while its CPU is mostly idle.

3. What can `DiskPressure` indicate?

    **Answer:** `DiskPressure=True` means a node filesystem or inode resource has crossed a pressure threshold. For example, exhausted image storage can trigger DiskPressure even when the main disk still appears to have some free bytes.

4. What can `PIDPressure` indicate?

    **Answer:** `PIDPressure=True` means the node is running short of process IDs. For example, a workload that repeatedly creates child processes can consume the available PID budget and affect other Pods.

5. What is a node heartbeat used for?

    **Answer:** A heartbeat is periodic evidence that kubelet is still reporting node status; Kubernetes tracks this through Node status and Lease updates. If Lease renewals stop arriving, the control plane may eventually mark the node unhealthy.

6. What does a stale `Lease` renewal suggest?

    **Answer:** A Lease that is not renewing suggests kubelet or its path to the API server may be impaired, but it does not identify which one. Compare the renewal time with kubelet logs and network evidence before drawing a conclusion.

7. Does `NotReady` identify the root cause?

    **Answer:** No. `NotReady` reports a condition, not its cause. A stopped kubelet, API connectivity failure, certificate problem, or host resource issue can all produce the same signal.

8. What does `kubectl get nodes -o wide` add beyond node names?

    **Answer:** `kubectl get nodes -o wide` adds fields such as node IP, operating system, kernel, and container runtime. For example, the runtime column can help distinguish a node using containerd from one using another runtime.

9. Why compare `LastHeartbeatTime` and `LastTransitionTime`?

    **Answer:** The heartbeat time shows when kubelet last reported; the transition time shows when the condition changed. If the last heartbeat is recent but the transition is old, that tells a different story than both timestamps being stale.

10. What is a node taint used for?

    **Answer:** A taint marks a node so Pods are not scheduled there unless they have a matching toleration. For example, a `NoSchedule` taint can keep ordinary application Pods off a node reserved for maintenance.

11. What is the difference between capacity and allocatable resources?

    **Answer:** Capacity is the node's total resource amount; allocatable is the amount Kubernetes makes available to Pods after system reservations. For example, an 8 GiB node may expose less than 8 GiB as allocatable because the OS and Kubernetes need memory too.

12. Why inspect Events together with conditions?

    **Answer:** Conditions summarize the current state, while Events can show recent reasons or transitions. For example, a DiskPressure condition tells you the node is pressured, and a related event may indicate which filesystem threshold was crossed.

13. Can a node be Ready while an application Pod is unhealthy?

    **Answer:** Yes. Node Ready describes node-level health, not each workload's health. For example, a Pod can be `CrashLoopBackOff` because its application exits even while the node stays Ready.

14. Which command gives detailed node conditions and taints?

    **Answer:** Run `kubectl describe node week19-control-plane` to inspect conditions, taints, capacity, and recent node events. For example, the Conditions section can show whether Ready or DiskPressure is currently true.

15. Why record timestamps during an incident?

    **Answer:** Timestamps let you order observations across Kubernetes, kubelet, and containerd logs. For example, matching a NotReady transition at 10:05 with a kubelet error at 10:04 is more useful than comparing untimed notes.


### Day 2 — Node NotReady Investigation

1. During a Node NotReady investigation, what Kubernetes-reported state should you compare with evidence from inside the kind node?

    **Answer:** Compare the Kubernetes view (node conditions, Lease, and Events) with read-only evidence inside the kind node (service state, logs, network, disk, and certificates). For example, a NotReady event plus a stopped kubelet is stronger evidence than either observation alone.

2. Why inspect the node's last heartbeat and transition time?

    **Answer:** Those times help establish when the node stopped reporting and when Kubernetes changed its condition. For example, a Lease last renewed at 09:58 and a Ready transition at 10:03 narrows the interval to investigate.

3. What does a failed ping prove?

    **Answer:** A failed ping proves only that an ICMP reply was not received. Firewalls may block ping while HTTPS or API traffic still works, so test the relevant service path using approved read-only checks too.

4. How can the kind node's network evidence be inspected?

    **Answer:** Inspect addresses and routes from inside the node with `docker exec week19-control-plane ip -brief address` and `docker exec week19-control-plane ip route`. These show configured interfaces and routes, but a route entry alone does not prove a destination is reachable.

5. Which services are important to inspect inside the kind node?

    **Answer:** Check kubelet, which reports node status and manages Pods, and containerd, which runs containers. For example, kubelet can be active while containerd is unhealthy, so inspect both rather than assuming one service represents the whole node.

6. Why check disk space during NotReady diagnosis?

    **Answer:** Low space or exhausted inodes can prevent kubelet and the runtime from writing state, downloading images, or starting containers. A read-only `df -h` and `df -i` can distinguish byte exhaustion from inode exhaustion.

7. How can certificate or clock problems affect a node?

    **Answer:** TLS certificates have validity windows and rely on a reasonably correct clock. For example, a clock far behind can make a valid certificate appear not yet valid, causing kubelet-to-API authentication to fail.

8. Why inspect node Events before restarting anything?

    **Answer:** Events may preserve the first reported symptom and its timing before later actions change the state. Read them with node and Pod status first; an event is evidence to investigate, not proof of a root cause by itself.

9. What information does `docker exec week19-control-plane systemctl status kubelet --no-pager` provide?

    **Answer:** It reports systemd's current kubelet state and recent status details. For example, it may show `active` plus a recent restart count or failure message, so still check the journal and node condition.

10. Why is speculation followed by a restart a poor first response?

    **Answer:** A restart changes the system and can erase useful evidence or interrupt workloads without addressing the cause. For example, restarting kubelet will not fix a full disk or a blocked API route.

11. What does an API connectivity error in kubelet logs suggest?

    **Answer:** It suggests kubelet could not complete communication with the API server, but the reason could be routing, API availability, DNS, TLS, or credentials. Correlate the exact error and timestamp with API and network evidence.

12. What can you compare when this lab has no healthy peer?

    **Answer:** Use a saved healthy baseline for the same node and compare it with current API-server evidence and kubelet errors. There is no healthy peer in this single-node lab, so do not imply that peer-to-peer comparison was performed.

13. What is the difference between a symptom and a root-cause hypothesis?

    **Answer:** A fact is directly observed; a hypothesis is a possible explanation that still needs a test. For example, 'Lease is stale' is a fact, while 'the firewall caused it' is a hypothesis until relevant network evidence supports it.

14. May the single node be drained in this exercise?

    **Answer:** No. This exercise is read-only and the only node is the control plane. Draining `week19-control-plane` would change cluster state and could disrupt the lab.

15. What should you do if evidence points to a shared network issue?

    **Answer:** Pause node-level changes and gather authorized evidence about the shared route, switch, firewall, or host path. For example, preserve timestamps and escalate the suspected network segment rather than changing node configuration speculatively.


### Day 3 — Kubelet and Runtime Evidence

1. What does `docker exec week19-control-plane systemctl is-active kubelet` tell you?

    **Answer:** It reports whether systemd currently considers kubelet active. For example, `active` is a useful status fact, but it does not prove kubelet can reach the API server or register a Ready node.

2. Why can an active kubelet still fail to register a healthy node?

    **Answer:** Yes. A running process can still have API, certificate, runtime, CNI, resource, or registration errors. For example, kubelet may be active while repeatedly logging TLS failures to the API server.

3. What does `docker exec week19-control-plane journalctl -u kubelet -b --no-pager -n 100` show?

    **Answer:** It prints kubelet journal entries from the current boot, which can show recent errors and their order. For example, look for API connection or certificate errors around the node's Ready transition.

4. What does `-n 100` limit?

    **Answer:** `-n 100` limits the output to the 100 most recent matching log lines; it is a line count, not a time window. If the relevant error is older, choose an appropriate read-only time filter or inspect a wider range.

5. What role does containerd play?

    **Answer:** containerd is the container runtime service that manages container lifecycle and implements the CRI kubelet uses. For example, kubelet asks the runtime to start a Pod's containers rather than starting them directly.

6. Which runtime service should you check inside this lab's kind node?

    **Answer:** This kind node uses `containerd`; check its service status and logs alongside kubelet. If kubelet reports a CRI connection error, containerd's state can help determine whether the runtime is available.

7. What can a missing CRI socket error mean?

    **Answer:** It may mean the configured socket path is wrong, the socket was not created, or the runtime is not ready. For example, a kubelet configured for a missing socket cannot ask containerd to start Pods.

8. When investigating Pod startup or resource-management problems, why verify that kubelet and containerd use compatible cgroup drivers?

    **Answer:** Cgroups organize processes and enforce resource limits. Kubelet and containerd must manage Pods' cgroups compatibly; a mismatch can cause errors creating or managing Pods and inconsistent resource accounting or limits. Check both components' actual configuration when the symptoms point to these areas. A mismatch is a clue, not proof of root cause, and this read-only exercise does not change configuration.

9. How can image-pull problems appear in runtime or kubelet evidence?

    **Answer:** They may appear as Pod Events or kubelet/runtime messages such as image pull failures. For example, `ErrImagePull` points to a failed pull attempt, but the exact log or event is needed to distinguish a bad image name from registry access trouble.

10. Why must logs be redacted before sharing?

    **Answer:** Logs can contain tokens, private keys, internal addresses, or workload details. Before sharing an excerpt, remove secrets and identifiers while retaining the timestamp and error text needed for diagnosis.

11. What does a kubelet certificate error suggest?

    **Answer:** It can indicate expiry, an untrusted CA, an identity mismatch, or clock skew. For example, check certificate validity and time-related errors before concluding that the certificate itself must be replaced.

12. Why inspect both kubelet and containerd logs?

    **Answer:** Kubelet logs show orchestration requests and node management; containerd logs show runtime/container operations. If kubelet reports a failed container start, the matching containerd log can add the lower-level failure reason.

13. Should you restart either service during this read-only exercise?

    **Answer:** No. The task is read-only, so inspect status and logs but do not restart kubelet or containerd. A restart is a state change and could hide the original symptom.

14. Where should node-level commands be executed?

    **Answer:** Run node-level commands from WSL through `docker exec week19-control-plane ...`, which executes them inside the kind node container. Without that prefix, a command such as `systemctl` would inspect the WSL environment instead.

15. What should you write down from each log inspection?

    **Answer:** Record the timestamp, service, exact relevant error, affected component, and the next safe check. For example, note '10:04 UTC, kubelet, API TLS handshake failed' rather than writing only 'node broken'.


### Day 4 — Static Pods and Control-Plane Health

1. What is a static Pod?

    **Answer:** A static Pod is defined by a manifest on the node and launched directly by kubelet, rather than being created by a Deployment controller. For example, kubeadm commonly runs the API server as a static Pod from a local manifest.

2. How does kubelet learn about kind's control-plane static Pods?

    **Answer:** Kubelet watches a configured static-Pod manifest directory and reconciles the files it finds there. In this kind node, inspect the kubelet configuration or the known manifest path rather than assuming every cluster uses the same setting.

3. Where are their manifests stored inside the kind node?

    **Answer:** In a kubeadm-style kind control-plane node, the manifests are commonly under `/etc/kubernetes/manifests`. Read-only inspection can confirm the files; do not edit them during this exercise.

4. Why can a static Pod remain managed when the API server is unavailable?

    **Answer:** Kubelet can read a local manifest and start its static Pod without asking the API server to create it. For example, the local etcd process can be launched from its manifest even if `kubectl` cannot reach the API.

5. Which command lists control-plane Pods in kube-system?

    **Answer:** Use `kubectl get pods -n kube-system -o wide` while the API is available to list system Pods and their node placement. For example, it can show which control-plane Pod is pending or restarting.

6. What does `kubectl describe pod` reveal for a component Pod?

    **Answer:** `kubectl describe pod` shows current status, container state, recent Events, and image details when the API is responsive. A `Failed` or repeated restart state is a clue to correlate with logs, not a complete diagnosis.

7. Why not edit `/etc/kubernetes/manifests` during initial diagnosis?

    **Answer:** Kubelet watches that directory and applies changes immediately, so an incorrect edit can restart or break a critical control-plane component. Start with read-only status, events, and logs to preserve evidence.

8. What happens when a static Pod manifest is changed?

    **Answer:** Kubelet detects the changed file and attempts to make the static Pod match it, often by terminating and recreating the Pod. A typo in the API-server manifest, for example, could make API access unavailable.

9. Why is `kubectl get pods` unavailable during an API outage?

    **Answer:** `kubectl` sends requests to the API server. If that server is down or unreachable, even a request to list Pods cannot return the cluster's current API state.

10. What local evidence can be used if the API is down?

    **Answer:** Read-only local evidence remains, including kubelet/containerd service status and journals, plus inspection of static manifests. For example, kubelet logs may show repeated attempts to start the API-server container.

11. Which node is the control plane in this lab?

    **Answer:** The control-plane node in this lab is `week19-control-plane`. Confirm the target context and node name before any command that could change state; for example, check `kubectl config current-context` and verify the node with `kubectl get nodes` first.

12. Why distinguish a control-plane Pod from a Deployment Pod?

    **Answer:** Static Pods are launched by the local kubelet from files; Deployment Pods are created and replaced by API controllers. If the API is unavailable, that difference explains why local control-plane processes may still run while ordinary reconciliation is impaired.

13. What does a mirror Pod represent?

    **Answer:** A mirror Pod is the API-visible representation of a static Pod. It lets tools display the Pod, but it is not the controller that starts or repairs the local static Pod.

14. Why should credentials and manifests be kept private?

    **Answer:** Manifests and credentials can reveal cluster topology or grant access. For example, a kubeconfig may contain a client credential, so do not paste it into notes or commit it to source control.

15. What should you do before any repair to a static Pod?

    **Answer:** Preserve evidence, consult the runbook for this Kubernetes distribution/version, and confirm backup and approval requirements. For example, record the current manifest and relevant logs before an authorized repair; do not improvise edits in this exercise.


### Day 5 — API Server and etcd Symptoms

1. What is the relationship between the API server and etcd?

    **Answer:** The API server is the Kubernetes control-plane API and reads/writes persistent cluster state in etcd. For example, creating a Deployment is an API request whose resulting object must be stored in etcd.

2. What symptoms might appear when the API server is unavailable?

    **Answer:** If the API server is unavailable, `kubectl` requests may fail or time out and controllers cannot make normal progress. Existing containers may still run, so API failure is not proof that every workload stopped.

3. What symptoms might indicate etcd trouble?

    **Answer:** Possible signs include API read/write errors, an unhealthy etcd Pod, failed client connections, or storage problems. For example, an etcd health error in API logs should be correlated with etcd's own status and logs.

4. Why can an etcd outage prevent new Pods from being scheduled?

    **Answer:** The scheduler and controllers rely on API state, which the API server persists in etcd. If that state cannot be read or written, Kubernetes cannot reliably record scheduling decisions or desired-state changes.

5. Can already-running containers continue during API/etcd trouble?

    **Answer:** Often, already-running containers continue for a time because they are running on the nodes, but management, scheduling, and replacement are impaired. A crashed Pod may not be recreated until control-plane communication recovers.

6. Why inspect API-server and etcd Pod state/logs separately?

    **Answer:** API-server evidence describes the request/control-plane layer; etcd evidence describes the backing datastore. Checking both helps distinguish an API process problem from an inability to read or persist state.

7. What ports do the API server and local etcd commonly use?

    **Answer:** The Kubernetes API server commonly listens on TCP 6443; etcd client traffic commonly uses TCP 2379 and etcd peer traffic TCP 2380. Confirm the actual configuration before assuming these defaults apply to a different cluster.

8. Why check disk pressure on an etcd node?

    **Answer:** etcd needs reliable disk space and I/O to persist cluster state. A full filesystem can prevent writes or make etcd unhealthy, so check both free space and filesystem/inode pressure using read-only commands.

9. How can clock skew or certificates cause API communication failures?

    **Answer:** TLS validation depends on valid certificate times, trusted issuers, identities, and a sufficiently accurate clock. For example, a large time skew can make an otherwise valid client certificate appear expired or not yet valid.

10. Why is etcd state considered highly sensitive?

    **Answer:** etcd stores cluster objects, including Secrets and authorization configuration, and can enable broad control over the cluster. Treat backups and access to etcd data as highly sensitive, just like administrative credentials.

11. Should you restore etcd as a first diagnostic action?

    **Answer:** No. Restoring etcd overwrites or replaces cluster state and is a recovery action, not an initial diagnostic. First preserve evidence and follow an approved procedure with a verified backup and explicit authorization.

12. Why does this single-control-plane lab lack control-plane failover?

    **Answer:** This lab has one control-plane node and one etcd member, so there is no second control plane or etcd quorum to take over. If that node fails, API access is unavailable until it is recovered.

13. What local process manages kind's static etcd Pod?

    **Answer:** The node's local kubelet reads the static-Pod manifest and launches the etcd container. That is why local kubelet/runtime evidence may still be available when the API server is not.

14. What evidence should you gather before escalation?

    **Answer:** Collect a timestamped record of API health, node conditions, Pod states/Events, relevant API and etcd logs, disk status, and recent changes. For example, include the exact error and the command/source that produced it, but redact credentials.

15. What is the safe response when cause is unknown?

    **Answer:** Keep the cause marked unknown until evidence supports a conclusion. Preserve observations, avoid speculative restarts or restores, and escalate with the next safe checks needed.


### Day 6 — Incident Timeline Exercise

1. What is the synthetic incident in this day's exercise?

    **Answer:** The exercise describes a kind node becoming NotReady after a reported node-container restart. Treat the restart as a reported event to verify, not automatically as the cause of NotReady.

2. Why build a timeline instead of listing errors without times?

    **Answer:** A timeline shows which observations happened first and helps test causal order. For example, if the kubelet error predates the container restart, the restart alone may not explain the original failure.

3. Which Kubernetes evidence can establish when the node changed state?

    **Answer:** Use Node condition transition times, heartbeat/Lease renewal times, and Kubernetes Events. For example, compare the Ready transition timestamp with the last Lease renewal to bound when reporting stopped.

4. Which host evidence can show kubelet behavior?

    **Answer:** Kubelet's journal and systemd status can show service behavior; use the read-only `docker exec week19-control-plane journalctl -u kubelet -b --no-pager -n 100` for recent logs. Record timestamps and exact errors rather than paraphrasing them.

5. Which host evidence can show runtime behavior?

    **Answer:** Containerd's journal and service status show runtime behavior; inspect with `docker exec week19-control-plane journalctl -u containerd -b --no-pager -n 100`. A container start failure near the kubelet error can help connect the two layers.

6. Why include node-container/network state?

    **Answer:** The node container's address, routes, or availability may change during a restart and affect reporting. For example, compare the current address/route with a saved baseline, but do not treat configuration alone as proof of connectivity.

7. What is the difference between a fact and a hypothesis?

    **Answer:** A fact is an observation with a source, such as a recorded container start time; a hypothesis is an explanation, such as 'the restart caused the API connection failure.' Keep them separate until a safe check supports the explanation.

8. How do you test a hypothesis safely?

    **Answer:** Choose a read-only check that could either support or weaken the idea. For example, compare kubelet error timestamps with API availability and network evidence instead of restarting a service to see what happens.

9. Why record recent changes?

    **Answer:** Recent package, configuration, host, or network changes may align with the start of symptoms. For example, a VPN or firewall change at 10:00 is a timeline item to investigate, not proof that it caused the incident.

10. What does the container start time help correlate?

    **Answer:** The current container start time helps anchor when that container instance began. It is not necessarily a complete restart history and does not by itself show why it restarted; corroborate it with host/container logs.

11. Why not infer root cause from a single NotReady event?

    **Answer:** NotReady is a status with several possible causes, including kubelet, runtime, network, certificates, or resource pressure. One event cannot distinguish those causes, so use corroborating evidence.

12. What should an incident timeline entry contain?

    **Answer:** Include the timestamp and time zone, evidence source, exact observation, and confidence. For example: '10:04 UTC, kubelet journal, API TLS handshake failed' is more useful than 'network seems broken'.

13. Why avoid restarting kubelet during the exercise?

    **Answer:** Restarting kubelet changes system state and can remove clues about the original failure; it is also outside this read-only exercise. Capture status and logs first and leave remediation to an approved procedure.

14. What comparison is available without a healthy peer?

    **Answer:** Compare a saved healthy record of this same node with current service, network, and API-server evidence. Because there is no healthy peer, clearly note that the comparison is historical rather than peer-based.

15. What is a useful outcome if the root cause remains unknown?

    **Answer:** Escalate with the verified timeline, facts, hypotheses tested, remaining uncertainty, and safe next checks. An evidence-backed 'cause not yet known' is better than presenting a guess as a conclusion.


### Day 7 — Review and Escalation

1. What does `NotReady` tell you?

    **Answer:** `NotReady` means Kubernetes is not currently receiving or accepting normal Ready health for the node. It identifies a problem signal; it does not say whether the cause is kubelet, network, runtime, or something else.

2. What does it not tell you?

    **Answer:** It does not identify root cause or prove every process on the node stopped. For example, a NotReady node may still have containers running even though the API cannot manage them normally.

3. How can you inspect kubelet logs in this kind lab?

    **Answer:** From WSL, inspect the node's kubelet journal with `docker exec week19-control-plane journalctl -u kubelet -b --no-pager -n 100`. The command runs inside the kind node and can be correlated with Kubernetes Events.

4. Why avoid editing static Pod manifests during initial diagnosis?

    **Answer:** Kubelet watches static-Pod manifests and acts on changes immediately; a typo can restart a critical control-plane Pod. For example, changing the API-server manifest during diagnosis could make the API unavailable, so inspect it read-only first.

5. What information belongs in an escalation note?

    **Answer:** Include impact, affected nodes/components, a timestamped timeline, status/Events/log evidence, recent changes, checks performed, and a safe next request. This lets the next responder continue without repeating risky checks.

6. Why include timestamps and time zone?

    **Answer:** Logs and events from different machines may use different local times. Including a time zone, such as `10:04 UTC`, makes it possible to correlate them accurately with another system's `02:04 PDT` entry.

7. Why distinguish user impact from technical symptoms?

    **Answer:** User impact describes what people experience; technical symptoms describe what systems report. For example, 'users cannot load the service' is impact, while 'the node condition is NotReady' is a technical signal.

8. What recent-change details are useful?

    **Answer:** Record relevant deployments, package updates, configuration edits, host reboots, or network/VPN changes with approximate times and sources. A change is a lead to investigate, not automatically the cause.

9. Why list actions not taken?

    **Answer:** Listing actions not taken shows that the investigation remained read-only and prevents another responder from repeating an assumed restart or restore. For example, state explicitly that kubelet was inspected but not restarted.

10. What is a safe escalation when etcd is suspected unhealthy?

    **Answer:** Preserve logs and state, verify backup and recovery prerequisites, and follow the approved on-call/vendor runbook. Do not restore etcd just because it is suspected; restoration is destructive and needs an authorized recovery plan.

11. Why not paste unredacted logs or kubeconfigs?

    **Answer:** Logs and kubeconfigs may contain tokens, private keys, internal hostnames, or sensitive topology. Share only a redacted excerpt; for example, retain the error and timestamp but remove credential values.

12. How can control-plane failure affect workers?

    **Answer:** Existing Pods on workers may continue running, but API access, scheduling, and reconciliation can fail if the control plane is unavailable. A worker can therefore keep serving an existing Pod while being unable to receive new desired state.

13. Why avoid assuming `kubectl` failure means every workload stopped?

    **Answer:** No. `kubectl` failure means the client could not get a response from the API; it does not show what each node's runtime is doing. Check local or application health through approved evidence before claiming workloads stopped.

14. What makes a troubleshooting hypothesis testable?

    **Answer:** A testable hypothesis names observations that would support it and observations that would weaken it. For example, 'API routing is broken' can be checked against kubelet connection errors and read-only route/API reachability evidence.

15. What is the overall goal of evidence-first response?

    **Answer:** Evidence-first response aims to understand impact and likely cause while minimizing additional risk. A clear timeline and safe next step help the authorized owner repair the issue without guessing.

