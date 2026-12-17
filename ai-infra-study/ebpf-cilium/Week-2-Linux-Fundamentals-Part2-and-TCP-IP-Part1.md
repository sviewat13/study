# Week 2: Linux Fundamentals (Part 2) + TCP/IP Fundamentals (Part 1)
**Duration:** 8 hours | **Topics:** File Descriptors, Sockets, Interrupts, Context Switching + Ethernet/IP/Routing

## 🎯 Learning Objectives

By the end of this week you will understand:
- How file descriptors work (the bridge between programs and I/O)
- What sockets are and how they work
- Hardware interrupts and how kernel responds
- Context switching between processes
- Basic networking: Ethernet, IP, ARP, routing

---

## 📚 Part 1: File Descriptors, Sockets, Interrupts

### 1. File Descriptors (What?)

A **file descriptor (FD)** is a number that represents an open resource.

**Concept:**
```
Your Program thinks: "I want to write to file X"
                    ↓
            Uses File Descriptor: 3
                    ↓
            Kernel knows: "FD 3 = file X"
                    ↓
            Kernel writes to actual file
```

**Standard file descriptors (every process has these):**
```
FD 0 = stdin  (keyboard input)
FD 1 = stdout (screen output)
FD 2 = stderr (error messages to screen)
FD 3+ = other files, sockets, pipes, etc.
```

**Why use numbers instead of names?**
- Faster (number lookup vs string lookup)
- Programs can pass FDs to other programs
- Kernel tracks what each program has open

---

### 2. Sockets (What?)

A **socket** is a file descriptor for network communication.

**Analogy:**
```
Telephone Jack = Socket
Telephone Cable = Network Connection
Dialing a number = Connecting to IP:port
Listening for call = Server waiting for connection
```

**Types of sockets:**
```
TCP Socket (SOCK_STREAM)
- Reliable, ordered delivery
- Like a phone call (connection required)
- Used for: HTTP, SSH, Databases

UDP Socket (SOCK_DGRAM)
- Fast, unreliable, no connection
- Like postcards (send and forget)
- Used for: DNS, Video streaming
```

**Socket lifecycle:**

Server side:
```
1. socket()   - Create socket
2. bind()     - Bind to port (which address to listen on)
3. listen()   - Start listening for connections
4. accept()   - Accept incoming connection (blocks until client arrives)
5. read()     - Read data from client
6. write()    - Send data to client
7. close()    - Close connection
```

Client side:
```
1. socket()   - Create socket
2. connect()  - Connect to server (needs IP:port)
3. write()    - Send data
4. read()     - Receive data
5. close()    - Close connection
```

---

### 3. Interrupts and Context Switching (What?)

**Interrupt:** A signal to the CPU that something needs attention NOW.

```
CPU running Process A
                    ↓
        [INTERRUPT: Keyboard pressed]
                    ↓
CPU stops Process A
                    ↓
Kernel runs interrupt handler
                    ↓
Handler says: "Keyboard input available"
                    ↓
CPU resumes Process A
(or switches to another process)
```

**Types of interrupts:**
- **Hardware interrupts** - from devices (keyboard, network card, disk)
- **Software interrupts** - from programs via system calls
- **Exceptions** - CPU errors (division by zero)

**Context Switch:** Switching from one process to another.

```
Timeline:
Time 0.00s: Process A running (calculation)
Time 0.01s: Time slice expires → INTERRUPT
           Kernel saves Process A state
           Kernel loads Process B state
Time 0.02s: Process B running (reading file)
Time 0.03s: I/O completes → INTERRUPT
           Kernel switches back to Process A
Time 0.04s: Process A resumes where it left off
```

**Why switches happen:**
1. Time slice expires (scheduler tick)
2. Process waits for I/O (read file, network)
3. Process explicitly yields (`sched_yield`)
4. Higher priority task arrives

---

## 🔧 Hands-On Labs (Part 1)

### Lab 2.1: Explore Your Open File Descriptors

