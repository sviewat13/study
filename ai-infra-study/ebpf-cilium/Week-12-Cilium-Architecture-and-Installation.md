# Week 12: Cilium Architecture and Installation
**Duration:** 8 hours | **Topics:** Cilium agent, eBPF datapath, endpoint identities, kube-proxy replacement

## 🎯 Learning Objectives

By the end of this week you will understand:
- Cilium architecture components
- eBPF datapath vs traditional kube-proxy
- Endpoint identities
- Cilium agent and operator
- Installation on kind cluster

---

## 📚 Cilium Architecture

### 1. Cilium Components (What?)

**Cilium Agent:**
```
Runs on every node
Responsibilities:
  - Load eBPF programs into kernel
  - Manage network policies
  - Track pod endpoints
  - Collect metrics/telemetry
  
Language: Go
Type: DaemonSet (one per node)
```

**Cilium Operator:**
```
Runs on control plane (usually 2-3 replicas)
Responsibilities:
  - Manage cluster-wide state
  - Allocate node IDs
  - Coordinate IPAM (IP allocation)
  - Handle configuration
  
Language: Go
Type: Deployment
```

**Hubble:**
```
Observability tool (included with Cilium)
Responsibilities:
  - Collect flow information
  - Show traffic flows
  - Visualize connectivity
  
Language: Go + React (UI)
Type: Optional DaemonSet
```

---

### 2. eBPF Datapath (What?)

**Traditional (iptables/kube-proxy):**
```
Packet arrives
        ↓
iptables rules match
        ↓
kube-proxy decides routing
        ↓
Packet forwarded
        ↓
CPU intensive, context switches
```

**Cilium eBPF datapath:**
```
Packet arrives
        ↓
eBPF program runs in kernel (XDP or TC)
        ↓
Direct decision (no userspace)
        ↓
Fast native code (compiled)
        ↓
No kube-proxy needed
        ↓
CPU efficient, kernel execution
```

**Benefits:**
```
- No context switches (kernel stays in control)
- Native performance (like XDP)
- Atomic transactions (no race conditions)
- Policy evaluation per-packet
```

---

### 3. Endpoint Identities (What?)

**Endpoint** = pod with network identity

**Problem Cilium solves:**
```
IP addresses change:
  Pod restarts → new IP
  Scaling → new IPs
  
Tracking by IP is unreliable
Solution: Track by labels (identity)
```

**How it works:**
```
Pod created with labels:
  app: web
  tier: frontend

Cilium assigns identity ID: 1234
        ↓
All pods with same labels get same identity ID
        ↓
Policy rules use identity, not IP
        ↓
When pod deleted and new one created with same labels:
  New pod automatically gets same identity ID
  Policy continues to work!
```

**Identity propagation:**
```
Pod's labels → Cilium identity ID
              ↓
         eBPF datapath
              ↓
        Uses identity, not IP
              ↓
Policies automatically apply to all matching pods
```

---

### 4. kube-proxy Replacement (What?)

**How Cilium replaces kube-proxy:**

Traditional:
```
Service 10.96.1.100:80
        ↓
kube-proxy watches Services
        ↓
Adds iptables/IPVS rules
        ↓
Incoming traffic matched by kernel
        ↓
Forwarded to pod
```

Cilium:
```
Service 10.96.1.100:80
        ↓
Cilium agent watches Services
        ↓
Loads eBPF program
        ↓
Incoming traffic processed by eBPF
        ↓
Direct forward to pod (no iptables)
        ↓
Faster, simpler, fewer rules
```

---

## 🔧 Hands-On Labs

### Lab 12.1: Install Cilium

**Goal:** Get Cilium running on kind cluster

**Prerequisites:**
```bash
# If not already done
kind create cluster --name cilium-demo

# Verify cluster ready
kubectl get nodes
# Should show control-plane ready
```

**Install Cilium:**
```bash
# Option 1: Using helm (recommended)
helm repo add cilium https://helm.cilium.io
helm repo update

helm install cilium cilium/cilium \
  --namespace kube-system \
  --set kubeProxyReplacement=strict \
  --set k8sServiceHost=cilium-demo-control-plane \
  --set k8sServicePort=6443

# Wait for Cilium pods
kubectl -n kube-system get pods -l k8s-app=cilium
# Should show "Running" status

# Option 2: Using manifest
kubectl apply -f https://raw.githubusercontent.com/cilium/cilium/v1.11/install/kubernetes/quick-install.yaml
```

**Verify installation:**
```bash
# Check Cilium pods
kubectl -n kube-system get pods -l k8s-app=cilium

# Check if kube-proxy is disabled (kube-proxy-replacement=strict)
kubectl -n kube-system get pods -l k8s-app=kube-proxy
# Should show 0 pods running
```

---

### Lab 12.2: Inspect Cilium Agent

**Goal:** See Cilium running on a node

