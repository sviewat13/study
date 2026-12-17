# Week 15: Capstone Project - Secure Industrial Simulator Network
**Duration:** 8 hours | **Topics:** Integration project, security policies, testing, benchmarking, documentation

## 🎯 Project Objectives

Deploy a complete Kubernetes cluster with Cilium that:
1. ✅ Hosts a .NET REST API
2. ✅ Runs Modbus TCP simulators (industrial equipment)
3. ✅ Enforces network security policies
4. ✅ Monitors traffic with Hubble
5. ✅ Passes security tests
6. ✅ Benchmarks performance

---

## 📋 Project Components

### Component 1: .NET REST API (Test Runner)
```
Responsibilities:
  - HTTP API for starting/stopping tests
  - Initiates connections to Modbus simulators
  - Reports test results
  
Image: mcr.microsoft.com/dotnet/aspnet:7.0
Ports: 8080 (HTTP)
```

### Component 2: Modbus TCP Simulators
```
Responsibilities:
  - Simulates industrial devices (PLC)
  - Listens on port 502 (Modbus TCP)
  - Responds to read/write register requests
  
Image: Custom (or mock using Python)
Ports: 502 (Modbus TCP)
```

### Component 3: Unauthorized Client (Test)
```
Responsibilities:
  - Attempts unauthorized access
  - Should be blocked by policy
  - Verifies policy enforcement
  
Image: busybox/curl
Behavior: Attempts to reach port 502
```

### Component 4: Authorized Client
```
Responsibilities:
  - Legitimate access to Modbus
  - Should be allowed by policy
  - Performs actual Modbus operations
  
Image: Custom (Modbus client)
Behavior: Reads/writes to Modbus
```

### Component 5: Hubble for Observability
```
Responsibilities:
  - Capture all traffic flows
  - Show policy decisions
  - Provide evidence of enforcement
```

---

## 🏗️ Architecture

```
                    Kubernetes Cluster (Cilium)
                            |
        ┌───────────────────┼───────────────────┐
        |                   |                   |
    API Pod           Modbus Simulator     Test Client
   (Port 8080)        (Port 502)
        |                   |
        └───────────────────┼───────────────────┘
                            |
                    CiliumNetworkPolicy
                      (Traffic Rules)
                            |
                        Hubble
                   (Traffic Visibility)
```

---

## 🔧 Lab: Deploy Capstone Project

### Phase 1: Cluster Setup

**Create cluster:**
```bash
kind create cluster --name capstone

# Install Cilium
helm install cilium cilium/cilium \
  --namespace kube-system \
  --set kubeProxyReplacement=strict

# Wait for Cilium
kubectl -n kube-system get pods -l k8s-app=cilium
```

---

### Phase 2: Create Namespace and Deploy Applications

**Create namespace:**
```bash
kubectl create namespace industrial
```

**Deploy REST API:**
```yaml
# Save as api-deployment.yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: test-api
  namespace: industrial
spec:
  replicas: 1
  selector:
    matchLabels:
      app: test-api
  template:
    metadata:
      labels:
        app: test-api
        tier: api
    spec:
      containers:
      - name: api
        image: mcr.microsoft.com/dotnet/samples:aspnetapp-nanoserver-ltsc2022
        ports:
        - containerPort: 8080
---
apiVersion: v1
kind: Service
metadata:
  name: test-api
  namespace: industrial
spec:
  ports:
  - port: 8080
    targetPort: 8080
  selector:
    app: test-api
```

