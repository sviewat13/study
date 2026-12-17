# Kubernetes Lab Environment: Windows and macOS

## 1. What You Will Build

Yes: you can build the same logical three-node kubeadm lab on Windows or macOS. Hyper-V is Windows-only; this guide uses UTM on macOS instead. Apple Silicon Macs need ARM64 guests, not the AMD64 guests used on your Windows laptop.

| Ubuntu hostname | Kubernetes role | Fixed Kubernetes IP | Windows RAM | M3 Pro Mac RAM | Disk | vCPUs |
|---|---|---|---|---|---|---|
| `ubuntu1` | Control plane and one etcd member | `192.168.250.11/24` | 4 GiB | **3 GiB preferred; 2 GiB minimum** | 30 GiB | 2 |
| `ubuntu2` | Worker | `192.168.250.12/24` | 3 GiB | **2 GiB** | 30 GiB | 2 |
| `ubuntu3` | Worker | `192.168.250.13/24` | 3 GiB | **2 GiB** | 30 GiB | 2 |

Use Ubuntu Server 24.04 LTS on every VM. The Windows configuration reserves 10 GiB RAM across the VMs. For your **M3 Pro Mac with 18 GB unified memory**, use **3 + 2 + 2 GiB**, totaling **7 GiB of VM RAM**. The all-2-GiB option totals 6 GiB but leaves less room for control-plane activity; 3 GiB is the recommended control-plane allocation for this Mac lab.

Leave additional host memory for macOS/Windows, virtualization overhead, and other applications; these allocations do not guarantee bottleneck-free operation. This compact Mac setup is for light Kubernetes exercises, not large applications or a full monitoring/security stack. Increase VM memory if workload demands require it, and monitor macOS Activity Monitor's Memory Pressure. Use an SSD with at least 100 GiB free, preferably more. Three 30 GiB virtual disks can grow toward 90 GiB in total, plus hypervisor overhead and snapshots. Keep VM disks outside OneDrive, iCloud Drive, and other actively synchronized folders.

This cluster is **not HA**: only ubuntu1 runs the control plane and etcd, and all three VMs share one physical host. The platforms do not share one cluster automatically. Building on a Mac creates a separate cluster, even if it uses the same names and private IPs. Do not copy Hyper-V disks onto an Apple Silicon Mac or reuse the Windows cluster's certificates to create a second active cluster.

**Already have the working Windows cluster?** Treat this as a reference. Verify existing settings rather than recreating networks, reinstalling Ubuntu, rerunning `kubeadm init`, or rejoining nodes.

### Where commands run

| Label | Where to type |
|---|---|
| **WINDOWS HOST** | Windows PowerShell; administrator rights only where specified |
| **MAC HOST** | macOS Terminal, not inside Ubuntu |
| **ALL UBUNTU VMS** | Repeat inside each of ubuntu1, ubuntu2, ubuntu3 |
| **UBUNTU1** | Ubuntu terminal or SSH session to the control-plane VM |
| **UBUNTU2 / UBUNTU3** | Ubuntu terminal or SSH session to that worker |

Never paste Linux service, disk, or networking commands into the host terminal by mistake. `hostname` tells you where you are. A kubectl context tells you which cluster a client targets, not which machine hosts your terminal.

### Address ranges

| Range | Purpose |
|---|---|
| `192.168.250.0/24` | Private node-to-node network |
| `10.244.0.0/16` | Pod addresses, matching the Flannel configuration |
| `10.96.0.0/12` | Virtual Kubernetes Service addresses |

Check for overlap with LAN, VPN, Docker, WSL, other VMs, and remote VPN routes before using these examples. A default route does not itself constitute an overlap. If a range conflicts, redesign it before initialization and replace references consistently. Never change a working cluster's IPs casually.

## 2. Windows: Hyper-V Host Preparation

### Step W1: Confirm Hyper-V availability

**WINDOWS HOST:** Open Hyper-V Manager. Hyper-V requires a supported Windows edition and hardware virtualization; Windows Home does not include the full Hyper-V role. If it is unavailable on a company-managed laptop, obtain IT approval rather than bypassing policy. Installing/enabling Hyper-V may require a reboot.

Download an official **Ubuntu Server 24.04 LTS AMD64 ISO** for an Intel/AMD Windows host. Verify its checksum against Ubuntu's release files. Do not select ARM64 for this x86-64 setup.

