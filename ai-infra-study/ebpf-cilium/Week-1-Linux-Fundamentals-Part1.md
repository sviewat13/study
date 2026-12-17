# Week 1: Linux Operating System Fundamentals (Part 1)
**Duration:** 8 hours | **Topics:** User/Kernel Space, Processes, Threads, System Calls

## 🎯 Learning Objectives
By the end of this week you will understand:
- How user applications talk to the kernel
- What processes and threads are
- How system calls work
- Why this matters for eBPF

## 📚 What You Need to Know

### 1. User Space vs. Kernel Space (What?)

Your computer has two levels of execution:

```
Your Application (User Space)
        ↓ (via system call)
Linux Kernel (Kernel Space)
        ↓ (returns result)
Your Application (User Space)
```

**User Space** = Where your applications run (Python, .NET, Go, etc.)
- Limited permissions (safe)
- Cannot directly access hardware
- Runs in an isolated sandbox

**Kernel Space** = The Linux operating system core
- Full hardware access
- Manages memory, files, network, devices
- Runs with highest privilege level

**Why?** Protection. If one app crashes, it doesn't crash the entire system.

---

### 2. What is a Process? (What?)

A **process** is an instance of a running program.

```
Example:
$ python script.py    ← Creates 1 process
$ python script.py    ← Creates another separate process (different PID)
```

Each process has:
- **PID** (Process ID) - unique identifier
- **Memory** - its own isolated memory space
- **File Descriptors** - open files, sockets, pipes
- **State** - running, waiting, stopped

---

### 3. What are Threads? (What?)

A **thread** is a lightweight execution unit inside a process.

```
One Process
├── Thread 1 (lighter than a process)
├── Thread 2
└── Thread 3

All share:
- Same memory space
- Same file descriptors
- BUT run independently
```

**Process vs Thread:**
- **Process:** Heavy, isolated, slow to create
- **Thread:** Light, shares memory with other threads in same process, fast to create

---

### 4. System Calls (What?)

A **system call** is how user space asks kernel space to do something.

```
User Application needs to: "Read from file"
                    ↓
            System Call (read)
                    ↓
         Linux Kernel handles it
                    ↓
            Returns data to user
```

**Common system calls:**
- `read()` - read from file
- `write()` - write to file
- `open()` - open file
- `fork()` - create new process
- `socket()` - create network socket
- `connect()` - connect to server

---

## 🔧 Hands-On Labs

### Lab 1.1: See Your Processes

**Goal:** View running processes and their PIDs

**What to do:**
```bash
# Terminal 1 - List all processes
ps aux

# Output looks like:
# USER       PID  PPID  COMMAND
# root         1     0  /sbin/init
# ubuntu      123    45  bash
#
# Column meanings:
# PID = Process ID
# PPID = Parent Process ID
# COMMAND = What program is running
```

**Try it:**
```bash
# See just your own processes
ps

# See processes in a tree (parent-child relationship)
ps forest

# Real-time process monitor
top
# Press 'q' to quit
```

**What you'll see:**
- bash (your shell)
- Any programs you're running
- Each has its own PID

---

### Lab 1.2: Understand Your Current Process

**Goal:** Know details about the process you're in

**What to do:**
```bash
# What shell are you running?
echo $$
# This prints the PID of your current shell

# What's the parent process ID?
echo $PPID

# See it in /proc - the kernel's process filesystem
ls -la /proc/$$
# This shows the directory for your shell process
```

**Examine the process info:**
```bash
# See all files associated with your process
ls -la /proc/$$/

# Key files:
# - cmdline: command that started this process
# - status: process details (memory, state, etc)
# - fd/: open file descriptors
# - maps: memory mappings
```

**Try it:**
```bash
# See what your shell has open
cat /proc/$$/fd/
# Output: 0 (stdin), 1 (stdout), 2 (stderr), other files

# See memory usage
cat /proc/$$/status
```

**Expected Output:**
```
Name:   bash
State:  S (sleeping)
VmRSS:  5432 kB (memory used)
Threads: 1
```

---

### Lab 1.3: Create a Child Process and Trace It

**Goal:** See how parent-child processes work

**What to do:**
```bash
# Terminal 1 - Create a child shell
bash
# You now have a new shell process (child of your original shell)

# Terminal 2 - Find the relationship
ps forest
# Output shows: original bash → new bash
```

**Check process hierarchy:**
```bash
# In Terminal 2, see parent-child tree
pstree
# or
ps -ef --forest
```

**Expected output:**
```
bash (PID 1000) ← your original shell
  └── bash (PID 2000) ← the new shell you created
```

**Exit the child shell:**
```bash
# Back in Terminal 1 (the child shell)
exit
# The child process terminates
```

---

### Lab 1.4: Watch System Calls (Introduction)

**Goal:** See what system calls a program makes

**What to do:**
```bash
# Create a simple test command
echo "hello" > /tmp/test.txt

# Trace what system calls it made
strace cat /tmp/test.txt
# This shows EVERY system call the program used
```