**Deploy Modbus Simulator:**
```yaml
# Save as modbus-deployment.yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: modbus-simulator
  namespace: industrial
spec:
  replicas: 2
  selector:
    matchLabels:
      app: modbus
  template:
    metadata:
      labels:
        app: modbus
        tier: simulator
    spec:
      containers:
      - name: modbus
        image: python:3-slim
        command:
        - python3
        - -c
        - |
          import socket
          import struct
          
          sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
          sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
          sock.bind(('0.0.0.0', 502))
          sock.listen(1)
          print('Modbus simulator listening on port 502')
          
          while True:
              conn, addr = sock.accept()
              print(f'Connection from {addr}')
              # Simple Modbus response
              request = conn.recv(1024)
              response = b'\x00\x01\x00\x00\x00\x05\x01\x03\x02\x00\x00'
              conn.send(response)
              conn.close()
        ports:
        - containerPort: 502
---
apiVersion: v1
kind: Service
metadata:
  name: modbus
  namespace: industrial
spec:
  ports:
  - port: 502
    targetPort: 502
  selector:
    app: modbus
```

**Apply deployments:**
```bash
kubectl apply -f api-deployment.yaml
kubectl apply -f modbus-deployment.yaml

# Wait for pods
kubectl -n industrial get pods -o wide
```

---

### Phase 3: Create Network Policies

**Default Deny Policy:**
```yaml
# Save as deny-all.yaml
apiVersion: cilium.io/v2
kind: CiliumNetworkPolicy
metadata:
  name: default-deny
  namespace: industrial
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
      - port: "443"
        protocol: TCP
```

**Allow API-to-Modbus:**
```yaml
# Save as allow-api-modbus.yaml
apiVersion: cilium.io/v2
kind: CiliumNetworkPolicy
metadata:
  name: allow-api-to-modbus
  namespace: industrial
spec:
  endpointSelector:
    matchLabels:
      app: modbus
  
  ingress:
  - fromEndpoints:
    - matchLabels:
        app: test-api
    toPorts:
    - ports:
      - port: "502"
        protocol: TCP
```

**Allow Authorized Client to Modbus:**
```yaml
# Save as allow-client-modbus.yaml
apiVersion: cilium.io/v2
kind: CiliumNetworkPolicy
metadata:
  name: allow-authorized-modbus
  namespace: industrial
spec:
  endpointSelector:
    matchLabels:
      app: modbus
  
  ingress:
  - fromEndpoints:
    - matchLabels:
        app: authorized-client
        tier: client
    toPorts:
    - ports:
      - port: "502"
        protocol: TCP
```

**Apply policies:**
```bash
kubectl apply -f deny-all.yaml
kubectl apply -f allow-api-modbus.yaml
kubectl apply -f allow-client-modbus.yaml
```

---

### Phase 4: Security Testing

**Deploy Authorized Client (should succeed):**
```bash
kubectl -n industrial run authorized-client \
  --image=busybox \
  --labels=app=authorized-client,tier=client \
  -- sleep 3600

# Test connection
kubectl -n industrial exec authorized-client -- nc -zv modbus 502
# Expected: connection successful

# Track in Hubble
hubble observe -n industrial --verdict=ALLOWED
```

**Deploy Unauthorized Client (should fail):**
```bash
kubectl -n industrial run unauthorized-client \
  --image=busybox \
  --labels=app=unauthorized-client \
  -- sleep 3600

# Test connection
kubectl -n industrial exec unauthorized-client -- nc -w 2 -zv modbus 502
# Expected: connection timeout (denied)

# Track in Hubble
hubble observe -n industrial --verdict=DENIED
```

**Test API connectivity:**
```bash
# API should reach Modbus
kubectl -n industrial exec -it test-api -- sh

# Inside API container
curl telnet://modbus:502
# Should connect

# Exit
exit
```

---

### Phase 5: Benchmarking

**Baseline (without policy enforcement):**

Create test without Cilium policies:
```bash
# Remove policies
kubectl delete -f allow-api-modbus.yaml
kubectl delete -f allow-client-modbus.yaml

# Run test
kubectl -n industrial exec authorized-client -- \
  for i in {1..1000}; do \
    nc -zv modbus 502; \
  done

# Record time and throughput
```

**With Cilium Policies:**

```bash
# Reapply policies
kubectl apply -f allow-api-modbus.yaml
kubectl apply -f allow-client-modbus.yaml

# Run same test
kubectl -n industrial exec authorized-client -- \
  for i in {1..1000}; do \
    nc -zv modbus 502; \
  done

# Record time and throughput
# Compare overhead
```