### Step W2: Inspect existing networks

**WINDOWS HOST: administrator PowerShell.** These commands only read state:

```powershell
Get-VMSwitch
Get-NetNat
Get-NetRoute -AddressFamily IPv4 | Select-Object DestinationPrefix, InterfaceAlias, NextHop
```

If WSL and Docker are in use, also inspect their networks **inside the appropriate WSL Ubuntu distribution**, not PowerShell:

```bash
ip -4 route
docker network inspect $(docker network ls -q) --format '{{.Name}}: {{range .IPAM.Config}}{{.Subnet}} {{end}}'
```

Skip the Docker command if Docker is not installed. Confirm `192.168.250.0/24` is unused, including on remote networks reached by VPN/Tailscale. Leave Default Switch and WSL switches untouched. Microsoft documents a single internal WinNAT prefix limitation: if `Get-NetNat` lists another NAT, stop and plan coexistence before creating one. Do not delete unknown NATs.

### Step W3: Create the private switch and NAT once

**WINDOWS HOST: administrator PowerShell.** Skip creation if your existing `K8sLab`, gateway, and `K8sLabNAT` already match the verification below. Run one command at a time; stop on errors rather than repeatedly recreating objects.

```powershell
New-VMSwitch -Name "K8sLab" -SwitchType Internal
New-NetIPAddress -InterfaceAlias "vEthernet (K8sLab)" -IPAddress 192.168.250.1 -PrefixLength 24
New-NetNat -Name "K8sLabNAT" -InternalIPInterfaceAddressPrefix "192.168.250.0/24"
```

Verify:

```powershell
Get-VMSwitch -Name "K8sLab"
Get-NetIPAddress -InterfaceAlias "vEthernet (K8sLab)" -AddressFamily IPv4
Get-NetNat -Name "K8sLabNAT"
```

Expect an Internal switch, gateway `192.168.250.1/24` eventually marked Preferred, and active NAT for `192.168.250.0/24`. The gateway is an address on Windows's virtual adapter, not on your Wi-Fi adapter. This NAT supplies outbound connectivity but **does not supply DHCP or DNS**.

### Step W4: Create three separate VMs

**WINDOWS HOST: Hyper-V Manager.** Repeat for ubuntu1, ubuntu2, and ubuntu3:

1. Select New -> Virtual Machine. Use the VM name from the inventory.
2. Choose Generation 2 and a separate storage location outside synchronized folders.
3. Allocate fixed startup RAM: 4096 MB for ubuntu1; 3072 MB for each worker. Uncheck Dynamic Memory.
4. Connect its single network adapter to `K8sLab`. Leave VLAN identification unchecked.
5. Create a separate 30 GB VHDX for this VM. Do not attach another VM's writable disk.
6. Attach the Ubuntu AMD64 ISO as a virtual DVD.
7. Before starting, open Settings -> Processor and assign two virtual processors.
8. Under Security, use Secure Boot template **Microsoft UEFI Certificate Authority** for Ubuntu. Put the DVD first under Firmware for installation.

If the ISO is rejected, verify its architecture/checksum and the Secure Boot template before changing anything else. Do not change the laptop's physical Secure Boot configuration to fix a guest boot error.

### Step W5: Install Ubuntu

**EACH UBUNTU VM: Hyper-V Connect console.** Install Ubuntu Server onto this VM's dedicated virtual disk. Set the server name to ubuntu1, ubuntu2, or ubuntu3 as appropriate; create a non-root sudo user and select OpenSSH Server. Do not select optional MicroK8s or other Kubernetes distributions in the featured snaps screen.

There is no DHCP on `K8sLab`. The installer can continue without networking; do not enable a second adapter just to work around that. Configure the static address after installation in Section 4. Skip optional online updates if networking is not yet available.

On the storage screen, check whether Ubuntu is using the full available LVM space; the installer may allocate only half to `/`. Section 5 explains how to inspect this safely. If you choose disk encryption, keep the unlock passphrase private and available at VM boot.

After installation, eject the ISO, put the installed virtual disk first in boot order, and boot Ubuntu. Hyper-V's VM display name and Ubuntu's hostname are independent; verify both. Installing the three VMs separately avoids duplicate guest identities from cloning.

