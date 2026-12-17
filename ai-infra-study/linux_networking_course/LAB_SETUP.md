# Shared laboratory and examples

Use a disposable Ubuntu VM, not a production host. Commands assume Bash and the course root as working directory unless stated otherwise. `sudo` means elevated privileges. Package versions and device support vary. Never attach an experimental program to a management NIC or existing CNI hook.

## Install tools
```bash
sudo apt update
sudo apt install -y iproute2 iputils-ping tcpdump gcc libc6-dev clang llvm libbpf-dev linux-libc-dev bpftool ethtool sysstat strace iperf3 curl python3 pciutils nftables procps
```
Install matching Linux perf tools separately if needed. Docker, Kubernetes, Azure CLI and .NET SDK are optional and not installed by these commands.

## Isolated two-endpoint network
Network namespace = independent view of Linux networking; veth = connected virtual Ethernet interfaces. Run once, and keep it for successive labs. Check names do not already exist before creating.
```bash
sudo ip netns add l11client
sudo ip netns add l11server
sudo ip link add l11c type veth peer name l11s
sudo ip link set l11c netns l11client
sudo ip link set l11s netns l11server
sudo ip -n l11client addr add 10.203.11.1/24 dev l11c
sudo ip -n l11server addr add 10.203.11.2/24 dev l11s
sudo ip -n l11client link set l11c up
sudo ip -n l11server link set l11s up
sudo ip -n l11client link set lo up
sudo ip -n l11server link set lo up
sudo ip netns exec l11client ping -c 3 10.203.11.2
```

## C echo example
```bash
gcc -Wall -Wextra -std=c11 examples/lesson_1_1_tcp.c -o lesson_tcp
# terminal A
sudo ip netns exec l11server ./lesson_tcp server 10.203.11.2
# terminal B
sudo ip netns exec l11client ./lesson_tcp client 10.203.11.2
```
Server accepts one connection and exits. For loopback, run server and client without namespace prefix, using 127.0.0.1 instead.

## Compile BPF examples
Clang translates restricted C to BPF instructions. Generic XDP runs after ordinary packet metadata creation; it is for compatibility, not native performance testing.
```bash
for name in xdp_count xdp_parse xdp_drop_icmp; do
  clang -O2 -g -target bpf -I/usr/include/$(gcc -dumpmachine) -c examples/$name.c -o $name.o
done
```
Attach only one program at a time on the isolated server interface:
```bash
sudo ip netns exec l11server ip link set l11s xdpgeneric obj xdp_count.o sec xdp
sudo ip netns exec l11client ping -c 3 10.203.11.2
sudo ip netns exec l11server bpftool net
sudo bpftool prog show
sudo bpftool map show
```
Find the program's `map_ids`, then replace `MAP_ID` in `sudo bpftool map dump id MAP_ID`. Sum values across CPUs. Detach before switching to another object:
```bash
sudo ip netns exec l11server ip link set l11s xdpgeneric off
```
For parser, use xdp_parse.o instead; keys 0 IPv4, 1 IPv6, 2 ARP, 3 other (including VLAN; no inner parsing). For isolated ICMP drop, use xdp_drop_icmp.o instead, test ping fails, detach and verify ping succeeds. No production attachment.

## Native interop demonstration
```bash
cd examples
gcc -shared -fPIC -o libcounter.so counter.c
nm -D libcounter.so
```
C# console example (requires .NET SDK; library must be in native search path):
```csharp
using System.Runtime.InteropServices;
class Program {
    [DllImport("counter", EntryPoint="sum_two")]
    static extern ulong SumTwo(ulong a, ulong b);
    static void Main() => Console.WriteLine(SumTwo(10, 20));
}
```
Run with `LD_LIBRARY_PATH=/absolute/path/to/examples dotnet run`. Expected 30. This is an ABI demonstration, not a libbpf loader.

## .NET metrics demonstration
Create a disposable project with `dotnet new web -o MetricsDemo`. Replace Program.cs with:
```csharp
var app = WebApplication.CreateBuilder(args).Build();
long requests = 0;
app.MapGet("/", () => { Interlocked.Increment(ref requests); return "Hello"; });
app.MapGet("/metrics", () => Results.Text($"# TYPE demo_requests_total counter\ndemo_requests_total {Interlocked.Read(ref requests)}\n", "text/plain; version=0.0.4"));
app.Run("http://127.0.0.1:18084");
```
Run `dotnet run --project MetricsDemo --no-launch-profile` and call `/` before `/metrics`. This is an application counter, not a live BPF map exporter.

## Cleanup
Stop tcpdump, servers and clients with Ctrl+C. Detach XDP if attached, then remove only these lab namespaces:
```bash
sudo ip netns del l11client
sudo ip netns del l11server
```

## Validation
The original lesson 1.1 C program was previously loopback-tested. New BPF, namespace, .NET, AKS and advanced exercises are not execution-verified. AF_XDP and DPDK are architecture/inspection exercises, not complete implementations. No physical-NIC performance claims are made.
