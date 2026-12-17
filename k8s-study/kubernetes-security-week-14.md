# Kubernetes Study Guide — Week 14: Node Maintenance and Cluster Upgrades

**Audience:** Kubernetes learner · **Time:** 1 hour/day · **Plan:** Month 4, Week 2

## Goal

Practice the maintenance workflow—cordon, drain, maintain, and return a node—then understand the staged kubeadm upgrade process. All disruptive actions belong only on a disposable multi-node lab.

| Day | Focus |
|---|---|
| 1 | Node readiness and scheduling |
| 2 | Cordon and uncordon |
| 3 | Drain and Pod disruption |
| 4 | Maintenance readiness checklist |
| 5 | Hands-on kubeadm upgrade checks and dry-run rehearsal |
| 6 | Hands-on upgrade verification, failure detection, and recovery rehearsal |
| 7 | Review and cleanup |

## Safety and prerequisites

`drain` evicts workloads from a node; it can disrupt services and can be blocked by PodDisruptionBudgets or local storage. Do not run it on a production/shared cluster or a single-node learning cluster. Use disposable multi-node VMs with no important workloads. Back up state and verify recovery before any upgrade. Follow official documentation for the exact version transition; skip versions only when the version-specific policy explicitly permits it.

This continues the Week 13 Hyper-V kubeadm lab: control plane `ubuntu1` (`192.168.250.11`), workers `ubuntu2` (`192.168.250.12`) and `ubuntu3` (`192.168.250.13`). From the control-plane terminal, verify your Week 13 kubeconfig and run `kubectl get nodes -o wide` before each exercise. Use `ubuntu2` or `ubuntu3` for cordon/drain practice; do not drain `ubuntu1` in this single-control-plane cluster. Draining one worker at a time leaves the other worker available, subject to workload replicas and capacity.

## Core concepts

`cordon` marks a node unschedulable for new ordinary workloads. `drain` evicts eligible Pods so the node can be maintained. DaemonSet Pods are generally not evicted by drain; mirror/static Pods are also handled differently. After maintenance, `uncordon` permits scheduling again.

A kubeadm upgrade is staged: check version skew and release notes, upgrade the control plane according to the supported sequence, upgrade kubelet and client packages, then upgrade workers in a controlled order. Control-plane and kubelet versions have supported skew constraints.

## Day 1 — Inspect node state

```bash
kubectl get nodes -o wide
kubectl describe node NODE_NAME
kubectl get pods -A -o wide
```

Substitute an actual node name. Identify Ready conditions, taints, capacity, allocatable resources, and workloads assigned there. Do not modify it.

## Day 2 — Cordon in a disposable multi-node lab

Only if the lab has at least two worker-capable nodes and no important workloads:

```bash
kubectl cordon NODE_NAME
kubectl get nodes
```

The node should show `SchedulingDisabled`. Existing Pods continue running. Restore scheduling immediately:

```bash
kubectl uncordon NODE_NAME
```

Never cordon the only useful node in a cluster needed by other users.

## Day 3 — Safely Drain a Worker Node

**Goal:** Learn how to clear a worker node of eligible application Pods before maintenance.

**Where:** Run **every command below on ubuntu1**, using its Ubuntu terminal. The commands **target ubuntu2**; you do not need to open ubuntu2's terminal today. Do not run these commands in Windows PowerShell or WSL.

### Understand the difference

- **Cordon:** Prevent new ordinary Pods from being scheduled onto a node. Existing Pods stay.
- **Drain:** Cordon the node and evict eligible Pods already running there.
- **Uncordon:** Allow new Pods to be scheduled there again.

### Step 1: Verify the cluster

On **ubuntu1**, run:

```bash
export KUBECONFIG="$HOME/.kube/week13.conf"
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
kubectl get nodes
```

Expect server `https://192.168.250.11:6443` and three Ready nodes. Stop if the target differs or either worker is unhealthy. **Never drain ubuntu1 in this exercise.**

### Step 2: Inspect what would be affected

Still on **ubuntu1**, run:

```bash
kubectl get pods -A -o wide --field-selector spec.nodeName=ubuntu2
kubectl get pdb -A
kubectl get daemonsets -A
kubectl get deployments,statefulsets -A
```

Check for application Pods, disruption budgets, replica counts, and local data. If application Pods exist, inspect their owner and volumes before proceeding:

```bash
kubectl -n NAMESPACE describe pod POD_NAME
```

Replace both placeholders with values from the Pod list. Stop if workloads or data are important or unfamiliar. A Deployment can recreate an evicted Pod; an unmanaged Pod cannot automatically be replaced.

### Step 3: Drain ubuntu2

Only after those checks pass, run on **ubuntu1**:

```bash
kubectl drain ubuntu2 --ignore-daemonsets --timeout=120s
```

This prevents new ordinary scheduling and evicts eligible Pods. `--ignore-daemonsets` leaves DaemonSet Pods such as Flannel and kube-proxy running. **It does not shut down the VM.**

If drain reports a blocker or times out, stop and inspect the message. Do not add `--force` or `--delete-emptydir-data` to bypass it. A failed drain can still leave ubuntu2 cordoned and some Pods already evicted; inspect the state before deciding how to continue.

### Step 4: Observe the result

On **ubuntu1**, run:

```bash
kubectl get nodes
kubectl get pods -A -o wide --field-selector spec.nodeName=ubuntu2
```

Expect `ubuntu2` to show **`Ready,SchedulingDisabled`**. Flannel and kube-proxy may remain. Since you deleted the Week 13 application, there may be no application Pods to move; this is normal.

### Step 5: Restore scheduling

This is a maintenance simulation; do not reboot or upgrade the worker. On **ubuntu1**, run:

```bash
kubectl uncordon ubuntu2
kubectl get nodes
```

Expect ubuntu2 to return to **Ready**, without `SchedulingDisabled`. Uncordoning permits new scheduling; it does not automatically move Pods back.

**Done when:** You can explain cordon versus drain, identify which Pods stayed, and confirm ubuntu2 is schedulable again.

## Day 4 — Node maintenance checklist

**Goal:** Rehearse a complete worker maintenance workflow with an application you can test before, during, and after the drain. Allow about one hour; image downloads may take longer.

**Today's target is ubuntu2, not ubuntu1.** This is a simulation: do not reboot, upgrade packages, restart services, or change configuration. The maintenance activity is read-only inspection of ubuntu2's kubelet and containerd services.

### What does "confirm node identity/context" mean?

There are three separate questions to answer before changing anything:

| Question | How you check | Expected in this exercise |
|---|---|---|
| Which VM am I typing commands on? | `hostname` | `ubuntu1` for cluster commands; `ubuntu2` only for local service inspection |
| Which cluster will kubectl change? | Inspect its context and API server | Your Week 13 kubeconfig, server `https://192.168.250.11:6443` |
| Which node will the command affect? | Read the node argument and compare its IP | `ubuntu2`, IP `192.168.250.12` |

