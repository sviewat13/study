# Kubernetes Study Guide - Week 13: Build and Inspect a kubeadm Cluster

**Time:** Approximately 1 hour a day; VM provisioning and downloads may need extra sessions.  
**Goal:** Build one control-plane node and two worker nodes on your existing Hyper-V lab, explain their components, and understand what high availability (HA) requires.

## Before You Start

Weeks 4-12 used kind, which creates nodes inside Docker and handles their setup for you. This week you use `kubeadm` on the three Ubuntu Server VMs you already created in Hyper-V.

**Run the Linux commands only inside the named Ubuntu VM consoles (or SSH sessions to those VMs), never in WSL, Windows PowerShell, or a kind node.** The OS preparation steps change swap, packages, kernel settings, and system services. These commands are intended for your disposable lab VMs only.

Your VMs already use a Hyper-V internal switch and NAT. Do not recreate the switch or NAT, change their static IPs, enable VLAN tagging, or rename the Ubuntu hosts. You removed MicroK8s; this guide starts by verifying that it is absent from all three VMs. Do not run `kubeadm init` until those checks pass.

### Required environment

The following inventory is your lab. All three are Hyper-V VMs on the `K8sLab` internal switch with VLAN tagging disabled. Windows provides gateway `192.168.250.1` and NAT for subnet `192.168.250.0/24`. The VM addresses are configured statically with Netplan.

| Hyper-V VM / Ubuntu hostname | Static IPv4 | Week 13 role | Suggested resources |
|---|---|---|---|
| `ubuntu1` | `192.168.250.11/24` | Control plane | 2 vCPUs, 4 GiB RAM, 25 GiB disk |
| `ubuntu2` | `192.168.250.12/24` | Worker 1 | 2 vCPUs, 3-4 GiB RAM, 25 GiB disk |
| `ubuntu3` | `192.168.250.13/24` | Worker 2 | 2 vCPUs, 3-4 GiB RAM, 25 GiB disk |

All three VMs need Ubuntu Server 24.04 LTS (AMD64), Bash, systemd, a sudo-capable user, unique MAC addresses and machine identities, and internet access to approved package/image registries. The default Hyper-V MAC addresses should be unique; do not set custom MACs unless you discover a duplicate. Each VM must have one lab network interface, `eth0`, with the listed static address and gateway `192.168.250.1`.

These three VMs share one physical laptop, its power, and its network adapter. This is a useful three-node lab but does not provide physical host-level HA. The first kubeadm build has one control plane, so it is also not an HA control plane.

Before Day 2, check **Hyper-V Manager → VM Settings → Memory** while each VM is Off. For predictable Kubernetes capacity, use fixed memory if possible; on a 32 GiB host, 4 GiB per VM is a reasonable starting allocation. If using Dynamic Memory, ensure the startup and minimum memory are at least 2 GiB and the control plane can reach 4 GiB. Keep enough RAM for Windows and other tools. Also confirm each VM has two virtual processors. Inside Ubuntu, `free -h` and `nproc` show the guest's current view; do not continue if a node has less than 2 GiB available to the guest.

Use a private lab network. Permit required traffic only among lab machines: API TCP 6443, kubelet TCP 10250, and Flannel VXLAN UDP 8472 between nodes. Do not publicly expose etcd TCP 2379-2380. Consult the ports reference below before configuring firewalls; do not disable firewalls or open ports to the internet to force the lab to work.

This walkthrough uses the **Kubernetes v1.37 package repository**, a compatible Ubuntu containerd package, and **Flannel v0.28.10**. Recheck version-specific documentation for other versions. Flannel here provides connectivity, not a verified NetworkPolicy enforcement lab. This is not a hardened production configuration.

### Terminal labels

- **ALL THREE VMS:** Run once in each of `ubuntu1`, `ubuntu2`, and `ubuntu3`.
- **CONTROL PLANE (`ubuntu1`):** Run only on `ubuntu1`.
- **EACH WORKER (`ubuntu2`, then `ubuntu3`):** Run on the named worker.
- Stop at each expected-result check. Do not paste the whole week as one script.

