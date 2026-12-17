# Kubernetes Study Guide — Week 11: PersistentVolumes, Claims, and StorageClasses

**Audience:** Kubernetes beginner · **Time:** 1 hour/day · **Plan:** Month 3, Week 3

## Goal and daily outcomes

Understand how Kubernetes manages persistent storage and how Pods use it. This week teaches you the difference between **storage that exists** (PersistentVolume), **who requests it** (PersistentVolumeClaim), and **what provisions it** (StorageClass). You'll learn why storage requires special handling and how it persists across Pod failures.

| Day | Focus |
|---|---|
| 1 | Storage concepts: PV vs. PVC vs. StorageClass |
| 2 | Inspect what storage classes are available |
| 3 | Create and bind a PersistentVolumeClaim |
| 4 | Mount a claim inside a Pod and write data |
| 5 | Test persistence: delete Pod, data survives |
| 6 | Diagnose and fix an unbound claim |
| 7 | Understand cleanup and reclaim policies |

## Lab setup

**Terminal:** Run every command in this guide in Bash on Linux or WSL, not Windows PowerShell. Required tools are `docker`, `kind`, and `kubectl`, with Docker running. Internet access is needed to download the node and BusyBox images. All manifests are provided inline; no other study guide is required.

**Step 1: Verify the tools and Docker engine.**

```bash
command -v docker kind kubectl
docker info
```

All three tool paths must print and `docker info` must show a responding server. If a tool is missing, install it using the commands below in Ubuntu/WSL. These commands require `sudo` and internet access. If Docker Desktop already supplies a working Docker engine through WSL integration, skip the Docker installation block.

```bash
sudo apt-get update
sudo apt-get install -y curl ca-certificates
ARCH=$(uname -m)
case "$ARCH" in
  x86_64) ARCH=amd64 ;;
  aarch64|arm64) ARCH=arm64 ;;
  *) echo "This lab installation supports amd64 and arm64 only"; exit 1 ;;
esac
curl -fsSLo /tmp/kind "https://kind.sigs.k8s.io/dl/v0.31.0/kind-linux-$ARCH"
sudo install -m 0755 /tmp/kind /usr/local/bin/kind
KUBECTL_VERSION=$(curl -fsSL https://dl.k8s.io/release/stable.txt)
curl -fsSLo /tmp/kubectl "https://dl.k8s.io/release/$KUBECTL_VERSION/bin/linux/$ARCH/kubectl"
sudo install -m 0755 /tmp/kubectl /usr/local/bin/kubectl
```

For Ubuntu with systemd and no Docker engine installed:

```bash
sudo apt-get install -y docker.io
sudo systemctl enable --now docker
sudo usermod -aG docker "$USER"
```

Close and reopen your Bash terminal after the group change, then rerun `docker info`. With Docker Desktop, start Desktop and enable integration for your WSL distribution instead. Do not continue until Docker responds.

**Step 2: Create or select the dedicated disposable cluster.**

```bash
mkdir -p ~/k8s-study/week11
cd ~/k8s-study/week11
if ! kind get clusters | grep -qx week11; then
  kind create cluster --name week11 --wait 120s
fi
kubectl config use-context kind-week11
kubectl config current-context
kubectl wait --for=condition=Ready nodes --all --timeout=120s
kubectl create namespace week11 --dry-run=client -o yaml | kubectl apply -f -
```

**Expected:** Context `kind-week11`, Ready nodes, and namespace `week11` created or unchanged. Never run deletion commands in another cluster.

**Step 3: Verify storage and preload the container image.**

```bash
kubectl get storageclass
kubectl -n local-path-storage rollout status deployment/local-path-provisioner --timeout=120s
docker pull busybox:1.36
kind load docker-image busybox:1.36 --name week11
```

The Pod examples use `imagePullPolicy: Never`, so load this image into the named kind cluster before creating Pods.

Expected output:
```
NAME                 PROVISIONER             RECLAIMPOLICY   VOLUMEBINDINGMODE      ALLOWVOLUMEEXPANSION   AGE
standard (default)   rancher.io/local-path   Delete          WaitForFirstConsumer   false                  104s
```

`standard` is the StorageClass name; `rancher.io/local-path` is its provisioner. They do not need to have the same name. This walkthrough uses kind's `standard` class with `WaitForFirstConsumer` and `Delete`; do not substitute a cloud cluster. Ages, timestamps, generated PV names, and optional output columns vary by version. StorageClasses have no `Bound` status; PVs and PVCs do.

**Daily resume:** Keep Docker running and run the following before each day's exercise. Complete Days 3 through 7 in order, using the same directory and cluster; only Day 7 deletes the storage. The Pods stay running until explicitly deleted.

```bash
cd ~/k8s-study/week11
kubectl config use-context kind-week11
kubectl get nodes
```

**Creating files:** Whenever a step says to create a manifest, open the named file with `nano filename.yaml`, paste the complete YAML block, then press Ctrl+O, Enter, and Ctrl+X. Alternatively, use your editor. File names and all YAML contents are included at the point of use.

**If a Pod readiness check times out:** Do not delete its PVC. Run:

```bash
kubectl -n week11 get pods,pvc
kubectl -n week11 describe pod storage-demo
kubectl -n week11 describe pvc data
kubectl -n local-path-storage get pods
kubectl -n local-path-storage logs deployment/local-path-provisioner --tail=50
```

For `ErrImageNeverPull`, repeat the image pull/load commands in Step 3, then delete only the affected Pod and reapply its manifest. For `WaitForFirstConsumer`, ensure the consumer Pod has been applied. For `FailedScheduling`, read the Pod events for missing claims or node capacity. For provisioner errors, verify Docker has free disk space with `docker system df` and rerun the provisioner rollout check; do not prune volumes containing lab data.

## Core Concepts: The Storage Model

### The Problem: Pods Are Ephemeral, Data Must Persist

```
❌ Problem:
┌──────────────────────────────────────────────────────┐
│ Pod A (running)                                      │
│ - Writes data to /data/myfile.txt                   │
│ - Container dies                                     │
│ - Kubernetes creates Pod B (replacement)             │
│ - /data/myfile.txt is GONE ✗                         │
└──────────────────────────────────────────────────────┘

✓ Solution:
┌──────────────────────────────────────────────────────┐
│ Pod A ──→ mounts ──→ PersistentVolume (storage)     │
│           (PVC)                                      │
│                                                      │
│ Pod A dies                                           │
│                                                      │
│ Pod B ──→ mounts ──→ Same PersistentVolume ✓        │
│           (PVC)     Data is still there!            │
└──────────────────────────────────────────────────────┘
```

### Three Layers of Storage Abstraction

| Layer | What | Created by | Scope |
|-------|------|-----------|-------|
| **PersistentVolume (PV)** | Actual storage (disk, NFS, cloud storage) | Admin or provisioner | Cluster-wide |
| **PersistentVolumeClaim (PVC)** | Request for storage | You (developer) | Namespaced |
| **StorageClass** | "Recipe" for creating PVs automatically | Admin | Cluster-wide |

**Analogy:**
- PersistentVolume = A restaurant's kitchen (resource)
- PersistentVolumeClaim = Your order from the menu (request)
- StorageClass = The menu + how to cook (blueprint for provisioning)

```
┌─────────────────────────────────────────────────────────┐
│ StorageClass (cluster-wide)                             │
│ "fast-ssd: 10Gi, ReadWriteOnce, delete after use"     │
└──────────────────────────────────┬──────────────────────┘
                                   │
                    (automatic dynamic provisioning)
                                   │
                                   ↓
┌─────────────────────────────────────────────────────────┐
│ PersistentVolume (cluster-wide, persistent)            │
│ "pv-xyz: 10Gi SSD, Ready, Bound to my-claim"          │
└──────────────────────────────────┬──────────────────────┘
                                   │
                    (namespace-scoped binding)
                                   │
                                   ↓
┌─────────────────────────────────────────────────────────┐
│ PersistentVolumeClaim (namespaced)                      │
│ "my-claim: request 5Gi, ReadWriteOnce, Bound"         │
└──────────────────────────────────┬──────────────────────┘
                                   │
                    (mounted by Pods)
                                   │
                                   ↓
┌─────────────────────────────────────────────────────────┐
│ Pod (namespaced)                                        │
│ "Mount 'my-claim' at /data"                            │
│ - Writes to /data → PersistentVolume                   │
│ - Pod dies → data persists                             │
└─────────────────────────────────────────────────────────┘
```

