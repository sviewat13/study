# Kubernetes Study Guide — Week 12: Scheduling, Taints, Affinity, and Autoscaling

**Audience:** Kubernetes beginner · **Time:** 1 hour/day · **Plan:** Month 3, Week 4

## Goal and daily outcomes

Learn how Kubernetes decides which node runs a Pod (scheduling), how to constrain and influence those decisions, and how the system automatically scales Pods based on demand. This week teaches you the difference between **hard constraints** (Pod won't schedule) and **preferences** (scheduler prefers but will schedule elsewhere), and why the scheduler might leave Pods pending.

| Day | Focus |
|---|---|
| 1 | Scheduler basics: how Pods get assigned to nodes |
| 2 | Node labels and nodeSelector: simple hard constraints |
| 3 | Taints and tolerations: repelling Pods from nodes |
| 4 | Pod affinity and anti-affinity: co-locate or separate Pods |
| 5 | HPA (Horizontal Pod Autoscaler): scaling based on metrics |
| 6 | Diagnose unschedulable Pods: why they stay Pending |
| 7 | Review and synthesis |

## Lab setup and safety

Use a disposable kind cluster `week12`; create it with `kind create cluster --name week12` only if absent. Confirm context `kind-week12` before proceeding; otherwise stop and inspect contexts. Create namespace `week12`. Do not taint shared nodes or change cluster-wide labels for practice. The cluster may have one node, so some placement patterns cannot demonstrate distribution.

```bash
mkdir -p ~/k8s-study/week12
cd ~/k8s-study/week12
kubectl config current-context
kubectl create namespace week12
kubectl get nodes --show-labels
```

Continue only when the context is `kind-week12`.

The Week 12 examples use `imagePullPolicy: Never`, so the image must be present in the kind node before the Pod is created. Pull it into Docker and load it into the specifically named kind cluster (not the default cluster named `kind`):

```bash
docker pull nginx:stable-alpine
kind load docker-image nginx:stable-alpine --name week12
```

If `kind load` reports no nodes, check `kind get clusters` and `kubectl config current-context`. Continue only if the cluster `week12` exists and the active context is `kind-week12`.

## Core Concepts: Pod Scheduling Overview

### The Scheduler's Job

The **Kubernetes scheduler** is a control-plane component that answers one question for each pending Pod:

**"Which node should this Pod run on?"**

```
New Pod created (status: Pending)
        ↓
    ┌───────────────────────────────────────┐
    │ Scheduler runs                        │
    │ - Check resource requests             │
    │ - Check nodeSelector                  │
    │ - Check affinity/anti-affinity        │
    │ - Check tolerations vs. taints        │
    │ - Check node capacity                 │
    └───────────────────────────────────────┘
        ↓
    ┌─ YES ─────────────────────────────────┐
    │ Found a suitable node?                │
    └───────────────────────────────────────┘
        ↓
    Bind Pod to node
    kubelet pulls image, starts container
    Pod status: Running
    
    OR
    
    ┌─ NO ──────────────────────────────────┐
    │ No node satisfies requirements        │
    └───────────────────────────────────────┘
        ↓
    Pod remains Pending
    (will retry scheduler every few seconds)
```

### Key Scheduling Concepts

| Concept | Scope | Effect | Override Able |
|---------|-------|--------|---------------|
| **Resource requests** | Container-level | Minimum resources needed | Hard requirement |
| **nodeSelector** | Pod-level | Must have label | Hard requirement |
| **Affinity** | Pod-level | Prefer/require co-location | Soft or hard |
| **Anti-affinity** | Pod-level | Prefer/require separation | Soft or hard |
| **Taints** | Node-level | Repel Pods | Toleration allows override |
| **Tolerations** | Pod-level | Permit on tainted nodes | Not a selector |

### Terminology: Hard vs. Soft Constraints

```
Hard Constraint (Scheduling blocks without it):
  Pod says: "I MUST run on a node with label disk=ssd"
  Scheduler checks every node:
    - node1: disk=spinning → ✗ No
    - node2: disk=ssd     → ✓ Yes
    - node3: (no label)   → ✗ No
  Result: Pod scheduled on node2

Soft Constraint (Scheduler prefers but doesn't block):
  Pod says: "I PREFER nodes with disk=ssd (weight: 100)"
  Scheduler checks every node and scores them:
    - node1: disk=spinning → score: 10
    - node2: disk=ssd     → score: 110 (+ 100 preference weight)
    - node3: (no label)   → score: 10
  Result: Pod scheduled on node2 (highest score)
  
  If node2 is full but node1 has space:
    Scheduler says: "node2 is preferred, but node1 is available, so I'll use node1"
    Pod scheduled on node1 (constraint didn't block scheduling)
```

## Day 1 — Scheduler basics: how Pods get assigned to nodes

### Understanding Resource Requests

Resource requests tell the scheduler: "This Pod needs at least this much CPU and memory."

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: app
spec:
  containers:
  - name: app
    image: nginx:latest
    resources:
      requests:
        cpu: 250m          # 250 millicores (1/4 CPU)
        memory: 128Mi      # 128 megabytes
      limits:
        cpu: 500m          # Max 500m (hard limit)
        memory: 256Mi      # Max 256Mi (hard limit)
```

**Requests vs. Limits:**
- **Requests** = What the scheduler uses to decide placement ("You need space for 250m CPU")
- **Limits** = Hard ceiling at runtime ("Your process can't use more than 500m CPU")

**Without requests:**
```yaml
resources: {}  # OR omitted entirely
```
Scheduler assumes: "This Pod uses minimal resources" and may overcommit the node.

### Node Capacity and Allocatable

Every node reports resources to the scheduler:

```bash
kubectl describe node week12-control-plane
```

**Output example:**
```
Name:               week12-control-plane
...
Capacity:
  cpu:                4
  ephemeral-storage:  30Gi
  memory:             8Gi
...
Allocatable:
  cpu:                3.93
  ephemeral-storage:  27Gi
  memory:             7.5Gi
...
```

**Capacity** = Total resources on the node
**Allocatable** = Resources available for Pods (minus system reserve)

```
Capacity: 8Gi memory
  - kube-reserved: 256Mi (kubelet, kube-proxy)
  - system-reserved: 256Mi (OS, system daemons)
  = Allocatable: 7.5Gi for Pods
```

### Scheduler Decision Process

```
Step 1: Filter
  "Which nodes have enough resources AND satisfy constraints?"
  
  ┌─ Pod requests 500m CPU, 256Mi memory
  └─ Check all nodes:
     - node1: available 100m CPU, 1Gi memory → ✗ CPU insufficient
     - node2: available 1 CPU, 2Gi memory  → ✓ Both OK
     - node3: has nodeSelector=gpu, Pod doesn't want gpu → ✗ Label mismatch
  
  Result: Candidates = [node2]

Step 2: Score
  "Among candidates, which is best?"
  
  ┌─ Score each candidate:
     - Resource balance (spreads Pods, prevents hot spots)
     - Pod affinity preferences
     - Other policies
  
  Result: node2 has highest score

Step 3: Bind
  "Assign the Pod to the best node"
  
  └─ Pod → node2
     Status: Pending → Running (once image pulls and container starts)
```

### Hands-on: Observe the Scheduler

Create `web.yaml`:

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: web
  namespace: week12
spec:
  replicas: 1
  selector:
    matchLabels:
      app: week12-web
  template:
    metadata:
      labels:
        app: week12-web
    spec:
      containers:
        - name: web
          image: nginx:stable-alpine
          imagePullPolicy: Never
          ports:
            - containerPort: 80
          resources:
            requests:
              cpu: 50m
              memory: 64Mi
            limits:
              cpu: 250m
              memory: 128Mi
```

**Apply and watch scheduling:**

```bash
# Step 1: Apply Deployment
kubectl apply -f web.yaml

# Step 2: Immediately check status (likely Pending)
kubectl -n week12 get pods
# Status: Pending (scheduler running)

# Step 3: Watch until Running
kubectl -n week12 get pods -w
# Watch Pod transition Pending → Running
# Press Ctrl+C when Running

# Step 4: Check which node it was assigned to
kubectl -n week12 get pods -o wide
```

If the Pod shows `ErrImageNeverPull`, the image was not loaded into this cluster. Run the image preparation commands in Lab setup, then replace the failed Deployment Pod so it retries with the now-available image:

```bash
kubectl -n week12 delete pod -l app=week12-web
kubectl -n week12 rollout status deployment/web --timeout=120s
kubectl -n week12 get pods -l app=week12-web -o wide
```

Deleting this Pod is safe here because the Deployment creates a replacement; confirm the context is still `kind-week12` first.

**Expected output:**
```
NAME                   READY   STATUS    IP           NODE
web-6658b6d66d-abc     1/1     Running   10.244.0.5   week12-control-plane
```

**Step 5: Inspect scheduling events:**

```bash
kubectl -n week12 describe deployment web
```

**Look for events:**
```
Events:
  Type    Reason             Age   Message
  ----    ------             ----  -------
  Normal  ScalingReplicaSet  2m    Scaled up replica set web-6658b6d66d to 1
```

```bash
# More detailed: check Pod events
kubectl -n week12 describe pod <POD_NAME>
```

**Events section should show:**
```
Events:
  Type    Reason     Age   From               Message
  ----    ------     ----  ----               -------
  Normal  Scheduled  2m    default-scheduler  Successfully assigned week12/web-abc to week12-control-plane
  Normal  Created    1m    kubelet            Created container web
  Normal  Started    1m    kubelet            Started container web
```

**Key line:** "Successfully assigned ... to week12-control-plane" proves the scheduler made the decision.

### Understanding Why Pods Stay Pending

A Pod remains Pending when **no node satisfies ALL requirements**:

```
Scenario 1: Insufficient Resources
  Pod requests: 2 CPU, 4Gi memory
  Node 1: available 1 CPU, 8Gi memory → ✗ CPU insufficient
  Node 2: available 2 CPU, 1Gi memory → ✗ Memory insufficient
  Result: Pending (no node has both)

Scenario 2: nodeSelector Doesn't Match
  Pod spec:
    nodeSelector:
      disk: ssd
  Node 1: disk=spinning → ✗ No match
  Node 2: (no labels) → ✗ No match
  Result: Pending (no node has label)

Scenario 3: Toleration Missing
  Node 1 has taint: reserved=true
  Pod has no toleration for "reserved"
  Result: Pending (Pod can't run on tainted node)

Scenario 4: Hard Affinity Can't Be Satisfied
  Pod requires: "co-locate with Pod X"
  Pod X doesn't exist or has no running replicas
  Result: Pending (hard requirement can't be met)
```

### Summary: Day 1 Checklist

- [ ] Understand scheduler's role (node selection)
- [ ] Apply `web.yaml` Deployment
- [ ] Watch Pod transition Pending → Running
- [ ] Check which node was assigned
- [ ] View scheduling events
- [ ] Understand: Scheduler checks resources + constraints
- [ ] Know: Pending = no node satisfies all requirements

## Day 2 — Node labels and nodeSelector: simple hard constraints

### What Are Node Labels?

Node labels are **metadata tags on nodes** that help identify and categorize them.

```
Every node has built-in labels:
  kubernetes.io/hostname = week12-control-plane
  kubernetes.io/os = linux
  kubernetes.io/arch = amd64
  node-role.kubernetes.io/control-plane = (empty)

Custom labels (for your applications):
  disk-type = ssd
  gpu = nvidia-t4
  environment = production
  region = us-east-1
  zone = us-east-1a
```

### nodeSelector: Simple Hard Constraint

A **nodeSelector is a Pod-level constraint** that says: "I can only run on nodes with these labels."

```
Pod spec:
  nodeSelector:
    disk: ssd

Scheduler logic:
  "Find nodes where label disk=ssd exists"
  
  node1: disk=spinning    → ✗ No
  node2: disk=ssd        → ✓ Yes
  node3: (no disk label) → ✗ No
  
  Result: Can only schedule on node2
          If node2 is full or missing → Pod Pending
```

### The nodeSelector is a HARD constraint

```
Important:
  - If no node has the label → Pod Pending forever
  - If all nodes with the label are full → Pod Pending
  - nodeSelector doesn't prefer; it requires
  - There's NO fallback or alternative
```

### Hands-on: Inspect Current Labels

**Step 1: See all node labels**

```bash
kubectl get nodes --show-labels
```

**Output example (kind cluster):**
```
NAME                    STATUS   ROLES           AGE   LABELS
week12-control-plane    Ready    control-plane   5m    beta.kubernetes.io/arch=amd64,beta.kubernetes.io/os=linux,kubernetes.io/arch=amd64,kubernetes.io/hostname=week12-control-plane,kubernetes.io/os=linux,node-role.kubernetes.io/control-plane=
```

**Step 2: Detailed view of one node**

```bash
kubectl describe node week12-control-plane
```

**Output (Labels section):**
```
Labels:
  beta.kubernetes.io/arch=amd64
  beta.kubernetes.io/os=linux
  kubernetes.io/arch=amd64
  kubernetes.io/hostname=week12-control-plane
  kubernetes.io/os=linux
  node-role.kubernetes.io/control-plane=
```

**Step 3: Add a custom label (for testing)**

```bash
kubectl label nodes week12-control-plane disk-type=ssd
```

**Verify:**
```bash
kubectl get nodes --show-labels | grep disk-type
```

Expected:
```
week12-control-plane    disk-type=ssd,...
```

### Using nodeSelector in a Pod

Create `pod-with-selector.yaml`:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: fast-pod
  namespace: week12
spec:
  nodeSelector:
    disk-type: ssd      # Match the label we just added
  containers:
  - name: app
    image: nginx:stable-alpine
    imagePullPolicy: Never
    resources:
      requests:
        cpu: 50m
        memory: 64Mi
```

**Apply and verify:**

```bash
kubectl apply -f pod-with-selector.yaml
kubectl -n week12 get pods -o wide
```

**Expected:**
```
NAME       READY   STATUS    NODE
fast-pod   1/1     Running   week12-control-plane
```

**Pod was scheduled because the node has the required label.**

### Testing nodeSelector with Non-existent Label

Create `pod-no-match.yaml`:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: gpu-pod
  namespace: week12
spec:
  nodeSelector:
    gpu: nvidia      # ❌ No node has this label!
  containers:
  - name: app
    image: nginx:stable-alpine
    imagePullPolicy: Never
```

**Apply and watch:**

```bash
kubectl apply -f pod-no-match.yaml
kubectl -n week12 get pods -w
# gpu-pod stays Pending
```

**Pod remains Pending because no node has label `gpu: nvidia`.**

**Check events:**

```bash
kubectl -n week12 describe pod gpu-pod
```

**Output:**
```
Events:
  Type     Reason            Age   Message
  ----     ------            ----  -------
  Warning  FailedScheduling  2m    0/1 nodes are available: 1 node(s) didn't match Pod's node selector.
```

### Using nodeSelector with Deployment

Update `web.yaml` to use nodeSelector:

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: web
  namespace: week12
spec:
  replicas: 2
  selector:
    matchLabels:
      app: week12-web
  template:
    metadata:
      labels:
        app: week12-web
    spec:
      nodeSelector:
        disk-type: ssd    # Constraint at template.spec level
      containers:
        - name: web
          image: nginx:stable-alpine
          imagePullPolicy: Never
          resources:
            requests:
              cpu: 50m
              memory: 64Mi
            limits:
              cpu: 250m
              memory: 128Mi
```

**Apply:**

```bash
kubectl apply -f web.yaml
kubectl -n week12 get pods -o wide
```

**Expected (all Pods on nodes with the label):**
```
NAME                   READY   STATUS    NODE
web-6658b6d66d-abc     1/1     Running   week12-control-plane
web-6658b6d66d-xyz     1/1     Running   week12-control-plane
```

Both Pods scheduled to week12-control-plane (it has the label).

### nodeSelector vs. Affinity

| Aspect | nodeSelector | Affinity |
|--------|------------|----------|
| **Syntax** | Simple key-value | Complex expressions |
| **Flexibility** | Only equality matching | IN, NOT IN, EXISTS, etc. |
| **Hard/Soft** | Always hard | Can be hard or soft |
| **Topology** | Per-node only | Can use topology domains |
| **Use case** | Simple constraints | Advanced placement |

**nodeSelector example:**
```yaml
nodeSelector:
  disk: ssd
```
Meaning: "Label disk must equal ssd"

**Affinity equivalent (more flexible):**
```yaml
affinity:
  nodeAffinity:
    requiredDuringSchedulingIgnoredDuringExecution:
      nodeSelectorTerms:
      - matchExpressions:
        - key: disk
          operator: In
          values: [ssd, nvme]  # Can be either value
```
Meaning: "Label disk must be in [ssd, nvme]"

### Common nodeSelector Patterns

#### Pattern 1: Hardware Specialty

```yaml
nodeSelector:
  node-type: gpu      # Only GPU nodes
```

#### Pattern 2: Performance Tier

```yaml
nodeSelector:
  performance: high   # High-performance nodes only
```

#### Pattern 3: Environment Separation

```yaml
nodeSelector:
  environment: production   # Production-only nodes
```

#### Pattern 4: Fault Domain

```yaml
nodeSelector:
  zone: us-west-2a   # Specific availability zone
```

### Hands-on: Test Label Matching

**Create nodes with different labels (simulate multi-node):**

Since your kind cluster has one node, let's test label matching logic:

```bash
# Add multiple labels to simulate different node types
kubectl label nodes week12-control-plane \
  environment=test \
  workload-type=general-purpose

# Verify
kubectl get nodes --show-labels
```

**Create Pods with matching and non-matching selectors:**

```bash
# This will schedule
kubectl run test-pod-1 --image=nginx:stable-alpine --image-pull-policy=Never \
  -n week12 \
  --overrides='{"spec":{"nodeSelector":{"environment":"test"}}}'

# This will NOT schedule (label doesn't exist)
kubectl run test-pod-2 --image=nginx:stable-alpine --image-pull-policy=Never \
  -n week12 \
  --overrides='{"spec":{"nodeSelector":{"environment":"production"}}}'

# Check status
kubectl -n week12 get pods
```

### Understanding Label Scope

```
Labels are PER-NODE:
  
  node1: disk=ssd, environment=prod, zone=us-east-1a
  node2: disk=spinning, environment=dev, zone=us-east-1b
  node3: disk=nvme, environment=prod, zone=us-east-1c

Pod says: nodeSelector: disk=ssd
  → Can run on: node1 only

Pod says: nodeSelector: environment=prod
  → Can run on: node1, node3
  
Pod says: nodeSelector: disk=ssd, environment=dev
  → Can run on: (no node has both labels)
  → Pod Pending
```

### Troubleshooting nodeSelector Issues

| Issue | Cause | Fix |
|-------|-------|-----|
| Pod Pending with nodeSelector | Label doesn't exist on any node | Check labels: `kubectl get nodes --show-labels` |
| Label typo | Misspelled key or value | Compare exact spelling in Pod spec vs. node labels |
| Case sensitivity | Labels are case-sensitive | Ensure exact case match (disk vs. Disk) |
| Wrong node selected | Multiple nodes have label, Pod on unexpected one | Check all nodes' labels |
| Label removed after scheduling | Admin removed label | Pod keeps running (label checked at schedule time only) |

### Summary: Day 2 Checklist

- [ ] Inspect node labels: `kubectl get nodes --show-labels`
- [ ] Add custom label: `kubectl label nodes <node> disk-type=ssd`
- [ ] Create Pod with nodeSelector matching existing label
- [ ] Verify Pod schedules to correct node
- [ ] Create Pod with nodeSelector for non-existent label
- [ ] Verify Pod stays Pending
- [ ] Check events for FailedScheduling
- [ ] Understand: nodeSelector is a hard constraint
- [ ] Know difference: nodeSelector vs. affinity

## Day 3 — Taints and tolerations: repelling Pods from nodes

### What Are Taints?

A **taint is a node-level setting** that says: "This node will repel Pods unless they have a matching toleration."

Think of it as: **"I reject Pods by default"**

```
Without taint:
  Any Pod can schedule on the node (if space available)

With taint:
  Pod can only schedule if it explicitly tolerates the taint
```

### Taint Structure

Every taint has three parts:

```
key=value:effect

key:    A label key (e.g., "reserved", "gpu", "zone")
value:  A label value (e.g., "true", "prod", "high-memory")
effect: What happens if toleration doesn't match
```

### Taint Effects

| Effect | Meaning | Pod Behavior |
|--------|---------|--------------|
| **NoSchedule** | Pod cannot schedule at all | Pod stays Pending (won't be scheduled) |
| **NoExecute** | Pod cannot run; evict if running | Pod running on node → forcibly evicted |
| **PreferNoSchedule** | Avoid if possible, but allow if needed | Soft constraint; scheduler tries to avoid |

```
Scenario 1: NoSchedule
  Node has taint: reserved=true:NoSchedule
  Pod doesn't have matching toleration
  → Scheduler rejects the Pod
  → Pod Pending

Scenario 2: NoExecute
  Node has taint: reserved=true:NoExecute
  Existing Pod on node doesn't have toleration
  → Kubernetes EVICTS the Pod immediately
  → Pod goes to another node or Pending

Scenario 3: PreferNoSchedule
  Node has taint: reserved=true:PreferNoSchedule
  Pod doesn't have toleration
  → Scheduler prefers other nodes
  → But allows it if no space elsewhere
```

### Tolerations: Allowing a Pod on a Tainted Node

A **toleration is a Pod-level setting** that says: "I can tolerate this taint."

```
Node: reserved=prod:NoSchedule (repels all Pods)

Pod WITHOUT toleration:
  → Cannot schedule → Pending

Pod WITH toleration:
  tolerations:
  - key: reserved
    operator: Equal
    value: prod
    effect: NoSchedule
  → Can schedule ✓
```

**CRITICAL:** Toleration does NOT attract the Pod to that node. It only permits it.

```
Confusing thought:
  "If I add a toleration, will the Pod go to the tainted node?"
  
Answer: NO! Toleration says "I'm allowed", not "I want to go there"
         You still need nodeSelector or affinity to select that node

Correct approach:
  If you want to guarantee a Pod runs on a tainted node:
    1. Add toleration (permission)
    2. Add nodeSelector or affinity (selection)
```

### Common Taint Use Cases

#### Use Case 1: Dedicated Nodes

```yaml
# Admin taints a node:
kubectl taint nodes gpu-node workload-type=gpu:NoSchedule

# Only GPU workloads should run here
# So only GPU Pods get toleration:

apiVersion: v1
kind: Pod
metadata:
  name: ml-training
spec:
  tolerations:
  - key: workload-type
    operator: Equal
    value: gpu
    effect: NoSchedule
  nodeSelector:
    workload-type: gpu    # Actually select the node
  containers:
  - name: training
    image: tensorflow:latest
```

#### Use Case 2: Node Drain (Maintenance)

```yaml
# Admin taints a node for maintenance:
kubectl taint nodes node-1 maintenance=true:NoExecute

# EFFECT: All Pods without toleration are EVICTED

# Long-running services can tolerate:
apiVersion: apps/v1
kind: Deployment
metadata:
  name: critical-service
spec:
  template:
    spec:
      tolerations:
      - key: maintenance
        operator: Equal
        value: "true"
        effect: NoExecute
        tolerationSeconds: 300  # Give 5 minutes to gracefully shut down
      containers:
      - name: service
        image: app:latest
```

#### Use Case 3: Node Issues (automatically applied)

Kubernetes automatically adds taints when nodes have problems:

```
Node runs out of disk space:
  Taint: disk-pressure=true:NoExecute (evicts Pods)

Node runs out of memory:
  Taint: memory-pressure=true:NoExecute (evicts Pods)

Node is not ready:
  Taint: not-ready=true:NoExecute (evicts Pods)
```

System Pods (kube-system) automatically tolerate these.

### Hands-on: Test Taints and Tolerations

**Step 1: Inspect current taints**

```bash
kubectl describe nodes week12-control-plane
```

**Look for Taints section:**
```
Taints: <none>
```

If the control-plane has a taint preventing user Pods, it would show something like:
```
Taints: node-role.kubernetes.io/control-plane:NoSchedule
```

**Step 2: Create a test taint (on your lab node only!)**

```bash
# Add a test taint (NOT on shared nodes!)
kubectl taint nodes week12-control-plane test-taint=yes:NoSchedule
```

**Verify:**
```bash
kubectl describe nodes week12-control-plane | grep Taints
# Output: test-taint=yes:NoSchedule
```

**Step 3: Try to schedule a Pod without toleration**

```yaml
# pod-no-toleration.yaml
apiVersion: v1
kind: Pod
metadata:
  name: intolerant-pod
  namespace: week12
spec:
  containers:
  - name: app
    image: nginx:stable-alpine
    imagePullPolicy: Never
```

```bash
kubectl apply -f pod-no-toleration.yaml
kubectl -n week12 get pods -w
# Pod stays Pending
```

**Check events:**
```bash
kubectl -n week12 describe pod intolerant-pod
```

**Output:**
```
Events:
  Type     Reason            Age   Message
  ----     ------            ----  -------
  Warning  FailedScheduling  1m    0/1 nodes are available: 1 node(s) have taint {test-taint: yes}, pod does not tolerate
```

**Step 4: Create a Pod WITH toleration**

```yaml
# pod-with-toleration.yaml
apiVersion: v1
kind: Pod
metadata:
  name: tolerant-pod
  namespace: week12
spec:
  tolerations:
  - key: test-taint
    operator: Equal
    value: "yes"
    effect: NoSchedule
  containers:
  - name: app
    image: nginx:stable-alpine
    imagePullPolicy: Never
```

```bash
kubectl apply -f pod-with-toleration.yaml
kubectl -n week12 get pods -o wide
```

**Expected:**
```
NAME             READY   STATUS    NODE
tolerant-pod     1/1     Running   week12-control-plane
intolerant-pod   0/1     Pending   <none>
```

**tolerant-pod schedules because it has the toleration!**

**Step 5: Clean up the taint**

```bash
kubectl taint nodes week12-control-plane test-taint=yes:NoSchedule-
# Note the dash (-) at the end to remove the taint
```

**Verify:**
```bash
kubectl describe nodes week12-control-plane | grep Taints
# Output: Taints: <none>
```

**Now the intolerant-pod can schedule:**
```bash
kubectl -n week12 get pods -w
# intolerant-pod should transition to Running
```

### Toleration Matching Rules

Taints and tolerations must match EXACTLY:

```
Taint: key=value:effect
Toleration must match all three parts

Taint: gpu=nvidia:NoSchedule
  ✓ Toleration with same key, value, effect
  ✗ Toleration with different key
  ✗ Toleration with different value
  ✗ Toleration with different effect (NoExecute vs. NoSchedule)

Toleration operator:
  Equal         - value must match exactly
  Exists        - key must exist (any value OK)
```

### Special Toleration: Existing all Taints

```yaml
# Tolerate ALL taints (use carefully!)
tolerations:
- operator: Exists
  effect: NoSchedule
```

This Pod can run on any node with any NoSchedule taint.

### Real-World Scenario: Multi-Tenant Cluster

The nodes have **both labels and taints**. These are separate settings: the label is matched by `nodeSelector`; the taint is matched by a toleration.

```
Cluster has 4 nodes:
  node-1: label tenant=alpha; taint tenant=alpha:NoSchedule
  node-2: label tenant=beta;  taint tenant=beta:NoSchedule
  node-3: label tenant=gamma; taint tenant=gamma:NoSchedule
  node-4: no tenant label; no tenant taint (shared infrastructure)
```

For example, the node setup for `node-1` is:

```bash
kubectl label node node-1 tenant=alpha
kubectl taint node node-1 tenant=alpha:NoSchedule
```

The **label** `tenant=alpha` is what the selector uses. The **taint** `tenant=alpha:NoSchedule` is what the toleration allows. Alpha's Pod needs both:

```yaml
spec:
  nodeSelector:
    tenant: alpha
  tolerations:
    - key: tenant
      operator: Equal
      value: alpha
      effect: NoSchedule
```

The selector chooses a node labeled `tenant=alpha`; the toleration permits placement on a node tainted `tenant=alpha:NoSchedule`. The Pod can run only on `node-1` if it is the only node with that label. A toleration without the selector would allow the Pod onto a matching tainted node, but would not direct it there.

Beta's Pod uses the corresponding pair: selector `tenant: beta` and toleration key `tenant`, value `beta`, effect `NoSchedule`. A system Pod with a broad toleration may be allowed onto tainted nodes, but without an appropriate selector or affinity it is not guaranteed to run on any particular node.

### Troubleshooting Taint Issues

| Issue | Cause | Fix |
|-------|-------|-----|
| Pod Pending on tainted node | Missing or mismatched toleration | Add exact toleration |
| Toleration added but Pod still Pending | Toleration allows, but doesn't select | Add nodeSelector or affinity |
| Pod running but NoExecute taint added | Pod is evicted | Pod must have toleration with tolerationSeconds |
| Toleration too permissive | Using operator: Exists | Use specific key/value if possible |

### Summary: Day 3 Checklist

- [ ] Understand: Taint repels Pods; toleration permits them
- [ ] Inspect node taints: `kubectl describe nodes`
- [ ] Add test taint: `kubectl taint nodes <node> key=value:effect`
- [ ] Create Pod without toleration (stays Pending)
- [ ] Create Pod with toleration (schedules)
- [ ] Verify scheduling events
- [ ] Remove taint and verify Pod schedules
- [ ] Understand: Toleration ≠ Selection (need both for guaranteed placement)

## Day 4 — Pod affinity and anti-affinity: co-locate or separate Pods

### Pod Affinity vs. Node Affinity

| Type | Constrains based on | Use Case |
|------|-------------------|----------|
| **Node Affinity** | Node labels | "Run on high-memory nodes" |
| **Pod Affinity** | Other Pod labels | "Run on the same node as Pod X" |
| **Pod Anti-Affinity** | Other Pod labels | "Run on different nodes from Pod X" |

### Pod Affinity: Co-location

Pod affinity says: **"I want to run near other Pods"**

```
Scenario: Frontend and Database Pods
  Pod A (frontend) says:
    "I want to run on the same node as the database Pod"
  
  Scheduler checks: "Where does the database Pod run?"
    → database Pod on node-2
  
  Scheduler places: frontend Pod on node-2
  Result: Frontend and database are co-located (low latency)
```

### Pod Anti-Affinity: Separation

Pod anti-affinity says: **"I want to run away from other Pods"**

```
Scenario: High-availability Deployment
  Replicas of "web" service:
    Pod A says: "Avoid other web Pods"
    Pod B says: "Avoid other web Pods"
  
  Scheduler places: Pod A on node-1, Pod B on node-2
  Result: If node-1 dies, Pod B still runs on node-2 (availability!)
```

### Hard vs. Soft Constraints

Affinity supports both:

```
Hard (requiredDuringSchedulingIgnoredDuringExecution):
  "I MUST run with/away from Pod X"
  If unsatisfiable → Pod stays Pending
  
Soft (preferredDuringSchedulingIgnoredDuringExecution):
  "I PREFER to run with/away from Pod X"
  If unsatisfiable → Scheduler places anyway
```

### Topology Domains

Affinity rules can be topology-aware:

```
kubernetes.io/hostname = node-specific
  "Same node as Pod X"

topology.kubernetes.io/zone = AZ
  "Same availability zone as Pod X"

topology.kubernetes.io/region = Region
  "Same region as Pod X"

custom-domain = anything you define
  "Same rack as Pod X" (if you labeled nodes with this)
```

### Hands-on: Test Pod Anti-Affinity

**Step 1: Create a Deployment with anti-affinity**

Create `web-with-anti-affinity.yaml`:

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: web-spread
  namespace: week12
spec:
  replicas: 3
  selector:
    matchLabels:
      app: web-spread
  template:
    metadata:
      labels:
        app: web-spread
    spec:
      affinity:
        podAntiAffinity:
          # Soft constraint: prefer different nodes
          preferredDuringSchedulingIgnoredDuringExecution:
          - weight: 100  # Higher weight = stronger preference
            podAffinityTerm:
              labelSelector:
                matchLabels:
                  app: web-spread
              topologyKey: kubernetes.io/hostname
      containers:
      - name: web
        image: nginx:stable-alpine
        imagePullPolicy: Never
        resources:
          requests:
            cpu: 50m
            memory: 64Mi
```

**Field breakdown:**

| Field | Purpose |
|-------|---------|
| `affinity.podAntiAffinity` | Define anti-affinity rules |
| `preferredDuringScheduling...` | Soft constraint (not mandatory) |
| `weight: 100` | Strength (0-100; higher = stronger) |
| `labelSelector` | Select Pods to avoid (same app label) |
| `topologyKey` | Names the node label used to decide which nodes count as the same placement domain |

In this anti-affinity rule, `topologyKey: kubernetes.io/hostname` means “avoid putting matching `web-spread` Pods on the same node.” Kubernetes reads the `kubernetes.io/hostname` label from each node; its value is normally unique per node, so each node is its own topology domain.

For example, if one matching Pod is on `node-1`, a second Pod prefers a node with a different hostname, such as `node-2`. With the soft `preferredDuringScheduling...` rule, it may still use `node-1` if no better placement is available. With the hard `requiredDuringScheduling...` rule, it cannot use `node-1` while a matching Pod is there.

The topology key changes the size of the domain. `topology.kubernetes.io/zone` groups nodes by availability zone instead of by individual node; anti-affinity with that key prefers (or, if required, demands) a different zone. Custom topology keys work only when the corresponding label is present on the nodes. `topologyKey` does not label nodes and is not a Pod label.

**Step 2: Apply and observe**

```bash
kubectl apply -f web-with-anti-affinity.yaml
kubectl -n week12 get pods -o wide
```

**Expected output (single-node cluster):**
```
NAME                    READY   STATUS    NODE
web-spread-abc          1/1     Running   week12-control-plane
web-spread-def          1/1     Running   week12-control-plane
web-spread-ghi          1/1     Running   week12-control-plane
```

**Note:** All 3 Pods on same node because kind cluster has only one node. Anti-affinity prefers distribution but doesn't block scheduling on the same node.

**On multi-node clusters, Pods would spread across nodes.**

### Hard Anti-Affinity (Blocking)

Change preferred to required:

```yaml
affinity:
  podAntiAffinity:
    # Hard constraint: MUST be on different nodes
    requiredDuringSchedulingIgnoredDuringExecution:
    - labelSelector:
        matchLabels:
          app: web-spread
      topologyKey: kubernetes.io/hostname
```

**On single-node cluster result:**
```
web-spread-abc          1/1     Running   week12-control-plane
web-spread-def          0/1     Pending   <none>
web-spread-ghi          0/1     Pending   <none>
```

**Why:** Required anti-affinity says "must be on different nodes", but only one node exists. Remaining Pods stay Pending.

**On multi-node cluster result:**
```
web-spread-abc          1/1     Running   node-1
web-spread-def          1/1     Running   node-2
web-spread-ghi          1/1     Running   node-3
```

Pods spread across nodes as required.

### Pod Affinity: Prefer the Same Topology Domain

**Pod affinity attracts; Pod anti-affinity avoids.** With `topologyKey: kubernetes.io/hostname`, the topology domain is one node.

Suppose `database` is already running on `node-1` and has the label `app: database`:

| Node | Matching `app: database` Pod? | Preferred by this app-affinity rule? |
|---|---|---|
| `node-1` | Yes | Yes: same hostname domain as the database |
| `node-2` | No | No: no matching database Pod in this hostname domain |

The app Pod below prefers `node-1`; it does **not** avoid it. Because this is a soft preference, the scheduler may still choose another eligible node if needed. To prefer a different node from the database, use `podAntiAffinity` instead.

Create `database-pod.yaml`:

First prepare the database image and a dummy password for this disposable lab. PostgreSQL requires an initialization password; omitting it causes the container to exit and repeatedly restart. Do not use this practice password for real data.

```bash
kubectl config current-context
```

Continue only in `kind-week12`:

```bash
docker pull postgres:15-alpine
kind load docker-image postgres:15-alpine --name week12
kubectl -n week12 create secret generic database-auth --from-literal=POSTGRES_PASSWORD=lab-only-change-me --dry-run=client -o yaml | kubectl apply -f -
```

Save this complete manifest as `database-pod.yaml`:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: database
  namespace: week12
  labels:
    app: database
    tier: backend
spec:
  containers:
  - name: db
    image: postgres:15-alpine
    imagePullPolicy: Never
    env:
    - name: POSTGRES_PASSWORD
      valueFrom:
        secretKeyRef:
          name: database-auth
          key: POSTGRES_PASSWORD
```

Create `app-pod.yaml` with affinity to database:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: app
  namespace: week12
  labels:
    app: myapp
    tier: frontend
spec:
  affinity:
    podAffinity:
      # Soft: prefer same node as database
      preferredDuringSchedulingIgnoredDuringExecution:
      - weight: 100
        podAffinityTerm:
          labelSelector:
            matchLabels:
              app: database
          topologyKey: kubernetes.io/hostname
  containers:
  - name: app
    image: nginx:stable-alpine
    imagePullPolicy: Never
```

**Apply:**

```bash
kubectl apply -f database-pod.yaml
kubectl apply -f app-pod.yaml
kubectl -n week12 wait --for=condition=Ready pod/database pod/app --timeout=120s
kubectl -n week12 get pods -o wide
```

**If the existing database shows `CrashLoopBackOff`:** the container is repeatedly exiting, and Kubernetes delays successive restarts. Inspect the error before changing anything:

```bash
kubectl -n week12 logs database -c db --previous --tail=50
```

With the original manifest, expect a message about an uninitialized database and a missing superuser password. If the logs show a different error, investigate that error instead. `PodScheduled: True` means scheduling succeeded; this is a container startup problem, not an affinity failure.

After creating the Secret and saving the corrected manifest above, recreate only this disposable lab Pod. A standalone Pod's environment cannot be updated in place. **This example has no PVC: deleting the Pod can destroy its database data. Do not use this recovery on a database containing data you need.** Confirm context `kind-week12`, then run:

```bash
kubectl -n week12 delete pod database
kubectl apply -f database-pod.yaml
kubectl -n week12 wait --for=condition=Ready pod/database --timeout=120s
kubectl -n week12 exec database -- pg_isready -U postgres
kubectl -n week12 get pod database -o wide
```

Expect `accepting connections`, a Ready Pod, and no increasing restart count. The app here is only an Nginx scheduling example; co-location does not mean it connects to PostgreSQL or verifies database health. When finished with this example, delete the lab Pods and their Secret together; never disable PostgreSQL authentication to bypass startup errors.

**Expected on a single-node kind cluster:**
```
NAME       READY   STATUS    NODE
database   1/1     Running   week12-control-plane
app        1/1     Running   week12-control-plane
```

Both run on the only node. On a multi-node cluster, the app prefers the node hosting the matching database Pod because both Pods share the `kubernetes.io/hostname` topology domain. The affinity does not require the same node; `requiredDuringSchedulingIgnoredDuringExecution` would make the rule a hard requirement.

### Real-World Scenario: Multi-Tier Application

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: backend
  namespace: week12
spec:
  replicas: 3
  selector:
    matchLabels:
      app: backend
  template:
    metadata:
      labels:
        app: backend
    spec:
      # Spread backend replicas across nodes
      affinity:
        podAntiAffinity:
          preferredDuringSchedulingIgnoredDuringExecution:
          - weight: 100
            podAffinityTerm:
              labelSelector:
                matchLabels:
                  app: backend
              topologyKey: kubernetes.io/hostname
      containers:
      - name: backend
        image: app:v1
---
apiVersion: apps/v1
kind: Deployment
metadata:
  name: cache
  namespace: week12
spec:
  replicas: 3
  selector:
    matchLabels:
      app: cache
  template:
    metadata:
      labels:
        app: cache
    spec:
      # Co-locate cache with backend for low latency
      affinity:
        podAffinity:
          preferredDuringSchedulingIgnoredDuringExecution:
          - weight: 100
            podAffinityTerm:
              labelSelector:
                matchLabels:
                  app: backend
              topologyKey: kubernetes.io/hostname
      containers:
      - name: cache
        image: redis:7-alpine
```

**One possible result on a 3-node cluster (not guaranteed by these rules):**

The backend's `preferredDuringScheduling...` anti-affinity only prefers different nodes; it does not require the three backend replicas to spread out. The cache's `preferredDuringScheduling...` affinity only prefers nodes that contain a backend Pod. If all three nodes contain a backend, all three nodes are eligible, and this rule does not assign one cache to each backend or node. Multiple cache replicas may land on the same node.

To require each cache Pod to share a node with a backend and to prevent cache replicas from sharing a node, replace the cache Deployment's `affinity` section with:

```yaml
      affinity:
        podAffinity:
          requiredDuringSchedulingIgnoredDuringExecution:
          - labelSelector:
              matchLabels:
                app: backend
            topologyKey: kubernetes.io/hostname
        podAntiAffinity:
          requiredDuringSchedulingIgnoredDuringExecution:
          - labelSelector:
              matchLabels:
                app: cache
            topologyKey: kubernetes.io/hostname
```

This gives one cache per node only when backend Pods are already present on separate eligible nodes and enough nodes and resources are available. It still does not create fixed backend/cache pairs. Otherwise, some cache Pods may remain Pending.

```
node-1: backend-1, cache-1
node-2: backend-2, cache-2
node-3: backend-3, cache-3
```

This is an illustrative placement when both Deployments' rules can be satisfied.

### Affinity Weight System

Soft constraints use weights (0-100):

```
Pod has multiple soft preferences:

Preference 1 (weight: 100): co-locate with Pod A
  → Score if on same node as Pod A

Preference 2 (weight: 50): prefer SSD nodes
  → Score if node has disk=ssd

Preference 3 (weight: 30): prefer high-memory nodes
  → Score if node has memory=high

Scheduler calculates total score for each node:
  node-1: 100 (has Pod A) + 50 (is SSD) + 0 = 150
  node-2: 0 + 50 (is SSD) + 30 (high-memory) = 80
  node-3: 0 + 0 + 30 (high-memory) = 30

Result: Pod scheduled on node-1 (highest score)
```

### Troubleshooting Affinity Issues

| Issue | Cause | Fix |
|-------|-------|-----|
| Pod Pending with required affinity | Target Pod doesn't exist or label mismatch | Check target Pod labels and existence |
| Anti-affinity not spreading Pods | Single node cluster OR soft preference not strong enough | Use required (hard) constraint or get more nodes |
| Affinity scheduled to wrong node | Label selector doesn't match or topologyKey incorrect | Verify labels: `kubectl get pods --show-labels` |
| High latency between co-located Pods | Preference not enforced (soft constraint) | Use required affinity or check if Pods actually co-located |

### Summary: Day 4 Checklist

- [ ] Understand difference: node affinity vs. pod affinity
- [ ] Understand: hard (required) vs. soft (preferred) constraints
- [ ] Create Deployment with soft anti-affinity
- [ ] Verify Pods schedule (even without spreading on single-node)
- [ ] Create Deployment with required anti-affinity
- [ ] Verify additional Pods stay Pending on single-node
- [ ] Create Pod with affinity to co-locate with another
- [ ] Understand topologyKey (hostname vs. zone vs. region)
- [ ] Know: affinity uses weights for soft preferences

## Day 5 — HPA (Horizontal Pod Autoscaler): scaling based on metrics

### What is HPA?

The **Horizontal Pod Autoscaler (HPA)** is a Kubernetes controller that automatically adjusts the number of Pod replicas based on metrics.

```
Traditional approach (manual):
  Admin monitors: "CPU usage is high"
  Admin runs: kubectl scale deployment web --replicas=10
  More Pods deployed → load distributed → CPU drops
  
HPA approach (automatic):
  HPA monitors: "CPU is above 70%"
  HPA triggers: kubectl scale deployment web --replicas=10
  More Pods deployed → load distributed → CPU drops
  HPA monitors: "CPU dropped below 50%"
  HPA triggers: kubectl scale deployment web --replicas=3
  Pods removed → cost savings
```

### HPA Components

1. **Metrics API** - Provides resource measurements (CPU, memory)
2. **HPA Controller** - Reads metrics and scales Pods
3. **Resource Requests** - Baseline for percentage calculations

```
Example: CPU-based scaling
  Pod requests: 100m CPU
  Target: 70% utilization
  
  Current usage: 70m CPU (70%)
    → No action (target met)
  
  Current usage: 140m CPU (140%)
    → Scale up (double replicas to halve per-Pod usage)
  
  Current usage: 30m CPU (30%)
    → Scale down (reduce replicas to increase per-Pod usage)
```

### Prerequisites for HPA

| Prerequisite | Why | How to verify |
|--------------|-----|---------------|
| **Metrics API** | HPA reads CPU/memory metrics | `kubectl top nodes` returns values |
| **Resource Requests** | Percentage calculated from requests | Pod spec has `resources.requests.cpu` |
| **Deployment/Replica Set** | HPA scales the replica count | `kubectl get deployment` shows replicas |
| **Min/Max Replicas** | Bounds on scaling | HPA config has `minReplicas` and `maxReplicas` |

### Hands-on: Check Metrics Availability

**Step 1: Check if Metrics Server is installed**

```bash
kubectl get deployment -n kube-system metrics-server
```

**Output (if installed):**
```
NAME             READY   UP-TO-DATE   AVAILABLE   AGE
metrics-server   1/1     1            1           5m
```

**Output (if NOT installed):**
```
Error from server (NotFound): deployments.apps "metrics-server" not found
```

**Step 2: Try to get metrics**

```bash
kubectl top nodes
```

**Output (if available):**
```
NAME                    CPU(cores)   CPU%   MEMORY(bytes)   MEMORY%
week12-control-plane    145m         3%     1024Mi          12%
```

**Output (if unavailable):**
```
error: metrics not available yet
```

This is **normal for kind clusters** - they often don't include Metrics Server by default.

**Step 3: Check metrics API**

```bash
kubectl get apiservices | grep metrics
```

**Output (if available):**
```
v1beta1.metrics.k8s.io                 local                        True        5m
```

### Creating an HPA

Create `hpa.yaml`:

```yaml
apiVersion: autoscaling/v2
kind: HorizontalPodAutoscaler
metadata:
  name: web-scaler
  namespace: week12
spec:
  scaleTargetRef:
    apiVersion: apps/v1
    kind: Deployment
    name: web
  minReplicas: 1
  maxReplicas: 5
  metrics:
  - type: Resource
    resource:
      name: cpu
      target:
        type: Utilization
        averageUtilization: 70
  - type: Resource
    resource:
      name: memory
      target:
        type: Utilization
        averageUtilization: 80
```

**Field breakdown:**

| Field | Purpose |
|-------|---------|
| `scaleTargetRef` | Which Deployment to scale |
| `minReplicas` | Never scale below this |
| `maxReplicas` | Never scale above this |
| `metrics[].resource.name` | CPU or memory metric |
| `averageUtilization` | Target utilization % |

**Scaling logic:**
```
HPA calculates: desired_replicas = current_usage_pct / target_pct * current_replicas

Example:
  Current usage: 140% (140m CPU out of 100m requested)
  Target: 70%
  Current replicas: 1
  
  desired = 140 / 70 * 1 = 2 replicas
  
  HPA scales to 2 replicas → usage drops to ~70% per Pod
```

### Hands-on: Create HPA (even without Metrics Server)

**Step 1: Ensure Deployment has resource requests**

```bash
kubectl apply -f web.yaml  # From Day 1, has requests/limits
```

**Step 2: Create HPA**

```bash
kubectl apply -f hpa.yaml
```

**Step 3: Check HPA status**

```bash
kubectl -n week12 get hpa
```

**Output (if metrics available):**
```
NAME          REFERENCE          TARGETS         MINPODS   MAXPODS   REPLICAS   AGE
web-scaler    Deployment/web     68%/70%, 45%/80%   1         5         2          5m
```

Metrics shown; HPA is working.

**Output (if metrics NOT available):**
```
NAME          REFERENCE          TARGETS                                MINPODS   MAXPODS   REPLICAS   AGE
web-scaler    Deployment/web     <unknown>/70%, <unknown>/80%           1         5         1          5m
```

Metrics unavailable; HPA can't make decisions (on kind clusters).

**Step 4: Describe HPA for details**

```bash
kubectl -n week12 describe hpa web-scaler
```

**Output:**
```
Name:                                  web-scaler
Namespace:                             week12
Selector:                              <unset>
Min replicas:                          1
Max replicas:                          5
Deployment Scaling Up events:
  Type    Reason            Age   Message
  ----    ------            ----  -------
  Normal  SuccessfulRescale 2m    New size: 2; reason: cpu resource utilization (some value) > 70%

Current Replicas:                       2
Desired Replicas:                       2

Metrics:
  Resource Cpu on Pods / 70%:          68% (68m / 100m)
  Resource Memory on Pods / 80%:       45% (45Mi / 100Mi)
```

### Why HPA Often Shows Unknown on kind

```
Requirements for HPA to work:
  1. Metrics Server installed and running      ← kind usually missing
  2. Metrics API responding                    ← depends on #1
  3. kubelet reporting metrics                 ← depends on #1
  4. Pod resource requests defined             ← we have this
  
If any missing → metrics show <unknown>
```

### HPA Scaling Behavior

```
Current state: 2 replicas, CPU at 50%
Target: 70%

Action: None (50% < 70%, usage acceptable)

---

Current state: 2 replicas, CPU at 140%
Target: 70%

Calculation: ceil(140 / 70 * 2) = ceil(4) = 4 replicas
Action: Scale to 4 replicas
Delay: Wait ~3 minutes before scaling down again

---

Current state: 4 replicas, CPU at 35%
Target: 70%

Calculation: ceil(35 / 70 * 4) = ceil(2) = 2 replicas
Action: Scale to 2 replicas (but check scale-down policies)
Delay: Wait ~5 minutes before another scale-down

---

Scale-up: Immediate (fast response)
Scale-down: Delayed (prevent thrashing)
```

### HPA with Custom Metrics

Beyond CPU/memory, HPA can use custom metrics:

```yaml
metrics:
- type: Pods
  pods:
    metric:
      name: requests_per_second
    target:
      type: AverageValue
      averageValue: "1000"
```

Requires: Custom metric provider (Prometheus, CloudWatch, etc.)

### Real-World Scenario: Web Service

```yaml
apiVersion: autoscaling/v2
kind: HorizontalPodAutoscaler
metadata:
  name: api-server-scaler
  namespace: production
spec:
  scaleTargetRef:
    kind: Deployment
    name: api-server
  minReplicas: 3        # Always have 3 for HA
  maxReplicas: 50       # Cap at 50 to avoid cost explosion
  behavior:
    scaleUp:
      stabilizationWindowSeconds: 0  # Scale up immediately
      policies:
      - type: Percent
        value: 100      # Can double replicas each time
    scaleDown:
      stabilizationWindowSeconds: 300  # Wait 5 min before scaling down
      policies:
      - type: Percent
        value: 50       # Scale down by max 50%
  metrics:
  - type: Resource
    resource:
      name: cpu
      target:
        type: Utilization
        averageUtilization: 70
  - type: Resource
    resource:
      name: memory
      target:
        type: Utilization
        averageUtilization: 80
```

### Troubleshooting HPA

| Issue | Cause | Fix |
|-------|-------|-----|
| HPA shows `<unknown>` metrics | Metrics Server not installed | Install on your cluster |
| HPA not scaling despite high CPU | Resource requests missing | Add `resources.requests` to Pod spec |
| HPA scales too aggressively | Scale-up delay too short | Increase `stabilizationWindowSeconds` |
| HPA not scaling down | Scale-down policies too conservative | Reduce scale-down delay or percentage |
| HPA at max replicas but still high CPU | Max replicas too low | Increase `maxReplicas` or add more nodes |

### Important: HPA is NOT Enough

```
HPA only scales Pod replicas; it doesn't solve:

Problem 1: Pod Pending due to insufficient node capacity
  10 Pods requested, nodes full
  HPA tries to create replica 11 → Pod Pending
  No resources to run it!
  Fix: Add more nodes (Cluster Autoscaler) or reduce max replicas

Problem 2: Pod resource requests too low
  Pod requests 50m CPU, but needs 500m
  HPA thinks: "Plenty of space", doesn't scale
  App is slow despite having "free" replicas!
  Fix: Set realistic resource requests

Problem 3: Pod startup latency
  HPA decides: "Need more Pods"
  Pod image pull takes 30 seconds
  Traffic spike hits before Pods are ready
  Fix: Pre-warm Pod pool or use vertical scaling too
```

### Summary: Day 5 Checklist

- [ ] Check if Metrics Server is installed: `kubectl get deployment -n kube-system metrics-server`
- [ ] Try metrics: `kubectl top nodes` and `kubectl top pods -A`
- [ ] Ensure Deployment has resource requests (needed for HPA)
- [ ] Create HPA manifest with min/max replicas and CPU target
- [ ] Apply HPA: `kubectl apply -f hpa.yaml`
- [ ] Check HPA status: `kubectl get hpa`
- [ ] Describe HPA: `kubectl describe hpa`
- [ ] Understand: metrics API required for CPU-based scaling
- [ ] Know: HPA is one part of autoscaling; also need Cluster Autoscaler

## Day 6 — Diagnose unschedulable placement

**Goal:** Deliberately create a Pod that cannot be scheduled, find the reason in its Events, and fix only its Deployment. Allow about 45–60 minutes. Metrics Server is not needed.

**What you are testing:** A `nodeSelector` is a requirement on **node labels**. If no node has the requested label, the scheduler cannot assign the Pod to a node. The Pod stays Pending with no node assigned. This is different from `CrashLoopBackOff`, where a container has started and repeatedly exited.

### Step 1: Prepare the dedicated lab

Run these commands in Bash inside Linux or WSL, not PowerShell:

```bash
cd ~/k8s-study/week12
kind get clusters
kubectl config current-context
```

Continue only if cluster `week12` exists and the active context is exactly `kind-week12`. If another context is active, select the existing lab cluster with `kubectl config use-context kind-week12`, then check again. Do not change a shared or production cluster.

```bash
kubectl create namespace week12 --dry-run=client -o yaml | kubectl apply -f -
kubectl get nodes
kubectl get nodes -L training.example.invalid/zone
kubectl describe nodes
docker pull nginx:stable-alpine
kind load docker-image nginx:stable-alpine --name week12
```

**Check before proceeding:**

- The kind node should be Ready.
- No node should have `training.example.invalid/zone=nowhere`. A blank label column means the label is absent. If a node already has that value, stop: this lab would not produce the intended mismatch.
- In `describe nodes`, note any `Taints` left from earlier exercises. An untolerated `NoSchedule` or `NoExecute` taint can independently block recovery. If one exists, review the earlier lab's cleanup before continuing; do not remove unfamiliar taints.
- The image load should succeed. Pulling into Docker alone is not enough because this lab uses `imagePullPolicy: Never`.

This exercise uses a new Deployment named `day6-scheduling`, not `web`. Leave earlier Deployments and HPAs unchanged. If `day6-scheduling` already exists, inspect it before reusing it; continue only if it is your disposable Day 6 resource.

### Step 2: Create the deliberately broken Deployment

Copy the entire following Bash block. It writes the complete manifest into a new file in your current directory. If `day6-scheduling.yaml` already contains work you need, use a different file name consistently instead of overwriting it.

```bash
cat > day6-scheduling.yaml <<'EOF'
apiVersion: apps/v1
kind: Deployment
metadata:
  name: day6-scheduling
  namespace: week12
spec:
  replicas: 1
  selector:
    matchLabels:
      app: day6-scheduling
  template:
    metadata:
      labels:
        app: day6-scheduling
    spec:
      nodeSelector:
        training.example.invalid/zone: nowhere
      containers:
        - name: web
          image: nginx:stable-alpine
          imagePullPolicy: Never
          ports:
            - containerPort: 80
          resources:
            requests:
              cpu: 50m
              memory: 64Mi
            limits:
              cpu: 250m
              memory: 128Mi
EOF
kubectl apply -f day6-scheduling.yaml
kubectl -n week12 get pods -l app=day6-scheduling -o wide
```

**Expected:** One Pod with a generated name, `0/1` Ready, status `Pending`, and `NODE` shown as `<none>`. It may take a short time for scheduling Events to appear. Do not wait for this broken Pod to become Ready; the mismatch is intentional.

### Step 3: Find evidence of the failure

```bash
kubectl -n week12 describe pods -l app=day6-scheduling
kubectl get nodes -L training.example.invalid/zone
```

In the Pod description, look for:

| Field | Expected evidence | Plain-English meaning |
|---|---|---|
| `Node` | `<none>` | No node has been assigned |
| `Node-Selectors` | `training.example.invalid/zone=nowhere` | The Pod requires this node label |
| `PodScheduled` condition | `False` | Scheduling has not succeeded |
| Events | `Warning FailedScheduling` with a node selector/affinity mismatch | No eligible node matches the requirement |

The Event wording varies by Kubernetes version. A typical message contains `didn't match Pod's node affinity/selector`. It may also list other blockers, such as untolerated taints or insufficient CPU. Read all reasons rather than assuming every Pending Pod has the same cause.

**Explain before fixing:** “This Pod requires a node labeled `training.example.invalid/zone=nowhere`, but my node does not have that label.” Container logs are not useful for this particular failure because the container has not started. Inspect the Pod's Events, not only the Deployment's Events.

### Step 4: Remove the incorrect requirement

Open the manifest:

```bash
nano day6-scheduling.yaml
```

Delete only these two lines:

```yaml
      nodeSelector:
        training.example.invalid/zone: nowhere
```

After the edit, this part of the file should look like this. Keep the remaining container settings unchanged:

```yaml
    spec:
      containers:
        - name: web
          image: nginx:stable-alpine
          imagePullPolicy: Never
```

In Nano, press Ctrl+O, Enter, then Ctrl+X. Apply the corrected file and wait for recovery:

```bash
kubectl apply -f day6-scheduling.yaml
kubectl -n week12 rollout status deployment/day6-scheduling --timeout=120s
kubectl -n week12 get pods -l app=day6-scheduling -o wide
```

**Expected:** The Deployment creates a replacement Pod from the updated template. The rollout completes, and the replacement Pod is `1/1 Running` with a node assigned. Its generated name changes; you are not repairing the old Pod in place.

Do not add the fake label to the node just to make the error disappear. The deliberate mistake was in this Deployment's requirement, not the cluster's labels.

### Step 5: Verify the application and handle other errors

Check that Nginx responds inside the new Pod:

```bash
kubectl -n week12 exec deployment/day6-scheduling -- wget -qO- http://127.0.0.1:80/
```

Expect HTML containing `Welcome to nginx!`. This confirms the local application listener works; it does not test a Service or external access.

If the rollout times out, inspect only this exercise's Pods:

```bash
kubectl -n week12 describe pods -l app=day6-scheduling
```

- Still reports a selector mismatch: confirm the two lines were removed from the file and reapply it.
- Reports an untolerated taint: review the node's `Taints` and the earlier taint exercise; do not remove unknown cluster settings.
- Reports insufficient resources: inspect `kubectl describe nodes` for allocated requests; earlier workloads may already reserve capacity. Do not delete other workloads blindly.
- Shows `ErrImageNeverPull`: repeat the image pull/load commands in Step 1, then restart only this Deployment with `kubectl -n week12 rollout restart deployment/day6-scheduling` and rerun the rollout check.

### Step 6: Clean up and explain

After confirming context `kind-week12`, remove only the Day 6 Deployment:

```bash
kubectl config current-context
kubectl -n week12 delete deployment day6-scheduling
kubectl -n week12 get pods -l app=day6-scheduling
```

Pods may briefly show `Terminating`; repeat the last command until none remain. Keep the manifest as your practice artifact. Do not delete the whole namespace until Day 7.

**Done when:** You can show the original `FailedScheduling` evidence, explain why the label requirement could not be met, demonstrate the corrected Pod's node assignment and HTTP response, and clean up only your test Deployment.

## Day 7 — Review and cleanup

Explain the scheduler, requests, nodeSelector, affinity, taints/tolerations, and HPA prerequisites. Clean only the namespace after verifying context:

```bash
kubectl config current-context
kubectl delete namespace week12
```

Optionally delete only the verified disposable kind cluster `week12`.

## Check yourself

1. What does a toleration do—and not do?
2. Why can a Pod remain Pending?
3. What must be available for CPU-based HPA to make decisions?

**Answers:** Toleration permits matching tainted nodes; it does not select them. Unsatisfied resources or constraints can prevent scheduling. Resource requests and a metrics provider/API are needed.

## Troubleshooting

| Symptom | Inspect |
|---|---|
| Pod Pending | `describe pod`, events, requests, selectors, affinity, taints |
| nodeSelector mismatch | Node labels and exact required key/value |
| toleration has no effect | Verify key/value/effect; it only permits placement |
| `kubectl top` unavailable | Metrics API/provider and cluster configuration |
| HPA metric unknown | Metrics provider, target resource requests, HPA events |

## References

- [Kubernetes scheduler](https://kubernetes.io/docs/concepts/scheduling-eviction/kube-scheduler/)
- [Assign Pods to Nodes](https://kubernetes.io/docs/concepts/scheduling-eviction/assign-pod-node/)
- [Taints and Tolerations](https://kubernetes.io/docs/concepts/scheduling-eviction/taint-and-toleration/)
- [Horizontal Pod Autoscaling](https://kubernetes.io/docs/tasks/run-application/horizontal-pod-autoscale/)
