# Lesson 1.1 — How two computers communicate

Course: Linux Networking, eBPF, XDP and Network Performance Engineering. Beginner in networking; experienced C# programmer. Suggested time: 90–120 minutes.

## 1. First principles

Imagine Alice mailing Bob a letter. Communication requires a sender, receiver, address, medium and agreed rules. A network connects devices so they can exchange information. A protocol defines communication rules.

A bit is a binary digit (0 or 1); a byte is eight bits, representing 0–255. ASCII maps characters to numbers; UTF-8 is a character encoding compatible with ASCII for its first 128 values. `Hello` is five bytes: 72, 101, 108, 108, 111. Hexadecimal (base 16) uses 0–9 and A–F; 65 decimal = 0x41 = 01000001 binary.

```csharp
byte[] data = System.Text.Encoding.UTF8.GetBytes("Hello");
foreach (byte b in data)
    Console.WriteLine($"{b}: {Convert.ToString(b, 2).PadLeft(8, '0')}");
```

Physical media carry electrical signals (copper), light (fiber) or radio waves (wireless). A network interface card (NIC) is hardware that sends and receives network signals. A network interface is an OS-visible communication endpoint; it may be physical or virtual. A device driver is software that operates hardware.

## 2. Addresses and delivery

| Term | Meaning | Example |
|---|---|---|
| MAC | Media Access Control address, local Ethernet delivery identifier | 02:00:00:00:00:01 |
| IP | Internet Protocol address, logical network address | 192.168.1.10 |
| Port | TCP/UDP endpoint number (16 bits) | 502 for Modbus TCP |
| LAN | Local area network | Office Ethernet |
| Switch | Forwards Ethernet frames using learned MAC addresses | Local network switch |
| Router | Forwards IP packets between networks | Home router |
| Prefix | Number of leading address bits identifying a network | /24 |
| ARP | Address Resolution Protocol, resolves local IPv4 to link-layer address | Who has 192.168.1.20? |
| Cache | Stored information for reuse | Neighbor table |
| Unicast | Addressed to one destination | A to B |
| Broadcast | Addressed to all devices in a local broadcast domain | ARP request |
| Flooding | Switch sends copies through multiple relevant ports when needed | Unknown destination MAC |

MAC addresses are not necessarily permanent or unique. IPv4 addresses are 32 bits; IPv6 addresses are 128 bits. TCP/UDP ports range from 0 to 65535, with 0 special. An ephemeral port is a temporary local port normally selected for an outgoing connection.

```
A (192.168.1.10/24) ---- Switch ---- B (192.168.1.20/24)
                           |
                       C (192.168.1.30/24)
```

Local communication requires no internet or router if both devices are on the same link with compatible addressing and policy. Different networks normally require a router. A switch learns source MAC addresses and forwards known unicast frames toward the learned destination port.

## 3. Protocol layers and encapsulation

A network stack is cooperating networking software/hardware. Each layer has a distinct responsibility.

| Layer | Protocol | Data unit | Role |
|---|---|---|---|
| Application | HTTP (Hypertext Transfer Protocol), Modbus TCP | Message | Meaning of information |
| Transport | TCP (Transmission Control Protocol), UDP (User Datagram Protocol) | Segment/datagram | Application communication |
| Network | IP | Packet | Addressing/routing |
| Data link | Ethernet | Frame | Local delivery |
| Physical | Signaling | Encoded signals | Physical transfer |

TLS (Transport Layer Security) protects communication using cryptography. TCP provides reliable ordered byte streams, or reports failure; UDP sends independent datagrams without built-in delivery guarantees.

A header is protocol information; payload is the carried information. Encapsulation wraps data with protocol information; decapsulation reverses it.

```
Hello (5 bytes)
[TCP header 20+][Hello]
[IPv4 header 20+][TCP header][Hello]
[Ethernet header 14][IPv4 header][TCP header][Hello][padding/trailer if needed]
```

Minimum headers shown; optional headers and physical overhead omitted. One TCP write is not necessarily one segment or one receive call. TCP does not preserve message boundaries. Applications define framing (how to determine where a message ends).