**Goal:** See what files and sockets a process has open

**What to do:**
```bash
# See what your shell process has open
ls -la /proc/$$/fd/

# Output:
# 0 → /dev/pts/0  (stdin - your terminal)
# 1 → /dev/pts/0  (stdout - your terminal)
# 2 → /dev/pts/0  (stderr - your terminal)
# lrwx------ ... cwd -> /home/user  (current working directory)
```

**Understand it:**
```bash
# Count how many file descriptors you have open
ls /proc/$$/fd/ | wc -l
# Usually 3-10 depending on processes running

# Open a file and watch FDs change
bash
# In this new shell, open a file
exec 3< /tmp/test.txt
# Now check FDs
ls /proc/$$/fd/
# You should see FD 3 pointing to /tmp/test.txt

# Close it
exec 3<-
```

---

### Lab 2.2: See Network Sockets

**Goal:** View TCP and UDP sockets on your system

**What to do:**
```bash
# Terminal 1 - Start a simple server listening on port 8888
nc -l 8888
# (nc = netcat, listens on port 8888)

# Terminal 2 - See the listening socket
netstat -tln | grep 8888
# or
ss -tln | grep 8888
# Output: LISTEN  127.0.0.1:8888

# This shows:
# State: LISTEN (waiting for connections)
# Local address: 127.0.0.1:8888 (this machine, port 8888)
```

**Connect to it:**
```bash
# Terminal 2 - Connect to the server
nc 127.0.0.1 8888
# This creates a socket and connects

# Back in Terminal 2 - See the connection
ss -t
# Shows:
# ESTAB 127.0.0.1:8888 (server listening)
# ESTAB 127.0.0.1:XXXXX (client connected)

# Type something
hello
# Back in Terminal 1 (server), you'll see "hello"
```

**Understand socket states:**
```
LISTEN      - Server waiting for connection
ESTABLISHED - Both sides connected
TIME_WAIT   - Connection closing
CLOSE_WAIT  - Waiting for other side to close
```

---

### Lab 2.3: Track Context Switches

**Goal:** See how often the kernel switches between processes

**What to do:**
```bash
# Terminal 1 - Start a CPU-heavy process
# This loop does lots of calculations
yes > /dev/null &

# Terminal 2 - Monitor context switches
watch -n 1 'grep ctxt /proc/stat'
# This shows context switches per second
# Output: ctxt 1234567
# Higher number = more context switches

# Kill the process
killall yes

# Context switches should decrease
```

**More detailed view:**
```bash
# See context switches per process
ps -eo pid,comm,etime,stime | head -10

# Or use 'pidstat' if available
pidstat 1
# Shows CPU % for each process
# Higher context switches when many processes compete for CPU
```

---

### Lab 2.4: Trace Interrupts with strace (Advanced)

**Goal:** See what interrupts a process experiences

**What to do:**
```bash
# Run a command and trace signal-related activity
strace -e signal,eventfd bash
# This shows signals (software interrupts) sent to bash

# Try something in that bash:
sleep 5
# Then press Ctrl+C
# You'll see SIGINT signal

# Output in strace:
# --- SIGINT {si_signo=SIGINT, si_code=SI_KERNEL} ---
# This shows kernel sent SIGINT (interrupt signal)
```

---

## 📚 Part 2: TCP/IP Fundamentals

### 1. Ethernet (What?)

**Ethernet** is how devices talk on a local network.

**Key concept:**
```
Your Computer A wants to send to Computer B on same network
                    ↓
Uses MAC addresses (physical network card addresses)
                    ↓
Sends data frame (Ethernet packet)
```

**MAC Address:**
```
Like a postal code for your network card
Format: 00:1A:2B:3C:4D:5E
(48 bits = 6 bytes)
```

**Ethernet Frame:**
```
[Dest MAC (6B)] [Src MAC (6B)] [Type (2B)] [Data (46-1500B)] [CRC (4B)]

Example: I want to send to my neighbor (same local network)
1. Find neighbor's MAC address (using ARP - see below)
2. Put neighbor's MAC in destination
3. Put my MAC in source
4. Put my data in middle
5. Send it
```