A kubectl **context** selects a cluster, a client identity, and optionally a default namespace. It does not tell you which VM your terminal is on. The node argument is also independent: `kubectl drain ubuntu2` runs on ubuntu1 but targets ubuntu2.

### Step 1: Verify the management terminal, cluster, and target

**Where: ubuntu1's Ubuntu terminal**, through Hyper-V Connect or SSH. Not Windows PowerShell or WSL. Run:

```bash
hostname
export KUBECONFIG="$HOME/.kube/week13.conf"
kubectl config current-context
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
kubectl get nodes -o wide
kubectl describe node ubuntu1
```

**Expected:** Hostname `ubuntu1`, context `kubernetes-admin@kubernetes`, API address `https://192.168.250.11:6443`, and all three nodes Ready with their known `.11`, `.12`, and `.13` addresses. Neither worker should show `SchedulingDisabled`. The ubuntu1 description should still include the control-plane `NoSchedule` taint; do not remove it. That leaves ubuntu2 and ubuntu3 as the two application nodes for this lab.

Stop if any identity, address, or health check differs. Context names are not globally unique, so check the server address as well as the context name. Never use `kubectl config view --raw` to share credentials.

### Step 2: Create a small, isolated application

**Where: ubuntu1.** First check whether the practice namespace already exists:

```bash
kubectl get namespace week14-maintenance --ignore-not-found
```

No output means the name is unused. If it exists, inspect it and continue only if it contains your disposable Day 4 resources. Do not overwrite or delete unfamiliar work.

```bash
mkdir -p ~/k8s-study/week14
cd ~/k8s-study/week14
kubectl create namespace week14-maintenance
nano maintenance-demo.yaml
```

Paste the complete manifest below into Nano. **Use spaces, not tabs, and preserve the indentation exactly.** Copy only the YAML content, not the Markdown fence lines. Save with Ctrl+O, Enter, and exit with Ctrl+X. If the file already exists, inspect it before replacing its contents.

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: web
  namespace: week14-maintenance
spec:
  replicas: 2
  selector:
    matchLabels:
      app: maintenance-web
  template:
    metadata:
      labels:
        app: maintenance-web
    spec:
      affinity:
        podAntiAffinity:
          requiredDuringSchedulingIgnoredDuringExecution:
            - labelSelector:
                matchLabels:
                  app: maintenance-web
              topologyKey: kubernetes.io/hostname
      containers:
        - name: nginx
          image: nginx:stable-alpine
          ports:
            - containerPort: 80
          readinessProbe:
            httpGet:
              path: /
              port: 80
          resources:
            requests:
              cpu: 50m
              memory: 32Mi
            limits:
              memory: 128Mi
---
apiVersion: v1
kind: Service
metadata:
  name: web
  namespace: week14-maintenance
spec:
  selector:
    app: maintenance-web
  ports:
    - port: 80
      targetPort: 80
---
apiVersion: policy/v1
kind: PodDisruptionBudget
metadata:
  name: web-budget
  namespace: week14-maintenance
spec:
  minAvailable: 1
  selector:
    matchLabels:
      app: maintenance-web
