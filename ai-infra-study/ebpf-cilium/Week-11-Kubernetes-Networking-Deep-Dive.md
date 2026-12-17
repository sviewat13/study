# Week 11: Kubernetes Networking Deep Dive
**Duration:** 8 hours | **Topics:** Pod IP assignment, overlay networks, DNS, NetworkPolicy

## 🎯 Learning Objectives

By the end of this week you will understand:
- Pod IP assignment (IPAM)
- Overlay vs native routing
- Kubernetes DNS
- Network policies
- Calico and BGP basics

---

## 📚 Kubernetes Networking Deep Dive

### 1. Pod IP Assignment (What?)

**IPAM** = IP Address Management

**How it works:**
```
Pod created by kubelet
        ↓
Kubelet calls CNI plugin
        ↓
CNI asks IPAM component: "What IP should this pod have?"
        ↓
IPAM allocates from pool (e.g., 10.244.0.0/16)
        ↓
CNI assigns IP to pod's veth interface
        ↓
Pod has unique IP across cluster
```

**IP pooling:**
```
10.244.0.0/16 = cluster pod network
  ├─ 10.244.0.0/24 = node 1 subnet
  ├─ 10.244.1.0/24 = node 2 subnet
  └─ 10.244.2.0/24 = node 3 subnet

Each node gets /24 subnet for its pods
Pods within node talk directly (switch)
Cross-node traffic needs routing/overlay
```

---

### 2. Overlay vs Native Routing (What?)

**Native Routing:**
```
Network knows routes:
  10.244.0.0/24 via node1
  10.244.1.0/24 via node2
  10.244.2.0/24 via node3

Pod1 on node1 wants to send to pod2 on node2
        ↓
Pod1: "destination is 10.244.1.x, need to route"
        ↓
Kernel checks routing table
        ↓
Routes to 10.244.1.0/24 via node2
        ↓
Sends directly to node2

Requires: BGP-aware network or static routes
Faster (no encapsulation overhead)
```

**Overlay Network (VXLAN):**
```
Encapsulate pod-to-pod packets in host-to-host tunnel

Pod1@node1 → Pod2@node2
        ↓
Kernel: "destination IP 10.244.1.x not in my subnet"
        ↓
Encapsulates: wraps pod packet in host-to-host packet
        ↓
Sends via host ethernet (can reach any network)
        ↓
Node2 receives, decapsulates
        ↓
Pod2 receives inner packet

Requires: no special network setup
Slower (encapsulation overhead ~5-10%)
Works anywhere
```

---

### 3. Kubernetes DNS (What?)

**CoreDNS** = DNS server inside Kubernetes

**Service DNS:**
```
Service name: "web"
Namespace: "default"

Full DNS name: web.default.svc.cluster.local

Query: nslookup web.default.svc.cluster.local
Response: 10.96.1.100 (Service IP)
```

**Pod DNS:**
```
Pod gets search domains:
  default.svc.cluster.local
  svc.cluster.local
  cluster.local

Pod can ping "web" (CoreDNS resolves to full name)
Or ping "web.default" (adds svc.cluster.local)
Or ping "web.default.svc.cluster.local" (full)
```

---

### 4. NetworkPolicy (What?)

**NetworkPolicy** = firewall rules in Kubernetes

**Example:**
```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: deny-all
spec:
  podSelector: {}
  policyTypes:
  - Ingress
  # Empty ingress = no traffic allowed
```

**Allow specific traffic:**
```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: allow-web
spec:
  podSelector:
    matchLabels:
      tier: web
  policyTypes:
  - Ingress
  ingress:
  - from:
    - podSelector:
        matchLabels:
          tier: frontend
    ports:
    - port: 80
  # Only allow traffic from frontend pods on port 80
```

---

## 🔧 Hands-On Labs

### Lab 11.1: Inspect Pod Network Setup

**Goal:** See how pod gets its IP

**What to do:**

Create a pod and inspect its networking:
```bash
# Start a pod
kubectl run -n demo nettest --image=busybox --rm -it -- sh

# Inside the pod
ip addr
# Output: eth0 with IP like 10.244.0.5

ip route
# Output:
# default via 10.244.0.1 dev eth0
# 10.244.0.0/24 dev eth0  (direct subnet)

# Try to ping another pod
ping 10.244.0.6
# If another pod exists

# Try to reach service
ping web.default.svc.cluster.local
# Should resolve to service IP
```

**On host machine:**
```bash
# See veth devices created by Kubernetes
ip link show
# Output shows many veth* devices (one per pod)

# Check which namespace is pod
docker ps
# Find the pod container

# Inspect container network
docker inspect <container-id> | grep NetworkSettings

# Or check host routing table
ip route show
# Shows routes for pod subnets
```

