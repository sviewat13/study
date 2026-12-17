# Quick Reference: Commands & Concepts Cheat Sheet

## Linux Fundamentals Quick Reference

### Process Management
```bash
# List processes
ps aux                  # All processes with details
ps forest               # Show parent-child relationships
top                     # Real-time process monitor
pidstat 1               # Per-process stats

# Process info
echo $$                 # Current shell PID
ls -la /proc/$$/        # Process details
cat /proc/$$/status     # Memory, threads, etc
ps -ef --forest         # Tree view
```

### File Descriptors & Sockets
```bash
# File descriptors
ls -la /proc/$$/fd/     # Open FDs for shell
ls /proc/$$/fd/         # Count open FDs
lsof -p $$              # List open files for PID

# Sockets
ss -tln                 # Listening TCP sockets
netstat -tln            # Alternative to ss
ss -t                   # All TCP connections
nc -l 8080              # Listen on port 8080
nc host port            # Connect to host:port
```

### System Calls & Tracing
```bash
# System call tracing
strace command          # Trace syscalls
strace -e trace=read,write cmd  # Filter syscalls
strace -c cmd           # Summary by syscall

# System monitoring
vmstat 1                # Memory, CPU, I/O stats
iostat 1                # Disk I/O stats
```

---

## Networking Quick Reference

### IP & Routing
```bash
# IP configuration
ip addr show            # All interfaces and IPs
ip addr add 10.0.0.1/24 dev eth0  # Add IP
ip link set eth0 up     # Bring interface up

# Routing
ip route show           # Routing table
ip route add 10.0.0.0/8 via 192.168.1.1  # Add route
route -n                # Numerical routing table

# Network info
ip neigh show           # ARP table
arp -a                  # Alternative ARP view
ip link show            # Interface details (MTU, MAC)
```

### DNS & DHCP
```bash
# DNS
nslookup domain.com     # Query DNS
dig domain.com          # Detailed DNS query
host domain.com         # Quick DNS lookup
cat /etc/resolv.conf    # DNS configuration

# DHCP
dhclient eth0           # Request DHCP lease
dhclient -r eth0        # Release DHCP lease
```

### Packet Capture & Analysis
```bash
# tcpdump (packet capture)
sudo tcpdump -i eth0 'port 80'      # Capture HTTP
sudo tcpdump -i eth0 arp -v         # Capture ARP
sudo tcpdump -i eth0 'port 443' -A  # With ASCII
sudo tcpdump -i lo 'tcp port 8080' -S  # Absolute seq

# Monitor in real-time
watch -n 1 'netstat -tln'           # Watch connections
watch 'ss -t | wc -l'               # Watch TCP count
```

---

## Container & Namespace Quick Reference

### Network Namespaces
```bash
# Create namespace
sudo ip netns add myns              # Create namespace
sudo ip netns list                  # List namespaces
sudo ip netns exec myns bash        # Enter namespace

# Namespace info
sudo ip -n myns addr show           # IPs in namespace
sudo ip -n myns route show          # Routes in namespace

# Veth (virtual ethernet)
sudo ip link add veth0 type veth peer name veth1  # Create pair
sudo ip link set veth0 netns myns   # Move to namespace

# Delete
sudo ip netns delete myns           # Delete namespace
```

### Bridges
```bash
# Create bridge
sudo ip link add mybr0 type bridge  # Create
sudo ip link set mybr0 up           # Bring up
sudo ip addr add 10.0.0.1/24 dev mybr0  # Add IP

# Connect interfaces
sudo ip link set veth0 master mybr0 up  # Add to bridge

# Monitor
brctl show                          # Show bridges
brctl showmacs mybr0                # Show MAC table
bridge fdb show                     # Forwarding DB
```

---

## eBPF Quick Reference

### Compilation
```bash
# Compile kernel part (.bpf.c to .bpf.o)
clang -O2 -target bpf -c program.bpf.c -o program.bpf.o

# View bytecode
llvm-objdump -d program.bpf.o       # Disassembly
llvm-nm program.bpf.o               # Symbols
llvm-objdump -h program.bpf.o       # Sections

# Compile user space (needs libbpf)
gcc -o userspace userspace.c `pkg-config --cflags --libs libbpf`
```