| Day | Main task | Evidence to keep |
|---|---|---|
| 1 | Verify the three existing VMs and network | Names, static IPs, routes, connectivity |
| 2 | Prepare all three nodes | Runtime active, swap disabled, matching packages |
| 3 | Initialize and inspect the control plane | Healthy API, static Pod manifests |
| 4 | Install networking and join both workers | Three Ready nodes, working application |
| 5 | Work through an HA scenario | Endpoint diagram, etcd quorum table |
| 6 | Investigate health | API, node, component, DNS, Service, HTTP evidence |
| 7 | Repeat and finish safely | Independent checks and scoped cleanup |

Record your goal, machine, expected result, actual result, and explanation each day. Never put tokens, kubeconfig contents, private keys, or passwords in shared notes or chat.

## Day 1 - Identify Machines and Plan the Network

**Understand:** A control plane manages the cluster; a worker runs application workloads. A VM IP identifies a machine interface. A Pod CIDR is a separate address range allocated to Pods.

### Step 1: Verify each VM's identity and network

Run this in each VM's Hyper-V console, one VM at a time:

```bash
hostname
cat /etc/os-release
ps -p 1 -o comm=
ip -br addr
ip route
free -h
nproc
df -h /
ip link
sudo cat /sys/class/dmi/id/product_uuid
```

Also run `hostname` in each VM.

| Hyper-V VM | Expected hostname | Expected `eth0` address |
|---|---|---|
| VM `ubuntu1` | `ubuntu1` | `192.168.250.11/24` |
| VM `ubuntu2` | `ubuntu2` | `192.168.250.12/24` |
| VM `ubuntu3` | `ubuntu3` | `192.168.250.13/24` |

All three should show gateway `192.168.250.1` in `ip route`, and a different MAC address and product UUID. MicroK8s should be absent (`snap list microk8s` should report no matching snaps installed); `ip -br addr` should not show old `cali...` or `vxlan.calico` interfaces after reboot. Stop if a hostname, address, identity, or leftover Kubernetes interface is unexpected. **Do not rename these VMs**; the remaining steps use their current names.

### Step 2: Record addresses and routes

Fill in this note:

```text
Control plane: ubuntu1  private IP: 192.168.250.11
Worker 1:      ubuntu2  private IP: 192.168.250.12
Worker 2:      ubuntu3  private IP: 192.168.250.13
Gateway:                 192.168.250.1
Pod CIDR:         10.244.0.0/16
Service CIDR:     10.96.0.0/12
```

The VM subnet `192.168.250.0/24`, Pod CIDR `10.244.0.0/16`, and Service CIDR `10.96.0.0/12` must not overlap. You already checked your host's Wi-Fi, WSL, Docker, and Kubernetes ranges against the VM subnet. Do not change the established Hyper-V subnet in this lab. This guide's Flannel manifest assumes Pod CIDR `10.244.0.0/16`.

### Step 3: Check the gateway, VM-to-VM path, and internet

From **each VM**, ping the other two VMs. Run only the two commands for that VM:

```bash
# On ubuntu1:
ping -c 3 192.168.250.12
ping -c 3 192.168.250.13

# On ubuntu2:
ping -c 3 192.168.250.11
ping -c 3 192.168.250.13

# On ubuntu3:
ping -c 3 192.168.250.11
ping -c 3 192.168.250.12
```

From each VM, also run `ping -c 3 192.168.250.1` and `curl -I --max-time 10 https://ubuntu.com`. Expect peer and gateway ping replies and HTTPS response headers. A ping failure alone does not prove NAT is broken, but VM-to-VM reachability is required for kubeadm. Fix that before continuing.

**Done when:** All three VMs have the listed hostnames and static addresses, can reach each other, and have internet access. You can distinguish VM, Pod, and Service networks. Take a clean Hyper-V checkpoint for each VM if supported.

## Day 2 - Prepare Linux, containerd, and Packages

**Understand:** `containerd` runs containers; `kubelet` is the node agent; `kubeadm` bootstraps the cluster; `kubectl` sends API requests. Installing packages does not create a cluster.

### Step 1: Disable swap

**ALL THREE VMS:**

```bash
sudo swapoff -a
swapon --show
```

**Expected:** No swap entries. This change is temporary. For persistence, use `sudo nano /etc/fstab` and comment out only the swap entry, if present, with `#`. Preserve filesystem mounts. If another service manages swap, use its documented configuration. Recheck after reboot.

### Step 2: Prepare kernel networking

