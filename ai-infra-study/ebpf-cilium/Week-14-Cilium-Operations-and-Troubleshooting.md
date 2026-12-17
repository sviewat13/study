# Week 14: Cilium Operations and Troubleshooting
**Duration:** 8 hours | **Topics:** Metrics, monitoring, debugging dropped packets, DNS issues, performance troubleshooting

## 🎯 Learning Objectives

By the end of this week you will understand:
- Cilium metrics and monitoring
- Prometheus/Grafana integration
- Debugging dropped packets
- DNS troubleshooting
- MTU and routing issues
- Performance optimization

---

## 📚 Cilium Operations

### 1. Cilium Metrics (What?)

**Key metrics:**

```
cilium_endpoints_total          = number of pods
cilium_policy_decisions_total   = policy evaluation count
cilium_policy_allowed           = allowed flows
cilium_policy_denied            = denied flows
cilium_drop_total               = dropped packets (by reason)
cilium_bpf_map_* metrics        = internal map statistics
```

**Metric sources:**
```
Cilium agent exports metrics on :6942/metrics
Prometheus scrapes these metrics
Grafana visualizes them
Alerts based on thresholds
```

---

### 2. Common Issues (What?)

**Dropped packets - causes:**
```
1. NetworkPolicy denying
2. MTU mismatch (packet too large)
3. Invalid destination
4. No route to host
5. Rate limiting
```

**DNS issues - causes:**
```
1. CoreDNS not responding
2. Policy blocking DNS port 53
3. Network connectivity issue
4. Invalid DNS name
```

**Connectivity issues - causes:**
```
1. NetworkPolicy too restrictive
2. MTU too small for path
3. Missing routes
4. kube-proxy conflicts (if not fully replaced)
```

---

## 🔧 Hands-On Labs

### Lab 14.1: Enable Cilium Metrics

**Goal:** Get metrics exposed

**What to do:**
```bash
# Cilium already exports metrics by default
# Check if accessible

# Port-forward to metrics port
CILIUM_POD=$(kubectl -n kube-system get pods -l k8s-app=cilium -o jsonpath='{.items[0].metadata.name}')
kubectl -n kube-system port-forward $CILIUM_POD 6942:6942 &

# Fetch metrics
curl http://localhost:6942/metrics | head -50

# Output shows:
# # HELP cilium_endpoints_total Total number of endpoints
# cilium_endpoints_total 15
# cilium_policy_decisions_total{...} 1234
# cilium_drop_total{...} 23
```

---

### Lab 14.2: Set Up Prometheus + Grafana

**Goal:** Monitor Cilium with visualization

**Install Prometheus:**
```bash
# Using Helm
helm repo add prometheus-community https://prometheus-community.github.io/helm-charts
helm install prometheus prometheus-community/kube-prometheus-stack \
  --namespace monitoring --create-namespace

# Wait for pods
kubectl -n monitoring get pods
```

**Configure Cilium metrics scraping:**
```bash
# Prometheus automatically discovers Cilium metrics via ServiceMonitor
# Cilium creates ServiceMonitor if installed with Helm

# Verify
kubectl -n kube-system get servicemonitor
```

**Access Grafana:**
```bash
# Get password
kubectl -n monitoring get secret --all-namespaces -o jsonpath="{.items[?(@.type=='Opaque')].data.admin-password}" | base64 -d

# Port-forward
kubectl -n monitoring port-forward svc/prometheus-grafana 3000:80 &

# Open http://localhost:3000
# Login with admin / <password>
# Add Prometheus as data source
# Import Cilium dashboard
```

---

### Lab 14.3: Diagnose Dropped Packets

**Goal:** Use Cilium tools to find why packets are dropped

**Create test scenario:**
```bash
# Create apps
kubectl create namespace drop-test
kubectl -n drop-test run server --image=busybox --labels=app=server -- nc -l -p 8080

# Try to connect (without policy, should work)
kubectl -n drop-test run client --image=busybox --labels=app=client -it -- nc server 8080
# Type: hello
# Server responds
```

**Add restrictive policy:**
```yaml
apiVersion: cilium.io/v2
kind: CiliumNetworkPolicy
metadata:
  name: drop-test
  namespace: drop-test
spec:
  endpointSelector:
    matchLabels:
      app: server
  ingress: []
  # Empty ingress = drop all incoming
```

```bash
kubectl apply -f drop-test.yaml

# Try to connect (should drop now)
kubectl -n drop-test run client2 --image=busybox -it -- nc -w 2 server 8080
# Connection timeout (dropped)
```

**Diagnose drops:**
```bash
# Monitor drops
hubble observe -n drop-test --verdict=DENIED

# Output might show:
# drop-test  DENIED  client→server  TCP:8080  Policy denied

# Get detailed endpoint info
CILIUM_POD=$(kubectl -n kube-system get pods -l k8s-app=cilium -o jsonpath='{.items[0].metadata.name}')
kubectl -n kube-system exec $CILIUM_POD -- cilium endpoint list -n drop-test

# Check which policy rule matched
cilium policy get
```