## 3. macOS: UTM Host Preparation

### Step M1: Choose the correct architecture and backend

**Your Mac:** M3 Pro, 18 GB unified memory. Choose Ubuntu Server 24.04 LTS **ARM64** and native ARM64 virtualization. Use the Mac RAM column in Section 1, not the Windows allocation.

**MAC HOST:** Open Apple menu -> About This Mac. In Terminal, you can also run:

```bash
uname -m
```

| Mac hardware | Ubuntu Server 24.04 ISO | UTM configuration |
|---|---|---|
| Apple Silicon, such as M1/M2/M3/M4 | ARM64 (`arm64` / `aarch64`) | Virtualize native ARM64 Linux |
| Intel Mac | AMD64 (`amd64` / `x86_64`) | Virtualize native x86-64 Linux |

Terminal under Rosetta can report x86-64 on Apple Silicon; About This Mac is the authority for the physical chip. Do not emulate AMD64 Linux on Apple Silicon for this lab: it is unnecessarily slow. ARM64 images and binaries must be available for workloads and later security tools; not every third-party lab tool supports ARM64.

Install full **UTM for macOS** from its official site and verify the Ubuntu ISO checksum. Use the **QEMU-backed Linux VM with hardware virtualization**, not cross-architecture emulation. This walkthrough relies on QEMU's selectable named Host Networks; do not select the Apple Virtualization backend for this particular network recipe. UI labels can differ by UTM version; if the named host-network selector is absent, stop and check the backend/version rather than silently using per-VM isolated networking.

### Step M2: Plan two adapters per VM

Unlike the Windows path, this Mac path uses:

- **Internet adapter:** UTM Shared Network, DHCP. Used for package/image downloads and SSH from the Mac.
- **Lab adapter:** Host Only mode attached to the same named UTM Host Network, static `.11`, `.12`, or `.13`. Used for Kubernetes node traffic. No default gateway on this adapter.

The host-only network has no DHCP or internet access. The Internet adapter supplies both. The fixed node addresses must not overlap the Shared Network's DHCP subnet or any host/VPN routes.

**MAC HOST:** Inspect host routes and Docker networks if applicable:

```bash
netstat -rn -f inet
```

```bash
docker network inspect $(docker network ls -q) --format '{{.Name}}: {{range .IPAM.Config}}{{.Subnet}} {{end}}'
```

Skip Docker if absent. UTM's Shared Network subnet is assigned by macOS; inspect the actual DHCP address and default route inside a guest during installation. Do not assume it is `192.168.250.0/24` or that its gateway is `.1`.

### Step M3: Create a common host-only network

**MAC HOST: UTM Settings/Preferences -> Network -> Host Networks.** Add a named network `K8sLab` and keep its generated network UUID. All three VMs must select this **same network entry**, not three independently created host-only networks.

UTM documents that this named host network supplies no DHCP. The static subnet will be defined inside Ubuntu. If UTM asks for subnet information, use the same verified `192.168.250.0/24` plan; do not enable an unplanned gateway or duplicate a Shared Network subnet.

Do not assume the Mac has an address on this isolated network. This guide connects the Mac to each guest over its Shared Network address; the `.11`-`.13` lab addresses are for node-to-node communication.

### Step M4: Create each VM with two NICs

**MAC HOST: UTM.** Repeat for each VM:

1. Create a new Linux VM with native architecture, using the QEMU backend with hardware virtualization enabled. Select the matching Ubuntu Server ISO.
2. Set its name to ubuntu1, ubuntu2, or ubuntu3. Assign **2 vCPUs and a 30 GiB disk to each VM**. In UTM's memory settings, use **3072 MiB for ubuntu1** and **2048 MiB each for ubuntu2 and ubuntu3**. These are the recommended 3 + 2 + 2 GiB allocations for your 18 GB M3 Pro. Do not add a graphical Ubuntu desktop.
3. Before installing, edit Network device 1: use **Shared Network** and a supported VirtIO network card. Leave guest isolation disabled if host SSH access is required.
4. Add Network device 2: choose **Host Only**, and select the named **K8sLab** Host Network created above. Do not use Emulated VLAN for this link: UTM documents that those networks are separate per VM.
5. Record the MAC address of each adapter and its role. Every adapter needs a unique MAC. Do not regenerate them after configuring Netplan MAC matching.
6. Install Ubuntu Server, with its correct hostname, a sudo user, and OpenSSH Server. Use DHCP only on the Shared Network adapter; leave the lab adapter unconfigured until Section 4.
7. Do not install MicroK8s or optional Kubernetes distributions. Use the dedicated virtual disk only; eject the installer ISO after installation.