### Access Modes: How Pods Can Mount

| Access Mode | Meaning | Example Use |
|-------------|---------|-------------|
| **ReadWriteOnce (RWO)** | One node can mount for read+write; multiple Pods on that node can share it | Node-local storage |
| **ReadOnlyMany (ROX)** | Multiple nodes can mount for read-only | Config file shared by many Pods |
| **ReadWriteMany (RWX)** | Multiple nodes can mount for read+write | Shared file storage (NFS) |

**Important:** Access mode describes capability, not guarantee. Your Pod **won't** automatically get RWX just because you request it—the underlying storage must support it.

```
RWO storage (e.g., block device):
┌─────────────┐
│ StorageClass│ → PersistentVolume
│ (block dev) │   (e.g., /dev/sda)
└─────────────┘
       ↓
  Multiple Pods on ONE node can mount for writing; RWO is not single-Pod exclusivity

RWX storage (e.g., NFS):
┌─────────────┐
│ StorageClass│ → PersistentVolume
│   (NFS)     │   (e.g., nfs://server/share)
└─────────────┘
       ↓
  Multiple Pods on different nodes can mount and write simultaneously
```

## Day 1 — Storage concepts: PV vs. PVC vs. StorageClass

### What is a PersistentVolume (PV)?

A **PersistentVolume is cluster-wide storage**. Think of it as:
- A physical resource (disk, NFS share, cloud storage)
- Pre-allocated by an administrator
- OR dynamically created by a provisioner
- Exists independently of any Pod

**Static provisioning** (admin creates PVs):
```yaml
apiVersion: v1
kind: PersistentVolume
metadata:
  name: pv-manual-1
spec:
  capacity:
    storage: 10Gi
  accessModes:
    - ReadWriteOnce
  storageClassName: manual
  hostPath:
    path: /mnt/data
```

Admin says: "I've created a 10Gi volume at /mnt/data on the node. Developers can claim it."

This is a conceptual, single-node `hostPath` example, not a command to run for this lab. Declaring `capacity: 10Gi` does not allocate or enforce a 10Gi filesystem quota. Host paths are node-specific and should not be used as portable production storage.

**Dynamic provisioning** (provisioner creates PVs on demand):
```yaml
apiVersion: storage.k8s.io/v1
kind: StorageClass
metadata:
  name: fast-ssd
provisioner: rancher.io/local-path  # Automatically creates PVs
reclaimPolicy: Delete               # Delete backing data when PVC deleted
volumeBindingMode: WaitForFirstConsumer
```

Provisioner says: "When you claim storage, I'll automatically create a PV from this blueprint."

This is an illustrative custom class, not an SSD guarantee. The installed provisioner's configuration determines the backing path and storage medium.

### What is a PersistentVolumeClaim (PVC)?

A **PersistentVolumeClaim is a namespaced request for storage**. Think of it as:
- A purchase order for storage
- Created by developers in their namespace
- "I need 5Gi of RWO storage"
- Kubernetes matches it with an available PV (or provisions one)

```yaml
apiVersion: v1
kind: PersistentVolumeClaim
metadata:
  name: my-data
  namespace: week11
spec:
  accessModes:
    - ReadWriteOnce         # Read-write by one node
  storageClassName: standard  # Which StorageClass to use
  resources:
    requests:
      storage: 1Gi          # Request 1Gi
```

Developer says: "I need 1Gi of storage in this namespace. Please provision it using the 'standard' StorageClass."

### What is a StorageClass?

A **StorageClass is a blueprint for provisioning storage**. Think of it as:
- A template: "When someone requests storage, create it like this"
- Specifies which provisioner to use
- Specifies parameters (size, performance tier, etc.)
- Specifies reclaim policy (what happens to data when PVC deleted)

```yaml
apiVersion: storage.k8s.io/v1
kind: StorageClass
metadata:
  name: standard
provisioner: rancher.io/local-path       # Who provides the storage
reclaimPolicy: Delete                     # Delete data when PVC deleted
volumeBindingMode: WaitForFirstConsumer   # Wait until Pod is scheduled
```

This describes the existing kind class; do not create a second default class. Kind's provisioner configuration determines the storage directory inside its node container (commonly under `/var/local-path-provisioner`), not a StorageClass `path` parameter.

### The Binding Process

For `WaitForFirstConsumer`, create a Pod referencing the PVC after Step 1. The scheduler selects a suitable node, then provisioning and binding complete before the Pod starts. Do not wait for binding before creating that Pod. With `Immediate`, provisioning can begin as soon as the PVC is created.

```
Step 1: You create a PVC
┌─────────────────────────────────┐
│ PersistentVolumeClaim           │
│ - name: my-data                 │
│ - storage: 5Gi                  │
│ - accessMode: RWO              │
│ - Status: Pending               │ ← Waiting for a PV
└─────────────────────────────────┘

Step 2: Provisioner runs
- Checks StorageClass "standard"
- Creates a new PersistentVolume with 5Gi
┌─────────────────────────────────┐
│ PersistentVolume                │
│ - name: pv-abc123               │
│ - capacity: 5Gi                 │
│ - accessMode: RWO               │
│ - Status: Available              │ ← Ready to be claimed
└─────────────────────────────────┘

Step 3: Kubernetes binds them
┌─────────────────────────────────┐
│ PersistentVolumeClaim           │
│ - Status: Bound                 │
│ - Bound to: pv-abc123           │ ← Now connected!
└─────────────────────────────────┘

Step 4: Pod mounts the PVC
┌─────────────────────────────────┐
│ Pod                             │
│ - volumeMounts:                 │
│   - mountPath: /data            │
│   - name: storage               │
│ - volumes:                      │
│   - persistentVolumeClaim:      │
│     claimName: my-data          │ ← Mounts the claim
└─────────────────────────────────┘
  ↓ (data flows through)
┌─────────────────────────────────┐
│ PersistentVolume (pv-abc123)    │
│ - Actual disk storage           │
└─────────────────────────────────┘
```

### Hands-on: Inspect your cluster's storage

**Check what StorageClasses are available:**
```bash
kubectl get storageclass
```

**Expected output (kind cluster):**
```
NAME                 PROVISIONER             RECLAIMPOLICY   VOLUMEBINDINGMODE      ALLOWVOLUMEEXPANSION   AGE
standard (default)   rancher.io/local-path   Delete          WaitForFirstConsumer   false                  104s
```

**Detailed view of the default StorageClass:**
```bash
kubectl describe storageclass standard
```

**Output:**
```
Name:            standard
IsDefaultClass:  Yes
Provisioner:     rancher.io/local-path
Parameters:      <none>
ReclaimPolicy:   Delete
VolumeBindingMode: WaitForFirstConsumer
```

**Check existing PersistentVolumes:**
```bash
kubectl get pv
```

**Expected (kind cluster):**
```
No resources found
```
This is normal—no PVs exist yet because no one has claimed storage.

**Key Insight:** StorageClass exists (defined by kind), but PVs are created on-demand when you claim them.

## Day 2 — Inspect what storage classes are available

### Understanding StorageClass Parameters

A StorageClass defines:
1. **Provisioner** - Which program creates PVs (e.g., rancher.io/local-path, ebs.csi.aws.com)
2. **Parameters** - How to provision (size, location, encryption, etc.)
3. **Reclaim Policy** - What happens to data after PVC deleted
4. **Volume Binding Mode** - When to provision (immediately or wait for Pod)

### StorageClass Types and Examples

#### Example 1: Local Path (kind default)

```yaml
apiVersion: storage.k8s.io/v1
kind: StorageClass
metadata:
  name: standard
provisioner: rancher.io/local-path
reclaimPolicy: Delete
volumeBindingMode: WaitForFirstConsumer
```

**What it does:**
- Creates storage on the **local node's filesystem**
- Perfect for: Single-node kind clusters, dev/test
- Not suitable for: Production, multi-node HA (data tied to one node)

**Lifecycle:**
```
PVC created → Provisioner waits for Pod → Pod scheduled to node X
→ Provisioner creates /var/local-path-provisioner/pvc-xyz on node X
→ Pod mounts it → Pod writes data → Pod deleted → Data persists
→ PVC deleted → Data deleted (reclaimPolicy: Delete)
```

#### Example 2: AWS EBS (cloud storage)

```yaml
apiVersion: storage.k8s.io/v1
kind: StorageClass
metadata:
  name: ebs-gp3
provisioner: ebs.csi.aws.com
reclaimPolicy: Delete
parameters:
  type: gp3
  iops: "3000"
  throughput: "125"
  encrypted: "true"
```