## 4. Full local communication sequence

```
A                                      B
|---- ARP request (broadcast) -------->|
|<--- ARP reply (MAC address) ---------|
|---- SYN ---------------------------->|
|<--- SYN + ACK -----------------------|
|---- ACK ---------------------------->|
|---- application bytes -------------->|
|<--- application response ------------|
```

ARP is needed when the relevant neighbor mapping is not cached. SYN synchronizes initial TCP sequence information, ACK acknowledges sequence information. Sequence numbers track positions in TCP's byte stream. A connection is logical state, not a dedicated physical wire. For a remote network, ARP normally resolves the next-hop router rather than the final destination. Extra acknowledgments and connection close are omitted above.

Example: A sends from 192.168.1.10:49152 to B at 192.168.1.20:502. TCP uses source and destination addresses and ports to distinguish connections. The application protocol is Modbus, not TCP itself.

## 5. Linux and .NET

Kernel: privileged central operating system code managing resources. User space: normal applications. System call: controlled request to the kernel. Socket: operating-system communication endpoint. Buffer: memory for temporary data. File descriptor: integer handle to an open kernel-managed resource. A blocking operation waits until it can complete or fails.

```
.NET or C application (user space)
             | socket API / system call
Linux kernel: socket -> TCP/IP -> driver
             |
NIC -> physical network
```

| C operation | Meaning | .NET counterpart |
|---|---|---|
| socket | Create endpoint | new Socket() |
| bind | Assign local address | Bind() |
| listen | Prepare for connections | Listen() |
| accept | Obtain connected socket | AcceptAsync() |
| connect | Establish connection | ConnectAsync() |
| send / recv | Submit / receive bytes | SendAsync / ReceiveAsync |
| close | Release descriptor | Dispose() |

## 6. Laboratory: isolated virtual network

Use a disposable Ubuntu 24.04 VM. A virtual machine is a software-defined computer running its own OS. A network namespace isolates networking resources; a veth pair is a pair of linked virtual Ethernet interfaces. Both namespaces share one kernel. No physical NIC is needed for this experiment.

Install tools (sudo runs a command with elevated privileges; apt installs packages):

```bash
sudo apt update
sudo apt install -y iproute2 iputils-ping tcpdump gcc libc6-dev
ip -br link
ip -br addr
ip route
```

