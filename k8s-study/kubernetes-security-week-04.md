# Kubernetes Security Study Guide — Week 4

**Audience:** Kubernetes beginner  
**Time:** 60 minutes a day for 7 days  
**Long-term goal:** CKA → CKS  
**Week 4 goal:** Read basic Kubernetes YAML, understand cluster components, use `kubectl`, and deploy a workload to a disposable local cluster.  
**Prepared:** October 19, 2026

## How this fits your schedule

This is the fourth week of Month 1 in your study plan. You have practiced Linux, networking, and containers; now you will connect those ideas to Kubernetes. You will create a local cluster, submit a manifest, and inspect the resulting Pod.

This guide uses **kind** (Kubernetes in Docker) as its example local cluster. The commands run in a Linux terminal such as Ubuntu in WSL2 or a Linux VM, with Docker available. kind creates Kubernetes nodes as Docker containers; it is for learning, not a production cluster. If you already use minikube, you can use it instead, but cluster creation and context names differ.

| Day | Topic | Evidence of completion |
|---|---|---|
| 1 | YAML structure and Kubernetes manifests | Read and validate a simple Pod manifest |
| 2 | Kubernetes architecture and desired state | Explain how a manifest becomes a running Pod |
| 3 | `kubectl`, kubeconfig, and contexts | Inspect the client, cluster context, and API server |
| 4 | Create a disposable local cluster | Confirm the kind node and Kubernetes version |
| 5 | Apply a manifest and inspect a Pod | Create a Pod and check its status, events, and logs |
| 6 | Troubleshoot and clean up safely | Diagnose a deliberate manifest issue and remove only the lab Pod |
| 7 | Practical review | Recreate the Pod, verify it, and delete the disposable cluster |

## Before you begin

### Use a learning environment

Use Ubuntu or Debian in WSL2 or a Linux VM. Run the Bash commands inside that Linux environment, not PowerShell. Docker Desktop with WSL integration or Docker Engine on Linux can provide the Docker daemon.

You need:

- Docker CLI and a working Docker daemon.
- `kubectl`, the Kubernetes command-line client.
- `kind`, the local Kubernetes cluster tool.
- Internet or approved registry access for downloading tools and the `nginx:stable-alpine` image.

Check Docker first:

```bash
docker version
```

The output should include both client and server sections. If Docker is unavailable, follow the official instructions for your environment from the Week 3 guide. Do not change Docker socket permissions to bypass an access problem.

Install `kubectl` and kind by following their official installation pages:

