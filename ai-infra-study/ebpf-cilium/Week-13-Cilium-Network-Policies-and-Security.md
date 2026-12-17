# Week 13: Cilium Network Policies and Security
**Duration:** 8 hours | **Topics:** CiliumNetworkPolicy, L3/L4/L7 rules, Hubble visualization, policy enforcement

## 🎯 Learning Objectives

By the end of this week you will understand:
- CiliumNetworkPolicy syntax and capabilities
- L3/L4 vs L7 policy differences
- Hubble for traffic visualization
- Policy enforcement and monitoring
- Troubleshooting denied connections

---

## 📚 Cilium Network Policies

### 1. Policy Levels (What?)

**L3 Policy (Network Layer):**
```yaml
Allow traffic based on:
  - Source IP/pod
  - Destination IP/pod
  - Protocol (TCP/UDP)

Example: Allow frontend pods to backend pods
```

**L4 Policy (Transport Layer):**
```yaml
Allow traffic based on:
  - Everything in L3
  - Plus port numbers

Example: Allow frontend to backend on port 8080 only
```

**L7 Policy (Application Layer):**
```yaml
Allow traffic based on:
  - Everything in L3/L4
  - Plus HTTP method, URL path, etc

Example: Allow GET /api/users but deny POST /api/admin
Requires: Protocol analysis (DPI)
```

---

### 2. CiliumNetworkPolicy (What?)

**CiliumNetworkPolicy** = Cilium-specific policy format

**Advantages over Kubernetes NetworkPolicy:**
```
- L7 rules (application layer)
- Identity-based (not just IP)
- More flexible selectors
- Easier egress rules
```

**Basic structure:**
```yaml
apiVersion: cilium.io/v2
kind: CiliumNetworkPolicy
metadata:
  name: allow-frontend-to-backend
  namespace: demo
spec:
  endpointSelector:
    matchLabels:
      app: backend      # Policy applies to these pods
  
  ingress:              # Incoming traffic rules
  - fromEndpoints:
    - matchLabels:
        app: frontend
    toPorts:
    - ports:
      - port: "8080"
        protocol: TCP
  
  egress:               # Outgoing traffic rules
  - toEndpoints:
    - matchLabels:
        app: external
```

---

### 3. Hubble (What?)

**Hubble** = Cilium's observability platform

**What it does:**
```
- Captures all network flows
- Drops/allows decisions
- DNS queries
- Shows in real-time
- Web UI visualization
```

**Flow information:**
```
Source pod → Destination pod
  Protocol: TCP
  Port: 80
  Decision: ALLOWED
  Timestamp: 2024-01-15 10:30:45
  Bytes: 1234
```

---

## 🔧 Hands-On Labs

### Lab 13.1: Create L3/L4 Network Policy

**Goal:** Restrict traffic between pods

**Setup - Create apps:**
```bash
kubectl create namespace policy-demo

# Frontend
kubectl -n policy-demo run frontend --image=busybox --labels=app=frontend -- sleep 1000

# Backend  
kubectl -n policy-demo run backend --image=busybox --labels=app=backend -- sleep 1000

# External
kubectl -n policy-demo run external --image=busybox --labels=app=external -- sleep 1000
```

**Create policy - Deny all by default:**
```yaml
# Save as deny-all.yaml
apiVersion: cilium.io/v2
kind: CiliumNetworkPolicy
metadata:
  name: default-deny
  namespace: policy-demo
spec:
  endpointSelector: {}
  ingress: []
  egress:
  - toEndpoints:
    - matchLabels:
        io.kubernetes.pod.namespace: kube-system
    toPorts:
    - ports:
      - port: "53"
        protocol: UDP
      # Allow DNS
```

**Apply it:**
```bash
kubectl apply -f deny-all.yaml

# Test - should fail
kubectl -n policy-demo exec frontend -- ping backend
# Request timed out (denied by policy)
```

**Create policy - Allow frontend to backend:**
```yaml
# Save as allow-frontend-backend.yaml
apiVersion: cilium.io/v2
kind: CiliumNetworkPolicy
metadata:
  name: allow-frontend-backend
  namespace: policy-demo
spec:
  endpointSelector:
    matchLabels:
      app: backend
  
  ingress:
  - fromEndpoints:
    - matchLabels:
        app: frontend
    toPorts:
    - ports:
      - port: "8080"
        protocol: TCP
```

**Apply it:**
```bash
kubectl apply -f allow-frontend-backend.yaml

# Test
kubectl -n policy-demo exec frontend -- ping backend
# Still times out (ping uses ICMP, not TCP 8080)

# Use TCP on correct port
kubectl -n policy-demo exec frontend -- nc -z backend 8080
# May work if backend listens on 8080
```

---

### Lab 13.2: L7 Policy (HTTP-aware)

**Goal:** Control traffic based on HTTP method/path

**Create apps:**
```bash
# Backend with simple HTTP server
kubectl -n policy-demo run web-backend --image=python:3-slim --labels=app=web \
  -c 'python -m http.server 8080' -- sleep 1000
```