**What it does:**
- Creates AWS EBS volumes (block storage)
- Requires an installed EBS CSI driver and AWS permissions; not available in this kind lab
- Perfect for: Production AWS deployments, with a separate PVC per database replica
- Supports: ReadWriteOnce (one node per mount)

**Lifecycle:**
```
PVC created → AWS API creates new EBS volume (vol-xyz)
→ Pod mounts it → Data written to EBS → Pod deleted
→ EBS volume persists (data survives pod loss)
→ PVC deleted → reclaimPolicy determines fate (Delete or Retain)
```

#### Example 3: NFS (network file system)

```yaml
apiVersion: storage.k8s.io/v1
kind: StorageClass
metadata:
  name: nfs-shared
provisioner: nfs.csi.k8s.io
parameters:
  server: 192.168.1.100
  share: /exported
reclaimPolicy: Retain          # Keep data even after PVC deleted
```

**What it does:**
- Creates directories on remote NFS server
- Requires an installed NFS CSI driver and reachable NFS share; not available in this kind lab
- Perfect for: Multiple Pods needing same data, shared storage
- Supports: ReadWriteMany (multiple nodes can mount simultaneously)

**Lifecycle:**
```
PVC 1 created → NFS provisioner creates /exported/pvc1
PVC 2 created → NFS provisioner creates /exported/pvc2

Pod A (node 1) mounts PVC 1 → writes file.txt
Pod B (node 2) mounts PVC 1 → reads file.txt (same file!)

Pod A deleted → data persists
PVC 1 deleted → reclaimPolicy: Retain → data stays on NFS server!
```

### Reclaim Policies Explained

What happens to the **underlying storage** when you delete a PVC?

| Policy | What Happens | Use Case |
|--------|-------------|----------|
| **Delete** (StorageClass default) | Provisioner deletes the PV and backing storage after claim release; cleanup is asynchronous | Ephemeral data, dev/test |
| **Retain** | Storage persists; manual cleanup required | Important data, backups |
| **Recycle** (deprecated) | Legacy PV policy; not supported as a StorageClass reclaim policy | Do not use for this lab |

```
Scenario 1: reclaimPolicy: Delete
PVC created → PV created (10Gi)
    ↓ (you use it, then delete PVC)
PVC deleted → PV deleted → Storage destroyed ✗
    Data is gone forever!

Scenario 2: reclaimPolicy: Retain
PVC created → PV created (10Gi)
    ↓ (you use it, then delete PVC)
PVC deleted → PV remains (status: Released)
    Admin must manually clean up; data is safe ✓
```

### Hands-on: Inspect your StorageClass

**Step 1: List all StorageClasses**
```bash
kubectl get storageclass
```

**Output (kind cluster):**
```
NAME                 PROVISIONER             RECLAIMPOLICY   VOLUMEBINDINGMODE      ALLOWVOLUMEEXPANSION   AGE
standard (default)   rancher.io/local-path   Delete          WaitForFirstConsumer   false                  104s
```

**Step 2: Detailed view**
```bash
kubectl describe storageclass standard
```

**Output:**
```
Name:                     standard
IsDefaultClass:           Yes
Provisioner:              rancher.io/local-path
Parameters:               <none>
ReclaimPolicy:            Delete
AllowVolumeExpansion:      False
VolumeBindingMode:        WaitForFirstConsumer
```

**What each field means:**

| Field | Value | Meaning |
|-------|-------|---------|
| `IsDefaultClass` | Yes | When you create a PVC without `storageClassName`, this is used |
| `Provisioner` | rancher.io/local-path | Program that creates storage |
| `Parameters` | <none> | No class-specific parameters; backing paths are set in the provisioner's configuration |
| `ReclaimPolicy` | Delete | Delete storage when PVC deleted |
| `VolumeBindingMode` | WaitForFirstConsumer | Wait until Pod schedules before creating PV |

**Step 3: Get YAML view**
```bash
kubectl get storageclass standard -o yaml
```

**Step 4: Check if any PVs exist yet**
```bash
kubectl get pv
```

**Expected output:**
```
No resources found
```

This is normal—PVs are created on-demand when you claim storage.

### Key Differences: Default StorageClass vs. Specified

**Without specifying storageClassName:**
```yaml
apiVersion: v1
kind: PersistentVolumeClaim
metadata:
  name: my-claim
spec:
  accessModes:
    - ReadWriteOnce
  # storageClassName: omitted! Uses default
  resources:
    requests:
      storage: 1Gi
```

Kubernetes says: "Use the default StorageClass (standard)"

**Specifying a storageClassName:**
```yaml
apiVersion: v1
kind: PersistentVolumeClaim
metadata:
  name: my-claim
spec:
  accessModes:
    - ReadWriteOnce
  storageClassName: standard      # Explicitly request this class
  resources:
    requests:
      storage: 1Gi
```

Kubernetes says: "Use the 'standard' StorageClass"

**If you request a non-existent class:**
```yaml
storageClassName: does-not-exist
```

Result: PVC stays `Pending` until a matching StorageClass is provided or the claim is recreated with a valid class name. A missing class is different from an existing class whose provisioner is not running.

### Reclaim Policy Deep Dive

Conceptual sequence (do not run yet): `pvc-test.yaml` and its consumer Pod are not provided here. With `WaitForFirstConsumer`, a PVC alone will not create a PV. Day 7 performs cleanup using the actual lab resources.

```bash
# Create a claim with standard (Delete policy)
kubectl apply -f pvc-test.yaml

# Watch what happens to the PV
kubectl get pv

# Delete the PVC
kubectl delete pvc pvc-test

# Check PV status (should be gone since Delete policy)
kubectl get pv
```

Expected sequence:
```
Before delete:
pv-abc123    10Gi    RWO    Bound    pvc-test    standard      Delete

After deleting PVC:
(nothing returned - PV also deleted)
```

**If we had used `reclaimPolicy: Retain`:**
```
After deleting PVC:
pv-abc123    10Gi    RWO    Released    pvc-test    standard      Retain
↑ Status changed to Released; data still exists on disk!
```

Released PVs normally retain their old claim reference until an administrator explicitly reclaims them.

### Important Caveat: StorageClass Does NOT Guarantee Access Mode

Just because a StorageClass exists doesn't mean it supports your requested access mode:

```
You request:
  accessModes: [ReadWriteMany]

But local-path only supports:
  accessModes: [ReadWriteOnce]

Result:
  PVC stays Pending forever! ✗
```

**How to check:**
```bash
# Identify the provisioner; then consult its supported access modes
kubectl get storageclass standard -o jsonpath='{.provisioner}{"\n"}'
```

StorageClass objects do not list supported access modes. Check provisioner documentation and PVC events after creating a consumer Pod; `local-path` does not provide multi-node RWX storage.

### Summary: Day 2 Checklist