**ALL THREE VMS:** These blocks write lab-specific files. Stop if those files already contain configuration you need.

```bash
printf 'overlay\nbr_netfilter\n' | sudo tee /etc/modules-load.d/week13-k8s.conf
sudo modprobe overlay
sudo modprobe br_netfilter
cat <<'EOF' | sudo tee /etc/sysctl.d/week13-k8s.conf
net.ipv4.ip_forward = 1
net.bridge.bridge-nf-call-iptables = 1
net.bridge.bridge-nf-call-ip6tables = 1
EOF
sudo sysctl --system
sysctl net.ipv4.ip_forward net.bridge.bridge-nf-call-iptables
```

**Expected:** Both displayed settings equal `1`. Forwarding permits routing between interfaces; the bridge settings support this network plugin's packet handling. Investigate module errors rather than ignoring them.

### Step 3: Install and configure containerd

**ALL THREE VMS:**

```bash
sudo apt-get update
sudo apt-get install -y containerd ca-certificates curl gpg nano netcat-openbsd
containerd --version
sudo mkdir -p /etc/containerd
sudo test -e /etc/containerd/config.toml && sudo cp -n /etc/containerd/config.toml /etc/containerd/config.toml.before-week13
containerd config default | sudo tee /etc/containerd/config.toml > /dev/null
sudo nano /etc/containerd/config.toml
```

In Nano, use Ctrl+W to find `SystemdCgroup`. Change `SystemdCgroup = false` to `SystemdCgroup = true` in the `runc` options. For containerd 1.x the section is under `io.containerd.grpc.v1.cri`; for 2.x it is under `io.containerd.cri.v1.runtime`. Ensure the top-level `disabled_plugins` list does not contain `cri`. Save with Ctrl+O, Enter, and exit with Ctrl+X.

This aligns runtime cgroup management with systemd. The default configuration is generated for the installed containerd version; do not paste a 1.x configuration into 2.x. Resetting configuration is appropriate here only because these are fresh VMs.

```bash
sudo systemctl enable --now containerd
sudo systemctl restart containerd
systemctl is-active containerd
sudo containerd config dump | grep SystemdCgroup
```

**Expected:** `active` and `SystemdCgroup = true`. Otherwise inspect `sudo journalctl -u containerd -n 50 --no-pager` before continuing.

### Step 4: Install matching Kubernetes packages

**ALL THREE VMS:** These repository commands are for the unclustered lab nodes only, not upgrades to an existing cluster.

```bash
sudo mkdir -p -m 755 /etc/apt/keyrings
curl -fsSL https://pkgs.k8s.io/core:/stable:/v1.37/deb/Release.key -o /tmp/week13-kubernetes.key
sudo gpg --dearmor -o /etc/apt/keyrings/kubernetes-apt-keyring.gpg /tmp/week13-kubernetes.key
printf '%s\n' 'deb [signed-by=/etc/apt/keyrings/kubernetes-apt-keyring.gpg] https://pkgs.k8s.io/core:/stable:/v1.37/deb/ /' | sudo tee /etc/apt/sources.list.d/kubernetes.list
sudo apt-get update
sudo apt-get install -y kubelet kubeadm kubectl
sudo apt-mark hold kubelet kubeadm kubectl
sudo systemctl enable kubelet
kubeadm version -o short
kubectl version --client
dpkg-query -W kubelet kubeadm kubectl
```

**Expected:** All three packages use the same `1.37.x` patch version on all three VMs. Compare the output from `ubuntu1`, `ubuntu2`, and `ubuntu3`; resolve differences before proceeding. `hold` prevents accidental package upgrades.

The kubelet may be inactive or restarting before `init`/`join` supplies its configuration. Containerd, however, must already be active.

**Done when:** All three nodes have swap disabled, networking settings applied, active containerd with systemd cgroups, and matching Kubernetes packages. No kubeadm cluster exists yet.

## Day 3 - Initialize and Inspect the Control Plane

### Step 1: Verify the machine

**CONTROL PLANE only:**

```bash
hostname
sudo test -e /etc/kubernetes/admin.conf && echo 'STOP: a cluster may already exist here'
systemctl is-active containerd
swapon --show
```