Create each VM with a fresh installation instead of copying an already-bootstrapped node. A copied node can duplicate host keys, machine IDs, kubelet identities, and etcd state even when its MAC changes.

### Why macOS needs extra Kubernetes settings

Two NICs mean the default-route address is the Shared Network's DHCP address, not the fixed lab address. Before bootstrap, Section 6 configures kubelet's `--node-ip` and Flannel's `--iface=lab0` explicitly. Without these, Kubernetes may choose the wrong node address or tunnel interface.

## 4. Configure Static Addresses Inside Ubuntu

### Step U1: Identify the VM and its current networking

**ALL UBUNTU VMS, one VM at a time:** Use the hypervisor console initially.

```bash
hostname
cat /etc/os-release
uname -m
ip -br addr
ip link
ip route
ls /etc/netplan
```

Expect the right hostname, Ubuntu 24.04, and the correct architecture. On Windows the single adapter is normally `eth0`; on UTM the interface names may be `enp0s1`, `enp0s2`, or something else. Never assume a name without checking it.

### Step U2: Back up and inspect existing Netplan files

**INSIDE THE VM being configured:**

```bash
sudo cp -a /etc/netplan "/root/netplan-before-lab-$(date +%Y%m%d-%H%M%S)"
sudo cat /etc/netplan/*.yaml
```

Netplan merges its YAML files. Do not add a conflicting second configuration or overwrite unrelated interfaces. The following instructions assume one existing installer/cloud-init YAML file on a fresh VM. If multiple files configure the same NIC, resolve them before proceeding.

If the existing file is `50-cloud-init.yaml`, prevent cloud-init from regenerating its network settings. Open:

```bash
sudo nano /etc/cloud/cloud.cfg.d/99-disable-network-config.cfg
```

Enter this line, save with Ctrl+O, Enter, and exit with Ctrl+X:

```yaml
network: {config: disabled}
```

This disables cloud-init's network generation only, not networking or all cloud-init services. If this file already has content, inspect and preserve unrelated configuration.

### Step U3-Windows: One-NIC Netplan example

**WINDOWS GUESTS ONLY: inside each Ubuntu VM.** Open the existing Netplan YAML with `sudo nano`, using its actual filename. On your Windows lab this is `/etc/netplan/50-cloud-init.yaml`.

For **ubuntu1**, use:

```yaml
network:
  version: 2
  renderer: networkd
  ethernets:
    eth0:
      dhcp4: false
      addresses:
        - 192.168.250.11/24
      routes:
        - to: default
          via: 192.168.250.1
      nameservers:
        addresses:
          - 1.1.1.1
          - 8.8.8.8
```

On ubuntu2 change only `.11` to `.12`; on ubuntu3 use `.13`. Replace `eth0` only if inspection showed another interface name. Public DNS servers above are examples; use approved reachable DNS servers if required by your network. Windows NAT's gateway address is not automatically a DNS server.

### Step U3-macOS: Two-NIC Netplan example

**MAC GUESTS ONLY: inside each Ubuntu VM.** Open its existing Netplan YAML file. For ubuntu1, replace the two example MAC addresses below with that VM's actual adapter MAC addresses recorded in UTM. The Shared Network adapter becomes `wan0`; the Host Only adapter becomes `lab0`.

```yaml
network:
  version: 2
  renderer: networkd
  ethernets:
    wan0:
      match:
        macaddress: "02:00:00:00:01:01"
      set-name: wan0
      dhcp4: true
      dhcp4-overrides:
        route-metric: 100
    lab0:
      match:
        macaddress: "02:00:00:00:01:02"
      set-name: lab0
      dhcp4: false
      addresses:
        - 192.168.250.11/24
```

**Do not copy the example MAC addresses unchanged.** Use each VM's unique MACs and corresponding `.11`, `.12`, or `.13` address. There is deliberately **no default route or DNS server on lab0**. DHCP on wan0 provides outbound routing and DNS. If guest interface renaming cannot complete while the interfaces are active, keep console access and follow the reboot check below before starting Kubernetes.