- [ ] Run `kubectl get storageclass` (see what's available)
- [ ] Run `kubectl describe storageclass standard` (understand the default)
- [ ] Check `reclaimPolicy` (how data is handled)
- [ ] Check `volumeBindingMode` (when provisioning happens)
- [ ] Verify no PVs exist yet (`kubectl get pv` returns nothing)
- [ ] Understand: StorageClass is the blueprint; PVs are created on-demand

## Day 3 - Hands-on: Create a PVC and verify delayed binding

**Goal:** Request 1Gi of storage and confirm that Kubernetes is waiting for a consumer Pod. You will create that Pod in Day 4, not today.

**Expected end state:** With this lab's `standard` StorageClass using `WaitForFirstConsumer`, PVC `data` is `Pending` and no PV has been provisioned for it. This is a successful Day 3 result.

### Step 1: Check the namespace and StorageClass

Run these commands in your `~/k8s-study/week11` directory, where you will keep the lab manifests:

```bash
kubectl get namespace week11
kubectl get storageclass standard
```

**Check:** The namespace exists and the StorageClass shows `WaitForFirstConsumer` under `VOLUMEBINDINGMODE`.

If the namespace is missing, create it:

```bash
kubectl create namespace week11
```

If `standard` is missing, return to Day 2 and identify the available StorageClass. Use its name in Step 2. If its binding mode is `Immediate`, provisioning can start when the PVC is created, so a `Bound` PVC and an existing PV can be normal before Day 4.

### Step 2: Create the PVC manifest

Create `pvc.yaml` in your lab directory with this content:

```yaml
apiVersion: v1
kind: PersistentVolumeClaim
metadata:
  name: data
  namespace: week11
  labels:
    app: storage-demo
spec:
  accessModes:
    - ReadWriteOnce
  storageClassName: standard
  resources:
    requests:
      storage: 1Gi
```

| Field | What it does |
|-------|--------------|
| `name: data` | Names the claim that the Day 4 Pod will reference |
| `namespace: week11` | Places the claim in the same namespace as that Pod |
| `ReadWriteOnce` | Allows read/write mounting from a single node |
| `storageClassName: standard` | Selects the StorageClass checked in Step 1 |
| `storage: 1Gi` | Requests 1Gi of storage |

### Step 3: Apply the manifest

```bash
kubectl apply -f pvc.yaml
```

**Expected output on the first run:**

```text
persistentvolumeclaim/data created
```

If you already applied the same manifest, `unchanged` is also normal. Do not delete the claim just to repeat this step.

### Step 4: Check the PVC status and the reason

```bash
kubectl -n week11 get pvc data -o custom-columns=NAME:.metadata.name,STATUS:.status.phase,STORAGECLASS:.spec.storageClassName
kubectl -n week11 describe pvc data
```

**Expected status before a consumer Pod exists:**

```text
NAME   STATUS    STORAGECLASS
data   Pending   standard
```

In the `describe` output, look for an event like this (ages and formatting vary):

```text
Normal  WaitForFirstConsumer  ...  waiting for first consumer to be created before binding
```

**Interpretation:** The request exists, but provisioning is deliberately delayed until a Pod references `data` and the scheduler selects a suitable node. Waiting longer will not trigger provisioning by itself. Do not wait for `Bound` before continuing to Day 4.

### Step 5: Check whether any PVs exist

```bash
kubectl get pv
```

**Expected output in a fresh lab with no consumer Pod:**

```text
No resources found
```

**This is not an error.** You have created a storage request (PVC), not yet a provisioned volume (PV).

PVs are cluster-scoped, so this command also lists volumes from other namespaces. If you see PVs from earlier exercises, that does not mean `week11/data` is bound; use its PVC status and the PV's `CLAIM` column to identify the relevant volume.

### Step 6: Record the checkpoint and continue to Day 4

For a fresh run with `WaitForFirstConsumer`, you should now have:

| Check | Expected result |
|-------|-----------------|
| PVC `week11/data` | Exists, with status `Pending` |
| PVC events | `WaitForFirstConsumer` |
| PV for `week11/data` | Not created yet |
| Consumer Pod | Not created yet |

Keep `data` and `pvc.yaml`; Day 4 uses them. Continue to **Day 4: Mount a claim inside a Pod and write data**, create its `pod.yaml`, and apply it there.

After creating the Day 4 Pod, verify the transition with:

```bash
kubectl -n week11 wait --for=condition=Ready pod/storage-demo --timeout=60s
kubectl -n week11 get pvc data
kubectl get pv
```

**Expected after successful provisioning:** PVC `data` becomes `Bound`, a PV appears with `CLAIM` equal to `week11/data`, and Pod `storage-demo` becomes Ready. Provisioning and binding happen before the container can mount the volume.

### Troubleshooting: When your result differs

| Observation | What to do |
|-------------|------------|
| `Pending` with `WaitForFirstConsumer`, no consumer Pod | Expected. Continue to Day 4. |
| `Bound` before Day 4 | Check for an existing consumer Pod or an `Immediate` StorageClass. Do not delete working resources. |
| StorageClass not found | Compare `storageClassName` with `kubectl get storageclass`. Correct the manifest before proceeding. |
| Pod already created, but PVC still `Pending` | Describe both `data` and `storage-demo`; inspect provisioning errors and Pod scheduling events. |
| PVC status is `Lost` | Investigate the referenced PV; this is not normal delayed binding. |

For the already-created Pod case, collect:

```bash
kubectl -n week11 describe pvc data
kubectl -n week11 describe pod storage-demo
```

### Optional Hands-on: Recognize an invalid StorageClass

This separate exercise demonstrates a real configuration error. It is not required to continue to Day 4 and does not replace PVC `data`.

**1. Create `broken-claim.yaml`:**

```yaml
apiVersion: v1
kind: PersistentVolumeClaim
metadata:
  name: broken-claim
  namespace: week11
spec:
  accessModes:
    - ReadWriteOnce
  storageClassName: does-not-exist
  resources:
    requests:
      storage: 1Gi
```

**2. Apply it and inspect the events:**

```bash
kubectl apply -f broken-claim.yaml
kubectl -n week11 describe pvc broken-claim
```

**Expected:** The claim stays `Pending`, with a warning such as:

```text
storageclass.storage.k8s.io "does-not-exist" not found
```

If the event has not appeared yet, run `describe` again. Unlike `WaitForFirstConsumer`, this message identifies an invalid StorageClass name.

**3. Remove only the intentionally broken claim:**

```bash
kubectl -n week11 delete pvc broken-claim
```

To correct this request, you would delete the broken claim, change its manifest to a valid StorageClass, and recreate it. For this exercise, leave it deleted: the Day 4 Pod uses `data`, not `broken-claim`.

### Day 3 Completion Checklist

- [ ] Confirm the `week11` namespace and the selected StorageClass exist
- [ ] Create and apply `pvc.yaml` once
- [ ] Check PVC `data` and read its events
- [ ] Explain why `Pending` and `No resources found` are expected with `WaitForFirstConsumer`
- [ ] Keep PVC `data` for Day 4; do not wait for binding before creating its consumer Pod
- [ ] If you ran the optional exercise, delete only `broken-claim`

## Day 4 — Mount a claim inside a Pod and write data

### How Pods Use Storage: volumeMounts and volumes

A Pod connects to a PVC through two configuration sections:

1. **volumeMounts** (in container spec) - "Mount this volume at this path in the container"
2. **volumes** (in Pod spec) - "Define a volume; it's a PersistentVolumeClaim"

```
Container perspective:
  volumeMounts:
    - name: data                  # Reference name
      mountPath: /data            # Path inside container (e.g., /data)
              ↓
              └─→ Inside container, a directory at /data is available

Pod perspective:
  volumes:
    - name: data                  # Same reference name
      persistentVolumeClaim:
        claimName: data           # Points to PVC named "data"
              ↓
              └─→ Links to actual PVC object
```

### Complete Pod with Storage: Example

Create `pod.yaml`:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: storage-demo
  namespace: week11
  labels:
    app: storage-demo
spec:
  containers:
    - name: writer
      image: busybox:1.36
      imagePullPolicy: Never
      # Command: write data to /data, then sleep
      command: 
        - sh
        - -c
        - |
          if [ ! -f /data/check.txt ]; then
            echo "Data written at $(date)" > /data/check.txt
            echo "Pod hostname: $(hostname)" >> /data/check.txt
          fi
          sleep 3600
      # Mount the PVC at /data
      volumeMounts:
        - name: data
          mountPath: /data          # Inside container: /data
      # Resource limits (optional, but good practice)
      resources:
        requests:
          memory: "64Mi"
          cpu: "100m"
        limits:
          memory: "128Mi"
          cpu: "500m"
  
  # Define the volume: reference the PVC
  volumes:
    - name: data
      persistentVolumeClaim:
        claimName: data             # Must match PVC name in same namespace
  
  restartPolicy: Never
```

**Field-by-field breakdown:**

| Section | Field | Meaning |
|---------|-------|---------|
| `containers[].volumeMounts[].name` | `data` | Reference name (matches volumes[].name) |
| `containers[].volumeMounts[].mountPath` | `/data` | Path inside container where volume is mounted |
| `volumes[].name` | `data` | Reference name |
| `volumes[].persistentVolumeClaim.claimName` | `data` | Name of PVC to mount (must exist!) |

### Understanding the Mount Path

Inside the container:

```
Before mounting:
/
├── bin/
├── etc/
├── home/
└── (no /data directory)

After mounting PVC at /data:
/
├── bin/
├── etc/
├── home/
└── data/          ← Now available (backed by PVC)
    ├── file1.txt
    ├── file2.txt
    └── (contents from PersistentVolume)
```

Any writes to `/data` go to the PersistentVolume, not the container's local filesystem.

### Hands-on: Create and run the Pod

**Step 1: Ensure PVC exists** (from Day 3)
```bash
kubectl -n week11 get pvc
```

Expected before creating the first consumer Pod (selected columns):
```
NAME   STATUS    STORAGECLASS
data   Pending   standard
```

`Pending` with a `WaitForFirstConsumer` event is normal. Continue to Step 2; waiting alone will not trigger provisioning. After the Pod is created, verify that the PVC becomes `Bound` and the Pod becomes Ready.

**Step 2: Apply the Pod**
```bash
kubectl apply -f pod.yaml
```

**Step 3: Wait for Pod to be ready**
```bash
kubectl -n week11 wait --for=condition=Ready pod/storage-demo --timeout=60s
```

Always include `-n week11`: your shell directory does not select a Kubernetes namespace. Without this flag, `kubectl` uses the namespace configured in your current context (usually `default`), which can produce `pods "storage-demo" not found` even when the Pod exists in `week11`.

If the namespace-qualified command also returns `NotFound`, check whether the Pod was created:

```bash
kubectl -n week11 get pod storage-demo
```

If it is missing, create `pod.yaml` using the complete YAML in "Complete Pod with Storage: Example" above, then run:

```bash
kubectl apply -f pod.yaml
kubectl -n week11 wait --for=condition=Ready pod/storage-demo --timeout=120s
```

`kubectl wait` only observes an existing Pod; it does not create one. If `apply` fails, resolve that error before waiting. Do not delete PVC `data` to fix a missing Pod.

Expected:
```
pod/storage-demo condition met
```

**Alternative: watch status**
```bash
kubectl -n week11 get pods -w
# Watch until STATUS = Running
# Press Ctrl+C to stop watching
```

**Step 4: Verify the Pod is running**
```bash
kubectl -n week11 get pods
```

Expected:
```
NAME            READY   STATUS    RESTARTS   AGE
storage-demo    1/1     Running   0          30s
```

**Step 5: Check what was written**
```bash
kubectl -n week11 exec storage-demo -- cat /data/check.txt
```

Expected output:
```
Data written at Thu Oct 31 12:34:56 UTC 2026
Pod hostname: storage-demo
```

**Success!** The Pod successfully:
- Mounted the PVC at `/data`
- Wrote a file to it
- File persists in the PersistentVolume

### Understanding Volume Lifecycle

```
Timeline:
┌──────────────────────────────────────────────────────────┐
│ PVC created (status: Pending)                            │
└──────────────────────────────────────────────────────────┘
                        │
┌──────────────────────────────────────────────────────────┐
│ Pod created with volumeMount referencing the PVC         │
└──────────────────────────────────────────────────────────┘
                        │
         (kubelet sees volumeMount references PVC)
                        │
┌──────────────────────────────────────────────────────────┐
│ Provisioner triggered (local-path now provisions)        │
│ PVC status: Bound                                        │
│ PV created: pv-abc123def456                              │
└──────────────────────────────────────────────────────────┘
                        │
┌──────────────────────────────────────────────────────────┐
│ kubelet mounts the PV to the node                        │
│ Container's /data is now the PV filesystem               │
│ Pod can read/write to /data                              │
└──────────────────────────────────────────────────────────┘
                        │
┌──────────────────────────────────────────────────────────┐
│ Pod runs: writes /data/check.txt                         │
│ Data is in the PersistentVolume (not container layer!)   │
└──────────────────────────────────────────────────────────┘
```

### Common Mount Errors

| Error | Cause | Fix |
|-------|-------|-----|
| `Pod Pending: FailedScheduling` | No node has capacity | Check node resources: `kubectl get nodes` |
| `Pod Pending: UnschedulableAndUnresolvable` | PVC doesn't exist or wrong name | Check PVC: `kubectl -n week11 get pvc` |
| `Mount failed: no such file or directory` | Container filesystem issue | Check volumeMount path spelling |
| `Permission denied` | Container user can't write | Check file permissions on PV |
| `Pod Running but can't access /data` | Wrong mount path, permissions, or storage I/O issue | Check the Pod's mounts, logs, permissions, and events; an unbound required PVC prevents container startup |

### Hands-on: Verify multiple paths work

Create a variant Pod with different mount paths:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: storage-demo-2
  namespace: week11
spec:
  containers:
    - name: app
      image: busybox:1.36
      imagePullPolicy: Never
      command: 
        - sh
        - -c
        - |
          # Same PVC, different mount path
          echo "Test from /storage" > /storage/test.txt
          sleep 3600
      volumeMounts:
        - name: data
          mountPath: /storage        # Different path!
  volumes:
    - name: data
      persistentVolumeClaim:
        claimName: data              # Same PVC
```

Apply and verify:
```bash
kubectl apply -f pod-variant.yaml
kubectl -n week11 wait --for=condition=Ready pod/storage-demo-2 --timeout=60s
kubectl -n week11 exec storage-demo-2 -- cat /storage/test.txt

# Also verify both Pods share the same data:
kubectl -n week11 exec storage-demo -- ls -la /data
# Should show files from both Pods!
```

**Key insight:** Multiple Pods can mount the same PVC (if access mode allows), and they share the same filesystem!

### Summary: Day 4 Checklist

- [ ] Ensure PVC exists (Pending is normal before the first consumer)
- [ ] Create `pod.yaml` with correct volumeMounts and volumes
- [ ] Ensure `volumeMounts[].name` matches `volumes[].name`
- [ ] Ensure `claimName` matches PVC name
- [ ] Apply Pod: `kubectl apply -f pod.yaml`
- [ ] Wait for Running: `kubectl wait --for=condition=Ready ...`
- [ ] Verify data written: `kubectl exec ... -- cat /data/file.txt`
- [ ] Understand: Pod can write to /data, data persists in PV

## Day 5 — Test persistence: delete Pod, data survives

### The Core Test: Storage Outlives Pods

This is the **fundamental promise of persistent storage**: When a Pod dies, the PersistentVolume persists, and a new Pod can access the same data.

```
┌─────────────────────────────────────────────────────┐
│ Pod A (running)                                     │
│ - Writes /data/file.txt = "Hello from Pod A"       │
│ - Process running                                  │
└─────────────────────────────────────────────────────┘
         ↓ (data persists)
┌─────────────────────────────────────────────────────┐
│ PersistentVolume (pv-abc123)                        │
│ - Contains: /data/file.txt = "Hello from Pod A"    │
└─────────────────────────────────────────────────────┘

Pod A dies (failure, deletion, restart)
         ↓
┌─────────────────────────────────────────────────────┐
│ Pod B (new replacement)                             │
│ - Mounts the SAME PVC                              │
│ - Reads /data/file.txt = "Hello from Pod A"        │
│ - Can see Pod A's data ✓                            │
└─────────────────────────────────────────────────────┘
         ↓
┌─────────────────────────────────────────────────────┐
│ PersistentVolume (pv-abc123)                        │
│ - Contains: /data/file.txt = "Hello from Pod A"    │
│ - Pod B adds: /data/another.txt = "From Pod B"     │
└─────────────────────────────────────────────────────┘
```

### Hands-on Persistence Test

**Step 1: Verify data was written** (from Day 4)

If you already ran `storage-demo`, verify its output:
```bash
kubectl -n week11 exec storage-demo -- cat /data/check.txt
```

Expected:
```
Data written at Thu Oct 31 12:34:56 UTC 2026
Pod hostname: storage-demo
```

**Step 2: Record the Pod's hostname**

Record the entire file output, especially its timestamp. Recreated Pods with the same name normally have the same hostname, so hostname alone does not prove persistence. The writer creates this file only if it does not already exist.

**Step 3: Delete the Pod**

```bash
kubectl -n week11 delete pod storage-demo
```

Expected:
```
pod "storage-demo" deleted
```

**Step 4: Verify the Pod is gone**

```bash
kubectl -n week11 get pod storage-demo
```

Expected:
```
Error from server (NotFound): pods "storage-demo" not found
```

If you ran the optional variant, `storage-demo-2` may still be running; that does not affect this check.

**Step 5: Verify the PVC still exists**

```bash
kubectl -n week11 get pvc
```

Expected:
```
NAME   STATUS   VOLUME                   CAPACITY   AGE
data   Bound    pvc-abc123def456         1Gi        10m
```

**Key observation:** PVC is still Bound! The underlying storage was NOT deleted.

**Step 6: Recreate the Pod from the same manifest**

```bash
kubectl apply -f pod.yaml
```

**Step 7: Wait for the new Pod to be ready**

```bash
kubectl -n week11 wait --for=condition=Ready pod/storage-demo --timeout=60s
```

**Step 8: Read the data that was written by the FIRST Pod**

```bash
kubectl -n week11 exec storage-demo -- cat /data/check.txt
```

Expected output:
```
Data written at Thu Oct 31 12:34:56 UTC 2026
Pod hostname: storage-demo
```

**The timestamp should match the file recorded before deletion.** The new Pod does not overwrite the existing file, so this demonstrates persistence.

### Detailed Timeline

```
Time 0:00
  kubectl apply -f pvc.yaml
  PVC created, status: Pending

Time 0:05
  kubectl apply -f pod.yaml
  Pod created
  
Time 0:10
  PVC status: Bound (provisioner ran)
  PV created: pvc-abc123def456
  
Time 0:15
  Pod running
  Command writes: /data/check.txt with timestamp T1
  
Time 0:20
  kubectl delete pod storage-demo
  Pod deleted
  ✓ PVC still exists
  ✓ PV still exists
  ✓ Data still in PV
  
Time 0:25
  kubectl apply -f pod.yaml
  New Pod created (same name, different instance)
  
Time 0:30
  New Pod running
  Command finds /data/check.txt already exists and leaves it unchanged
  File still contains timestamp T1
```

### Why the File Is Not Overwritten

Looking at the original `pod.yaml` command:

```yaml
command:
  - sh
  - -c
  - |
    if [ ! -f /data/check.txt ]; then
      echo "Data written at $(date)" > /data/check.txt
      echo "Pod hostname: $(hostname)" >> /data/check.txt
    fi
    sleep 3600
```

**Behavior:**
- First Pod: Creates `/data/check.txt`, writes "Data written at T1"
- Delete Pod
- Second Pod: The existence check skips writing and preserves "Data written at T1"

Without the existence check, `>` would overwrite the file on every Pod startup. Persistent storage preserves files, but it does not prevent an application from overwriting them.

### Better Persistence Test

Create `persistence-test.yaml` that APPENDS instead of overwrites:

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: storage-demo
  namespace: week11
spec:
  containers:
    - name: writer
      image: busybox:1.36
      imagePullPolicy: Never
      command:
        - sh
        - -c
        - |
          # Append, don't overwrite
          echo "Data written at $(date) by Pod $(hostname)" >> /data/persistent.txt
          echo "---" >> /data/persistent.txt
          sleep 3600
      volumeMounts:
        - name: data
          mountPath: /data
  volumes:
    - name: data
      persistentVolumeClaim:
        claimName: data
  restartPolicy: Never
```

**Test sequence:**

```bash
# Step 1: Remove the earlier Pod before changing its immutable command
kubectl -n week11 delete pod storage-demo --ignore-not-found
# Create and run the first append-test Pod
kubectl apply -f persistence-test.yaml
kubectl -n week11 wait --for=condition=Ready pod/storage-demo --timeout=60s
sleep 5  # Let it write data

# Step 2: Check content
kubectl -n week11 exec storage-demo -- cat /data/persistent.txt
# Output:
# Data written at Thu Oct 31 12:34:56 UTC 2026 by Pod storage-demo
# ---

# Step 3: Delete Pod
kubectl -n week11 delete pod storage-demo
sleep 3

# Step 4: Recreate same Pod
kubectl apply -f persistence-test.yaml
kubectl -n week11 wait --for=condition=Ready pod/storage-demo --timeout=60s
sleep 5

# Step 5: Check content again
kubectl -n week11 exec storage-demo -- cat /data/persistent.txt
# Output:
# Data written at Thu Oct 31 12:34:56 UTC 2026 by Pod storage-demo
# ---
# Data written at Thu Oct 31 12:36:20 UTC 2026 by Pod storage-demo
# ---
```

**Success!** You can see:
- First entry: written by original Pod
- Second entry: written by new Pod
- Same file, same location, both present ✓

### Understanding Data Retention: Reclaim Policy

What happens to data when you delete the **PVC** (not just the Pod)?

```
Scenario 1: reclaimPolicy = Delete (default for local-path)
  kubectl delete pvc data
  → PVC deleted
  → PV automatically deleted
  → Data on disk deleted
  → Unrecoverable ✗

Scenario 2: reclaimPolicy = Retain
  kubectl delete pvc data
  → PVC deleted
  → PV marked "Released" (still exists)
  → Data on disk remains
  → Admin must manually clean up ✓
```

### Hands-on: Test reclaim behavior (safe for Delete)

Since kind's default StorageClass uses `reclaimPolicy: Delete`, testing deletion is destructive. Let's verify the policy first:

```bash
kubectl get storageclass standard -o yaml
```

Look for:
```yaml
reclaimPolicy: Delete
```

This means: "When you delete a PVC, delete the data too."

For your test, you can:
1. Delete the Pod (data persists) ← we tested this
2. Do NOT delete the PVC (keep data safe for now)
3. Recreate Pod and verify data is there ← we tested this

### Comparison: Container Layer vs. PersistentVolume

```
Container Local Storage:
  Pod A writes to /tmp/data.txt
  Pod A deletes
  Data is GONE (ephemeral)

PersistentVolume Storage:
  Pod A writes to /data/persistent.txt (PVC mount)
  Pod A deletes
  Data PERSISTS (permanent)
  Pod B reads the same file
```

**This is THE difference that makes persistent storage worth using.**

### Summary: Day 5 Checklist

- [ ] Verify original Pod wrote data
- [ ] Delete Pod: `kubectl delete pod storage-demo`
- [ ] Verify PVC still exists and is Bound
- [ ] Verify PV still exists
- [ ] Recreate Pod from same manifest
- [ ] Wait for Pod to be ready
- [ ] Verify data from original Pod is still accessible
- [ ] Understand: Pod lifecycle ≠ data lifecycle

## Day 6 — Diagnose and fix an unbound claim

### Why PVCs Stay Pending: Diagnosis Flowchart

```
PVC Status: Pending
        │
        ├─→ Is there a Pod using it yet?
        │   ├─ YES (Pod created) → Check provisioner logs
        │   └─ NO (no Pod) → Check volumeBindingMode
        │
        ├─→ Check StorageClass exists
        │   ├─ YES → Continue
        │   └─ NO → Error: StorageClass not found
        │
        ├─→ Check requested accessMode is supported
        │   ├─ YES (SC supports it) → Check capacity
        │   └─ NO → Error: Access mode not supported
        │
        ├─→ Check requested size ≤ available space
        │   ├─ YES → Continue
        │   └─ NO → Error: Insufficient space
        │
        └─→ Check provisioner is running
            ├─ YES → Check provisioner logs
            └─ NO → Error: Provisioner Pod not running
```

### Common Reasons for Pending PVCs

#### Issue 1: StorageClass Doesn't Exist

**Symptom:**
```bash
kubectl -n week11 describe pvc data

Events:
  Type     Reason                Age   Message
  ----     ------                ----  -------
  Warning  ProvisioningFailed    2m    storageclass.storage.k8s.io "missing-class" not found
```

**Diagnosis:**
```bash
# Check what StorageClasses exist
kubectl get storageclass
```

**Fix:**
```bash
# Only for an unbound, disposable claim with no data: edit pvc.yaml first.
# Set storageClassName: standard. This field cannot be patched in place.
# Delete any consumer Pods before deleting the claim.
kubectl -n week11 delete pvc data
kubectl apply -f pvc.yaml
```

#### Issue 2: Access Mode Not Supported

**Scenario:** You request RWX (ReadWriteMany) but StorageClass only supports RWO (ReadWriteOnce)

**Symptom:**
```bash
kubectl -n week11 describe pvc data

AccessModes:  RWX (ReadWriteMany)    ← Requested
Status:       Pending               ← Can't find matching PV

# No events about access mode, just keeps pending
```

**Diagnosis:**
```bash
# Identify the provisioner; supported modes are not listed in StorageClass
kubectl describe storageclass standard

# Consult the rancher.io/local-path documentation and PVC events.
# This lab's node-local storage does not provide multi-node RWX.
```

**Fix:**
```bash
# Access modes cannot be patched in place.
# For an unbound, disposable claim only: remove consumers, then recreate.
kubectl -n week11 delete pvc data
# Edit pvc.yaml to use ReadWriteOnce
kubectl apply -f pvc.yaml
```

#### Issue 3: Insufficient Capacity

**Scenario (capacity-aware provisioners):** You request 1000Gi but only 10Gi is available. The following event is illustrative, not expected output from kind's local-path provisioner.

Local-path generally records the requested capacity without enforcing a directory quota or reserving that much disk space. A large request may still bind; writes can later fail when the node filesystem fills up. Do not use an oversized claim as a reliable failure test in this lab.

**Symptom:**
```bash
kubectl -n week11 describe pvc data

Requested:  1000Gi
Status:     Pending

Events:
  Warning  ProvisioningFailed    Failed to provision volume: requested size 1000Gi exceeds available space
```

**Diagnosis:**
```bash
# Check available space on nodes
kubectl get nodes -o wide

# SSH to node and check:
# df -h  (on the node)
```

**Fix:**
```bash
# Kubernetes does not support shrinking a PVC.
# For an unbound, disposable claim only: remove consumers, edit pvc.yaml
# to request 1Gi, then delete and recreate the claim.
kubectl -n week11 delete pvc data
kubectl apply -f pvc.yaml
```

#### Issue 4: Provisioner Pod Not Running

**Scenario:** StorageClass exists but the provisioner program crashed

**Symptom:**
```bash
kubectl -n week11 describe pvc data

Status: Pending
Events: (no provisioning events, nothing happens)
```

**Diagnosis:**
```bash
# Check if provisioner Pod is running
kubectl get pods -A | grep -i provisioner

# Example: look for local-path-provisioner
kubectl get pods -n local-path-storage
```

**Expected output:**
```
NAMESPACE              NAME                                      READY   STATUS
local-path-storage    local-path-provisioner-6fd6c74cf4-2xjxj   1/1     Running
```

**If not running:**
```bash
# Check Pod logs
kubectl -n local-path-storage logs -f local-path-provisioner-6fd6c74cf4-2xjxj
```

**Fix:** Restart provisioner:
```bash
kubectl -n local-path-storage delete pod local-path-provisioner-6fd6c74cf4-2xjxj
# Wait for it to respawn
kubectl -n local-path-storage get pods -w
```

#### Issue 5: Waiting for First Consumer

**Scenario:** StorageClass uses `volumeBindingMode: WaitForFirstConsumer`

**Symptom:**
```bash
kubectl -n week11 describe pvc data

Status: Pending
Events:
  Normal  WaitForFirstConsumer  waiting for first consumer to be created before binding PVC
```

**This is NOT an error!** This is expected behavior.

**Why:** Provisioner waits until a Pod is scheduled before creating the PV. This allows optimal node placement.

**Fix:** Create a Pod that uses the PVC:
```bash
kubectl apply -f pod.yaml
# PVC will bind once Pod is scheduled
```

### Hands-on: Create and diagnose broken PVCs

#### Test 1: Wrong StorageClass

Create `pvc-broken-1.yaml`:

```yaml
apiVersion: v1
kind: PersistentVolumeClaim
metadata:
  name: broken-class
  namespace: week11
spec:
  accessModes:
    - ReadWriteOnce
  storageClassName: this-does-not-exist    # ❌ Wrong!
  resources:
    requests:
      storage: 1Gi
```

**Diagnose:**
```bash
kubectl apply -f pvc-broken-1.yaml
kubectl -n week11 describe pvc broken-class

# Should see: storageclass.storage.k8s.io "this-does-not-exist" not found
```

**Fix:**
Edit `pvc-broken-1.yaml` to use `storageClassName: standard`, then run:

```bash
kubectl -n week11 delete pvc broken-class
kubectl apply -f pvc-broken-1.yaml
```

To trigger binding, create a consumer Pod whose `claimName` is `broken-class`.

#### Test 2: Unsupported AccessMode

Create `pvc-broken-2.yaml`:

```yaml
apiVersion: v1
kind: PersistentVolumeClaim
metadata:
  name: broken-access-mode
  namespace: week11
spec:
  accessModes:
    - ReadWriteMany        # ❌ local-path doesn't support this!
  storageClassName: standard
  resources:
    requests:
      storage: 1Gi
```

**Diagnose:**
```bash
kubectl apply -f pvc-broken-2.yaml
kubectl -n week11 describe pvc broken-access-mode

# Initially WaitForFirstConsumer is expected. To test mode validation,
# create a consumer Pod whose claimName is broken-access-mode, then
# inspect the claim events and provisioner logs for an unsupported mode.
```

**Fix:**
```bash
kubectl -n week11 delete pvc broken-access-mode
# Edit pvc-broken-2.yaml to use ReadWriteOnce before reapplying
kubectl apply -f pvc-broken-2.yaml
```

Delete any consumer Pod first to avoid PVC deletion waiting on in-use protection. Recreate that consumer afterward to trigger provisioning.

### Systematic Debugging Guide

When a PVC stays Pending:

**Step 1: Get basic info**
```bash
kubectl -n week11 get pvc data -o wide
```

**Step 2: Describe the PVC (check events)**
```bash
kubectl -n week11 describe pvc data
```

**Step 3: Check the StorageClass**
```bash
kubectl get storageclass
kubectl describe storageclass standard
```

**Step 4: Check if provisioner is running**
```bash
kubectl get pods -A | grep -i provision
```

**Step 5: Check PV status (if any PV created)**
```bash
kubectl get pv
kubectl describe pv pv-name
```

**Step 6: Check events cluster-wide**
```bash
kubectl get events -A --sort-by=.metadata.creationTimestamp
```

**Step 7: For WaitForFirstConsumer, apply a Pod**
```bash
kubectl apply -f pod.yaml
# Wait and recheck PVC status
```

### Summary: Day 6 Checklist

- [ ] Create a broken PVC (wrong StorageClass name)
- [ ] Describe it and identify the error
- [ ] Fix the unbound test claim by editing its manifest, deleting it, and recreating it; remove consumers first
- [ ] Verify it binds
- [ ] Create a second broken PVC (unsupported access mode)
- [ ] Diagnose and fix it
- [ ] Understand each common failure mode
- [ ] Know where to look for errors (PVC events, provisioner logs)

## Day 7 — Understand cleanup and reclaim policies

### The Three Cleanup Scenarios

#### Scenario 1: Delete Pod Only

```
kubectl delete pod storage-demo

Result:
✓ Pod is deleted
✓ PVC still exists and is Bound
✓ PV still exists with data
✓ Data is safe

Next: Create a new Pod that mounts the same PVC
```

**Safe to do anytime.** Pod can be recreated later.

#### Scenario 2: Delete Pod AND PVC

```
kubectl delete pod storage-demo
kubectl delete pvc data

With reclaimPolicy: Delete (default):
  PVC deleted → PV deleted → Underlying storage deleted
  ✗ Data is gone forever!

With reclaimPolicy: Retain:
  PVC deleted → PV remains (status: Released)
  ✓ Data persists; manual cleanup needed
```

**Risk: data loss!** Check reclaim policy before deleting.

#### Scenario 3: Delete Everything

```
kubectl delete pvc data
kubectl delete storageclass standard    # ❌ DON'T DO THIS!
kubectl delete pv pv-abc123               # ❌ DON'T DO THIS!

These are infrastructure resources used by the whole cluster.
Only delete if you created them and understand consequences.
```

**Never delete cluster-provided StorageClasses or PVs.**

### Understanding Reclaim Policies

#### Reclaim Policy: Delete

```yaml
apiVersion: storage.k8s.io/v1
kind: StorageClass
metadata:
  name: auto-cleanup
provisioner: rancher.io/local-path
reclaimPolicy: Delete              # ← Default for local-path
```

**Behavior:**
```
PVC created and Bound to PV
PV contains: /var/local-path-provisioner/pvc-xyz/data.txt

kubectl delete pvc data
  → PVC is deleted
  → PV automatically deleted
  → Physical storage deleted
  → Data unrecoverable ✗
```

**Best for:** Development, testing, ephemeral data

**Risky for:** Production data, databases, critical files

#### Reclaim Policy: Retain

```yaml
apiVersion: storage.k8s.io/v1
kind: StorageClass
metadata:
  name: keep-data
provisioner: rancher.io/local-path
reclaimPolicy: Retain              # ← Preserve data
volumeBindingMode: WaitForFirstConsumer
```

**Behavior:**
```
PVC created and Bound to PV
PV contains: /data/database.db

kubectl delete pvc data
  → PVC is deleted
  → PV status changes to "Released"
  → Physical storage NOT deleted
  → Data remains (safe!) ✓
  → Admin must manually clean up
```

**Best for:** Production, important data, compliance requirements

**Trade-off:** More manual cleanup work

`Retain` is not a backup. With kind's node-local storage, deleting the kind cluster or its node container can destroy retained data too. Back up important files outside the cluster before removing it. A StorageClass policy change affects newly provisioned PVs, not the reclaim policy already stored on existing PVs.

#### Reclaim Policy: Recycle (Deprecated)

```yaml
reclaimPolicy: Recycle
```

**Behavior:** Storage is wiped and made available again

**Status:** Deprecated; use Retain or Delete instead

### Hands-on: Understand your StorageClass's Policy

**Check the default StorageClass:**
```bash
kubectl get storageclass -o wide
```

**Output:**
```
NAME                 PROVISIONER             RECLAIMPOLICY   VOLUMEBINDINGMODE      ALLOWVOLUMEEXPANSION   AGE
standard (default)   rancher.io/local-path   Delete          WaitForFirstConsumer   false                  104s
```

**Note:** Reclaim Policy is Delete. This is fine for lab work, but production systems should use Retain or Delete with careful planning.

**Detailed view:**
```bash
kubectl describe storageclass standard
```

**Output:**
```
Name:            standard
...
ReclaimPolicy:   Delete
...
```

### Safe Cleanup Procedure

Before deleting ANY storage-related objects, follow this checklist:

**Before deleting PVC:**
```bash
# 1. Identify what data is stored
kubectl -n week11 describe pvc data

# 2. Check if data is important
# (If important: back it up or use Retain policy)

# 3. Check the actual bound PV's reclaim policy (it may differ from the class)
PV_NAME=$(kubectl -n week11 get pvc data -o jsonpath='{.spec.volumeName}')
kubectl get pv "$PV_NAME" -o custom-columns=NAME:.metadata.name,RECLAIM:.spec.persistentVolumeReclaimPolicy

# 4. If Delete policy and data is important: STOP! Back up first
# 5. If confident: proceed to deletion
```

**Safe deletion order:**
```bash
# Step 1: Delete Pods using the PVC
kubectl -n week11 delete pod storage-demo storage-demo-2 --ignore-not-found

# Step 2: Verify no Pods are using it
kubectl -n week11 get pods

# Step 3: Only then, delete the PVC
kubectl -n week11 delete pvc data

# Step 4: Verify PVC is gone
kubectl -n week11 get pvc

# Step 5: Verify PV is gone (if Delete policy) or Released (if Retain)
kubectl get pv
```

### Hands-on: Safe Cleanup of Lab Cluster

**Step 1: List everything in week11 namespace**
```bash
kubectl -n week11 get all,pvc
kubectl get pv
```

`all` lists common workload resources, not every resource type. PVs are cluster-scoped; `-n week11` does not filter them.

**Illustrative summary (actual output has additional columns):**
```
NAME                 STATUS   VOLUME                   CAPACITY
pvc/data             Bound    pvc-abc123def456         1Gi

pod/storage-demo     Running

pv/pvc-abc123def456  Bound    pvc-abc123def456         1Gi    RWO
```

**Step 2: Delete the Pod first**
```bash
kubectl -n week11 delete pods --all
```

**Step 3: Delete the PVC**
```bash
kubectl -n week11 delete pvc --all
```

**Step 4: Verify everything is gone**
```bash
kubectl -n week11 get pvc,pv
```

Expected:
```
No resources found
```

This assumes a fresh disposable lab cluster and `Delete` PVs. Cleanup is asynchronous; wait and recheck if PVs are still terminating. Other namespaces' PVs or intentionally retained volumes may still appear.

**Step 5: Delete the test namespace (optional)**
```bash
kubectl delete namespace week11
```

**Step 6: Keep the cluster itself (optional)**
```bash
# Don't delete the cluster if you want to reuse it
# kind delete cluster --name week11   # Only if you want to remove everything
```

### What NOT to Delete

**These are cluster infrastructure—NEVER delete unless you created them:**

```bash
# ❌ DON'T:
kubectl delete storageclass standard

# ❌ DON'T:
kubectl delete storageclass aws-ebs

# ❌ DON'T:
kubectl delete pv pv-system-owned

# ❌ DON'T:
kubectl delete volumesnapshotclass ...
```

**Exception:** Only delete if:
1. You explicitly created them
2. You have a backup
3. You understand the consequences
4. You've tested the recovery plan

### Clean vs. Messy Cluster States

**Messy (don't do this):**
```bash
# Unused PVCs (PVCs bind to PVs, not Pods; check that no Pod references them)
kubectl get pvc
NAME   STATUS   VOLUME                   AGE
old1   Bound    pv-ancient-1             9m
old2   Bound    pv-ancient-2             8m
old3   Bound    pv-ancient-3             7m

# Orphaned PVs (PVCs deleted but policy was Retain)
kubectl get pv
NAME             STATUS     VOLUME CLAIM
pv-old-1         Released   week11/old1
pv-old-2         Released   week11/old2
```

**Clean:**
```bash
# No unused PVCs
kubectl get pvc
No resources found

# No unused PVs
kubectl get pv
No resources found
```

### Real-World Checklist: Decommissioning Storage

When shutting down a service using persistent storage:

1. **Identify what data needs backup:**
   - Database files
   - Configuration
   - User uploads
   - Logs

2. **Decide reclaim policy:**
   - Critical data → Retain (manual cleanup)
   - Temporary data → Delete (automatic cleanup)

3. **Implement backups** (if critical)
   - Copy to cloud storage
   - Use VolumeSnapshot
   - Export database dumps

4. **Delete in order:**
  - Stop application controllers first so they cannot recreate Pods
  - Pods second
   - PVCs third
   - PVs last (if Retain)

5. **Verify cleanup:**
   - No orphaned resources
   - All data backed up (if needed)
   - No cost running on cloud

### Summary: Day 7 Checklist

- [ ] Understand difference between reclaimPolicy: Delete vs. Retain
- [ ] Check your cluster's default StorageClass policy
- [ ] Verify deleting a PVC deletes data (if Delete policy)
- [ ] Delete Pods first, then PVCs
- [ ] Verify cleanup with `kubectl get pvc,pv`
- [ ] Understand: Don't delete cluster infrastructure
- [ ] Practice safe deletion order
- [ ] Know when to use Retain vs. Delete for production

## Check Yourself

### Questions

1. **Storage layers:** Explain PV, PVC, and StorageClass and how they relate.
2. **Binding:** What causes a PVC to stay Pending indefinitely?
3. **Persistence:** Why does data survive Pod deletion but not PVC deletion?
4. **Access modes:** What's the difference between RWO and RWX?
5. **Reclaim policy:** When would you use Delete vs. Retain?
6. **Provisioning:** What's the difference between static and dynamic provisioning?

### Answers

1. **PV** = cluster-wide storage resource. **PVC** = namespaced request for storage. **StorageClass** = blueprint for automatically creating PVs when PVCs are created.

2. **Pending causes:**
   - StorageClass doesn't exist (typo in name)
   - Access mode not supported by SC
   - Insufficient capacity
   - Provisioner not running
   - `volumeBindingMode: WaitForFirstConsumer` (waiting for a Pod)

3. **Pod deleted:** Container layer gone, but PV remains on disk → data persists. **PVC deleted:** Kubernetes releases the PV; reclaim policy determines if data is deleted (Delete) or preserved (Retain).

4. **RWO (ReadWriteOnce)** = one node can mount for read+write. **RWX (ReadWriteMany)** = multiple nodes can mount simultaneously. Not all provisioners support RWX (e.g., local-path doesn't).

5. **Delete:** For ephemeral data, development clusters (automatic cleanup). **Retain:** For production data, databases (manual cleanup ensures safety).

6. **Static provisioning:** Admin manually creates PVs before users request them. **Dynamic provisioning:** StorageClass automatically creates PVs on-demand when PVCs are created.

## References

- [Persistent Volumes](https://kubernetes.io/docs/concepts/storage/persistent-volumes/)
- [PersistentVolumeClaims](https://kubernetes.io/docs/concepts/storage/persistent-volumes/#persistentvolumeclaims)
- [StorageClasses](https://kubernetes.io/docs/concepts/storage/storage-classes/)
- [Access Modes](https://kubernetes.io/docs/concepts/storage/persistent-volumes/#access-modes)
- [Reclaim Policies](https://kubernetes.io/docs/concepts/storage/persistent-volumes/#reclaiming)
- [Volume Snapshots](https://kubernetes.io/docs/concepts/storage/volume-snapshots/)