Create the network. Names and private addresses are chosen for this lab; use a disposable VM to avoid conflicts.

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
```

`ip -n` selects a namespace. `addr add` assigns an address; `dev` identifies an interface; `link set ... up` enables it. `lo` is loopback, used for communication within the namespace.

Terminal 1: capture frames before running ping. tcpdump captures traffic; `-i` selects interface, `-n` avoids name lookup, `-e` displays link headers, `-X` shows hexadecimal and ASCII data. A filter selects matching traffic.

```bash
sudo ip netns exec l11server tcpdump -i l11s -nn -e -X 'arp or icmp or tcp port 18081'
```

Terminal 2: ping sends ICMP (Internet Control Message Protocol) echo requests, normally answered by echo replies. `-c 3` limits the number of requests.

```bash
sudo ip netns exec l11client ping -c 3 10.203.11.2
sudo ip -n l11client neigh show
sudo ip -n l11client route show
```

Expect ARP on a fresh neighbor cache and ICMP echo request/reply pairs. These are illustrative observations, not measured lab output.

## 7. C implementation: fixed-length echo protocol

Save the companion `lesson_1_1_tcp.c` file (full code below). GCC is a C compiler; `-Wall -Wextra` enable common warnings; `-std=c11` selects the C language version; `-o` sets output name.

```bash
gcc -Wall -Wextra -std=c11 lesson_1_1_tcp.c -o lesson_tcp
# Terminal 2
sudo ip netns exec l11server ./lesson_tcp server 10.203.11.2
# Terminal 3, while the server is listening
sudo ip netns exec l11client ./lesson_tcp client 10.203.11.2
```

Expected server: `Listening on TCP port 18081`, then `Received: Hello`. Client: `Echo: Hello`. `ss -ltn` shows listening TCP sockets numerically (`-l` listening, `-t` TCP, `-n` numeric):

```bash
sudo ip netns exec l11server ss -ltn
```

Inspect while server awaits connection. It exits after one client. The program uses exactly five bytes in each direction as a simple application framing rule. It is not HTTP or Modbus. send/recv may transfer fewer bytes than requested, so a loop handles partial transfers. recv returning 0 before all five bytes means premature closure. htons converts a 16-bit integer to network byte order (most significant byte first); inet_pton converts textual IPv4 to binary form. AF_INET selects IPv4; SOCK_STREAM selects stream sockets; protocol 0 chooses default TCP here. sockaddr_in holds the IPv4 socket address. listen backlog is a queue limit hint for pending connections. accept returns a new descriptor for a connected socket. SO_REUSEADDR helps rebind after previous use. SIGPIPE is a signal for certain failed writes; ignoring it lets send report errors. EINTR indicates interruption by a signal; the transfer loop retries. perror prints system error information. size_t represents sizes; ssize_t is a signed size result. `%.*s` prints at most the specified number of characters, avoiding reading beyond the five-byte array.

```c
#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static void fail(const char *s) { perror(s); exit(EXIT_FAILURE); }
static void transfer(int fd, char *buf, size_t len, int sending) {
    while (len) {
        ssize_t n = sending ? send(fd, buf, len, 0) : recv(fd, buf, len, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) fail(sending ? "send" : "recv");
        if (n == 0) { fprintf(stderr, "Unexpected end of stream\n"); exit(EXIT_FAILURE); }
        buf += n; len -= (size_t)n;
    }
}
int main(int argc, char **argv) {
    if (argc != 3 || (strcmp(argv[1], "server") && strcmp(argv[1], "client"))) {
        fprintf(stderr, "Usage: %s server|client IPv4-address\n", argv[0]); return 1;
    }
    signal(SIGPIPE, SIG_IGN);
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) fail("socket");
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(18081);
    if (inet_pton(AF_INET, argv[2], &addr.sin_addr) != 1) { fprintf(stderr, "Invalid IPv4 address\n"); return 1; }
    char data[5] = {'H','e','l','l','o'};
    if (!strcmp(argv[1], "server")) {
        int yes = 1;
        if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) < 0) fail("setsockopt");
        if (bind(fd, (struct sockaddr *)&addr, sizeof addr) < 0) fail("bind");
        if (listen(fd, 8) < 0) fail("listen");
        puts("Listening on TCP port 18081"); fflush(stdout);
        int peer = accept(fd, NULL, NULL);
        if (peer < 0) fail("accept");
        transfer(peer, data, sizeof data, 0);
        printf("Received: %.*s\n", (int)sizeof data, data);
        transfer(peer, data, sizeof data, 1);
        close(peer);
    } else {
        if (connect(fd, (struct sockaddr *)&addr, sizeof addr) < 0) fail("connect");
        transfer(fd, data, sizeof data, 1);
        transfer(fd, data, sizeof data, 0);
        printf("Echo: %.*s\n", (int)sizeof data, data);
    }
    close(fd); return 0;
}
```

### Equivalent C# client

```csharp
using System.Net.Sockets;
using System.Text;
using var client = new TcpClient();
await client.ConnectAsync("10.203.11.2", 18081);
using var stream = client.GetStream();
await stream.WriteAsync(Encoding.ASCII.GetBytes("Hello"));
byte[] reply = new byte[5];
await stream.ReadExactlyAsync(reply);
Console.WriteLine(Encoding.ASCII.GetString(reply));
```

Run in the client namespace with .NET installed and a fresh server. ReadExactlyAsync handles partial reads. Example not tested here.

### Cleanup

Stop tcpdump and any remaining server with Ctrl+C before deleting the namespaces.

```bash
sudo ip netns del l11client
sudo ip netns del l11server
```

The veth pair is removed when the interfaces/namespaces are destroyed (assuming no processes retain the namespaces).

## 8. Applications and performance

Docker containers are isolated processes using a shared kernel. A Kubernetes pod is a group of containers sharing network identity; AKS is Azure Kubernetes Service. A common container networking design uses namespaces and veth pairs, but actual Kubernetes data paths vary. Industrial adapters use application protocols such as Modbus TCP and OPC UA over network transports.

Throughput is work per unit time; latency is time for an operation. Bandwidth is link capacity; PPS is packets per second. A 1 Gbit/s link has a theoretical raw rate of 125 MB/s (decimal), not guaranteed application throughput. A 1 ms request-response delay is not the same as throughput. Header overhead, CPU, queues, retransmissions and application work matter.

BPF originally meant Berkeley Packet Filter. eBPF is a restricted programmable execution technology used at supported OS events; XDP (eXpress Data Path) is an early receive attachment point. Native XDP can act before the ordinary kernel packet-management structure, sk_buff, is created. It may pass, drop or redirect traffic. Passed packets still need normal processing. It does not automatically accelerate JSON, TLS, HTTP routing or .NET business logic.

The 2018 CoNEXT XDP paper motivates early processing; its 24 Mpps single-core result concerns packet dropping in its experimental setup, not application requests. This lesson extends the supplied guides with original teaching examples rather than reproducing paper experiments.

## 9. Exercises and review

1. Convert 0x48 to decimal and binary. Why is a byte useful?
2. Can two local computers communicate with no router or internet?
3. Which identifier does an Ethernet switch primarily use for forwarding?
4. Why do we need both IP and MAC addresses?
5. What does ARP do? What changes for a remote network?
6. Why are ports required? Can 100 clients use one server port?
7. Explain the TCP handshake and why a single recv is not guaranteed to return an entire message.
8. What happens if the client uses port 18082 instead? Try it by changing the client invocation code in a separate copy.
9. Capture a second connection after restarting the server; compare ARP traffic and TCP flags.
10. Would XDP distinguish two HTTPS URLs simply by destination port?

### Answer key

1. 72; 01001000; groups eight bits into a useful numerical/storage unit. 2. Yes, with compatible local configuration and policy. 3. Destination MAC, learned using source MAC observations. 4. Local link delivery versus logical routing. 5. Resolve local IPv4 to link address; remote destinations normally use next-hop router MAC. 6. Identify transport endpoints; yes, connections differ in address/port tuples. 7. SYN, SYN-ACK, ACK establish state; TCP is a byte stream and reads can be partial. 8. Usually connection refused if no listener and no filtering, otherwise failure or timeout. 9. ARP may not repeat while cache is valid; new TCP handshake still occurs. 10. No; both share port and TLS protects application bytes.

## 10. References

- Primary paper: Høiland-Jørgensen et al., CoNEXT 2018, https://doi.org/10.1145/3281411.3281443
- TCP standard: https://www.rfc-editor.org/rfc/rfc9293.html
- ARP: https://www.rfc-editor.org/info/rfc826/
- Linux sockets: https://www.man7.org/linux/man-pages/man7/socket.7.html
- TCP on Linux: https://www.man7.org/linux/man-pages/man7/tcp.7.html
- Network namespaces: https://www.man7.org/linux/man-pages/man7/network_namespaces.7.html
- veth: https://www.man7.org/linux/man-pages/man4/veth.4.html
- .NET TCP: https://learn.microsoft.com/en-us/dotnet/fundamentals/networking/sockets/tcp-classes
- Kernel networking: https://www.kernel.org/doc/html/latest/networking/
- XDP tutorial: https://github.com/xdp-project/xdp-tutorial

Validation: C compiled with GCC warnings treated as errors and successfully exchanged Hello on Linux loopback using port 18081. Port 8080 was occupied in the test environment, so the lab uses 18081. Namespace lab and C# example were not executed. The examples are educational, blocking, single-client and lack production timeouts/authentication. Next lesson: bits, bytes, frames, packets and encapsulation in detail.