Continue only on `ubuntu1` (`192.168.250.11`), with no existing cluster, containerd active, and swap disabled. Check that MicroK8s is absent. If initialization previously failed, diagnose it rather than repeatedly running `init` or `reset`.

### Step 2: Initialize once

**CONTROL PLANE (`ubuntu1`):** Confirm its fixed lab address; do not prompt for or substitute a worker address:

```bash
ip -br addr
ip route
```

Confirm `eth0` has `192.168.250.11/24` and the default route uses `192.168.250.1`. Then initialize the single control plane:

```bash
K8S_VERSION=$(kubeadm version -o short)
sudo kubeadm init \
  --node-name ubuntu1 \
  --apiserver-advertise-address=192.168.250.11 \
  --control-plane-endpoint=192.168.250.11:6443 \
  --pod-network-cidr=10.244.0.0/16 \
  --service-cidr=10.96.0.0/12 \
  --cri-socket=unix:///run/containerd/containerd.sock \
  --kubernetes-version="$K8S_VERSION"
```

**Expected:** Control plane initialized successfully. Image downloads can take several minutes. This creates certificates, configuration, local etcd, and static Pod manifests. Output includes a join token: keep it private and do not paste it into notes or chat.

The control-plane endpoint here points to one VM, not an HA load balancer. This cluster is not highly available.

On failure, stop and inspect `sudo journalctl -u kubelet -n 80 --no-pager` and `sudo journalctl -u containerd -n 80 --no-pager`. Do not bypass preflight checks to force initialization.

### Step 3: Configure kubectl for your non-root user

**CONTROL PLANE:** Use a dedicated kubeconfig rather than overwriting an existing default:

```bash
mkdir -p "$HOME/.kube"
sudo install -m 600 -o "$(id -u)" -g "$(id -g)" /etc/kubernetes/admin.conf "$HOME/.kube/week13.conf"
export KUBECONFIG="$HOME/.kube/week13.conf"
kubectl config current-context
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
kubectl get --raw='/readyz'
kubectl get nodes -o wide
```

**Expected:** Context `kubernetes-admin@kubernetes`, server `https://192.168.250.11:6443`, API response `ok`, and node `ubuntu1`. The context name alone is not unique across kubeadm clusters: verify the server too. The node may be NotReady until networking is installed on Day 4.

Protect this administrative kubeconfig; never share its contents. **In every new control-plane terminal for Days 4-7**, run `export KUBECONFIG="$HOME/.kube/week13.conf"` and verify the server again. Shell variables do not persist across terminals.

### Step 4: Identify static Pod components

**CONTROL PLANE:**

```bash
sudo ls -l /etc/kubernetes/manifests
kubectl -n kube-system get pods -o wide
```

| Manifest/component | Plain-English purpose |
|---|---|
| `kube-apiserver` | Receives API requests |
| `etcd` | Stores Kubernetes cluster state |
| `kube-scheduler` | Chooses nodes for unassigned Pods |
| `kube-controller-manager` | Reconciles desired and observed state |

The kubelet reads these manifests from disk and starts the components. Do not edit them or put backup files in that watched directory. CoreDNS may still be Pending before networking. Do not use deprecated `componentstatuses` as your health test.

**Done when:** The API answers `ok`, the node is registered, and you can identify all four components.

## Day 4 - Install Networking, Join Both Workers, and Test an App

### Step 1: Install the CNI network plugin

**CONTROL PLANE:** Verify the dedicated kubeconfig server before applying anything:

```bash
export KUBECONFIG="$HOME/.kube/week13.conf"
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
mkdir -p ~/k8s-study/week13
cd ~/k8s-study/week13
curl -fL https://github.com/flannel-io/flannel/releases/download/v0.28.10/kube-flannel.yml -o kube-flannel.yml
less kube-flannel.yml
```

Press `q` to exit `less`. This is a privileged cluster networking manifest from the Flannel release. Review its images and configuration; its network must match `10.244.0.0/16`. Do not install a second CNI on an existing cluster.

```bash
kubectl apply -f kube-flannel.yml
kubectl -n kube-flannel rollout status daemonset/kube-flannel-ds --timeout=180s
kubectl wait --for=condition=Ready node/ubuntu1 --timeout=180s
```