### Step U4: Validate, apply, and check persistence

**INSIDE EACH VM:** Use spaces, never tabs. Save only YAML, without Markdown fence lines. Replace `50-cloud-init.yaml` below with the actual filename if different.

```bash
sudo chmod 600 /etc/netplan/50-cloud-init.yaml
sudo netplan generate
sudo netplan try
```

Stop if generation reports errors. `try` applies temporarily and asks for confirmation; use the hypervisor console, not an SSH session whose address may change. Verify the configuration, then press Enter to accept before the timeout. Recheck after reboot; do not reboot an existing working Kubernetes node as casual setup.

```bash
ip -br addr
ip route
curl -I --max-time 10 https://ubuntu.com
```

Windows guests: fixed IP on eth0, default route through `192.168.250.1`. Mac guests: fixed IP on lab0, DHCP address and default route on wan0. Never configure a Mac guest's gateway as `192.168.250.1` in this two-NIC design.

For a **new unclustered VM**, reboot, unlock any encrypted disk through the console, and verify those settings persist:

```bash
sudo reboot
```

### Step U5: Verify peer connectivity

**ON UBUNTU1:**

```bash
ping -c 3 192.168.250.12
ping -c 3 192.168.250.13
```

**ON UBUNTU2:**

```bash
ping -c 3 192.168.250.11
ping -c 3 192.168.250.13
```

**ON UBUNTU3:**

```bash
ping -c 3 192.168.250.11
ping -c 3 192.168.250.12
```

Expect replies and test internet access on all three VMs. These peer requests stay on the private lab network; internet traffic uses NAT. If they fail, check the selected common switch/network, addresses, duplicate MACs, and firewalls before Kubernetes installation.

Windows gateway ping may be blocked even while HTTPS works. If permitted by host policy, create a narrowly scoped ICMP rule once, **on the WINDOWS HOST in administrator PowerShell**:

```powershell
New-NetFirewallRule -DisplayName "K8sLab gateway ping" -Direction Inbound -Action Allow -Protocol ICMPv4 -IcmpType 8 -InterfaceAlias "vEthernet (K8sLab)" -LocalAddress 192.168.250.1 -RemoteAddress 192.168.250.0/24 -Profile Any
```

Skip this if the rule already exists; it is not required for NAT or Kubernetes. Do not disable the Windows, macOS, or Ubuntu firewall to bypass a problem. Ensure API TCP 6443, kubelet TCP 10250, and Flannel VXLAN UDP 8472 are permitted on the lab path as appropriate. Do not publicly expose etcd ports 2379-2380.

## 5. SSH, Resource Checks, and a Clean Starting Point

### Step C1: Enable SSH and use a host terminal

**ALL UBUNTU VMS:** After network access works:

```bash
sudo apt-get update
sudo apt-get install -y openssh-server
sudo systemctl enable --now ssh
systemctl is-active ssh
```

If Ubuntu's firewall is enabled, allow SSH from the host's appropriate management address using your approved policy. Do not expose port 22 publicly or disable the firewall. Verify SSH host fingerprints from the console before accepting them on a new client connection.

**WINDOWS HOST: Windows Terminal**, substitute your actual Ubuntu user:

```powershell
ssh imadmin@192.168.250.11
```

**MAC HOST: Terminal.** Obtain ubuntu1's wan0 DHCP address using `ip -4 -br addr show wan0` in its console, then substitute that actual address:

```bash
ssh YOUR_UBUNTU_USER@UBUNTU1_WAN_IP
```

The Mac management address may change with DHCP; the fixed lab address used by Kubernetes does not. Repeat for workers. In either host terminal, SSH sessions support convenient text copying; once logged in, `hostname` must show the expected Ubuntu VM before running node commands. Do not copy administrative kubeconfigs to workers just to make kubectl work there.

### Step C2: Verify CPU, RAM, storage, and identity

**ALL UBUNTU VMS:**

```bash
hostname
ps -p 1 -o comm=
free -h
nproc
df -h /
lsblk -o NAME,SIZE,TYPE,FSTYPE,MOUNTPOINTS
cat /etc/machine-id
ip link
```