- [Install kubectl](https://kubernetes.io/docs/tasks/tools/)
- [Install kind](https://kind.sigs.k8s.io/docs/user/quick-start/)

Avoid copying unverified install commands. Confirm both tools are available:

```bash
kubectl version --client
kind version
```

### Prepare the workspace

```bash
mkdir -p ~/k8s-study/week04
cd ~/k8s-study/week04
```

### Safety: use only the disposable lab cluster

Kubernetes commands act on the **current context**, which may point to a cluster other than the one you intend. Before changing resources, inspect the current context:

```bash
kubectl config current-context
kubectl config get-contexts
```

This guide creates a kind cluster named `week4-study`, which normally has the context name `kind-week4-study`. Do not apply or delete resources if the context does not match the lab cluster. Do not run `kubectl delete` against an unfamiliar context.

If a cluster named `week4-study` already exists, do not delete it automatically. Check whether it contains anything you need before reusing or removing it.

### Daily rhythm

- **10 minutes:** Recall yesterday’s topic without notes.
- **15 minutes:** Read today’s explanation.
- **30 minutes:** Complete the lab or investigation.
- **5 minutes:** Record what you observed and what you would check next.

---

## Day 1 — YAML structure and Kubernetes manifests

### Learning objectives

- Recognize YAML mappings, sequences, and nested values.
- Understand the main sections of a Kubernetes manifest.
- Distinguish YAML syntax validation from Kubernetes API validation.

### Lesson

YAML is a human-readable format for structured data:

- A **mapping** associates keys with values, such as `name: web`.
- A **sequence** is an ordered list; list items commonly start with `-`.
- **Indentation** shows nesting. Use spaces, not tabs.
- Field names and values are case-sensitive unless a specific API defines otherwise.

A Kubernetes manifest usually describes an API object. A basic object has:

| Field | Purpose |
|---|---|
| `apiVersion` | API group and version for the object |
| `kind` | Type of object, such as `Pod` |
| `metadata` | Object identity, labels, and annotations |
| `spec` | Desired configuration |

Valid YAML is not necessarily a valid Kubernetes object. A YAML parser can confirm that the file has valid YAML structure, but only Kubernetes schema and API validation can confirm that fields are appropriate for a resource.

### Lab — write and inspect a Pod manifest

Create `pod.yaml`:

```bash
cd ~/k8s-study/week04
cat > pod.yaml <<'EOF'
apiVersion: v1
kind: Pod
metadata:
  name: week4-web
  labels:
    app: week4-web
spec:
  containers:
    - name: web
      image: nginx:stable-alpine
      ports:
        - containerPort: 80
EOF
```

Read the file:

```bash
cat pod.yaml
```

Notice that `containers` is a sequence containing one item. That item is a mapping with `name`, `image`, and `ports` fields. `containerPort` documents a port used by the container; it does not publish the port outside the Pod or create a Service.

If `kubectl` is installed, try client-side validation:

```bash
kubectl apply --dry-run=client -f pod.yaml
```

This checks the manifest using the client’s available validation. It does not prove the image can be pulled, that the Pod can be scheduled, or that all server-side policies will accept it.

### Repair exercise

Identify the problem in each fragment:

**A — capitalized field**

```yaml
apiVersion: v1
Kind: Pod
```

**B — containers is not a sequence**

```yaml
spec:
  containers:
    name: web
    image: nginx:stable-alpine
```

**C — inconsistent indentation**

```yaml
metadata:
  name: week4-web
    labels:
      app: week4-web
```

### Check yourself

1. What is the purpose of `metadata`?
2. What does the dash under `containers` indicate?
3. Does successfully parsing YAML prove Kubernetes will run the object?

**Done when:** You can describe the structure of `pod.yaml` and identify a mapping, sequence, and nested field.

---

## Day 2 — Kubernetes architecture and desired state

### Lesson

A Kubernetes **cluster** consists of a control plane and one or more worker nodes. The control plane exposes the Kubernetes API and coordinates the cluster. Worker nodes run Pods.

| Component | Beginner-level purpose |
|---|---|
| API server | Receives and validates Kubernetes API requests |
| etcd | Stores Kubernetes API state |
| Scheduler | Selects a suitable node for an unscheduled Pod |
| Controllers | Reconcile observed state toward declared desired state |
| kubelet | Runs on each node and works with the container runtime to manage Pods |
| Container runtime | Pulls images and runs containers for the node |

The manifest describes **desired state**. When you submit it, the API server records the object if it is accepted. The scheduler and node components then act as needed. These steps are asynchronous: a successful `kubectl apply` means the API accepted the request, not necessarily that the application is already ready.

The cluster continuously reconciles its state. In later weeks, you will learn about Deployments, which manage replicated Pods. This week’s simple Pod is intended only to introduce the API and inspection workflow.

### Exercise — follow the request conceptually

For the `pod.yaml` from Day 1, answer:

1. Which component receives the request from `kubectl`?
2. Which component chooses a node for a Pod that has not yet been assigned?
3. Which node component ensures the Pod’s containers are running?
4. If the image cannot be downloaded, which command could show Pod events and status?

Use the official overview if you need more detail:

- [Kubernetes components](https://kubernetes.io/docs/concepts/overview/components/)

### Check yourself

1. What is the difference between desired state and observed state?
2. Does a successful `kubectl apply` guarantee that the application is serving requests?
3. What does the container runtime do on a worker node?

**Done when:** You can explain the broad path from a manifest submitted by `kubectl` to a container running on a node.

---

## Day 3 — `kubectl`, kubeconfig, and contexts

### Lesson

`kubectl` is the command-line client for the Kubernetes API. A **kubeconfig** file tells it how to connect and authenticate. A **context** groups a cluster, a user identity, and optionally a default namespace. The current context determines which cluster `kubectl` targets when a command does not specify another context.

Treat kubeconfig files as sensitive. They can contain credentials or references to credentials. Do not paste their contents into chat, tickets, or public forums.

### Lab — inspect the client and current target

```bash
kubectl version --client
kubectl config current-context
kubectl config get-contexts
kubectl config view --minify
```

`kubectl config view --minify` displays the current context’s configuration. Review it locally and do not share credentials or sensitive endpoint details.

If a cluster is already configured, these read-only commands inspect it:

```bash
kubectl cluster-info
kubectl get nodes
kubectl get namespaces
```

If there is no current context or the commands cannot connect, that is expected before creating a local cluster. Do not switch to an unfamiliar context just to make a command succeed.

### Useful command patterns

```bash
kubectl get pods
kubectl describe pod POD_NAME
kubectl logs POD_NAME
kubectl get pods -o wide
```

Replace `POD_NAME` with a real Pod name. `get` provides a concise resource list, `describe` shows details and recent events, and `logs` displays a container’s standard output and standard error.

### Check yourself

1. What does the current context determine?
2. Why should kubeconfig contents be treated as sensitive?
3. Which command would you use to inspect recent events related to a Pod?

**Done when:** You can inspect the current context and explain why you verify it before modifying cluster resources.

---

## Day 4 — Create a disposable kind cluster

### Lesson

kind runs Kubernetes nodes as containers. It creates a real Kubernetes API environment suitable for local development and learning. A single-node kind cluster is enough for this week’s Pod lab, but it does not represent a production cluster.

Creating a cluster usually updates the current kubeconfig context to the new kind context. Always check which context is active after cluster creation.

### Lab — create and verify the lab cluster

First inspect current clusters and contexts:

```bash
kind get clusters
kubectl config current-context
```

If `week4-study` is already listed, stop and verify that it is your disposable practice cluster before reusing or deleting it. Do not overwrite an existing cluster.

If it is not present, create it:

```bash
kind create cluster --name week4-study
```

Confirm the current context and cluster:

```bash
kubectl config current-context
kubectl cluster-info
kubectl get nodes -o wide
kubectl get namespaces
```

The current context should normally be `kind-week4-study`. The node should eventually show `Ready`; cluster startup and image downloads can take a few minutes.

If the context is not `kind-week4-study`, do not apply the lab manifest. Inspect the contexts with `kubectl config get-contexts` and determine why the expected context was not selected.

### Check yourself

1. What does kind use as the underlying nodes in this lab?
2. Why is the context check important before applying a manifest?
3. Does a single-node kind cluster represent a production environment?

**Done when:** You can show the `week4-study` kind cluster and a Ready node in its context.

---

## Day 5 — Apply a manifest and inspect a Pod

### Lesson

`kubectl apply -f FILE` submits the object described in a manifest. Applying a manifest again updates the object declaratively. A Pod may take time to move through states such as `Pending` and `ContainerCreating` before it becomes `Running`.

`Running` means the container has started; it does not guarantee the application is healthy or usable. For this basic web container, use `kubectl logs` and a local port-forward to check its behavior.

### Lab — create the Pod in the lab cluster

Verify the context before changing the cluster:

```bash
kubectl config current-context
```

Continue only if it prints `kind-week4-study`. Then apply the manifest:

```bash
cd ~/k8s-study/week04
kubectl apply -f pod.yaml
kubectl get pods
kubectl get pod week4-web -o wide
kubectl describe pod week4-web
```

Wait briefly for the status to settle:

```bash
kubectl wait --for=condition=Ready pod/week4-web --timeout=120s
```

Inspect its logs:

```bash
kubectl logs pod/week4-web
```

NGINX may produce little or no log output until it receives a request. In a separate terminal, forward a local port to the Pod:

```bash
kubectl port-forward pod/week4-web 8089:80
```

Leave port-forward running. In another terminal, test the page:

```bash
curl --max-time 3 http://127.0.0.1:8089/
```

You should receive the NGINX welcome page. Stop the port-forward with `Ctrl+C`; this only stops the local forwarding process, not the Pod.

### Check yourself

1. What does `kubectl apply -f pod.yaml` do?
2. What is the difference between `get` and `describe`?
3. Does `containerPort: 80` by itself publish the Pod to your host?

**Done when:** The Pod reaches Ready, you can inspect its details, and port-forwarding lets you fetch its web page.

---

## Day 6 — Troubleshoot, validate, and clean up the Pod

### Lesson

Use Kubernetes observations to narrow down a problem:

1. `kubectl get` — check the current resource state.
2. `kubectl describe` — inspect configuration and events.
3. `kubectl logs` — inspect application output if the container started.
4. `kubectl get events` — review recent events in the namespace.

A Pod stuck in `Pending`, `ImagePullBackOff`, or `CrashLoopBackOff` has a different likely cause. Read the actual status and events instead of guessing. Image pull failures can be caused by registry access, a typo, or unavailable image content; a crash loop indicates the container starts and then exits repeatedly.

### Lab A — inspect the healthy Pod

Confirm the context and Pod:

```bash
kubectl config current-context
kubectl get pod week4-web
kubectl describe pod week4-web
kubectl get events --sort-by=.metadata.creationTimestamp
```

For this guide, the context must be `kind-week4-study`.

### Lab B — validate without changing the cluster

Run a server-side dry run:

```bash
kubectl apply --dry-run=server -f ~/k8s-study/week04/pod.yaml
```

This sends a request to the API server for validation but does not persist the object. Server-side policies and API validation can still reject a manifest. A successful dry run does not prove that an image can be pulled or that a Pod can be scheduled.

### Lab C — remove only the practice Pod

Confirm the context again:

```bash
kubectl config current-context
```

Only if it is `kind-week4-study`, delete the named practice Pod:

```bash
kubectl delete pod week4-web
kubectl get pods
```

The Pod should no longer appear. The image can remain cached on the kind node. Keep `pod.yaml`; you will reapply it on Day 7.

### Check yourself

1. Which command shows events and other details for one Pod?
2. What does server-side dry-run do, and what does it not verify?
3. Why do you verify the context again before deleting the Pod?

**Done when:** You can use status, details, events, and dry-run validation, and safely remove the single lab Pod.

---

## Day 7 — Practical review

### Challenge — attempt without following the command blocks

Use the disposable `week4-study` cluster and your saved `pod.yaml`:

1. Explain what `apiVersion`, `kind`, `metadata`, and `spec` describe.
2. Check the current context and confirm it targets `kind-week4-study`.
3. Apply the Pod manifest.
4. Wait for the Pod to become Ready and inspect its node assignment.
5. Use `describe` to find events and `logs` to inspect the container.
6. Port-forward the Pod and request its page with `curl`.
7. Explain why `containerPort` does not expose the Pod by itself.
8. Delete only `week4-web`, then apply it again.
9. Confirm that it returns to Ready.
10. When finished, stop any port-forward and delete the disposable kind cluster using the named-cluster command below, after confirming that `week4-study` is your lab cluster:

```bash
kind get clusters
kind delete cluster --name week4-study
```

Deleting this kind cluster deletes its Kubernetes resources and its kind node containers. It does not remove your `pod.yaml` or local Docker images. Do not run this command if the cluster contains anything you need.

### Readiness checklist

- [ ] I can read a Kubernetes manifest and identify its API version, kind, metadata, and spec.
- [ ] I understand that `containers` is a list.
- [ ] I can explain the high-level roles of the API server, etcd, scheduler, controllers, kubelet, and runtime.
- [ ] I can explain desired state and why applying a manifest does not mean a workload is immediately ready.
- [ ] I know that the current `kubectl` context selects the target cluster.
- [ ] I can create and verify a disposable kind cluster.
- [ ] I can apply a manifest and inspect a Pod with `get`, `describe`, and `logs`.
- [ ] I can use `kubectl port-forward` for a local test.
- [ ] I can distinguish Pod readiness from merely having a container running.
- [ ] I can remove only the resources and cluster created for this lab.

If a task is difficult, repeat the corresponding lab and explain each command’s purpose in your own words.

---

## Reference answers

### Day 1

1. `metadata` identifies and describes an object, including its name and labels.
2. It marks a sequence item in the `containers` list.
3. No. YAML can parse correctly while still containing invalid Kubernetes fields or configuration.

### Day 2

1. Desired state is what the manifest requests; observed state is what the cluster currently has.
2. No. The API may accept the object even though scheduling, image pulling, or application startup later fails.
3. It pulls images and runs containers for Pods on the node, through the Kubernetes runtime integration.

### Day 3

1. It identifies the cluster and user configuration used by default for `kubectl` commands, and may include a default namespace.
2. It can contain authentication credentials or sensitive cluster connection information.
3. `kubectl describe pod POD_NAME`; `kubectl get events` can also show namespace events.

### Day 4

1. kind runs Kubernetes nodes as containers, commonly using Docker as the container engine for the local lab.
2. It prevents accidental operations against a different cluster selected in kubeconfig.
3. No. It is a disposable local environment for learning.

### Day 5

1. It submits the manifest to the API server to create or update the object.
2. `get` gives a concise summary; `describe` provides detailed fields and events.
3. No. It documents a container port; it does not publish the port on the host or create a Service.

### Day 6

1. `kubectl describe pod week4-web`.
2. It asks the API server to validate the request without persisting it; it does not prove successful scheduling or image startup.
3. The context selects the cluster that receives the delete request; confirming it avoids deleting a resource in the wrong cluster.

---

## Troubleshooting quick reference

| Symptom | What it may mean | Next check |
|---|---|---|
| `kubectl` cannot connect to a server | No cluster is running, or the current context/server is unavailable | Check `kubectl config current-context`, `kubectl config get-contexts`, and kind clusters |
| Wrong context is current | Another cluster is selected in kubeconfig | Stop before applying or deleting; inspect contexts and verify the intended lab cluster |
| kind cannot start a node | Docker may be unavailable or lack resources | Check `docker version` and Docker status |
| Pod stays `Pending` | Scheduling or resource constraints may be involved | Use `kubectl describe pod week4-web` and inspect events |
| Pod shows `ImagePullBackOff` | The image reference or registry access may be wrong | Inspect `describe` events, image name, and registry connectivity |
| Pod shows `CrashLoopBackOff` | Its container starts but repeatedly exits | Inspect `kubectl logs pod/week4-web` and `describe` |
| `kubectl apply` reports YAML or schema errors | The manifest may have bad indentation, field names, or object structure | Review the exact error and compare the YAML structure with Day 1 |
| Port-forward fails to bind | Another local process may already be using the local port | Choose a different local port, such as `8090:80`, and update the URL |
| `curl` cannot connect during port-forward | Port-forward may have stopped or failed | Check the port-forward terminal and retry while it is running |
| `kubectl logs` is empty | The application may not have written output yet | Generate a request through port-forward, then check logs again |

## Study record

```text
Date:
Day/topic:
What I can now explain:
Commands I practiced:
Observed output or error:
How I investigated:
What fixed the result:
How I verified it:
What I will repeat next time:
```

## Official references and optional reading

The lessons above are sufficient for the week. Use these references for clarification rather than reading every page in full.

- [Kubernetes components](https://kubernetes.io/docs/concepts/overview/components/) — control-plane and node components.
- [Kubernetes objects](https://kubernetes.io/docs/concepts/overview/working-with-objects/) — object metadata and specifications.
- [kubectl overview](https://kubernetes.io/docs/reference/kubectl/) — command-line tool reference.
- [kubectl cheat sheet](https://kubernetes.io/docs/reference/kubectl/cheatsheet/) — common commands and patterns.
- [Install kubectl](https://kubernetes.io/docs/tasks/tools/) — official client installation options.
- [kind quick start](https://kind.sigs.k8s.io/docs/user/quick-start/) — local cluster setup and usage.
- [Pod lifecycle](https://kubernetes.io/docs/concepts/workloads/pods/pod-lifecycle/) — Pod phases and conditions.

**Next:** Month 2 begins with Pods, namespaces, labels, and selectors. You will build on this week’s manifest and `kubectl` practice.