If it fails, run `kubectl -n kube-flannel get pods -o wide` and `kubectl -n kube-flannel describe pods`. Check `br_netfilter`, image-pull Events, Pod CIDR, required CNI binaries such as `/opt/cni/bin/portmap`, and the documented VXLAN firewall path. Do not install another plugin to hide the failure.

### Step 2: Check both workers can reach the API

Run this in **ubuntu2 and ubuntu3**, using the same fixed API address:

```bash
nc -vz -w 3 192.168.250.11 6443
```

**Expected:** Successful TCP connection. This checks the path and listener, not Kubernetes authentication. Fix endpoint/routing/firewall problems before joining.

### Step 3: Generate one temporary token and join both workers

**CONTROL PLANE:**

```bash
sudo kubeadm token create --ttl 30m --print-join-command
```

The output starts with `kubeadm join 192.168.250.11:6443` and includes a temporary token and CA certificate hash. Keep it private; do not put it in chat, screenshots, or shared notes. Use the command on both workers before the 30-minute token expires.

**On ubuntu2:** Disable Bash history in this terminal:

```bash
set +o history
```

Run the generated command in the **ubuntu2** console, with `sudo` at the beginning, and append `--node-name ubuntu2 --cri-socket=unix:///run/containerd/containerd.sock`. Then restore history:

```bash
set -o history
```

**Expected:** The node joined successfully. If the token expired, generate a fresh one. Otherwise inspect worker kubelet/runtime logs and API connectivity; do not disable CA verification or run `kubeadm init` on the worker.

**On ubuntu3:** Repeat the same process in the **ubuntu3** console, appending `--node-name ubuntu3 --cri-socket=unix:///run/containerd/containerd.sock`. Disable and restore history in that VM's terminal too. Do not run a join command on ubuntu1.

### Step 4: Verify three Ready nodes

**CONTROL PLANE:**

```bash
kubectl wait --for=condition=Ready nodes --all --timeout=180s
kubectl get nodes -o wide
kubectl -n kube-system rollout status deployment/coredns --timeout=180s
kubectl -n kube-flannel get pods -o wide
```

**Expected:** `ubuntu1`, `ubuntu2`, and `ubuntu3` are all Ready, CoreDNS is available, and Flannel has a Pod on each node. Worker `ROLES` may show `<none>`; that does not prevent workloads from running.

### Step 5: Run an application and test its Service

**CONTROL PLANE:**

```bash
kubectl create namespace week13
kubectl -n week13 create deployment web --image=nginx:stable-alpine
kubectl -n week13 rollout status deployment/web --timeout=180s
kubectl -n week13 expose deployment web --port=80 --target-port=80
kubectl -n week13 get pods -o wide
kubectl -n week13 get endpointslices -l kubernetes.io/service-name=web
kubectl -n week13 run client --image=busybox:1.36 --restart=Never --command -- sleep 86400
kubectl -n week13 wait --for=condition=Ready pod/client --timeout=180s
kubectl -n week13 exec client -- nslookup web.week13.svc.cluster.local
kubectl -n week13 exec client -- wget -qO- http://web/
```

**Expected:** The web Pod runs on `ubuntu2` or `ubuntu3` (the control plane normally has a `NoSchedule` taint), the Service has a ready backend, DNS resolves, and HTTP returns `Welcome to nginx!`.

These workloads use normal registry pulls through each VM's containerd, not kind's `imagePullPolicy: Never` workflow. Do not use `kind load docker-image` on VMs. Host Docker images are not the VM's containerd images. On pull failures, inspect Pod Events and approved registry/proxy access from the worker.

**Done when:** All three nodes are Ready and the client resolves and requests the application through its Service. This confirms basic connectivity, not HA or NetworkPolicy enforcement.

## Day 5 - Understand HA With a Concrete Failure Table

**Understand:** High availability means a component can fail without making the whole service unavailable. Although this lab has three VMs, it has only one control-plane node and one etcd member, so it is not an HA control plane.

### Step 1: Draw your current lab

```text
kubectl and kubelets -> ubuntu1 (192.168.250.11):6443
                one API server + one etcd member
                /                         \
       ubuntu2 (worker)                 ubuntu3 (worker)
```

Write what happens if `ubuntu1` becomes unavailable: new API requests and scheduling fail, although some already-running worker containers can continue. This is a design exercise; do not stop the VM during the walkthrough.

