# Week 3: TCP/IP Fundamentals (Part 2) + Container Networking (Part 1)
**Duration:** 8 hours | **Topics:** TCP/UDP, HTTP, Modbus TCP + Network Namespaces, veth, bridges

## 🎯 Learning Objectives

By the end of this week you will understand:
- How TCP three-way handshake works
- TCP flow control and retransmission
- UDP and when to use it
- HTTP as an application protocol
- Network namespaces (foundation for containers)
- Virtual Ethernet (veth) devices
- Network bridges

---

## 📚 Part 1: TCP/IP Protocols (Continued)

### 1. TCP Three-Way Handshake (What?)

**TCP** ensures reliable, ordered delivery. Before sending data, it establishes connection.

**The handshake:**
```
Client                           Server
  |                                |
  |------ SYN (SEQ=1000) -------->  |  "I want to connect, start at seq 1000"
  |                                |
  |<--- SYN+ACK (SEQ=2000, ACK=1001)--|  "OK, I'll start at seq 2000, got your 1000"
  |                                |
  |------ ACK (SEQ=1001, ACK=2001) |  "Perfect, let's talk"
  |                                |
  |========= Connected ============|  Now can exchange data
  |                                |
```

**What each step means:**
1. **SYN** = Synchronize (client proposes starting sequence number)
2. **ACK** = Acknowledge (confirm receipt and increment seq number)
3. After 3 steps, both sides synchronized, connection ready

**Why so complicated?**
- Each side needs to prove it can receive
- Each side needs to agree on starting sequence numbers
- Prevents duplicate packets from old connections

---

### 2. TCP Flow Control & Retransmission (What?)

**Flow Control:** Don't send too fast, receiver might drop packets

```
Sender (you)                    Receiver (server)
   |                                |
   |-- Send 1000 bytes ----------->  |
   |-- Send 1000 bytes ----------->  |  Buffer fills up!
   |-- Send 1000 bytes ----------->  |  "SLOW DOWN!"
   |                                |
TCP doesn't just dump data, receiver says "I can handle X bytes"
Sender respects this ("window size")
```

**Retransmission:** Lost packets are resent

```
Sender sends packets: 1, 2, 3
Receiver gets: 1, 3 (packet 2 lost)
Receiver says: "I got up to 1, resend from 2"
Sender resends: 2
Receiver gets: 2, 3 (complete!)
```

**Result:** TCP is reliable - all data arrives, in order, without corruption

---

### 3. UDP (What?)

**UDP** = fast, unreliable, no connection needed

```
TCP = reliable, ordered, connection-based  (like certified mail)
UDP = fast, unreliable, connectionless     (like shouting across street)
```

**UDP usage:**
```
DNS    - "What's the IP of google.com?" (small query, OK if lost)
Video  - Stream might have glitches but speed matters
Gaming - Player position updates (old positions don't matter)
```

**UDP packet (simpler than TCP):**
```
Destination IP, Destination Port, Source IP, Source Port, Data

No handshake, no sequence numbers, no acknowledgement
Just send and hope it arrives
```

---

### 4. HTTP (Application Protocol) (What?)

**HTTP** is how web browsers and servers talk. Uses TCP.

**Simple HTTP flow:**
```
1. Browser creates TCP socket to server:80
2. Browser sends: GET /index.html HTTP/1.1
3. Server responds: HTTP/1.1 200 OK
4. Server sends: (HTML content)
5. Connection closes (or keeps alive)
```

**HTTP Request format:**
```
GET /path HTTP/1.1
Host: example.com
User-Agent: MyBrowser/1.0
(blank line)
(optional body for POST/PUT requests)
```

**HTTP Response format:**
```
HTTP/1.1 200 OK
Content-Type: text/html
Content-Length: 1234
(blank line)
<html>... page content ...</html>
```

**Status codes:**
```
200 = OK (success)
404 = Not Found
500 = Server Error
```

---

### 5. Modbus TCP (What?)

**Modbus TCP** is used in industrial systems (like AVEVA Wonderware).

```
Unlike HTTP which is text, Modbus is binary protocol
Used to read/write values from industrial devices (PLCs, sensors)
```