### bpftool
```bash
# List programs
bpftool prog list                   # All loaded programs
bpftool prog show id 123            # Details of program 123
bpftool prog dump bytecode id 123   # Raw bytecode
bpftool prog dump xlated id 123     # Translated eBPF

# Map info
bpftool map list                    # All maps
bpftool map dump name mymap         # Dump map contents

# Feature check
bpftool feature probe               # Check kernel support
```

### bpftrace
```bash
# Simple traces
sudo bpftrace -e 'tracepoint:raw_syscalls:sys_enter { @++; }'

# Count by executable
sudo bpftrace -e 'tracepoint:raw_syscalls:sys_enter { @[execname]++; }'

# Latency histogram
sudo bpftrace -e '
  tracepoint:syscalls:sys_enter_read { @start[tid] = nsecs; }
  tracepoint:syscalls:sys_exit_read { @latency = hist((nsecs - @start[tid]) / 1000); }
'

# Filter by process
sudo bpftrace -e 'tracepoint:syscalls:sys_enter_read /comm == "bash"/ { print(arg0); }'
```

---

## Kubernetes Quick Reference

### Cluster Info
```bash
# Cluster health
kubectl cluster-info                # API server location
kubectl get nodes                   # Node status
kubectl get pods -A                 # All pods all namespaces
kubectl top nodes                   # Node resource usage

# Node details
kubectl describe node nodename       # Node details
kubectl logs -n kube-system -l k8s-app=kubelet  # Kubelet logs
```

### Pod Management
```bash
# Create/inspect pods
kubectl run myapp --image=nginx     # Create pod
kubectl get pods -n default         # List pods
kubectl describe pod myapp          # Pod details
kubectl exec -it myapp -- bash      # Enter pod

# Port forwarding
kubectl port-forward pod/myapp 8080:80  # Local port -> pod

# Logs
kubectl logs myapp                  # Pod logs
kubectl logs myapp -f               # Follow logs
kubectl logs myapp --previous       # Previous container logs
```

### Services & DNS
```bash
# Services
kubectl expose pod myapp --port=8080 --target-port=80  # Create service
kubectl get svc                     # List services
kubectl describe svc myapp          # Service details

# DNS inside pod
kubectl exec -it myapp -- nslookup kubernetes.default.svc.cluster.local
kubectl exec -it myapp -- nslookup myapp  # Short name
```

### NetworkPolicy
```bash
# Apply policy
kubectl apply -f policy.yaml        # Create policy
kubectl get networkpolicies         # List policies
kubectl describe np policyname      # Policy details

# Delete policy
kubectl delete np policyname        # Remove policy
```

---

## Cilium Quick Reference

### Installation
```bash
# Using Helm
helm install cilium cilium/cilium \
  --namespace kube-system \
  --set kubeProxyReplacement=strict

# Check status
kubectl -n kube-system get pods -l k8s-app=cilium
cilium status
```

### CLI Commands
```bash
# Access Cilium CLI
kubectl -n kube-system exec -it <cilium-pod> -- bash

# Cilium commands
cilium status                       # Overall status
cilium endpoint list                # List pods/endpoints
cilium endpoint get 123             # Endpoint details
cilium policy get                   # Loaded policies
cilium monitor                      # Real-time events
cilium monitor --type=drop          # Only drops
```

### CiliumNetworkPolicy
```bash
# Apply policy
kubectl apply -f cilium-policy.yaml

# List policies
kubectl get cnp                     # Short form
kubectl get ciliumnetworkpolicies

# View policy
kubectl describe cnp policyname     # Details

# Delete
kubectl delete cnp policyname
```

### Hubble
```bash
# CLI observability
hubble observe                      # All flows
hubble observe -n namespace         # Filter by namespace
hubble observe --verdict=DENIED     # Only denied
hubble observe -p pod-name          # Filter by pod

# UI
kubectl -n kube-system port-forward svc/hubble-ui 8081:80
# Open http://localhost:8081
```

---

## XDP Quick Reference

### Program Types
```c
SEC("xdp")          // XDP program
SEC("tc")           // Traffic control
SEC("kprobe")       // Kernel probe
SEC("uprobe")       // User probe
SEC("tracepoint")   // Tracepoint
```