---

### 2. IP (Internet Protocol) (What?)

**IP** is how packets reach computers across the internet.

**Key concept:**
```
Ethernet = local network (your building)
IP = internet wide (anywhere in world)
```

**IP Address:**
```
IPv4: 192.168.1.1 (32 bits = 4 numbers 0-255)
IPv6: 2001:db8::1 (128 bits, written in hex)
```

**How it works:**
```
My Computer: 192.168.1.10
Server in US: 1.2.3.4

I want to send data to server
                    ↓
Put in IP packet:
  Destination IP: 1.2.3.4
  Source IP: 192.168.1.10
  Data: (my message)
                    ↓
But how to send it? Need to find next hop (router)
                    ↓
Check routing table: "To reach 1.2.3.4, send to 192.168.1.1 (my router)"
                    ↓
Now create Ethernet frame to router's MAC address
                    ↓
Router receives it, checks IP destination
                    ↓
Router looks up its routing table: "To reach 1.2.3.4, send to 1.2.3.1 (next router)"
                    ↓
This continues hop-by-hop until packet reaches server
```

**Subnetting:**
```
192.168.1.0/24 = network
              ↓
192.168.1.0 to 192.168.1.255 (256 addresses)
           
/24 means first 24 bits are network, last 8 bits are host

Example:
192.168.1.0   = network address
192.168.1.1   = gateway (router)
192.168.1.2 to 192.168.1.254 = usable hosts
192.168.1.255 = broadcast
```

---

### 3. ARP (Address Resolution Protocol) (What?)

**ARP** finds the MAC address when you know the IP address.

```
Scenario: I need to send to 192.168.1.5
But I only know the IP, not the MAC address

What to do:
                    ↓
Send ARP broadcast: "Who has 192.168.1.5?"
                    ↓
Device with 192.168.1.5 responds: "I have it, my MAC is AA:BB:CC:DD:EE:FF"
                    ↓
Now I know MAC address, can send Ethernet frame
```

---

### 4. Routing (What?)

**Routing** = how packets find path to destination

```
Routing Table Example:
Destination     Gateway          Interface
0.0.0.0/0       192.168.1.1      eth0  (default route - use for anything else)
192.168.1.0/24  0.0.0.0          eth0  (local network - directly connected)
10.0.0.0/8      192.168.1.1      eth0  (send to gateway)
```

**How kernel routes:**
```
Packet arrives with destination 10.0.0.1
                    ↓
Kernel checks routing table
                    ↓
Match: 10.0.0.0/8 → send via 192.168.1.1
                    ↓
Kernel creates Ethernet frame to 192.168.1.1's MAC
                    ↓
Sends packet to gateway
```

---

## 🔧 Hands-On Labs (Part 2)

### Lab 2.5: See Your Network Configuration

**Goal:** Understand your IP, MAC, and routes

**What to do:**
```bash
# See your IP addresses
ip addr
# or old way:
ifconfig

# Output:
# eth0: flags=UP,BROADCAST,RUNNING
#       inet 192.168.1.10/24
#       inet6 fe80::1
#       ether 00:1a:2b:3c:4d:5e (this is MAC address)
```

**Understand it:**
```
eth0           = network interface name
inet 192.168.1.10/24  = your IPv4 address (you're on 192.168.1.0/24 network)
ether 00:1a:2b:3c:4d:5e = your MAC address (physical address on local network)
```

---

### Lab 2.6: Examine Your Routing Table

**Goal:** See how kernel decides where packets go

**What to do:**
```bash
# See your routing table
ip route
# or
route -n

# Output might look like:
# default via 192.168.1.1 dev eth0  (default route - use router for everything)
# 192.168.1.0/24 dev eth0  (direct connection to local network)
```