### Step 2: Draw an HA design

```text
clients and kubelets -> stable private API endpoint / load balancer
												 |             |             |
												cp-1          cp-2          cp-3
												etcd-1        etcd-2        etcd-3
```

This is a stacked-etcd design. The endpoint must survive a control-plane failure; a single unprotected load-balancer VM can itself be a single point of failure. Distinct failure domains, certificates, networking, capacity, and backups also matter.

### Step 3: Calculate etcd quorum

Quorum means a majority of configured voting members:

| Voting members | Votes needed | Failures tolerated while maintaining quorum |
|---|---|---|
| 1 | 1 | 0 |
| 2 | 2 | 0 |
| 3 | 2 | 1 |

Three members tolerate one failure only if the other two can communicate and the API remains reachable. Two members do not tolerate one failure. HA is not a backup: accidental deletion can be replicated to every member.

### Step 4: Answer before reading the explanations

1. If one of three etcd members fails, how many votes remain? **Two: quorum remains.**
2. If two fail, can etcd commit updates? **No: one vote is not a majority.**
3. If all API servers work but their only endpoint is unavailable, can clients use it? **No.**
4. Is this three-VM build HA? **No: only ubuntu1 runs the control plane and etcd.**

For certificate handling, identify who would distribute and renew control-plane certificates using the official HA documentation. For recovery, write where an etcd backup would be stored separately from the failed node and how you would validate a restore in a separate disposable lab. Do not perform a restore against this working cluster this week.

**Done when:** You can explain the endpoint and quorum independently. Use the official HA procedure in a separate planned lab, not extra copies of `init`, to build HA.

## Day 6 - Investigate Health Layer by Layer

**Goal:** Collect evidence without restarting or deleting components. Compare with Day 4's known-good state.

### Step 1: Confirm the target and API

**CONTROL PLANE:**

```bash
export KUBECONFIG="$HOME/.kube/week13.conf"
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
kubectl get --raw='/readyz?verbose'
```

**Expected:** Your VM's API address and successful readiness checks. This does not prove the application's DNS, Service, or HTTP path works.

### Step 2: Inspect nodes and components

```bash
kubectl get nodes -o wide
kubectl describe node ubuntu2
kubectl describe node ubuntu3
kubectl -n kube-system get pods -o wide
kubectl -n kube-flannel get pods -o wide
kubectl get events -A --sort-by=.metadata.creationTimestamp
```

Look for Ready nodes, pressure conditions, unexpected restarts, and recent Warning Events. Compare timestamps with current state: old Events may describe resolved problems. Events also expire, so an empty list does not prove no past failures.

### Step 3: Check the full application path

```bash
kubectl -n week13 get deployment,pods,service
kubectl -n week13 get endpointslices -l kubernetes.io/service-name=web
kubectl -n week13 exec client -- nslookup web.week13.svc.cluster.local
kubectl -n week13 exec client -- wget -qO- http://web/
```

If the client's 24-hour sleep finished, inspect its status first, then replace only that lab client:

```bash
kubectl -n week13 delete pod client
kubectl -n week13 run client --image=busybox:1.36 --restart=Never --command -- sleep 86400
kubectl -n week13 wait --for=condition=Ready pod/client --timeout=180s
```

Rerun DNS and HTTP checks. An exited diagnostic client is not necessarily a network failure.

### Step 4: Choose the next check from evidence

| Observation | Next check | Do not assume |
|---|---|---|
| API times out | Endpoint IP, TCP 6443 path, control-plane VM/runtime logs | Not automatically a kubeconfig error |
| Worker NotReady | Worker kubelet logs, containerd, CNI Pods | Do not rejoin before diagnosis |
| App Pending | `kubectl -n week13 describe pods -l app=web` | Not always insufficient CPU |
| ImagePullBackOff | Pod Events, registry access from worker | Host Docker images are not VM images |
| DNS fails | Client status, CoreDNS, resolver configuration | Running CoreDNS alone does not prove DNS works |
| DNS works, HTTP fails | Service selector, ready endpoints, app logs, listener | Resolved name does not prove HTTP works |

For host evidence, run on the **affected VM**, not your WSL host:

```bash
sudo journalctl -u kubelet -n 50 --no-pager
sudo journalctl -u containerd -n 50 --no-pager
```