**What to do:**
```bash
# Log into Cilium agent pod
POD=$(kubectl -n kube-system get pods -l k8s-app=cilium -o jsonpath='{.items[0].metadata.name}')
kubectl -n kube-system exec -it $POD -- bash

# Inside Cilium pod
cilium status
# Output shows:
# KVStore: Ok, etcd
# Kubernetes: 1.21 (api-server)
# Cilium: OK (agent running)
# BPF: OK (eBPF programs loaded)
# IPAM: OK (IP allocation working)

# See loaded eBPF programs
bpftool prog list
# Shows XDP, TC, kprobe programs

# See endpoints (pods)
cilium endpoint list
# Output shows all pods and their status

# Monitor traffic in real-time
cilium monitor --type=drop
# Shows dropped packets
```

---

### Lab 12.3: Deploy App with Cilium

**Goal:** Test Cilium networking on pods

**Deploy apps:**
```bash
# Create namespace
kubectl create namespace cilium-demo

# Deploy frontend
kubectl -n cilium-demo apply -f - << 'EOF'
apiVersion: apps/v1
kind: Deployment
metadata:
  name: frontend
spec:
  replicas: 2
  selector:
    matchLabels:
      app: frontend
  template:
    metadata:
      labels:
        app: frontend
        tier: web
    spec:
      containers:
      - name: nginx
        image: nginx:latest
        ports:
        - containerPort: 80
EOF

# Deploy backend
kubectl -n cilium-demo apply -f - << 'EOF'
apiVersion: apps/v1
kind: Deployment
metadata:
  name: backend
spec:
  replicas: 2
  selector:
    matchLabels:
      app: backend
  template:
    metadata:
      labels:
        app: backend
        tier: api
    spec:
      containers:
      - name: api
        image: nginx:latest
        ports:
        - containerPort: 80
EOF

# Expose services
kubectl -n cilium-demo expose deployment frontend --port=80 --target-port=80
kubectl -n cilium-demo expose deployment backend --port=80 --target-port=80

# Wait for pods
kubectl -n cilium-demo get pods -o wide
```

---

### Lab 12.4: Check Cilium Endpoints

**Goal:** See how Cilium tracks pods

**What to do:**
```bash
# Log into Cilium agent
POD=$(kubectl -n kube-system get pods -l k8s-app=cilium -o jsonpath='{.items[0].metadata.name}')
kubectl -n kube-system exec -it $POD -- bash

# Inside Cilium pod
cilium endpoint list
# Output shows:
# ENDPOINT   LABELS                             STATE   
# 123        k8s:app=frontend                   ready
# 124        k8s:app=backend                    ready
# ...

# Get detailed info on endpoint
cilium endpoint get 123
# Shows:
# - Policy rules
# - IP address
# - Connected endpoints
# - eBPF programs loaded

# Inspect policy
cilium policy get
# Shows enforced policies
```

---

### Lab 12.5: Test Pod Connectivity

**Goal:** Verify pods can communicate

**What to do:**
```bash
# From frontend pod
kubectl -n cilium-demo exec -it <frontend-pod> -- bash

# Try to reach backend service
curl http://backend
# Should return nginx response

# Check DNS
nslookup backend
# Should resolve to service IP

# Track in Cilium monitor
# In another terminal:
kubectl -n kube-system exec -it $CILIUM_POD -- cilium monitor

# From pod, curl again
curl http://backend
# See traffic flows in monitor output
```

---

### Lab 12.6: View eBPF Programs

**Goal:** See eBPF datapath in action

**What to do:**
```bash
# In Cilium pod
cilium status | grep BPF
# Output: BPF: OK

# List loaded programs
bpftool prog list
# Shows:
# ID TYPE NAME         LOADED
# 1  xdp  cilium_xdp   yes
# 2  tc   cilium_tc_in yes
# 3  tc   cilium_tc_out yes
# ...

# Show program details
bpftool prog show id 1
# Shows compilation timestamp, size, etc

# Dump bytecode
bpftool prog dump xlated id 1 | head -50
# Shows eBPF instructions (like assembly)
```

---

## 📝 Review Questions

1. What are the main Cilium components?
2. What's the difference between Cilium agent and operator?
3. How does Cilium replace kube-proxy?
4. What is endpoint identity and why important?
5. How does eBPF datapath improve performance?
6. What is Hubble?
7. What eBPF hooks does Cilium use?

---

## 📋 Deliverable

1. ✅ Cilium successfully installed (`kubectl get pods -n kube-system | grep cilium`)
2. ✅ `cilium status` output showing all components OK
3. ✅ Diagram: Cilium architecture with eBPF datapath
4. ✅ `cilium endpoint list` showing pods and identities
5. ✅ eBPF program list from `bpftool prog list`
6. ✅ Answer all review questions

---

## ⬜ Next Steps

- ✅ Complete all 6 labs
- ✅ Cilium running on cluster
- ⬜ Next week: Cilium network policies and Hubble

---

## 🔗 Additional Resources

- **Cilium documentation:** https://docs.cilium.io/
- **Cilium getting started:** https://docs.cilium.io/en/stable/gettingstarted/
- **BPF/XDP reference:** https://docs.cilium.io/en/stable/reference-guides/bpf/
