# Week 10: Advanced Benchmarking (Part 2) + Kubernetes Networking Intro
**Duration:** 8 hours | **Topics:** Performance tuning, XDP paper analysis, Kubernetes fundamentals

## 🎯 Learning Objectives

By the end of this week you will understand:
- Advanced performance benchmarking
- Reading and analyzing XDP paper results
- Kubernetes pods and services
- CNI (Container Network Interface)
- kube-proxy responsibilities

---

## 📚 Benchmarking & Kubernetes Intro

### 1. Performance Analysis (What?)

**VM vs Native XDP:**
```
XDP runs in two modes:
  
VM/Generic mode:
  Runs in kernel as software
  Works on any NIC
  ~1-5 Gbps throughput (varies)
  
Native mode:
  Runs in NIC driver
  Requires driver support
  10+ Gbps throughput
  Hardware offload can achieve line rate (100+ Gbps)
```

**Measuring overhead:**
```
Latency = delay added by processing
Throughput = packets per second
CPU = processor utilization (%)

Formula:
  Overhead % = (baseline - optimized) / baseline * 100
```

---

### 2. Kubernetes Networking (What?)

**Pod** = container in Kubernetes (like Docker container)

**Pod networking requirements:**
```
1. Each pod gets unique IP
2. Pods can reach each other (even across nodes)
3. Pods can reach external networks
4. No NAT by default (or transparent NAT)
```

**Service** = abstraction for accessing pods

```
Pod IPs: 10.244.1.1, 10.244.1.2, 10.244.1.3
        ↓
Service (virtual IP): 10.96.1.1
        ↓
Requests to 10.96.1.1 load-balanced to pods
```

---

### 3. CNI (Container Network Interface) (What?)

**CNI** = plugin interface for Kubernetes networking

**How it works:**
```
Kubelet (Kubernetes agent) calls CNI plugin
        ↓
CNI plugin:
  1. Creates network namespace
  2. Creates veth pair
  3. Attaches to network
  4. Assigns IP address
  5. Sets up routes
        ↓
Container can communicate
```

**Common CNI plugins:**
```
Flannel    - simple VXLAN overlay network
Calico     - BGP-based, L3 routing
Cilium     - eBPF-based, advanced features
Weave      - mesh network
```

---

### 4. kube-proxy (What?)

**kube-proxy** = network proxy in Kubernetes

**Responsibilities:**
```
1. Watch Service objects
2. When Service IP:port accessed, forward to pod
3. Implement load balancing (round-robin, random)
4. Handle connection tracking
5. Provide DNS resolution (service → IP)
```

**Two modes:**
```
iptables mode:
  Uses netfilter (iptables)
  Simple but can be slow with many rules
  
IPVS mode:
  Uses IPVS (IP Virtual Server)
  Faster than iptables
  Better for high connection count
```

---

## 🔧 Hands-On Labs

### Lab 10.1: Detailed Performance Profiling

**Goal:** Get detailed CPU profile during network activity

**What to do:**

Terminal 1 - Start iperf3:
```bash
iperf3 -s -p 5201
```

Terminal 2 - Profile CPU:
```bash
# Install perf if needed
sudo apt-get install linux-tools-generic

# Collect performance data
sudo perf record -F 99 -a -g iperf3 -c 127.0.0.1 -p 5201 -t 10

# This records where CPU spends time (-F 99 = sample at 99 Hz, -g = call graphs)
```

Terminal 2 - Analyze:
```bash
# Show top functions
sudo perf report

# Or text summary
sudo perf report --stdio | head -50
```

**Output shows:**
```
Overhead    Command    Symbol
 15.42%     iperf3    [kernel.kallsyms]  __copy_user_enhanced_fast_string
  12.31%     iperf3    [kernel.kallsyms]  dev_queue_xmit
   8.92%     iperf3    libpthread        pthread_rwlock_unlock
   ...
```

**What it means:**
```
15.42% = 15% of CPU time in copying data
12.31% = 12% in network transmission
8.92% = 8% in pthread locks
(shows where bottleneck is)
```

---

### Lab 10.2: Analyze XDP Paper Results

**Goal:** Understand research paper performance claims

**Get the paper:**
```bash
# "The eXpress Data Path (CoNEXT 2018)" paper
# Available at: https://doi.org/10.1145/3281411.3281443
# or search "eXpress Data Path CoNEXT 2018"
```