---

### Lab 11.2: Test Pod-to-Pod Communication

**Goal:** Verify cross-node pod connectivity

**Setup - Create pods on different nodes:**
```bash
# If you have multi-node cluster
kubectl -n demo run pod1 --image=busybox --rm -it -- sh
# Note its IP

# In another terminal
kubectl -n demo run pod2 --image=busybox --rm -it -- sh
# Note its IP

# From pod1 - ping pod2
ping <pod2-ip>
# Should succeed
```

**Check traffic path:**
```bash
# In pod1
traceroute <pod2-ip>
# Shows hops to reach pod2

# Or use iperf if on same node
iperf3 -s  # in pod2
iperf3 -c <pod2-ip>  # in pod1
```

---

### Lab 11.3: Inspect CoreDNS

**Goal:** Understand Kubernetes DNS

**What to do:**
```bash
# Check CoreDNS pods
kubectl -n kube-system get pods | grep coredns

# Try DNS from pod
kubectl -n demo run dns-test --image=busybox --rm -it -- sh

# Inside pod shell
nslookup kubernetes.default
# Output:
# Server: 10.96.0.10 (CoreDNS)
# Name: kubernetes.default
# Address: 10.96.0.1

# Try service DNS
nslookup web.demo
# Should resolve to service IP

# Try pod DNS
# If pod is 10.244.0.5 in default namespace
nslookup 5-0-244-10.default.pod.cluster.local
# Shows pod hostname
```

---

### Lab 11.4: Create NetworkPolicy

**Goal:** Test network policies

**Create a policy:**
```yaml
# Save as policy.yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: allow-web
  namespace: demo
spec:
  podSelector:
    matchLabels:
      app: web
  policyTypes:
  - Ingress
  ingress:
  - from:
    - podSelector:
        matchLabels:
          app: client
    ports:
    - port: 80
      protocol: TCP
```

**Apply it:**
```bash
kubectl apply -f policy.yaml

# Verify
kubectl -n demo get networkpolicy
```

**Test it:**
```bash
# Create web pod
kubectl -n demo run web --image=nginx --labels=app=web -- sleep 100000

# Create client pod (should be allowed)
kubectl -n demo run client --image=busybox --labels=app=client -- sleep 100000

# From client pod
kubectl -n demo exec -it client -- wget -O- http://web
# Should succeed (allowed)

# Create other pod (should be blocked)
kubectl -n demo run other --image=busybox --labels=app=other -- sleep 100000

# From other pod
kubectl -n demo exec -it other -- wget --timeout=2 -O- http://web
# Should timeout (denied)
```

---

### Lab 11.5: Check Calico/BGP Routes

**Goal:** Understand how routes propagate (if using Calico)

**Check Calico:**
```bash
# See if Calico is installed
kubectl -n calico-system get pods

# If not installed, Flannel or other plugin used
kubectl -n kube-system get pods | grep -E 'flannel|calico|cilium'
```

**Check routes:**
```bash
# On each node, see routes
ip route show

# Output shows pod subnets and their gateways
# 10.244.0.0/24 via 192.168.1.10 (node routing)
# 10.244.1.0/24 via 192.168.1.11
```

**Check BGP (if Calico):**
```bash
# View BGP neighbors
calicoctl node status
# Shows BGP peers

# View routes
calicoctl ipam show
# Shows IP allocations
```

---

## 📝 Review Questions

1. How does CNI plugin assign IPs to pods?
2. Overlay network vs native routing: when use each?
3. What's the overhead of VXLAN overlay?
4. How does Kubernetes DNS work?
5. What is NetworkPolicy and when use it?
6. Can you have overlapping pod networks? Why/why not?
7. How does traffic reach a pod from external?

---

## 📋 Deliverable

1. ✅ Pod network configuration (ip addr output)
2. ✅ Kubernetes cluster routing table
3. ✅ DNS resolution output (service and pod DNS)
4. ✅ NetworkPolicy YAML and test results
5. ✅ Diagram: overlay vs native routing
6. ✅ Answer all review questions

---

## ⬜ Next Steps

- ✅ Complete all 5 labs
- ✅ Understand Kubernetes networking
- ⬜ Next week: Cilium installation and architecture

---

## 🔗 Additional Resources

- **Kubernetes networking:** https://kubernetes.io/docs/concepts/services-networking/
- **NetworkPolicy:** https://kubernetes.io/docs/concepts/services-networking/network-policies/
- **CoreDNS:** https://coredns.io/
- **Calico docs:** https://docs.projectcalico.org/