**Understand it:**
```
default via 192.168.1.1 dev eth0
  means: For any IP not in other routes, send to 192.168.1.1 (router) via eth0

192.168.1.0/24 dev eth0
  means: Anything in 192.168.1.0 to 192.168.1.255 is directly on eth0 network
```

---

### Lab 2.7: Trace an ARP Request

**Goal:** See how ARP discovers MAC addresses

**What to do:**

Terminal 1 - Capture network traffic:
```bash
# Install tcpdump if needed
sudo tcpdump -i eth0 arp -v
# This captures all ARP packets on eth0
```

Terminal 2 - Trigger ARP request:
```bash
# Ping a local computer (or gateway)
ping 192.168.1.1
```

Terminal 1 - See the ARP:
```
# Output might show:
# ARP, Request who-has 192.168.1.1 tell 192.168.1.10
#   (you asking "who has this IP?")
# ARP, Reply 192.168.1.1 is-at 00:50:56:12:34:56
#   (router responding with MAC address)
```

**What you learned:**
- Your computer broadcasts "who has 192.168.1.1?"
- Gateway responds with its MAC address
- Now your computer can send Ethernet frames to gateway

---

### Lab 2.8: Understand TCP Handshake (Preview)

**Goal:** See how TCP connections start

**What to do:**

Terminal 1 - Capture packets:
```bash
sudo tcpdump -i lo -S 'port 8888' -v
# Capture on loopback interface, port 8888
```

Terminal 2 - Start server:
```bash
nc -l 8888
```

Terminal 3 - Connect to server:
```bash
nc 127.0.0.1 8888
```

Terminal 1 - See the handshake:
```
Flags [S]  - SYN (client saying "I want to connect, SEQ=1000")
Flags [S.] - SYN+ACK (server saying "OK, SEQ=2000, your SEQ was 1000+1")
Flags [.] - ACK (client saying "OK, got your SEQ")
           ↓
Now connection established, can send data
```

---

## 📝 Review Questions

**Part 1 (File Descriptors & Sockets):**

1. What do FD 0, 1, 2 represent?
2. What's the difference between TCP and UDP sockets?
3. What does "LISTEN" state mean for a socket?
4. What happens during a context switch?

**Part 2 (Networking):**

5. What's the difference between MAC address and IP address?
6. When do you need ARP?
7. What does `/24` in `192.168.1.0/24` mean?
8. How does a packet find its way to a distant server?

---

## 🧠 Key Concepts to Remember

| Concept | What It Is | Example |
|---------|-----------|---------|
| **File Descriptor** | Number for open resource | FD 3 = file, socket, pipe |
| **Socket** | FD for network I/O | TCP socket to server |
| **TCP** | Reliable ordered connection | HTTP, SSH |
| **UDP** | Fast unreliable packets | DNS, Video |
| **Context Switch** | Switching processes | Kernel switches Process A to B |
| **Interrupt** | Signal for attention | Timer, keyboard, network packet |
| **MAC Address** | Local network address | 00:1A:2B:3C:4D:5E |
| **IP Address** | Internet address | 192.168.1.1 |
| **Subnet** | Group of IPs on same local network | 192.168.1.0/24 |
| **ARP** | Find MAC from IP | "Who has 192.168.1.5?" |
| **Routing** | Directing packets to destination | Use router for 10.0.0.0/8 |

---

## 📋 Deliverable

Create a document with:
1. ✅ Output of `ip addr` (your network config)
2. ✅ Output of `ip route` (your routing table)
3. ✅ Diagram showing: User app → FD → Kernel → Network card
4. ✅ Answers to all review questions

---

## ⬜ Next Steps

- ✅ Complete all 8 labs
- ✅ Create deliverable document
- ✅ Answer review questions
- ⬜ Next week: Container networking (namespaces, veth, bridges)

---

## 🔗 Additional Resources

- **IP command:** `man ip`
- **TCP/IP basics:** https://en.wikipedia.org/wiki/OSI_model
- **Netstat/ss guide:** `man ss`, `man netstat`
- **tcpdump tutorial:** `man tcpdump`