**Modbus packet structure:**
```
[Slave ID: 1 byte] [Function code: 1 byte] [Data] [CRC: 2 bytes]

Function codes:
  0x03 = Read Holding Registers
  0x10 = Write Multiple Registers
  etc.
```

**Example - read value from sensor:**
```
Client sends: [01][03][0000][0001][CCXX]
  01 = Slave ID 1 (the sensor)
  03 = Read registers function
  0000 = Start at register 0
  0001 = Read 1 register
  CCXX = Checksum

Server responds: [01][03][02][1234][CCXX]
  01 = Slave ID
  03 = Function confirmation
  02 = 2 bytes follow
  1234 = The register value (hex)
  CCXX = Checksum
```

---

## 🔧 Hands-On Labs (Part 1)

### Lab 3.1: Capture TCP Handshake with tcpdump

**Goal:** See real TCP three-way handshake

**Terminal 1 - Capture packets:**
```bash
sudo tcpdump -i lo 'port 9000' -S
# -S = show absolute sequence numbers
# -i lo = loopback interface
# 'port 9000' = only port 9000
```

**Terminal 2 - Start server:**
```bash
nc -l 127.0.0.1 9000
```

**Terminal 3 - Connect:**
```bash
nc 127.0.0.1 9000
```

**Terminal 1 - Expected output:**
```
IP 127.0.0.1.xxxxx > 127.0.0.1.9000: Flags [S], seq 1000, length 0    ← SYN
IP 127.0.0.1.9000 > 127.0.0.1.xxxxx: Flags [S.], seq 2000, ack 1001, length 0  ← SYN+ACK
IP 127.0.0.1.xxxxx > 127.0.0.1.9000: Flags [.], ack 2001, length 0    ← ACK
```

**Send some data:**

In Terminal 3:
```
hello world
```

Terminal 1 - See data:
```
IP 127.0.0.1.xxxxx > 127.0.0.1.9000: Flags [P.], seq 1001, ack 2001, length 11
  (P = PSH = push data to application)
  11 = "hello world" = 11 bytes
```

---

### Lab 3.2: Compare TCP vs UDP

**Goal:** See difference in behavior

**TCP test:**
```bash
# Terminal 1 - Listen for TCP
nc -l 127.0.0.1 9001

# Terminal 2 - Connect (must connect first)
nc 127.0.0.1 9001
# Type: hello

# Terminal 1 - Receives "hello" ✓
```

**UDP test:**
```bash
# Terminal 1 - Listen for UDP
nc -u -l 127.0.0.1 9002

# Terminal 2 - Send UDP (no connection needed)
echo "hello" | nc -u 127.0.0.1 9002

# Terminal 1 - Receives "hello" ✓
# (but if data was lost, would never know)
```

**Packet capture of both:**
```bash
# Terminal 1 - Capture both
sudo tcpdump 'port 9001 or port 9002' -v

# Terminal 2 - TCP test
nc 127.0.0.1 9001

# Terminal 3 - UDP test
echo "data" | nc -u 127.0.0.1 9002

# Notice:
# TCP: SYN, SYN+ACK, ACK, then data
# UDP: Just data, no handshake
```

---

### Lab 3.3: Inspect HTTP Traffic

**Goal:** See real HTTP request/response

**Terminal 1 - Capture HTTP:**
```bash
sudo tcpdump -i lo 'port 8080' -A
# -A = show ASCII content (see HTTP text)
```

**Terminal 2 - Start simple HTTP server:**
```bash
# Python 3
python3 -m http.server 8080

# Output: Serving HTTP on 0.0.0.0 port 8080
```

**Terminal 3 - Make HTTP request:**
```bash
curl http://127.0.0.1:8080/
```

**Terminal 1 - See HTTP:**
```
GET / HTTP/1.1
Host: 127.0.0.1:8080
User-Agent: curl/7.68.0
...

HTTP/1.1 200 OK
Server: SimpleHTTPServer/0.6 Python/3.8.10
...
<HTML directory listing>
```

**What you see:**
- HTTP request with GET, Host, User-Agent
- HTTP response with 200 OK
- Actual HTML content
- All sent over TCP (after handshake)

---

## 📚 Part 2: Container Networking Fundamentals

### 1. Network Namespaces (What?)

**Namespace** = isolated network environment