```

**Read the rules before applying:** Two replicas provide two web Pods. Required anti-affinity prevents them from sharing a node. With the control plane tainted, one should run on each worker. The PDB requires at least one matching Pod to remain available during eviction. It does not create replacement Pods or protect against an unexpected VM failure.

**Validate first, on ubuntu1:** This checks YAML and API validation without creating or changing the resources:

```bash
kubectl apply --dry-run=server -f maintenance-demo.yaml
```

Expect successful dry-run messages for the Deployment, Service, and PodDisruptionBudget. If validation fails, stop before applying. For a YAML parsing error, display hidden characters in your file:

```bash
sed -n '1,80l' maintenance-demo.yaml
```

Here `\t` indicates a tab and `$` marks the end of a line; `$` is normal. Correct tabs and indentation in Nano using the manifest above. Fields such as `image` must align with `name` in their container entry, and `targetPort` must align with `port`. Rerun the dry run after correcting the file.

**Only after all three resources pass validation**, apply and inspect:

```bash
kubectl apply -f maintenance-demo.yaml
kubectl -n week14-maintenance rollout status deployment/web --timeout=180s
kubectl -n week14-maintenance get pods -o wide
kubectl -n week14-maintenance get pdb
```

**Expected:** Two Ready web Pods, one on ubuntu2 and one on ubuntu3. The PDB should show `MIN AVAILABLE: 1` and `ALLOWED DISRUPTIONS: 1` once status has updated. If not, stop and inspect the Pods with `kubectl -n week14-maintenance describe pods`. Do not weaken placement rules or delete the PDB to make drain succeed.

### Step 3: Check the application and all existing workloads

**Where: ubuntu1.** Run a short-lived client request:

```bash
kubectl -n week14-maintenance run check-before --image=busybox:1.36 --restart=Never --rm -i --command -- wget -T 5 -qO- http://web/
```

This creates a temporary client Pod, performs an HTTP request to the Service, and removes that client afterward. Expect HTML containing `Welcome to nginx!`. Verify the temporary client is gone before draining; an unmanaged client Pod could otherwise block drain. If the request fails or the Pod is not removed, inspect it before continuing.

Drain affects the whole node, not just this namespace. Inspect everything on ubuntu2:

```bash
kubectl get pods -A -o wide --field-selector spec.nodeName=ubuntu2
kubectl get pdb -A
kubectl get deployments,statefulsets -A
kubectl get daemonsets -A
```

Apply Day 3's owner, volume, and disruption checks to any additional application Pods. Stop if unfamiliar workloads, important local data, or another PDB could be affected. Confirm ubuntu3 has enough capacity and the demo has two Ready replicas before proceeding.

### Step 4: Cordon and drain ubuntu2

**Where: ubuntu1.** Run each command separately:

```bash
kubectl cordon ubuntu2
kubectl get node ubuntu2
kubectl drain ubuntu2 --ignore-daemonsets --timeout=120s
```

Expect `SchedulingDisabled`, followed by a successful drain. Drain already includes cordon; the separate cordon here makes the two effects easier to observe. Flannel and kube-proxy remain on ubuntu2 because they are DaemonSet Pods. Do not add `--force`, `--disable-eviction`, or `--delete-emptydir-data` to bypass a blocker.

```bash
kubectl -n week14-maintenance get pods -o wide
kubectl -n week14-maintenance get pdb
```

**Expected during the drain:** The web Pod on ubuntu2 is evicted. The Deployment creates a replacement, but it stays **Pending** because ubuntu2 is cordoned and required anti-affinity prevents sharing ubuntu3 with the surviving web Pod. One Ready replica on ubuntu3 satisfies this demo's PDB. `ALLOWED DISRUPTIONS` should become `0` once status updates.

Test that the remaining replica serves traffic:

```bash
kubectl -n week14-maintenance run check-during --image=busybox:1.36 --restart=Never --rm -i --command -- wget -T 5 -qO- http://web/
```

Expect the Nginx page. This is a point-in-time availability check, not a guarantee of zero failed requests during every eviction. If drain times out, inspect its message and the current node/Pod state before proceeding; it may already have evicted some Pods and left the node cordoned.

### Step 5: Inspect the worker locally

**Switch to ubuntu2's Ubuntu console or SSH terminal.** Run:

```bash
hostname
ip -br addr
systemctl is-active kubelet
systemctl is-active containerd
```

Expect hostname `ubuntu2`, address `192.168.250.12/24`, and both services `active`. These `systemctl` commands inspect the machine where you type them; running them on ubuntu1 would inspect ubuntu1, not ubuntu2.

If either service is not active, inspect its logs on **ubuntu2**:

```bash
sudo journalctl -u kubelet -n 50 --no-pager
sudo journalctl -u containerd -n 50 --no-pager
```

Stop and investigate any fault before restoring scheduling. Do not restart services simply to complete this simulation. In real maintenance, an approved change would happen at this stage; today, read-only inspection is sufficient.

### Step 6: Restore scheduling and verify recovery

**Switch back to ubuntu1's terminal.** Do not run these kubectl commands on the worker, whose user account has no administrator kubeconfig.

```bash
hostname
export KUBECONFIG="$HOME/.kube/week13.conf"
kubectl get nodes -o wide
kubectl describe node ubuntu2
```

Confirm ubuntu2 remains Ready, without memory/disk/PID pressure, and ubuntu3 is still healthy. Then restore scheduling:

```bash
kubectl uncordon ubuntu2
kubectl -n week14-maintenance rollout status deployment/web --timeout=180s
kubectl get nodes
kubectl -n week14-maintenance get pods -o wide
kubectl -n week14-maintenance get pdb
kubectl -n kube-flannel get pods -o wide
kubectl -n kube-system get pods -o wide
kubectl -n week14-maintenance run check-after --image=busybox:1.36 --restart=Never --rm -i --command -- wget -T 5 -qO- http://web/
```

Expect three Ready nodes without `SchedulingDisabled`, two Ready web replicas on different workers, healthy system Pods, and the Nginx response. Here the Pending replacement can now schedule onto ubuntu2. In general, uncordon permits scheduling; it does not automatically move existing running Pods back.

### Step 7: Record evidence and clean up only the demo

**Where: ubuntu1.** Write down the management VM, API endpoint, maintenance target, before/during/after replica counts, PDB behavior, worker service status, and HTTP results. This is your completed maintenance checklist.

After confirming the API server is still your lab endpoint, remove only this exercise's namespace:

```bash
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
kubectl delete namespace week14-maintenance
kubectl get nodes
```

Do not delete system namespaces, reset Kubernetes, or remove VMs. All three nodes should remain Ready and schedulable, except ubuntu1's intentional control-plane taint.

**Done when:** You can distinguish the terminal's host, kubectl's cluster context, and the target node; complete the simulation; verify the application recovered; and leave ubuntu2 uncordoned.

## Day 5 — Hands-on kubeadm Upgrade Checks and Dry Run

**Goal:** Inspect the real cluster, identify available package versions, run kubeadm's upgrade planning checks, and rehearse its actions without upgrading the cluster. Allow about 60 minutes.

**What this lab does and does not do:** You will execute real commands and keep evidence files. You will not install packages, change repositories, drain nodes, renew live certificates, or perform a real Kubernetes upgrade. The dry run uses the installed kubeadm version as a same-version rehearsal; it does not prove a future version upgrade will succeed. Day 6 uses today's evidence to plan a specific supported upgrade.

**Before starting:** Finish Day 4 and resolve stuck Pods or runtime/AppArmor errors. Both workers must be uncordoned and healthy. A successful plan is not a substitute for an etcd backup, application-data backups, or a tested recovery process. Those are mandatory before a future real upgrade, not something to skip because this dry run succeeds.

### Step 1: Verify the cluster and record a baseline

**Where: ubuntu1's Ubuntu terminal**, not Windows PowerShell, WSL, ubuntu2, or ubuntu3.

```bash
hostname
export KUBECONFIG="$HOME/.kube/week13.conf"
kubectl config current-context
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
kubectl get nodes -o wide
kubectl get --raw='/readyz?verbose'
```

Expect hostname `ubuntu1`, context `kubernetes-admin@kubernetes`, API server `https://192.168.250.11:6443`, three Ready nodes, and successful API readiness checks. Neither worker should show `SchedulingDisabled`. Stop if these conditions are not met; do not upgrade or silently uncordon a node that is still undergoing maintenance.

Create a new private evidence directory. Keep using this ubuntu1 terminal so its variables remain available:

```bash
umask 077
LAB_DIR="$HOME/k8s-study/week14/day05-$(date +%Y%m%d-%H%M%S)"
mkdir -p "$LAB_DIR"
cd "$LAB_DIR"
kubectl get nodes -o custom-columns=NAME:.metadata.name,KUBELET:.status.nodeInfo.kubeletVersion > node-versions-before.txt
kubectl version -o yaml > client-server-before.yaml
kubectl get pods -A -o wide > pods-before.txt
```

These commands save a baseline without changing the cluster. `umask 077` restricts permissions on new files in this shell. Plan and dry-run output may contain configuration details; keep the directory private and never share complete credentials or private keys.

### Step 2: Compare the installed packages on all three VMs

**Where: run this block once inside each VM**, using three separate consoles or SSH sessions. Do not copy ubuntu1's administrator kubeconfig to the workers.

```bash
hostname
dpkg-query -W kubeadm kubelet kubectl
apt-mark showhold
kubeadm version -o short
kubelet --version
systemctl is-active kubelet
systemctl is-active containerd
swapon --show
```

Your last verified baseline was Kubernetes `1.37.2-1.1` on all three VMs. Treat the current command output as authoritative if versions have since changed. Expect held Kubernetes packages, active services, and no active swap.

Write a three-row inventory in your notes: hostname, kubeadm version, kubelet version, kubectl package version, and any mismatch. Installed package versions, running kubelet versions, and the API server version are distinct checks; a package installation alone does not prove the running component changed.

For today's matched-version lab, investigate unexpected differences before proceeding. In real upgrades, temporary version differences can be supported, but only within the version-specific skew policy. Workers' `kubectl get nodes` is not a prerequisite: their user accounts do not have the management kubeconfig.

### Step 3: Inspect the repository and available versions

**Where: return to the same ubuntu1 terminal.**

```bash
grep -R 'pkgs.k8s.io' /etc/apt/sources.list.d
apt-cache madison kubeadm kubelet kubectl
```