Expect systemd, two CPUs, adequate guest RAM, and distinct machine IDs and MAC addresses. On Hyper-V, `sudo cat /sys/class/dmi/id/product_uuid` also identifies the VM. That DMI file may be absent on ARM64, so do not make its existence an ARM prerequisite. Compare actual identities rather than regenerating them blindly.

`df -h /` shows filesystem size, not the whole virtual disk. If the disk is 30 GiB but `/` is only about 14 GiB, inspect LVM **inside that VM**:

```bash
sudo pvs
sudo vgs
sudo lvs
```

Only if you have the verified Week 13 layout, root is ext4 on `/dev/ubuntu-vg/ubuntu-lv`, and the volume group has free space that you intend to allocate entirely to `/`, back up important data and run:

```bash
sudo lvextend -l +100%FREE -r /dev/ubuntu-vg/ubuntu-lv
df -h /
```

Expect approximately 27 GiB after boot partitions. If the layout differs, stop: do not run partition growth, LUKS resizing, or formatting commands based on this example. Do not edit Hyper-V `.avhdx` checkpoint chains manually. No host disk expansion is needed when free LVM extents already exist inside the VM.

### Step C3: Confirm MicroK8s is not installed

**ALL UBUNTU VMS:**

```bash
snap list microk8s
```

Expected: no matching snap. If installed, do not install kubeadm alongside it. Inspect its workloads/storage and plan removal separately; never purge an installation containing data you need.

If MicroK8s was removed previously, inspect both network leftovers and the saved AppArmor profile:

```bash
ip -br addr
sudo test -e /etc/apparmor.d/cri-containerd.apparmor.d && sudo cat /etc/apparmor.d/cri-containerd.apparmor.d
```

Your Windows lab encountered a MicroK8s-specific profile that denied signals from `runc`, leaving Pods stuck Terminating. Removal plus reboot did not remove that saved policy. If this profile exists, review it against your current runtime's supported policy before starting maintenance exercises. A missing `signal (receive) peer=runc,` rule was the confirmed issue on ubuntu3; do not apply profile edits blindly to a different error. Keep AppArmor enforced, back up policy outside `/etc/apparmor.d`, and reload only a verified correction. Do not force-delete Pods or disable AppArmor to hide runtime failures.

## 6. Bootstrap Kubernetes: Shared Steps and macOS Differences

### Step K1: Prepare all three Linux nodes

**ALL UBUNTU VMS:** Follow Day 2 in [kubernetes-security-week-13.md](kubernetes-security-week-13.md) for swap, kernel modules/sysctls, containerd configuration, and Kubernetes packages. Those Linux preparation steps apply to both AMD64 and ARM64 Ubuntu; the package manager selects architecture-appropriate packages.

Check the current release documentation before choosing versions. Match the same supported Kubernetes minor and patch release across all three nodes; the existing Windows cluster uses v1.37.2. Do not upgrade or downgrade an existing cluster merely to match an example. Check ARM64 support for every additional image and downloaded binary.

Do not rerun the Hyper-V-specific network instructions in Week 13 on macOS. On Mac guests the static node interface is lab0, not eth0, and the default route is through wan0. Flannel configuration differs as described below.

### Step K2-macOS: Pin kubelet's node IP before init/join

**MAC GUESTS ONLY: inside each Ubuntu VM, after packages are installed but before init/join.** Inspect `/etc/default/kubelet` first; preserve any existing needed arguments rather than overwriting them.

```bash
sudo nano /etc/default/kubelet
```

On **ubuntu1**, set this line:

```text
KUBELET_EXTRA_ARGS=--node-ip=192.168.250.11
```

On **ubuntu2**, use `.12`; on **ubuntu3**, use `.13`. This pins the Kubernetes InternalIP to the stable private adapter, rather than the DHCP adapter. The kubeadm package's systemd unit reads this environment file; verify that configuration if using a different packaging method. Do not change a running joined node's identity using this as an ad hoc migration procedure.

### Step K3: Initialize only ubuntu1

**UBUNTU1 only, on a new cluster:** Follow Week 13 Day 3 with node name ubuntu1, advertise address `192.168.250.11`, control-plane endpoint `192.168.250.11:6443`, Pod CIDR `10.244.0.0/16`, Service CIDR `10.96.0.0/12`, and your installed Kubernetes version. Never run `kubeadm init` on the workers.