**Concept:**
```
Your Computer (Host Namespace)
├── Network Namespace A (Container 1 network stack)
│   ├── eth0 interface
│   ├── routing table
│   └── open ports
│
├── Network Namespace B (Container 2 network stack)
│   ├── eth0 interface
│   ├── routing table
│   └── open ports
│
└── Host's own network
    ├── eth0 interface
    └── routing table
```

**Each namespace has:**
- Its own network interfaces
- Its own routing table
- Its own open ports (can have port 8080 in both!)
- Its own firewall rules

**Why?** Containers can't interfere with each other's networking

---

### 2. Virtual Ethernet (veth) (What?)

**veth** = virtual ethernet cable connecting two namespaces

**Concept:**
```
Namespace A                          Namespace B
    |                                   |
  veth0 <=== Virtual Cable ===> veth1
    |                                   |
  (what you send to veth0 appears    (what appears here)
   as received from veth1)
```

**How it works:**
```
Container (Namespace A):
  Sends packet to veth0
                    ↓
Kernel routes through cable
                    ↓
Host Namespace:
  Receives on veth1-host
                    ↓
Can relay to other containers or internet
```

**Real example:**
```
Container 1 wants to send to Container 2
                    ↓
Container 1 sends to its eth0
                    ↓
eth0 is a veth device (one end of virtual cable)
                    ↓
Other end of cable connects to host's docker0 bridge
                    ↓
Bridge forwards to Container 2's veth
                    ↓
Container 2 receives on its eth0
```

---

### 3. Network Bridge (What?)

**Bridge** = virtual switch connecting multiple interfaces

**Concept:**
```
docker0 Bridge (virtual switch)
    |
    ├─── veth for Container 1
    ├─── veth for Container 2
    ├─── veth for Container 3
    └─── eth0 (to outside world)
```

**How bridge works:**
```
Container 1 sends to 192.168.1.5
                    ↓
Bridge sees packet on veth1
                    ↓
Bridge checks MAC address table: "192.168.1.5 is on veth2"
                    ↓
Bridge forwards to veth2
                    ↓
Container 2 receives (if 192.168.1.5 is its IP)
```

**Like a physical network switch:**
```
Physical switch:
  ports 1,2,3,4 connected to computers
  learns which MAC is on which port
  forwards frames to correct port

Virtual bridge:
  "ports" = veth interfaces
  learns which MAC on which veth
  forwards packets to correct veth
```

---

## 🔧 Hands-On Labs (Part 2)

### Lab 3.4: Create Network Namespaces

**Goal:** Create isolated network environments

**What to do:**
```bash
# Create two network namespaces
sudo ip netns add blue
sudo ip netns add red

# List them
ip netns list
# Output: blue
#         red

# Each namespace starts with no interfaces
sudo ip netns exec blue ip link
# Output: lo (loopback only)

# Same with red
sudo ip netns exec red ip link
# Output: lo (loopback only)
```

---

### Lab 3.5: Connect Two Namespaces with veth

**Goal:** Create virtual cable between two namespaces

**What to do:**
```bash
# Create a veth pair (two ends of virtual cable)
sudo ip link add veth-blue type veth peer name veth-red

# Put each end in a namespace
sudo ip link set veth-blue netns blue
sudo ip link set veth-red netns red

# Assign IPs to each end
sudo ip netns exec blue ip addr add 10.0.0.1/24 dev veth-blue
sudo ip netns exec red ip addr add 10.0.0.2/24 dev veth-red

# Bring them up
sudo ip netns exec blue ip link set veth-blue up
sudo ip netns exec red ip link set veth-red up

# Test connection
sudo ip netns exec blue ping 10.0.0.2
# Output: 64 bytes from 10.0.0.2: icmp_seq=1 ttl=64 time=0.123 ms ✓

# It worked! Ping response from other namespace
```

**What happened:**
```
blue namespace                      red namespace
veth-blue (10.0.0.1) <==veth cable==> veth-red (10.0.0.2)
                   ↓
            Kernel routes ICMP through cable
                   ↓
            red namespace receives
                   ↓
            red responds with ICMP reply
                   ↓
            blue receives response ✓
```

---

### Lab 3.6: Create a Bridge

**Goal:** Connect multiple namespaces via bridge

**Setup - Create 3 namespaces:**
```bash
sudo ip netns add ns1
sudo ip netns add ns2
sudo ip netns add ns3
```