**Output looks like:**
```
openat(AT_FDCWD, "/tmp/test.txt", O_RDONLY) = 3
read(3, "hello\n", 65536)                     = 6
write(1, "hello\n", 6)                        = 6
close(3)                                      = 0
exit_group(0)                                 = ?
```

**What happened:**
1. `openat()` - opened the file (got file descriptor 3)
2. `read()` - read from file descriptor 3
3. `write()` - wrote to file descriptor 1 (stdout = your terminal)
4. `close()` - closed the file
5. `exit_group()` - process exited

**Try on a network command:**
```bash
# See system calls when connecting to internet
strace ping -c 1 8.8.8.8 2>&1 | head -50
# This traces the ping command
```

---

### Lab 1.5: Follow an HTTP Request Through System Calls (Simplified)

**Goal:** Understand how a real application uses system calls

**Setup:**
```bash
# Create a simple Python HTTP server
cat > /tmp/simple_server.py << 'EOF'
import socket

sock = socket.socket()
sock.bind(("127.0.0.1", 9999))
sock.listen(1)
print("Server listening on port 9999...")

while True:
    conn, addr = sock.accept()
    data = conn.recv(1024)
    response = b"HTTP/1.1 200 OK\r\n\r\nHello from server!"
    conn.send(response)
    conn.close()
EOF
```

**What to do:**

Terminal 1 - Run the server and trace it:
```bash
strace -e trace=socket,bind,listen,accept,read,write,send python /tmp/simple_server.py
```

Terminal 2 - Connect to it:
```bash
curl http://127.0.0.1:9999
```

**Back in Terminal 1 - See the trace:**
```
socket(AF_INET, SOCK_STREAM, IPPROTO_TCP) = 3    ← Create socket
bind(3, {sin_port=9999, ...}, 16)                ← Bind to port 9999
listen(3, 1)                                      ← Wait for connections
accept(3, {...}, 16)                              ← Accept client connection
read(3, "GET / HTTP/1.1\r\n...")                  ← Read HTTP request
write(3, "HTTP/1.1 200 OK\r\n\r\nHello...")       ← Send HTTP response
```

**What you learned:**
- Application creates socket via system call
- Binds to port (kernel registers it)
- Listens for connections (kernel waits)
- When client connects, kernel calls `accept()`
- Application reads request and writes response
- All happens through system calls

---

## 📝 Review Questions

Try answering each question before reading the answer.

1. **What's the difference between user space and kernel space?**
   - What can/cannot each do?
   - Why do we have this separation?

   **Answer:** User space is where applications run with restricted access to memory and hardware. Kernel space is where the operating system runs with privileged access and manages resources. This separation helps prevent an application bug from damaging the kernel or interfering with other applications. Applications request kernel services through system calls.

2. **What is a process?**
   - What is a process ID (PID)?
   - Can a process have multiple threads?

   **Answer:** A process is a running instance of a program, with its own address space and resources. A PID is the number the operating system uses to identify it. Yes, a process can contain multiple threads.

3. **What is a thread?**
   - How is a thread different from a process?
   - Do threads in the same process share memory?

   **Answer:** A thread is an execution path within a process. Unlike separate processes, threads in the same process share its address space and many resources, such as open file descriptors. Each thread has its own execution state, including its own stack.

4. **What are system calls?**
   - Give 3 examples of system calls
   - Why can't user space directly talk to hardware?

   **Answer:** System calls are the interface applications use to request services from the kernel. Examples include `read()`, `write()`, and `socket()`. User-space code normally cannot directly access hardware because the CPU and operating system enforce privilege boundaries; the kernel manages that access to protect the system and other processes.

5. **In Lab 1.5 (HTTP server):**
   - Which system call creates a socket?
   - Which system call waits for a client to connect?
   - Which system call reads the client's request?

   **Answer:** `socket()` creates the socket, and `accept()` waits for and accepts a connection on the listening socket. The Python server's `conn.recv()` reads the request; on Linux this may appear as `recvfrom()` in a system-call trace, rather than `read()`. Similarly, implementations may use variants such as `accept4()`.

---

## 🧠 Key Concepts to Remember

| Concept | What It Is | Example |
|---------|-----------|---------|
| **User Space** | Where apps run, limited permissions | Your Python script |
| **Kernel Space** | OS core, full hardware access | Linux kernel |
| **Process** | Running instance of a program | `bash`, `python script.py` |
| **Thread** | Light execution unit in a process | Multiple tasks in one app |
| **PID** | Process identifier | `echo $$` shows your PID |
| **System Call** | How apps ask kernel to do things | `read()`, `write()`, `socket()` |
| **Context Switch** | Switching between processes/threads | Kernel responsibility |

---

## 🎓 Next Steps

- ✅ Complete all 5 labs
- ✅ Answer all review questions
- ✅ Understand why eBPF hooks into kernel space (you'll need this next week)
- ⬜ Next week: File descriptors, sockets, and interrupts

---

## 🔗 Additional Resources

- **Linux `ps` command tutorial:** `man ps` or `ps --help`
- **Understanding `/proc`:** `man proc`
- **System calls reference:** `man 2 read`, `man 2 write`, etc.
- **strace guide:** `man strace`