Set up the dedicated kubeconfig on ubuntu1 as documented there, then verify:

```bash
export KUBECONFIG="$HOME/.kube/week13.conf"
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
kubectl get --raw='/readyz'
kubectl get nodes -o wide
```

Expect the fixed API address, `ok`, and one node. NotReady is expected before the CNI is installed. On a Mac, do not continue if the node InternalIP is its wan0 address.

Keep the kubeconfig private. In new ubuntu1 Bash sessions, export the variable again or add the export once to `~/.bashrc`. Workers do not automatically receive an administrative kubectl configuration when joining.

### Step K4: Install Flannel once, with the correct interface

**UBUNTU1:** Follow Week 13 Day 4 to download and inspect the pinned Flannel release manifest. Check that its network is `10.244.0.0/16` and its images support the guest architecture. Install only one CNI.

**WINDOWS:** Use the manifest as documented in Week 13. Its default-interface selection matches the single eth0 network.

**MACOS:** Before the first apply, open the downloaded `kube-flannel.yml` with Nano. Inside the DaemonSet's main container named `kube-flannel`, find its `args` list. Preserve existing arguments and add `--iface=lab0` as another list item at the same indentation:

```yaml
        args:
        - --ip-masq
        - --kube-subnet-mgr
        - --iface=lab0
```

The snippet shows the relevant list, not a complete manifest. Do not replace the full file with it. Validate the edited manifest with a server-side dry run, then apply from ubuntu1. This ensures VXLAN uses the stable lab link on every node, not the NAT/download adapter.

```bash
kubectl apply --dry-run=server -f kube-flannel.yml
```

Only after validation succeeds:

```bash
kubectl apply -f kube-flannel.yml
kubectl -n kube-flannel rollout status daemonset/kube-flannel-ds --timeout=180s
kubectl wait --for=condition=Ready node/ubuntu1 --timeout=180s
kubectl -n kube-system rollout status deployment/coredns --timeout=180s
```

If the Mac's lab addresses are not reachable between guests, fix UTM networking before retrying. Do not remove control-plane taints or install a second CNI to mask a network error. The basic Flannel installation does not enforce NetworkPolicies.

### Step K5: Join ubuntu2, then ubuntu3

**EACH WORKER:** Check `hostname`, the fixed node IP, active containerd, swap disabled, matching packages, `SystemdCgroup = true`, and API connectivity:

```bash
nc -vz -w 3 192.168.250.11 6443
sudo test -e /etc/kubernetes/kubelet.conf && echo 'STOP: worker may already be joined'
```

If the STOP message appears, inspect `kubectl get nodes` from ubuntu1 before doing anything else. Do not repeatedly join or reset a node that is already Ready.

**UBUNTU1:** Generate a short-lived join command only when the workers are ready:

```bash
sudo kubeadm token create --ttl 30m --print-join-command
```

Keep the output private. **EACH WORKER:** Temporarily disable Bash history with `set +o history`, run the generated command with `sudo` at the beginning, and restore history with `set -o history`. Explicit `--node-name ubuntu2` or `ubuntu3` and `--cri-socket=unix:///run/containerd/containerd.sock` can be appended consistently with Week 13. Never add `--control-plane` for these workers.

On the Mac workers, the previously configured kubelet node-IP override must already match their lab addresses. Do not share join commands, tokens, certificate keys, or kubeconfig contents in chat. If a token is exposed, revoke it on ubuntu1; revoking a bootstrap token does not require rejoining nodes that already joined successfully.

### Step K6: Verify the complete cluster

**UBUNTU1:**

```bash
kubectl wait --for=condition=Ready nodes --all --timeout=180s
kubectl get nodes -o wide
kubectl -n kube-flannel get pods -o wide
kubectl -n kube-system get pods -o wide
```

Expect ubuntu1/ubuntu2/ubuntu3 Ready, InternalIPs `.11`/`.12`/`.13`, one healthy Flannel Pod and kube-proxy Pod per node, and Ready CoreDNS replicas. ARM Macs should report `arm64` architecture; an AMD64 guest is not expected there.

Complete Week 13's application, DNS, Service, and HTTP test. Check client and server placement with `kubectl -n week13 get pods -o wide`: successful traffic between Pods on different nodes verifies more than a same-node request. Ready nodes alone do not prove cross-node networking.