**Create bridge:**
```bash
# Create bridge interface
sudo ip link add mybr0 type bridge

# Bring it up
sudo ip link set mybr0 up

# Give it an IP
sudo ip addr add 10.1.0.1/24 dev mybr0
```

**Connect namespace 1 to bridge:**
```bash
# Create veth pair
sudo ip link add veth1-ns type veth peer name veth1-br

# Move to namespace
sudo ip link set veth1-ns netns ns1

# Connect other end to bridge
sudo ip link set veth1-br master mybr0 up

# Give namespace side an IP
sudo ip netns exec ns1 ip addr add 10.1.0.2/24 dev veth1-ns
sudo ip netns exec ns1 ip link set veth1-ns up
```

**Connect namespace 2 to bridge:**
```bash
sudo ip link add veth2-ns type veth peer name veth2-br
sudo ip link set veth2-ns netns ns2
sudo ip link set veth2-br master mybr0 up
sudo ip netns exec ns2 ip addr add 10.1.0.3/24 dev veth2-ns
sudo ip netns exec ns2 ip link set veth2-ns up
```

**Connect namespace 3:**
```bash
sudo ip link add veth3-ns type veth peer name veth3-br
sudo ip link set veth3-ns netns ns3
sudo ip link set veth3-br master mybr0 up
sudo ip netns exec ns3 ip addr add 10.1.0.4/24 dev veth3-ns
sudo ip netns exec ns3 ip link set veth3-ns up
```

**Test connectivity:**
```bash
# From ns1, ping ns2
sudo ip netns exec ns1 ping 10.1.0.3
# Output: 64 bytes from 10.1.0.3: icmp_seq=1 ttl=64 time=0.045 ms ✓

# From ns2, ping ns3
sudo ip netns exec ns2 ping 10.1.0.4
# Output: 64 bytes from 10.1.0.4: icmp_seq=1 ttl=64 time=0.056 ms ✓

# All three can communicate via bridge
```

**Visualize it:**
```
       mybr0 (bridge/virtual switch)
         |
   ┌─────┼─────┐
   |     |     |
veth1  veth2  veth3
   |     |     |
   ns1   ns2   ns3
  10.1.0.2 10.1.0.3 10.1.0.4
   
All connected, can ping each other
```

---

### Lab 3.7: Monitor Bridge with brctl

**Goal:** See bridge information

**What to do:**
```bash
# Install brctl if needed
sudo apt-get install bridge-utils

# Show bridge info
brctl show
# Output:
# bridge name    bridge id        STP enabled  interfaces
# mybr0          8000.0a010001       no       veth1-br
#                                              veth2-br
#                                              veth3-br

# This shows mybr0 has three veth devices connected
```

**Check bridge MAC table:**
```bash
brctl showmacs mybr0
# Output: Shows which MAC addresses are on which port
```

---

## 📝 Review Questions

**Part 1 (TCP/IP):**

1. Draw the TCP three-way handshake and explain each step
2. What's difference between TCP and UDP?
3. When would you use UDP instead of TCP?
4. What does HTTP request look like?

**Part 2 (Container Networking):**

5. What's a network namespace?
6. What is veth and why do we need it?
7. How does a bridge forward packets?
8. What's the difference between namespace networking and bridge?

---

## 📋 Deliverable

Create a document with:
1. ✅ Diagram: TCP three-way handshake
2. ✅ tcpdump output: HTTP request and response
3. ✅ Diagram: Network namespace layout with veth pair
4. ✅ Diagram: Bridge with 3 namespaces
5. ✅ Answers to all review questions

---

## ⬜ Next Steps

- ✅ Complete all 7 labs
- ✅ Create deliverable
- ✅ Clean up: remove test namespaces
  ```bash
  sudo ip netns delete blue red ns1 ns2 ns3
  sudo ip link delete mybr0
  ```
- ⬜ Next week: Docker networking and advanced container concepts

---

## 🔗 Additional Resources

- **ip netns reference:** `man ip-netns`
- **veth documentation:** `man veth`
- **bridge-utils:** `man brctl`
- **TCP/IP animation:** https://en.wikipedia.org/wiki/Transmission_Control_Protocol#Connection_establishment