### XDP Actions
```c
XDP_DROP            // Drop packet
XDP_PASS            // Pass to kernel
XDP_TX              // Send back out
XDP_REDIRECT        // Redirect to another interface
XDP_ABORTED         // Error - drop and log
```

### Common Helpers
```c
bpf_map_lookup_elem(&map, &key)
bpf_map_update_elem(&map, &key, &value, 0)
bpf_map_delete_elem(&map, &key)
bpf_get_current_pid_tgid()
bpf_get_current_comm(&comm, sizeof(comm))
bpf_ktime_get_ns()
bpf_ringbuf_reserve(&rb, size, 0)
bpf_ringbuf_submit(e, 0)
```

---

## Performance Testing Quick Reference

### iperf3
```bash
# Server
iperf3 -s -p 5201               # Listen

# Client (throughput)
iperf3 -c host -t 10            # 10 second test
iperf3 -c host -R               # Reverse (download)
iperf3 -c host -P 4             # 4 parallel streams

# Detailed
iperf3 -c host -i 1             # 1 second interval
iperf3 -c host --verbose        # Verbose output
```

### CPU Profiling
```bash
# Real-time stats
top                             # Interactive
pidstat 1                       # Per-process
mpstat 1                        # CPU stats

# Detailed profiling
sudo perf record -a sleep 10    # Sample 10 seconds
sudo perf report                # View results
sudo perf list                  # Available events

# System load
uptime                          # Load average
watch cat /proc/loadavg         # Watch load
```

---

## Debugging & Troubleshooting

### Network Debugging
```bash
# Check connectivity
ping -c 1 host                  # ICMP echo
nc -zv host port                # TCP port check
curl -v http://host:port        # HTTP request

# Trace route
traceroute host                 # Route path
tracepath host                  # Alternative (no ICMP needed)

# DNS debugging
dig @8.8.8.8 host               # Query specific DNS
nslookup -type=A host           # A record
host -t MX domain               # MX records
```

### Container Debugging
```bash
# Check pod networking
kubectl exec -it pod -- ip addr
kubectl exec -it pod -- ip route
kubectl exec -it pod -- ss -t

# DNS from pod
kubectl exec -it pod -- nslookup service
kubectl exec -it pod -- cat /etc/resolv.conf
```

### Cilium Debugging
```bash
# Check endpoint
cilium endpoint get 123         # Endpoint details
cilium endpoint status 123      # Detailed status

# Monitor traffic
cilium monitor --type=drop      # Dropped packets only
cilium monitor --reverse        # Show drop reason

# Check policies
cilium policy get               # Loaded policies
cilium identity list            # Endpoint identities
```

---

## Common Error Solutions

### "Connection refused"
```bash
# Check if service is listening
ss -tln | grep port
# Check firewall rules
cilium policy get
hubble observe --verdict=DENIED
```

### "No route to host"
```bash
# Check routing table
ip route show
# Check if destination exists
ping destination-ip
# Check namespace
ip netns list
```

### "Network unreachable"
```bash
# Check local routes
ip route show
# Check if network is reachable
ping default-gateway
# Check if pod can reach node
```

### "DNS resolution failed"
```bash
# Test DNS
nslookup service
# Check CoreDNS
kubectl -n kube-system logs -l k8s-app=coredns
# Check network policy
cilium policy get
```

---

## Useful One-Liners

```bash
# Monitor all network traffic
sudo tcpdump -i any -n 'tcp or udp' -v

# Count packets by protocol
sudo tcpdump -i any -n 'tcp or udp' | awk '{print $NF}' | sort | uniq -c

# Monitor Cilium drops
watch -n 1 'kubectl -n kube-system exec <pod> -- cilium monitor --type=drop'

# Check pod IPs
kubectl get pods -A -o wide | grep Running

# Measure latency between pods
kubectl exec -it pod1 -- ping -c 10 pod2 | tail -1

# Real-time flow visualization
kubectl exec -it <cilium-pod> -n kube-system -- cilium monitor --type=capture

# Check all policies
kubectl get cnp -A

# Find dropped traffic reason
hubble observe --follow --verdict=DENIED --protocol=tcp
```

---

**Last Updated:** December 2024
**Quick Reference for eBPF & Cilium Course**