## 7. Diagrams and Continuing the Course

### Windows network

```mermaid
flowchart TB
  Internet[Internet] --- Host[Windows host with outbound network access]
  Host --- NAT[K8sLabNAT and gateway 192.168.250.1]
  NAT --- Switch[K8sLab internal switch]
  Switch --- W1[ubuntu1 192.168.250.11]
  Switch --- W2[ubuntu2 192.168.250.12]
  Switch --- W3[ubuntu3 192.168.250.13]
```

### macOS network

```mermaid
flowchart TB
  Internet[Internet] --- NAT[macOS UTM Shared Network NAT]
  Host[Mac Terminal SSH over Shared Network] --- NAT
  NAT --- W1[ubuntu1 wan0 DHCP and lab0 .11]
  NAT --- W2[ubuntu2 wan0 DHCP and lab0 .12]
  NAT --- W3[ubuntu3 wan0 DHCP and lab0 .13]
  W1 --- Lab[Common K8sLab Host Network 192.168.250.0/24]
  W2 --- Lab
  W3 --- Lab
```

The Mac lab link carries node-to-node API, kubelet, and Flannel traffic; wan0 supplies downloads and host management. The private network's host-only label does not mean every isolated per-VM network is automatically shared: explicitly selecting the same named Host Network is essential.

After successful setup, continue with [kubernetes-security-week-13.md](kubernetes-security-week-13.md), then [kubernetes-security-week-14.md](kubernetes-security-week-14.md) and [kubernetes-security-week-15.md](kubernetes-security-week-15.md). Treat Hyper-V UI references as Windows-only, use the Mac lab0/wan0 substitutions, and keep the same node names and role assignments.

For maintenance, run kubectl on ubuntu1 targeting ubuntu2 or ubuntu3; run `systemctl` and host log checks inside the specific worker. Never drain ubuntu1 in this single-control-plane lab. Some later guides intentionally create separate kind clusters; follow their context/isolation rules instead of silently substituting this kubeadm cluster.

## 8. Daily Start, Stop, and Recovery Habits

1. Start the VMs and unlock encrypted disks in their consoles if required. Host restart does not guarantee encrypted guests boot unattended.
2. Confirm fixed node IPs, swap state, and runtime/kubelet health inside each node. On Mac, reconnect SSH through the actual wan0 address if DHCP changed.
3. On ubuntu1, export its dedicated kubeconfig, verify the server, and check all nodes before a lab.
4. Shut guests down gracefully using `sudo poweroff` inside each VM when finished; stop workers before the control plane. This lab will be unavailable while off. Do not terminate hypervisor processes or delete disks to stop it.
5. Keep backups outside the failed node. Hypervisor checkpoints are short-term lab rollback aids, not a tested etcd or persistent-volume backup strategy. Do not roll back one member of a live cluster casually.

Never run blanket firewall flushes, globally disable AppArmor, or remove unknown networking to fix a lab symptom. Capture evidence and change the smallest verified cause. This guide was checked against official platform documentation, but its VM provisioning paths must be verified on your installed hypervisor versions; no host networks or VMs are created by reading this document.

## References

- [Ubuntu Server downloads](https://ubuntu.com/download/server)
- [Ubuntu Server ARM downloads](https://ubuntu.com/download/server/arm)
- [Microsoft: Hyper-V NAT network setup](https://learn.microsoft.com/en-us/virtualization/hyper-v-on-windows/user-guide/setup-nat-network)
- [UTM for macOS](https://mac.getutm.app/)
- [UTM Ubuntu installation guide](https://docs.getutm.app/guides/ubuntu/)
- [UTM QEMU network modes](https://docs.getutm.app/settings-qemu/devices/network/network/)
- [UTM named Host Networks](https://docs.getutm.app/preferences/macos/#host-networks)
- [Netplan examples](https://netplan.readthedocs.io/en/stable/examples/)
- [Kubeadm installation](https://kubernetes.io/docs/setup/production-environment/tools/kubeadm/install-kubeadm/)
- [Kubernetes container runtime configuration](https://kubernetes.io/docs/setup/production-environment/container-runtimes/)
- [Flannel deployment](https://github.com/flannel-io/flannel#deploying-flannel-manually)