---

### Lab 14.4: Troubleshoot DNS

**Goal:** Diagnose DNS failures

**Create test:**
```bash
kubectl create namespace dns-test
kubectl -n dns-test run dns-client --image=busybox -it -- nslookup kubernetes.default
# Should resolve
```

**Break DNS (block port 53):**
```yaml
apiVersion: cilium.io/v2
kind: CiliumNetworkPolicy
metadata:
  name: block-dns
  namespace: dns-test
spec:
  endpointSelector: {}
  ingress: []
  egress:
  - toEndpoints:
    - matchLabels:
        io.kubernetes.pod.namespace: kube-system
  # No port 53 allowed!
```

```bash
kubectl apply -f block-dns.yaml

# Try DNS (should fail)
kubectl -n dns-test run dns-client2 --image=busybox -it -- nslookup kubernetes.default
# connection timeout (DNS blocked)
```

**Diagnose:**
```bash
# Monitor DNS attempts
hubble observe -n dns-test --protocol=UDP

# Look for port 53 traffic being denied
# Fix: allow DNS
# Or: add port 53 to egress
```

---

### Lab 14.5: Check MTU Issues

**Goal:** Understand MTU and packet fragmentation

**What to do:**
```bash
# Check MTU on interfaces
ip link show
# Output: eth0 ... mtu 1500

# Check cluster pod network MTU
kubectl get nodes -o wide

# If using VXLAN overlay, MTU is reduced
# VXLAN header = 50 bytes
# If host MTU = 1500, pod MTU = 1450

# Test with large packet
kubectl run -it test --image=busybox -- ping -s 1472 kubernetes.default
# -s 1472 = 1500 (MTU) - 28 (ICMP header) = 1472 data bytes
# Should work

# Try larger
kubectl run -it test --image=busybox -- ping -s 1500 kubernetes.default
# Should fail or fragment
```

**Diagnose MTU issues:**
```bash
# Check Cilium MTU setting
kubectl -n kube-system get daemonset cilium -o yaml | grep -i mtu

# Verify MTU inside pod
kubectl run -it test --image=busybox -- ip link show eth0
# Should show eth0 ... mtu 1450 (or 1500 if native routing)
```

---

### Lab 14.6: Performance Profiling

**Goal:** Find performance bottlenecks

**Setup:**
```bash
# Create load
kubectl -n drop-test run server --image=python:3-slim \
  -c 'python -m http.server 8080' --

# Multiple clients
for i in {1..10}; do
  kubectl -n drop-test run client$i --image=busybox \
    -c 'while true; do wget -O- http://server:8080; done' &
done
```

**Profile CPU:**
```bash
# In Cilium pod
CILIUM_POD=$(kubectl -n kube-system get pods -l k8s-app=cilium -o jsonpath='{.items[0].metadata.name}')
kubectl -n kube-system exec $CILIUM_POD -- bash

# Inside pod
cilium metrics list
# Shows CPU usage

# Or use regular Linux tools
top  # shows CPU usage

# Specific Cilium CPU
pidstat 1 | grep cilium
```

**Check BPF program performance:**
```bash
# See if programs are optimized
bpftool prog stats

# Output shows:
# program_id   run_time_us  run_cnt
# 1            12345       1000000  (took 12.3ms for 1M runs)

# Calculate average: 12.3us per execution
```

---

## 📝 Review Questions

1. What are key Cilium metrics?
2. What causes dropped packets in Cilium?
3. How do you troubleshoot DNS in Cilium?
4. What is MTU and how does overlay network affect it?
5. How do you use Hubble to diagnose issues?
6. What tools help profile performance?
7. What's the relationship between policy rules and drops?

---

## 📋 Deliverable

1. ✅ Cilium metrics exposed and accessible
2. ✅ Prometheus scraping Cilium metrics
3. ✅ Grafana dashboard showing traffic
4. ✅ Hubble output showing denied/allowed flows
5. ✅ MTU verification in pods
6. ✅ Performance profile output (top/pidstat)
7. ✅ Troubleshooting document with examples
8. ✅ Answer all review questions

---

## ⬜ Next Steps

- ✅ Complete all 6 labs
- ✅ Understand operational monitoring
- ⬜ Next week: Capstone project

---

## 🔗 Additional Resources

- **Cilium monitoring:** https://docs.cilium.io/en/stable/operations/metrics/
- **Hubble CLI:** https://docs.cilium.io/en/stable/gettingstarted/hubble_cli/
- **Troubleshooting guide:** https://docs.cilium.io/en/stable/operations/troubleshooting/