**Collect metrics:**
```bash
# Get Cilium metrics
kubectl -n kube-system port-forward svc/cilium 6942:6942 &
curl http://localhost:6942/metrics | grep -E 'policy|drop'

# Get performance stats
kubectl top pods -n industrial
kubectl top nodes
```

---

### Phase 6: Documentation

**Create deliverable document with:**

1. **Architecture Diagram**
   - Pods, services, policies
   - Traffic flows
   - Security enforcement

2. **Policy Verification**
   - Policy YAML files
   - Test results (allowed vs denied)
   - Hubble evidence

3. **Security Test Results**
   - Authorized client: ✅ Connected
   - Unauthorized client: ❌ Denied
   - Policy enforcement working

4. **Benchmark Results**
   - Baseline throughput
   - With-policy throughput
   - Overhead percentage
   - Latency impact

5. **Troubleshooting Report**
   - Issues encountered
   - Resolution steps
   - Lessons learned

6. **Cleanup Guide**
   ```bash
   # Cleanup commands
   kind delete cluster --name capstone
   rm -rf industrial/
   ```

---

## 📝 Project Checklist

**Deployment:**
- ✅ Kubernetes cluster running
- ✅ Cilium installed (kube-proxy replacement)
- ✅ Namespace created
- ✅ All pods running and ready
- ✅ Services accessible

**Security:**
- ✅ Default deny policy active
- ✅ Authorized client can reach Modbus
- ✅ Unauthorized client blocked
- ✅ API can reach Modbus
- ✅ Hubble shows all flows

**Testing:**
- ✅ Connection tests passed
- ✅ Policy enforcement verified
- ✅ Allowed traffic confirmed
- ✅ Denied traffic confirmed
- ✅ No unexpected drops

**Performance:**
- ✅ Baseline measured
- ✅ With-policy measured
- ✅ Overhead calculated
- ✅ Results documented

**Documentation:**
- ✅ Architecture diagram
- ✅ YAML manifests
- ✅ Test results
- ✅ Hubble screenshots
- ✅ Troubleshooting notes
- ✅ Cleanup script

---

## 🎓 Capstone Completion Criteria

**Pass Criteria:**
1. All pods running and healthy
2. Authorized clients can connect
3. Unauthorized clients blocked by policy
4. Hubble shows traffic flows
5. Performance measured before/after
6. Complete documentation provided
7. Reproducible cleanup

**Excellent (Bonus):**
1. L7 (HTTP/Modbus) policies
2. Advanced monitoring dashboards
3. Automatic test runner
4. Performance comparison with traditional kube-proxy
5. High availability setup (multiple replicas)

---

## 📋 Final Deliverables

Package including:
1. All YAML manifests (deployments, policies)
2. Architecture diagrams
3. Test results (console output)
4. Performance data (CSV/JSON)
5. Hubble flow captures
6. Final report (5-10 pages)
7. Cleanup and reproduction scripts

---

## 🎉 You Did It!

You have successfully:
- ✅ Learned Linux kernel fundamentals
- ✅ Understood networking protocols
- ✅ Learned eBPF and XDP
- ✅ Wrote tracing programs
- ✅ Learned Kubernetes networking
- ✅ Deployed and secured with Cilium
- ✅ Built a real-world project

**Next Steps:**
- Contribute to Cilium project
- Explore advanced eBPF (AF_XDP, CO-RE)
- Deploy on Azure AKS
- Optimize for your workloads
- Mentor others on eBPF/Cilium

---

## 🔗 Resources for Continued Learning

- **Cilium github:** https://github.com/cilium/cilium
- **eBPF.io:** https://ebpf.io/
- **XDP Project:** https://github.com/xdp-project/xdp-tutorial
- **Linux Kernel:** https://www.kernel.org/doc/html/
- **Kubernetes:** https://kubernetes.io/docs/

---

**Congratulations on completing the eBPF/Cilium Engineering course!**