**Key results from paper:**

Figure 3: Throughput comparison
```
VM-only (pure kernel):       2.6 Gbps
Generic XDP:                 3.2 Gbps (23% improvement)
Native XDP (ixgbe):         9.3 Gbps (258% improvement!)
Packet Generator baseline: 10+ Gbps (line rate)
```

**What to understand:**
```
1. XDP significantly faster than kernel network stack
2. Native XDP approaches line rate
3. VM/generic mode overhead (kernel CPU cycles)
4. Benefits decrease if CPU-bound (e.g., DPI)
```

---

### Lab 10.3: Set Up Kubernetes Locally

**Goal:** Get local Kubernetes cluster

**What to do:**

Install kind (Kubernetes in Docker):
```bash
# Download kind binary
curl -Lo ./kind https://kind.sigs.k8s.io/dl/latest/kind-linux-amd64
chmod +x ./kind
sudo mv ./kind /usr/local/bin/kind

# Or install with go
go install sigs.k8s.io/kind@latest
```

Create cluster:
```bash
# Create single-node cluster
kind create cluster --name test

# Check it
kubectl cluster-info
# Output: Kubernetes control plane is running...

kubectl get nodes
# Output: test-control-plane    Ready   master
```

---

### Lab 10.4: Deploy Simple App to Kubernetes

**Goal:** Understand pod networking

**Deploy an app:**
```bash
# Create namespace
kubectl create namespace demo

# Deploy nginx
kubectl -n demo create deployment web --image=nginx --replicas=3

# Wait for pods
kubectl -n demo get pods -o wide
# Shows pod IPs like 10.244.0.2, 10.244.0.3
```

**Expose via Service:**
```bash
kubectl -n demo expose deployment web --port=80 --target-port=80 --type=ClusterIP

kubectl -n demo get svc
# Shows:
# web  ClusterIP 10.96.1.100 <none> 80/TCP
```

**Test connectivity:**
```bash
# From inside a pod
kubectl -n demo run -it test --image=curl --rm -- sh

# Inside the pod shell
curl http://web
# This resolves service name to IP, connects

# Try pod IP directly
curl http://10.244.0.2
# This should also work
```

---

### Lab 10.5: Understand kube-proxy Rules

**Goal:** See how kube-proxy implements services

**What to do:**

Host machine - check iptables rules:
```bash
# kube-proxy adds many iptables rules
sudo iptables -t nat -L -v | grep KUBE | head -20

# Output shows:
# KUBE-SVC-* = Service rules
# KUBE-SEP-* = Service Endpoint rules (individual pods)
# DNAT (Destination NAT) = rewrite destination IP
```

**Detailed look:**
```bash
# Find specific service rule
kubectl -n demo get svc web -o wide
# Service IP: 10.96.1.100

# Find matching iptables rule
sudo iptables -t nat -L -v | grep 10.96.1.100

# Output shows chains that handle this Service IP
```

**How it works:**
```
1. Traffic to Service IP 10.96.1.100 matches rule
2. NAT redirects to one of pod IPs
3. Pod receives traffic (thinks it's direct connection)
4. Response from pod comes back
5. NAT translates response back to Service IP
6. Client sees response from Service (not pod)
```

---

## 📝 Review Questions

1. What is VM vs native XDP mode? Performance difference?
2. What is a pod? How does it differ from Docker container?
3. What is a Service in Kubernetes?
4. What does CNI do?
5. What are kube-proxy responsibilities?
6. What is IPVS mode vs iptables mode?
7. How does traffic reach a pod?

---

## 📋 Deliverable

1. ✅ perf report output showing CPU hotspots
2. ✅ XDP paper summary (2-3 pages)
3. ✅ Kubernetes cluster running (`kubectl get nodes`)
4. ✅ Diagram: Kubernetes Service to Pod routing
5. ✅ iptables rules showing kube-proxy NAT
6. ✅ Answer all review questions

---

## ⬜ Next Steps

- ✅ Complete all 5 labs
- ✅ Understand Kubernetes networking basics
- ⬜ Next week: Cilium installation and architecture

---

## 🔗 Additional Resources

- **perf tutorial:** `man perf` or https://perf.wiki.kernel.org/
- **Kubernetes docs:** https://kubernetes.io/docs/concepts/services-networking/
- **kube-proxy:** https://kubernetes.io/docs/reference/command-line-tools-reference/kube-proxy/