**Done when:** Your note includes API, node, component, DNS, and HTTP evidence, plus one limitation of each check. Redact sensitive details before sharing logs.

## Day 7 - Repeat Without Notes and Finish Safely

### Step 1: Explain the bootstrap sequence

Write it in your own words, then compare:

```text
Provision VMs -> check network/identity -> prepare Linux/runtime
-> install packages -> kubeadm init -> configure kubectl
-> install CNI -> kubeadm join worker -> test nodes/DNS/app
```

VM provisioning, firewall/network preparation, package installation, and CNI installation are tasks you performed around kubeadm. Kubeadm does not provision VMs or install your chosen CNI.

### Step 2: Repeat the important checks

**CONTROL PLANE (`ubuntu1`):** Verify the dedicated kubeconfig and server. Without copying commands, show three Ready nodes, identify the four components, inspect the web Pod's assigned node, and test DNS plus HTTP from the client. Use Days 3-6 as the answer key after attempting the checks.

### Step 3: Keep or remove only your lab resources

Week 14 covers maintenance, so keeping these disposable VMs can save rebuilding time. Record names, private IPs, versions, and kubeconfig location. Secure the VMs and shut them down through the hypervisor when appropriate. After restarting, recheck swap, containerd, network addresses, and readiness. VM snapshots are convenient lab checkpoints, not an etcd backup strategy.

To remove only the example application, first verify the server is your Week 13 VM:

```bash
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
kubectl delete namespace week13
```

This deletes the application's namespace, not the cluster or CNI. To retire the whole lab, remove only the three verified disposable VMs through Hyper-V after checking for needed data. Do not run `kind delete cluster` for these VMs, or `kubeadm reset` on an unknown host.

**Done when:** You can explain the tools, show functional evidence, and state why this cluster is not HA. If blocked by missing VMs, record that prerequisite rather than marking the build complete.

## Alternative: Inspect Your Existing kind Cluster

**Optional alternative if you specifically want to inspect the Week 12 kind cluster instead of building the kubeadm lab.** Run these steps in your usual Linux/WSL Bash terminal with Docker, kind, and kubectl. They inspect Week 12's cluster without initializing or joining nodes. Do not run the VM preparation blocks on WSL or confuse this inspection with the three-VM kubeadm build.

### Step 1: Confirm the existing cluster

```bash
kind get clusters
kubectl config current-context
```

Continue only if `week12` exists. If necessary, select it with `kubectl config use-context kind-week12` and verify again. Do not create or delete a cluster as part of this alternative.

### Step 2: Inspect the API and components

```bash
kubectl get --raw='/readyz'
kubectl get nodes -o wide
kubectl -n kube-system get pods -o wide
docker exec week12-control-plane ls -l /etc/kubernetes/manifests
```

**Expected:** API response `ok`, the kind node, and the four control-plane manifests. The last command reads inside the kind node's Docker container, not your WSL machine's `/etc/kubernetes`. Do not edit the manifests.

### Step 3: Explain the boundary

Read Day 3's component table, complete Day 5's HA questions, and use the read-only health checks from Day 6 that apply to kind. Existing Week 12 application failures may be useful examples; do not assume all old Pods are healthy.

Record: “I inspected a kind cluster. I have not yet prepared VMs, run kubeadm init, or joined a worker myself.” Schedule the VM track later. This alternative is not equivalent hands-on completion of the build.

## References

- [Install kubeadm and prerequisites](https://kubernetes.io/docs/setup/production-environment/tools/kubeadm/install-kubeadm/)
- [Container runtimes and systemd cgroups](https://kubernetes.io/docs/setup/production-environment/container-runtimes/)
- [Create a cluster with kubeadm](https://kubernetes.io/docs/setup/production-environment/tools/kubeadm/create-cluster-kubeadm/)
- [Kubernetes ports and protocols](https://kubernetes.io/docs/reference/networking/ports-and-protocols/)
- [Flannel deployment and requirements](https://github.com/flannel-io/flannel#deploying-flannel-manually)
- [HA topology options](https://kubernetes.io/docs/setup/production-environment/tools/kubeadm/ha-topology/)
- [kubeadm troubleshooting](https://kubernetes.io/docs/setup/production-environment/tools/kubeadm/troubleshooting-kubeadm/)