Expect the configured minor-version repository, originally `v1.37`, and package versions such as `1.37.2-1.1`. The list comes from the local APT cache. If it is stale and repository access is available, refresh metadata only:

```bash
sudo apt-get update
apt-cache madison kubeadm kubelet kubectl
```

`apt-get update` refreshes package indexes; it does not install or upgrade packages. Do not run `apt upgrade`, unhold packages, edit the repository, or select an invented version today. If only your installed patch is available, record that; you do not need a newer release to complete this rehearsal.

**Explain in your notes:** A patch upgrade stays within a minor release, such as `1.37.x` to a later `1.37.y`. A minor upgrade goes to the next supported minor release and requires the corresponding repository and procedure. Skipping minor releases is unsupported for kubeadm upgrades. Check the [official upgrade procedure](https://kubernetes.io/docs/tasks/administer-cluster/kubeadm/kubeadm-upgrade/) for the actual source and target versions rather than assuming a future minor is available.

### Step 4: Check certificates and execute the upgrade plan

**Where: ubuntu1 only.**

```bash
sudo kubeadm certs check-expiration
sudo kubeadm upgrade plan --kubeconfig=/etc/kubernetes/admin.conf
```

The first command reports certificate expiry; it does not renew certificates. The second inspects cluster upgrade readiness and reports current components, possible targets, and configuration compatibility. It requires the control-plane administrator configuration, so it is not a worker command.

**Expected:** A plan with component/version tables or a message indicating that no newer supported version is currently available. Read warnings about updating the kubeadm tool before executing any proposed target upgrade. Do not copy suggested `upgrade apply` commands from the output and run them.

**Important:** Upgrade planning is not necessarily a purely read-only API operation. Its health checks can create a temporary Job/Pod in `kube-system`. That is expected; it does not upgrade the control plane. If a Job remains or fails, inspect it rather than deleting system workloads or bypassing the check.

You can inspect recent evidence on ubuntu1 with:

```bash
kubectl -n kube-system get jobs,pods
kubectl -n kube-system get events --sort-by=.metadata.creationTimestamp
```

Record the current API version, suggested target versions, component configuration warnings, and any health-check result. If the plan fails, stop and diagnose the actual message. Typical boundaries are API access, node readiness, image/registry access, and health-check Pod scheduling. Do not add `--ignore-preflight-errors`, `--force`, or experimental-release flags to manufacture success.

If the failure is only a release-information lookup and you need an explicitly versioned inspection, the command supports a version argument. On ubuntu1, using the installed version avoids that internet lookup, but does not bypass cluster health checks:

```bash
CURRENT_VERSION=$(kubeadm version -o short)
sudo kubeadm upgrade plan "$CURRENT_VERSION" --kubeconfig=/etc/kubernetes/admin.conf
```

This does not discover newer releases. Note the limitation in your evidence rather than calling it a completed future-version upgrade plan.

### Step 5: Rehearse actions without applying an upgrade

**Where: ubuntu1 only, after the readiness checks succeed.** Confirm the dry-run option exists:

```bash
sudo kubeadm upgrade apply --help
```

Find `--dry-run`, which means output the actions without applying the upgrade. In the same terminal, run:

```bash
CURRENT_VERSION=$(kubeadm version -o short)
printf 'Rehearsal version: %s\n' "$CURRENT_VERSION"
sudo kubeadm upgrade apply "$CURRENT_VERSION" --dry-run --kubeconfig=/etc/kubernetes/admin.conf
```

**The `--dry-run` flag is mandatory. Never omit it.** This uses your installed version, not an unverified future target. Do not run `kubeadm init`, `kubeadm join`, `kubeadm upgrade node`, or a live `kubeadm upgrade apply` during this exercise.

Expect output describing proposed preflight checks, manifests, configuration updates, and upgrade phases. Dry-run implementations can use temporary local files; the key point is that this command must not apply new live control-plane manifests or upgrade live components. It may show proposed actions related to certificates, etcd, CoreDNS, or kube-proxy without actually performing them. If it reports an error, stop: do not retry without `--dry-run`.

Identify three proposed actions in your notes and explain each in plain English. For example: replacing an API server static Pod manifest would change the desired control-plane container configuration during a real upgrade. Do not share full dry-run output without checking it for sensitive configuration.

### Step 6: Verify the running versions did not change

**Where: ubuntu1, still in the evidence directory from Step 1.** If you opened a new terminal, restore `KUBECONFIG` and navigate to that directory before running the comparisons.

```bash
kubectl get nodes -o custom-columns=NAME:.metadata.name,KUBELET:.status.nodeInfo.kubeletVersion > node-versions-after.txt
kubectl version -o yaml > client-server-after.yaml
diff -u node-versions-before.txt node-versions-after.txt
diff -u client-server-before.yaml client-server-after.yaml
kubectl get nodes
kubectl get pods -A -o wide
kubectl get --raw='/readyz'
```

Expect no version differences, three Ready nodes without `SchedulingDisabled` on the workers, and healthy system Pods. No `diff` output means the files match. A temporary planning Job may explain a difference in the overall Pod list; do not mistake it for a Kubernetes version change. Investigate unexpected changes rather than assuming the dry run upgraded anything.

### Step 7: Write the real upgrade order and stop here

**Where: ubuntu1 for notes; no live upgrade commands in this step.** Create an evidence note:

```bash
nano upgrade-readiness.md
```

Record current versions for each node, repository minor version, available package versions, plan result, certificate findings, three dry-run actions, unchanged-version verification, unresolved blockers, and the following location map:

| Future upgrade stage | Where the command would run | What you must understand |
|---|---|---|
| Inspect readiness and backup/recovery prerequisites | ubuntu1 and the separate backup destination | The one control plane has no failover; an outage affects API access |
| Upgrade kubeadm and then the first control plane | ubuntu1 | An actual upgrade needs an explicitly chosen supported target and matching official instructions |
| Maintain the control-plane kubelet/client | ubuntu1 | Follow the documented drain/package/restart sequence; not today's worker-only drain simulation |
| Drain worker ubuntu2 | kubectl on ubuntu1, targeting ubuntu2 | Verify workload replicas, PDBs, capacity, and runtime cleanup first |
| Upgrade that worker's packages/configuration | inside ubuntu2 | Follow the documented kubeadm node and kubelet package sequence |
| Verify and uncordon ubuntu2 | kubectl on ubuntu1 | Return one worker to health before proceeding |
| Repeat worker maintenance | ubuntu3 locally; kubectl management on ubuntu1 | Never upgrade both workers blindly in parallel |

This table is an execution-location map, not a complete live upgrade procedure. For the actual order within each stage, use the [version-specific upgrade guide](https://kubernetes.io/docs/tasks/administer-cluster/kubeadm/kubeadm-upgrade/) and [Linux worker upgrade guide](https://kubernetes.io/docs/tasks/administer-cluster/kubeadm/upgrading-linux-nodes/).

**Done when:** You have inspected all three nodes, run the plan, completed an explicitly flagged same-version dry run, verified versions did not change, and written the next-step inventory. Keep the private evidence directory for Day 6. No namespace cleanup, unholding packages, live certificate renewal, or actual upgrade is required today.

## Day 6 — Hands-on Upgrade Verification and Recovery Rehearsal

**Goal:** Build an evidence-based upgrade runbook and prove that your verification checks can detect and recover from an application-access failure. Allow about 60 minutes.

**Where:** Run **every command today on ubuntu1**, inside its Ubuntu terminal or an SSH session to it. Do not run these commands on workers, Windows PowerShell, or WSL. The scheduler places the example application's Pods on eligible workers; you do not need to open a worker terminal today.

**Scope:** This is not a real Kubernetes upgrade. Day 5 tested kubeadm's planning and dry-run behavior; today tests your operational checks. You will create a disposable application, deliberately break only its Service selector, detect the failure, restore the selector, and record a go/no-go decision. Do not install packages, edit kube-system, stop services, drain nodes, restore etcd, or apply a live upgrade.

### Step 1: Confirm the lab and save today's baseline

**Where: ubuntu1.**

```bash
hostname
export KUBECONFIG="$HOME/.kube/week13.conf"
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
kubectl get nodes -o wide
kubectl get --raw='/readyz'
kubectl -n kube-system get pods -o wide
kubectl -n kube-flannel get pods -o wide
```

Expect ubuntu1, server `https://192.168.250.11:6443`, three Ready nodes, API response `ok`, and healthy system/network Pods. Both workers must be uncordoned. Stop and resolve existing failures before introducing a deliberate fault; otherwise you cannot distinguish your test from an unrelated problem.

Find and review your Day 5 `upgrade-readiness.md` note:

```bash
ls -d "$HOME"/k8s-study/week14/day05-*
```

Open the note in your actual Day 5 directory with Nano. If it is missing, complete Day 5 before claiming upgrade readiness. Create a separate directory for today's evidence and stay in this terminal:

```bash
umask 077
LAB_DIR="$HOME/k8s-study/week14/day06-$(date +%Y%m%d-%H%M%S)"
mkdir -p "$LAB_DIR"
cd "$LAB_DIR"
kubectl get nodes -o custom-columns=NAME:.metadata.name,KUBELET:.status.nodeInfo.kubeletVersion > node-versions-before.txt
kubectl version -o yaml > client-server-before.yaml
```

### Step 2: Choose a real candidate, or record that none is available

**Where: ubuntu1.** Inspect, but do not modify, the repository and package versions:

```bash
kubeadm version -o short
grep -R 'pkgs.k8s.io' /etc/apt/sources.list.d
apt-cache madison kubeadm kubelet kubectl
```

Compare with Day 5's plan. For this exercise, select a later stable **patch** in the currently configured minor only if that exact version exists for all three packages and the official documentation supports the transition. Write down both the Kubernetes version, such as `v1.37.y`, and its exact APT package version including the suffix. Here `y` is explanatory notation, not a value to type or a promise that a newer release exists.

If the installed version is the newest available, write **"No newer candidate available; verification rehearsal only."** Continue the disposable application exercise, but do not invent a target, downgrade, or change repositories. A future minor-version upgrade requires separately checking that the release exists and following its version-specific procedure; skipping minors is unsupported.

Review release notes, [version-skew policy](https://kubernetes.io/releases/version-skew-policy/), and the [upgrade procedure](https://kubernetes.io/docs/tasks/administer-cluster/kubeadm/kubeadm-upgrade/) for any real candidate. The rehearsal below works without changing your installed versions.

### Step 3: Deploy a disposable application and verify it works

**Where: ubuntu1.** Use a new namespace so the fault does not affect Day 4 or system components:

```bash
kubectl get namespace week14-upgrade-rehearsal --ignore-not-found
```

Expect no output. If it exists, inspect it before reusing it; do not overwrite or delete unfamiliar resources. The following creation block assumes it is a new namespace:

```bash
kubectl create namespace week14-upgrade-rehearsal
nano verification-app.yaml
```

Paste only the following YAML, using spaces rather than tabs. Save with Ctrl+O, Enter, then exit with Ctrl+X:

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: web
  namespace: week14-upgrade-rehearsal
spec:
  replicas: 2
  selector:
    matchLabels:
      app: upgrade-probe
  template:
    metadata:
      labels:
        app: upgrade-probe
    spec:
      containers:
        - name: nginx
          image: nginx:stable-alpine
          ports:
            - containerPort: 80
          readinessProbe:
            httpGet:
              path: /
              port: 80
          resources:
            requests:
              cpu: 50m
              memory: 32Mi
            limits:
              memory: 128Mi
---
apiVersion: v1
kind: Service
metadata:
  name: web
  namespace: week14-upgrade-rehearsal
spec:
  selector:
    app: upgrade-probe
  ports:
    - port: 80
      targetPort: 80
```

Validate first; do not proceed on a YAML/API validation error:

```bash
kubectl apply --dry-run=server -f verification-app.yaml
```

After both objects pass:

```bash
kubectl apply -f verification-app.yaml
kubectl -n week14-upgrade-rehearsal rollout status deployment/web --timeout=180s
kubectl -n week14-upgrade-rehearsal get pods --show-labels -o wide
kubectl -n week14-upgrade-rehearsal get service web
kubectl -n week14-upgrade-rehearsal get endpointslices -l kubernetes.io/service-name=web
```

Expect two Ready application Pods labeled `app=upgrade-probe`, a ClusterIP Service on port 80, and ready backend addresses matching the Pods. Placement across different workers is not guaranteed by this manifest and is not the goal of today's fault test.

Perform a functional check from a temporary client:

```bash
kubectl -n week14-upgrade-rehearsal run verify-before --image=busybox:1.36 --restart=Never --rm -i --command -- sh -c 'nslookup web.week14-upgrade-rehearsal.svc.cluster.local && wget -T 5 -qO- http://web/'
```

Expect DNS to resolve to the Service's ClusterIP and HTTP to return `Welcome to nginx!`. `&&` runs the HTTP request only if the lookup succeeds. `--rm -i` attaches to the temporary Pod and removes it when finished. If this baseline fails, stop and investigate rather than injecting the fault.

### Step 4: Introduce one fault and prove that health checks detect it

**Where: ubuntu1. This changes only the disposable web Service.** First save its working state:

```bash
kubectl -n week14-upgrade-rehearsal get service web -o yaml > service-before.yaml
```

Change the selector to a label value that none of the demo Pods have:

```bash
kubectl -n week14-upgrade-rehearsal patch service web --type=merge -p '{"spec":{"selector":{"app":"deliberately-missing"}}}'
kubectl -n week14-upgrade-rehearsal describe service web
kubectl -n week14-upgrade-rehearsal get endpointslices -l kubernetes.io/service-name=web
```

The EndpointSlice controller updates asynchronously. If old backend addresses still appear, watch until the endpoints are empty, then press Ctrl+C to stop the watch:

```bash
kubectl -n week14-upgrade-rehearsal get endpointslices -l kubernetes.io/service-name=web --watch
```

Now compare infrastructure health with application health:

```bash
kubectl get nodes
kubectl get --raw='/readyz'
kubectl -n week14-upgrade-rehearsal get deployment web
kubectl -n week14-upgrade-rehearsal run verify-broken --image=busybox:1.36 --restart=Never --rm -i --command -- sh -c 'nslookup web.week14-upgrade-rehearsal.svc.cluster.local && wget -T 5 -O- http://web/'
```

**Expected:** Nodes remain Ready, the API reports `ok`, and the Deployment still has two available replicas. DNS still resolves the Service name, but HTTP fails because there are no selected backends. Depending on Service routing behavior, wget may show refusal or timeout and kubectl may report a nonzero exit code. This failure is intentional; it is not evidence that the cluster needs a reset.

Record: **"NO-GO: application HTTP failed despite healthy nodes/API. Stop further maintenance and investigate Service selection."** Do not treat successful DNS, Ready nodes, or successful package commands as sufficient proof of application availability.

If the temporary test Pod remains after an interrupted command, inspect its status. Delete only that known test Pod if needed, not any system Pods or unrelated workloads. Do not leave the fault active while moving on to another exercise.

### Step 5: Repair the known cause and verify recovery

**Where: ubuntu1.** Restore the original selector; do not modify Pod labels or remove networking:

```bash
kubectl -n week14-upgrade-rehearsal patch service web --type=merge -p '{"spec":{"selector":{"app":"upgrade-probe"}}}'
kubectl -n week14-upgrade-rehearsal get endpointslices -l kubernetes.io/service-name=web
```

If necessary, watch as in Step 4 until the ready Pod addresses return, then stop the watch with Ctrl+C. Repeat the functional test:

```bash
kubectl -n week14-upgrade-rehearsal run verify-after --image=busybox:1.36 --restart=Never --rm -i --command -- sh -c 'nslookup web.week14-upgrade-rehearsal.svc.cluster.local && wget -T 5 -qO- http://web/'
```

Expect the Service name to resolve and the Nginx page to return. Record the fault, failed acceptance check, exact correction, and recovered result. This is a rollback of the deliberate **Service configuration change**, not a Kubernetes or etcd downgrade procedure.

### Step 6: Write an executable-location runbook and go/no-go record

**Where: ubuntu1, in today's evidence directory.**

```bash
nano upgrade-runbook.md
```

Use the following template. Fill it from observed outputs rather than marking untested items complete:

```text
Current API server version:
Current kubeadm/kubelet/kubectl versions on ubuntu1, ubuntu2, ubuntu3:
Candidate Kubernetes version and exact package version, or none available:
Official procedure and release notes checked:
Flannel/runtime/OS compatibility checked for that target:
Day 5 plan and dry-run result; limitations:
Etcd snapshot location outside ubuntu1 and restore-test evidence:
Application volume/database backup evidence, or reason not applicable:
Permitted maintenance window and expected single-control-plane outage:
Node order: ubuntu1 control plane, then ubuntu2, then ubuntu3:
Where each package, kubeadm, drain, verification, and uncordon step runs:
Acceptance checks: API readiness, node health, system Pods, ready endpoints, DNS, HTTP:
Observed failure: missing Service backends, HTTP fails while DNS/API work:
Observed recovery: selector restored, endpoints return, HTTP succeeds:
Stop criteria and escalation/recovery owner:
Actual-upgrade decision: GO or NO-GO, with evidence and missing prerequisites:
```

For a future upgrade, cluster-management kubectl commands run on ubuntu1, while worker package and kubeadm node operations run inside that specific worker. Use Day 5's location map and the official version-specific procedure; this template is not authorization to perform the upgrade now.

If no verified etcd backup/restore test exists, or there is no supported target, write **NO-GO for an actual upgrade**. A successful application rehearsal does not satisfy those missing prerequisites. A Kubernetes downgrade or an etcd restore is not the same as undoing a Service selector; do not improvise either on this cluster. Plan recovery separately before any live upgrade.

### Step 7: Confirm unchanged versions and clean up only today's app

**Where: ubuntu1.**

```bash
kubectl get nodes -o custom-columns=NAME:.metadata.name,KUBELET:.status.nodeInfo.kubeletVersion > node-versions-after.txt
kubectl version -o yaml > client-server-after.yaml
diff -u node-versions-before.txt node-versions-after.txt
diff -u client-server-before.yaml client-server-after.yaml
kubectl get nodes
```

Expect no version differences and all nodes Ready. Then verify the API address again and delete only today's disposable namespace:

```bash
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
kubectl delete namespace week14-upgrade-rehearsal
kubectl get namespace week14-upgrade-rehearsal --ignore-not-found
kubectl get pods -A -o wide
```

No output from the namespace check means cleanup completed. If deletion remains stuck, inspect Events and the affected node's runtime/AppArmor evidence; do not force-delete resources or disable protections. Preserve the local evidence directory and runbook, which are not stored in the deleted namespace.

**Done when:** You have a real version inventory/candidate decision, a tested DNS/HTTP baseline, an intentionally detected failure, verified recovery, unchanged Kubernetes versions, and a completed runbook with an honest go/no-go decision. No live Kubernetes upgrade was performed.

## Day 7 — Review

Explain the difference between cordon and drain; list drain prechecks and the sequence for returning a node to service. Create an upgrade runbook with explicit version and rollback decisions. Leave shared environments unchanged.

## Check yourself

1. Does cordon evict existing Pods?
2. Why can a PodDisruptionBudget block drain?
3. Why must upgrades follow version-specific steps?

**Answers:** No; it prevents new scheduling. PDBs protect availability by limiting concurrent voluntary disruptions. Version skew, package methods, and upgrade order vary.

## References

- [Safely drain a node](https://kubernetes.io/docs/tasks/administer-cluster/safely-drain-node/)
- [Node management](https://kubernetes.io/docs/concepts/architecture/nodes/)
- [kubeadm upgrade](https://kubernetes.io/docs/tasks/administer-cluster/kubeadm/kubeadm-upgrade/)

## Appendix A — Day 5 Upgrade Evidence: Commands and Notes

Use this appendix while completing Day 5. It maps each requested note to a command, where to run it, and what to record. These are inspection and planning commands; the dry run is explicitly non-mutating. **They do not perform a real Kubernetes upgrade.**

### A1. Record installed and running versions

**Inside each Ubuntu VM**, run once on ubuntu1, ubuntu2, and ubuntu3:

```bash
hostname
dpkg-query -W -f='${Package} ${Version}\n' kubeadm kubelet kubectl
kubeadm version -o short
kubelet --version
```

Record one row for each node. Example based on the lab's previously reported versions; replace with current output:

| Node | kubeadm package | kubeadm reported | kubelet reported | kubectl package |
|---|---|---|---|---|
| ubuntu1 | `1.37.2-1.1` | `v1.37.2` | `v1.37.2` | `1.37.2-1.1` |
| ubuntu2 | `1.37.2-1.1` | `v1.37.2` | `v1.37.2` | `1.37.2-1.1` |
| ubuntu3 | `1.37.2-1.1` | `v1.37.2` | `v1.37.2` | `1.37.2-1.1` |

Package versions describe what APT installed; `kubelet --version` reports the binary version; the API server's version is checked separately from ubuntu1. Do not copy a worker's admin kubeconfig just to run `kubectl` there.

**On ubuntu1**, with the Week 13 kubeconfig set:

```bash
export KUBECONFIG="$HOME/.kube/week13.conf"
kubectl version -o yaml
kubectl get nodes -o custom-columns=NAME:.metadata.name,KUBELET:.status.nodeInfo.kubeletVersion
```

Record the server/API version and each node-reported kubelet version. These are the cluster's current running versions.

### A2. Record repository channel and available package versions

**Inside each Ubuntu VM**, inspect the configured package source:

```bash
grep -R 'pkgs.k8s.io/core:/stable:' /etc/apt/sources.list.d
apt-cache madison kubeadm kubelet kubectl
```

The repository URL identifies the configured Kubernetes minor channel, for example `v1.37`. `apt-cache madison` lists versions currently visible in that VM's APT package metadata. Compare all three nodes; note the candidate version and exact package suffix, or record **no newer candidate available**.

If the package list may be stale, **inside the VM being checked**, refresh indexes and repeat the query:

```bash
sudo apt-get update
apt-cache madison kubeadm kubelet kubectl
```

`apt-get update` refreshes indexes only; it does not install or upgrade packages. Do not unhold packages, change repositories, install a candidate, or run `apt upgrade` as part of this appendix.

A patch upgrade changes the patch number within a minor series (for example, `1.37.x` to a later `1.37.y`). A minor upgrade changes the minor series and must follow the version-specific procedure. Skipping minor versions is unsupported for kubeadm upgrades. Check the [official upgrade guide](https://kubernetes.io/docs/tasks/administer-cluster/kubeadm/kubeadm-upgrade/) and [version-skew policy](https://kubernetes.io/releases/version-skew-policy/) for the actual source and target; do not assume a future version exists in your repository.

### A3. Record the kubeadm upgrade plan result

**On ubuntu1 only**, run:

```bash
sudo kubeadm upgrade plan --kubeconfig=/etc/kubernetes/admin.conf
```

Record whether the cluster is reported upgradeable, the current and suggested target versions, warnings, compatibility/configuration findings, and any failed checks. This command checks readiness and reports possible upgrades; it does not apply one. It may create a temporary health-check Job or Pod in `kube-system`.

If the plan fails, record the exact message and stop to diagnose it. Do not use `--force`, `--ignore-preflight-errors`, or experimental-release flags to manufacture a successful result. If no newer candidate is available, say so explicitly; do not invent a target.

### A4. Record certificate expiry findings

**On ubuntu1 only**, run:

```bash
sudo kubeadm certs check-expiration
```

Record certificate names, expiration dates, remaining validity, and any externally managed status. This is an inspection command; it does not renew certificates. Keep private keys, kubeconfig contents, and sensitive certificate data private. For this single-control-plane lab, an expired or near-expiry certificate is a blocker to investigate before planning a real upgrade.

### A5. Save and summarize the dry-run output

**On ubuntu1**, in the private evidence directory created in Day 5 Step 1, run the same-version rehearsal:

```bash
CURRENT_VERSION=$(kubeadm version -o short)
sudo kubeadm upgrade apply "$CURRENT_VERSION" --dry-run --kubeconfig=/etc/kubernetes/admin.conf 2>&1 | tee "$LAB_DIR/kubeadm-dry-run.txt"
```

`--dry-run` is mandatory. Do not remove it or run a live `kubeadm upgrade apply` today. Read the actual output and choose three actions it reports. Explain each in plain English. For example, if shown:

1. **Preflight checks:** kubeadm checks cluster and node prerequisites before a real upgrade.
2. **Control-plane manifest changes:** kubeadm would prepare static Pod configuration for the selected version.
3. **Addon/configuration updates:** kubeadm may prepare CoreDNS, kube-proxy, or configuration changes.

These are examples, not promised exact output. Record only actions that appear in your saved output. A dry run may create temporary local files, but it must not upgrade live components. If it reports an error, stop; never retry without `--dry-run`.

### A6. Verify versions are unchanged

**On ubuntu1**, from the same evidence directory used in Day 5 Step 1:

```bash
kubectl get nodes -o custom-columns=NAME:.metadata.name,KUBELET:.status.nodeInfo.kubeletVersion > node-versions-after.txt
kubectl version -o yaml > client-server-after.yaml
diff -u node-versions-before.txt node-versions-after.txt
diff -u client-server-before.yaml client-server-after.yaml
kubectl get nodes
kubectl get --raw='/readyz'
```

No `diff` output means the respective before/after files match. Expect all three nodes Ready and API readiness successful. If a diff appears, investigate it rather than assuming it is harmless. A temporary kubeadm planning Job can change the Pod inventory; it should not change Kubernetes versions.

### A7. Record blockers and the future execution locations

In `upgrade-readiness.md`, record unresolved blockers such as an unavailable target version, failed plan checks, unhealthy nodes, certificate concerns, missing backups, or an untested restore. Do not mark checks complete without evidence.

| Future operation | Where it runs | Key consideration |
|---|---|---|
| Cluster inventory, API checks, plan, and control-plane `kubeadm upgrade apply` | kubectl/kubeadm management on ubuntu1 | This is the only control plane; API access is interrupted if it is unavailable. |
| Inspect or upgrade ubuntu2's local kubelet/runtime/packages | Inside ubuntu2 | Check its local services and package state on that VM. |
| Inspect or upgrade ubuntu3's local kubelet/runtime/packages | Inside ubuntu3 | Work on one worker at a time. |
| Drain or uncordon a worker | kubectl on ubuntu1, targeting `ubuntu2` or `ubuntu3` | Check replicas, PDBs, capacity, and runtime cleanup first. |
| Verify cluster recovery | kubectl on ubuntu1 | Check API readiness, all nodes, system Pods, endpoints, DNS, and application traffic. |
| Store etcd snapshot / conduct restore rehearsal | Separate protected destination / separate disposable lab | A backup on ubuntu1 alone is not protection from ubuntu1 failure. |

For today's three-node cluster, a future upgrade would have to follow the current official, version-specific order: control plane first, then workers sequentially, with drain and verification appropriate to each stage. This table is a location map, not a complete upgrade procedure or authorization to upgrade.

If there is no supported target or no verified backup-and-restore path, record **NO-GO for an actual upgrade**. A successful dry run or application rehearsal does not replace those prerequisites.

### A8. Why upgrades must follow version-specific steps

Kubernetes is a group of versioned components, not one program. The API server, `kubeadm`, `kubelet`, `kubectl`, etcd, and the CNI plugin have compatibility rules. During a rolling upgrade, some components may temporarily run different versions. The supported combinations and safe order depend on the starting and target versions, so check the official procedure for that exact transition.

#### Hypothetical example: Kubernetes 1.37.2 to 1.38.x

This example explains the reasoning; **it does not assert that a 1.38 release is currently available or authorize an upgrade**. First verify the release exists, is supported, and is available for Ubuntu 24.04 and all three nodes.

Assume the official procedure supports upgrading this cluster from 1.37 to 1.38. The high-level sequence would be:

1. Select an available target patch and read its release notes, version-skew policy, and kubeadm upgrade instructions.
2. Verify the exact `kubeadm`, `kubelet`, and `kubectl` package versions and repository on **ubuntu1, ubuntu2, and ubuntu3**. Prepare and verify backups and recovery before any changes.
3. Upgrade kubeadm on **ubuntu1**, inspect the plan, and apply the supported control-plane upgrade there.
4. Upgrade/restart the control-plane kubelet and kubectl as directed, then verify the API server, system Pods, and node status.
5. Upgrade **one worker at a time**: from ubuntu1, cordon and drain ubuntu2; inside ubuntu2, follow the version-specific kubeadm/kubelet package and node-upgrade steps; then verify and uncordon ubuntu2 before proceeding to ubuntu3.
6. Follow the Flannel version's own upgrade instructions if that Kubernetes transition requires a CNI change. Recheck all nodes, system Pods, DNS, Service endpoints, and application traffic.

The exact package order and commands must come from the official guide for the chosen versions. This list is a conceptual example, not an executable runbook. Your current cluster has one control plane, so upgrading ubuntu1 can interrupt the API; a three-VM cluster is not automatically highly available.

#### Why not jump versions or upgrade components in arbitrary order?

- **Version skew:** Kubernetes supports only specified version relationships. For example, a kubelet must not be newer than the API server. An arbitrary package mix can be unsupported even if the commands complete.
- **Minor-version sequence:** kubeadm upgrades must follow the supported minor-by-minor path. Do not assume a direct jump across minor releases is supported.
- **Package repositories:** `pkgs.k8s.io` has separate channels by Kubernetes minor version. Selecting a package without confirming its exact version and repository can install the wrong component version.
- **Node role and order:** the first control-plane upgrade changes the API server; workers must be upgraded in a controlled, one-at-a-time sequence so the remaining nodes can continue serving workloads.
- **Add-ons and runtime:** CNI, etcd, and other add-ons have their own compatibility and upgrade requirements. kubeadm does not automatically make every third-party component compatible.

In this week's rehearsal, the same-version `--dry-run` demonstrates how to inspect proposed actions without changing the cluster. It does **not** prove a future-version upgrade is safe. For your real cluster, use the [official kubeadm upgrade guide](https://kubernetes.io/docs/tasks/administer-cluster/kubeadm/kubeadm-upgrade/) and [version-skew policy](https://kubernetes.io/releases/version-skew-policy/) after confirming an actual target release. Until then, record **NO-GO** for an actual upgrade.

## Appendix B — Week 14 Review Questions

Try answering these without looking at the answers. Use your three-VM lab details in the explanations.

1. What is the difference between `cordon` and `drain`? Which one evicts eligible Pods?
2. Before draining `ubuntu2`, which terminal do you use for `kubectl` commands, and which node does `kubectl drain ubuntu2` target?
3. During a drain, why might the Flannel and kube-proxy Pods remain on `ubuntu2`?
4. A PDB requires at least one of two web replicas to stay available. What should happen when drain tries to evict a replica? Does the PDB create its replacement?
5. After uncordoning a node, are evicted Pods guaranteed to move back to it? Why or why not?
6. What does `kubeadm upgrade plan` tell you, and does it upgrade the cluster?
7. Why is `kubeadm upgrade apply ... --dry-run` not proof that a future target version is safe to install?
8. Why should you record the exact `kubeadm`, `kubelet`, and `kubectl` versions and check version-skew policy before upgrading?
9. Why must a kubeadm minor-version upgrade follow the supported sequence instead of skipping directly to an arbitrary newer minor?
10. Where should etcd backups be stored, and why is a snapshot on ubuntu1's own disk insufficient for a host failure?
11. Your nodes and API are Ready, but a test request to the app fails. Should you declare the cluster healthy for an upgrade? What additional evidence should you check?
12. Is your current topology highly available? What happens to API access if ubuntu1 fails?

<details>
<summary>Suggested answers</summary>

1. Cordon prevents new ordinary Pods from scheduling; drain cordons and evicts eligible Pods. Drain performs the evictions.
2. Run kubectl on ubuntu1 with its kubeconfig; the named target is ubuntu2.
3. They are DaemonSet Pods. `kubectl drain --ignore-daemonsets` leaves DaemonSet-managed Pods running on the node.
4. Eviction should be blocked if it would violate the PDB. The PDB limits voluntary disruptions; a Deployment or other workload controller, not the PDB, creates replacement Pods.
5. No. Uncordon makes the node eligible for new scheduling; it does not move already-running Pods back.
6. It checks upgrade readiness and reports supported candidates or errors; it does not apply the upgrade. It may create a temporary health-check Job or Pod.
7. A same-version dry run rehearses and displays actions without changing the cluster. It does not validate target-version compatibility, repository availability, add-on support, or backups.
8. The package versions and running versions may differ, and only specific version skews are supported. Record all nodes and consult the policy for the selected source and target.
9. kubeadm supports specific minor-version transitions and component skews. Skipping a required minor or using an unsupported order may leave incompatible components or an unupgradeable cluster.
10. Store encrypted, access-controlled backups outside the node and preferably outside the host/failure domain. A host failure could destroy both ubuntu1 and a backup stored only on its disk.
11. No. Verify endpoints, DNS, Service routing, and application HTTP behavior in addition to node/API health. Application-level availability is part of the acceptance checks.
12. No. The cluster has one control plane and one etcd member. If ubuntu1 fails, the API endpoint and control-plane operations are unavailable, although some existing workloads on workers may continue running.

</details>