**L7 Policy - Allow only GET:**
```yaml
apiVersion: cilium.io/v2
kind: CiliumNetworkPolicy
metadata:
  name: allow-get-only
  namespace: policy-demo
spec:
  endpointSelector:
    matchLabels:
      app: web
  
  ingress:
  - fromEndpoints:
    - matchLabels:
        app: frontend
    toPorts:
    - ports:
      - port: "8080"
        protocol: TCP
      rules:
        http:
        - method: GET
```

**Apply and test:**
```bash
kubectl apply -f allow-get-only.yaml

# From frontend
kubectl -n policy-demo exec frontend -- wget -O- http://web-backend:8080
# Should work (GET request)

# Try POST (should fail)
kubectl -n policy-demo exec frontend -- curl -X POST http://web-backend:8080
# Should be denied
```

---

### Lab 13.3: Install and Use Hubble

**Goal:** Visualize traffic flows

**Install Hubble:**
```bash
# Install Hubble CLI
curl -L https://github.com/cilium/hubble/releases/latest/download/hubble-linux-amd64.tar.gz | tar xz
sudo mv hubble /usr/local/bin/

# Enable Hubble in Cilium (usually enabled by default)
# If not:
helm upgrade cilium cilium/cilium \
  --namespace kube-system \
  --set hubble.enabled=true \
  --set hubble.ui.enabled=true
```

**Use Hubble CLI:**
```bash
# Forward hubble relay port
kubectl -n kube-system port-forward svc/hubble-relay 4245:80 &

# Monitor flows in real-time
hubble observe
# Output shows all flows as they happen

# Filter by namespace
hubble observe -n policy-demo

# Filter by pod
hubble observe -p frontend

# Show only drops
hubble observe --follow --verdict=DENIED
```

**Hubble UI (web):**
```bash
# Forward UI port
kubectl -n kube-system port-forward -l k8s-app=hubble-ui svc/hubble-ui 8081:80 &

# Open in browser
# http://localhost:8081
# Shows live topology and traffic flows
```

---

### Lab 13.4: Monitor Policy Violations

**Goal:** See what traffic is being denied

**What to do:**
```bash
# In one terminal, monitor denies
hubble observe --verdict=DENIED

# In another, trigger denied traffic
kubectl -n policy-demo exec external -- ping frontend
# This will be denied

# Hubble output:
# default    DENIED    external→frontend    ICMP

# Try to reach backend from external (also denied)
kubectl -n policy-demo exec external -- nc -z backend 8080

# See it denied in Hubble
```

---

### Lab 13.5: Troubleshoot Connectivity Issues

**Goal:** Diagnose why traffic is blocked

**Scenario - Create problematic policy:**
```yaml
apiVersion: cilium.io/v2
kind: CiliumNetworkPolicy
metadata:
  name: bad-policy
  namespace: policy-demo
spec:
  endpointSelector:
    matchLabels:
      app: backend
  ingress:
  - fromEndpoints:
    - matchLabels:
        app: frontend
      # Port not specified, restricts to port 0!
```

**Symptoms:**
```
Frontend pod tries to reach backend
        ↓
Request is denied
        ↓
Can't understand why
```

**Troubleshooting steps:**

1. Check pods have labels:
```bash
kubectl -n policy-demo get pods --show-labels
```

2. Check policies in namespace:
```bash
kubectl -n policy-demo get ciliumnetworkpolicies
```

3. View policy details:
```bash
kubectl -n policy-demo describe cnp bad-policy
```

4. Check Cilium endpoint status:
```bash
CILIUM_POD=$(kubectl -n kube-system get pods -l k8s-app=cilium -o jsonpath='{.items[0].metadata.name}')
kubectl -n kube-system exec $CILIUM_POD -- cilium endpoint list -n policy-demo
```

5. Monitor flows:
```bash
hubble observe -n policy-demo --verdict=DENIED
# See which rules are denying
```

---

## 📝 Review Questions

1. What's the difference between L3, L4, and L7 policies?
2. What can CiliumNetworkPolicy do that Kubernetes NetworkPolicy can't?
3. What is Hubble and what does it show?
4. How do you filter HTTP traffic in a policy?
5. How do you troubleshoot denied traffic?
6. What's the syntax for allowing traffic from one pod to another?
7. How do you set up a default-deny policy?

---

## 📋 Deliverable

1. ✅ Deny-all policy working
2. ✅ Allow-frontend-to-backend policy working
3. ✅ L7 HTTP policy (GET only) working
4. ✅ Hubble CLI showing flows
5. ✅ Screenshot of Hubble UI
6. ✅ Troubleshooting document with Hubble output
7. ✅ Answer all review questions

---

## ⬜ Next Steps

- ✅ Complete all 5 labs
- ✅ Understand policy enforcement
- ⬜ Next week: Operations, troubleshooting, capstone

---

## 🔗 Additional Resources

- **CiliumNetworkPolicy:** https://docs.cilium.io/en/stable/security/policy/
- **Hubble UI:** https://github.com/cilium/hubble-ui
- **Policy troubleshooting:** https://docs.cilium.io/en/stable/security/troubleshooting/
