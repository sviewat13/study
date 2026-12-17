# Weeks 1–4 Linux Command Reference

A beginner-friendly index of the shell commands used in the first four eBPF course weeks. It explains what each command does, the options used in the labs, and which commands change your system.

> **Where to run these:** These are Linux commands. On Windows, use a Linux VM or WSL2. Commands that inspect Linux kernel features, create network namespaces, or attach eBPF programs may need a recent Linux kernel and may not work in every WSL setup.

## Before you start

- Commands are entered in a **terminal**. The prompt character `$` is not part of the command.
- Press **Ctrl+C** to stop a running foreground command such as `ping`, `tcpdump`, `nc`, or `watch`.
- `sudo` runs a command with administrator privileges. Only use it for commands you understand.
- Commands marked **Changes system** create or alter files, processes, containers, or networking. The namespace and bridge labs change kernel networking state; do them in a disposable Linux VM when possible.
- Some tools (`strace`, `tcpdump`, `nc`, `brctl`, `conntrack`, `bpftool`, `clang`) may need to be installed first.

## Quick command map

| Need | Commands |
|---|---|
| Processes and process IDs | `ps`, `top`, `pstree`, `echo $$`, `echo $PPID` |
| Files and process details | `ls`, `cat`, `echo`, `/proc`, `wc` |
| Trace system calls | `strace` |
| Network status | `ip`, `ss`, `netstat`, `route`, `ping` |
| Capture packets | `tcpdump` |
| Test a TCP/UDP connection | `nc` (netcat) |
| Run a local HTTP server or request | `python3 -m http.server`, `curl` |
| Create isolated networks | `ip netns`, `ip link`, `ip addr` |
| Inspect Linux bridges | `brctl` |
| Docker networking | `docker run`, `docker inspect`, `docker exec`, `docker stop`, `docker rm` |
| Inspect/compile eBPF | `bpftool`, `clang`, `llvm-objdump` |

## Shell basics used in the labs

| Syntax | Meaning | Example |
|---|---|---|
| `command1 \| command2` | Send command 1's output into command 2. | `ps -ef \| head -10` |
| `>` | Redirect output to a file, replacing its contents. **Changes system.** | `echo "hello" > /tmp/test.txt` |
| `&` | Run a command in the background. | `yes > /dev/null &` |
| `2>&1` | Send error output (file descriptor 2) to normal output (1). | `strace ping ... 2>&1` |
| `'text'` | Keep text together and prevent the shell from expanding most special characters. | `grep 'port 8888'` |
| `$$` | The process ID (PID) of the current shell. | `ls /proc/$$` |
| `$PPID` | The parent process ID of the current shell. | `echo $PPID` |
| `sudo` | Run the following command with elevated privileges; may ask for your password. | `sudo tcpdump ...` |
| `man NAME` | Open the manual page for a command or topic. Press `q` to exit. | `man ip` |

### Creating a file with a here-document

Several labs create a small source file by sending multiple lines into `cat`:

```bash
cat > /tmp/simple_server.py << 'EOF'
# Put the file contents here
EOF
```

`cat` receives the lines up to `EOF`; `>` writes them into the named file, replacing it if it already exists. The `EOF` marker must be on a line by itself. This **creates or overwrites a file**.

## Week 1 — Processes, `/proc`, and system calls

The module uses `python script.py` as an example of launching a program: it asks Python to run `script.py` from the current directory. The exact command may be `python3 script.py` on systems where Python 3 is named that way.

### Find and inspect processes

| Command | What it does |
|---|---|
| `ps aux` | Lists processes for all users, with details such as user, PID, CPU/memory, and command. |
| `ps` | Lists processes associated with the current terminal. |
| `ps --forest` | Displays a process tree. This is the explicit GNU `ps` option for the tree view. |
| `ps -ef --forest` | Lists processes in full format and shows parent-child relationships. `-e` means all processes; `-f` means full-format output. |
| `pstree` | Displays processes as a tree. |
| `top` | Interactive live process and resource monitor. Press `q` to quit. |
| `bash` | Starts a child Bash shell. Type `exit` to leave it. |
| `exit` | Ends the current shell. If it is a child shell, returns to its parent shell. |
| `echo $$` | Prints the PID of the current shell. |
| `echo $PPID` | Prints the PID of the current shell's parent. |

> The Week 1 text shows `ps forest`; use `ps --forest` or `ps -ef --forest` instead. `forest` needs the `--` option prefix.

### Inspect process files and file descriptors

| Command | What it does |
|---|---|
| `ls -la /proc/$$` | Lists the current shell's process directory in `/proc`, including hidden entries and details. |
| `ls -la /proc/$$/` | Lists the same process directory. |
| `ls -la /proc/$$/fd/` | Lists the process's open file descriptors. Entries commonly point to the terminal or open files/sockets. |
| `cat /proc/$$/fd/` | Attempts to read the descriptor entries. Prefer `ls -la /proc/$$/fd/` to inspect them; descriptors may not be readable as ordinary files. |
| `cat /proc/$$/status` | Prints process details such as state, memory, and thread count. |
| `cat /proc/$$/cmdline` | Prints the command line that started the process (arguments may be separated by NUL characters). |
| `cat /proc/$$/maps` | Prints the process's memory mappings. |
| `ls /proc/$$/fd/ \| wc -l` | Counts the entries in the current shell's file-descriptor directory. |

`/proc` is a virtual filesystem provided by the kernel. These commands inspect information; they do not normally modify it.

### Create a test file and trace system calls

| Command | What it does |
|---|---|
| `echo "hello" > /tmp/test.txt` | Writes `hello` plus a newline to `/tmp/test.txt`. **Creates or overwrites the file.** |
| `strace cat /tmp/test.txt` | Runs `cat` under `strace` and prints the system calls it makes. |
| `strace ping -c 1 8.8.8.8 2>&1 \| head -50` | Traces one ping, combines normal and error output, and displays the first 50 lines. `-c 1` asks `ping` to send one packet. |
| `strace -e trace=socket,bind,listen,accept,read,write,send python /tmp/simple_server.py` | Runs the Python server under `strace`, showing only the listed system-call categories. |
| `curl http://127.0.0.1:9999` | Sends an HTTP request to port 9999 on this same machine and prints the response. |

`strace` may need to be installed. Tracing a process shows its system calls; it does not mean you are directly running those calls from the shell.

## Week 2 — File descriptors, sockets, and basic networking

### File descriptors and shell redirection

| Command | What it does |
|---|---|
| `exec 3< /tmp/test.txt` | Opens the file for reading as file descriptor 3 in the current Bash process. |
| `exec 3<&-` | Closes file descriptor 3. This is the standard Bash syntax for closing an input descriptor. |
| `ls /proc/$$/fd/ \| wc -l` | Counts the current shell's open descriptor entries. |

> The Week 2 lab writes `exec 3<-` for closing the descriptor. Use `exec 3<&-` instead.

### Inspect listening and connected sockets

| Command | What it does |
|---|---|
| `nc -l 8888` | Starts a netcat listener on port 8888. Stop it with Ctrl+C. |
| `netstat -tln \| grep 8888` | Searches TCP listening sockets for port 8888. `-t` TCP, `-l` listening, `-n` numeric addresses/ports. `netstat` may be absent on newer systems; use `ss`. |
| `ss -tln \| grep 8888` | Shows TCP listening sockets, filtered to lines containing `8888`. |
| `nc 127.0.0.1 8888` | Connects to the local listener on port 8888. Text typed in one terminal is sent to the other. |
| `ss -t` | Shows TCP sockets. Add `-l` to show listeners or `-n` for numeric addresses and ports. |

### Monitor processes and context switches

| Command | What it does |
|---|---|
| `yes > /dev/null &` | Starts a CPU-using process in the background and discards its output. **Starts a process.** |
| `watch -n 1 'grep ctxt /proc/stat'` | Repeats the command every second. `ctxt` is the system-wide context-switch counter, not a per-second rate. Press Ctrl+C to stop. |
| `killall yes` | Stops processes named `yes`. **Terminates processes**; avoid this if you have another `yes` process you need. |
| `ps -eo pid,comm,etime,stime \| head -10` | Shows selected process columns, then the first 10 lines. `-e` all processes; `-o` selects output columns. |
| `pidstat 1` | Reports per-process CPU statistics every second. Usually provided by the `sysstat` package. Stop with Ctrl+C. |
| `strace -e signal,eventfd bash` | Starts Bash under `strace`, showing signal-related calls and `eventfd` activity. Press Ctrl+C to generate SIGINT; type `exit` to leave the traced shell. |
| `sleep 5` | Waits for five seconds. |

### Inspect addresses and routes

| Command | What it does |
|---|---|
| `ip addr` | Lists network interfaces and their IP/MAC addresses. |
| `ifconfig` | Older tool for displaying/configuring interfaces. It may not be installed; prefer `ip addr` for inspection. |
| `ip route` | Lists the kernel's IPv4 routing table. |
| `route -n` | Older way to display routes using numeric addresses. It may not be installed; prefer `ip route`. |
| `ping 192.168.1.1` | Sends ICMP echo requests to the example address to test reachability. Use your actual gateway/device address; stop with Ctrl+C. |

### Capture ARP and TCP packets

| Command | What it does |
|---|---|
| `sudo tcpdump -i eth0 arp -v` | Captures ARP packets on interface `eth0` with verbose output. Replace `eth0` with an interface shown by `ip addr`; stop with Ctrl+C. |
| `sudo tcpdump -i lo -S 'port 8888' -v` | Captures traffic on loopback (`lo`) for port 8888; `-S` prints absolute TCP sequence numbers and `-v` adds detail. |
| `nc -l 8888` | Starts the local TCP listener used in the handshake exercise. |
| `nc 127.0.0.1 8888` | Connects to that listener over loopback. |

`tcpdump` captures traffic visible on the chosen interface. `sudo` is commonly needed to capture packets.

## Week 3 — TCP, UDP, HTTP, namespaces, veth, and bridges

### Test TCP and UDP

| Command | What it does |
|---|---|
| `sudo tcpdump -i lo 'port 9000' -S` | Captures loopback traffic on port 9000, showing absolute TCP sequence numbers. |
| `nc -l 127.0.0.1 9000` | Listens for TCP connections on loopback port 9000. |
| `nc 127.0.0.1 9000` | Connects to the TCP listener. |
| `nc -l 127.0.0.1 9001` | Listens for the TCP comparison exercise on port 9001. |
| `nc 127.0.0.1 9001` | Connects to the TCP listener on port 9001. |
| `nc -u -l 127.0.0.1 9002` | Listens for UDP datagrams on loopback port 9002. `-u` selects UDP. |
| `echo "hello" \| nc -u 127.0.0.1 9002` | Sends the text `hello` as UDP data to port 9002. |
| `sudo tcpdump 'port 9001 or port 9002' -v` | Captures packets matching either port. The quoted text is a tcpdump filter expression. |
| `echo "data" \| nc -u 127.0.0.1 9002` | Sends the text `data` to the UDP listener. |

Some netcat versions use different listener syntax. If `nc -l 127.0.0.1 PORT` fails, check `nc -h` or the package's manual page.

### Serve and request HTTP

| Command | What it does |
|---|---|
| `sudo tcpdump -i lo 'port 8080' -A` | Captures loopback traffic on port 8080 and prints payloads as ASCII where possible. |
| `python3 -m http.server 8080` | Starts Python's simple HTTP server on port 8080 in the current directory. Stop with Ctrl+C. |
| `curl http://127.0.0.1:8080/` | Requests the server's root page from the same machine. |

### Create and inspect network namespaces

The following `ip netns` and `ip link` commands **change host networking state** and generally require `sudo`.

| Command | What it does |
|---|---|
| `sudo ip netns add blue` | Creates a network namespace named `blue`. |
| `sudo ip netns add red` | Creates a namespace named `red`. |
| `ip netns list` | Lists named network namespaces. |
| `sudo ip netns exec blue ip link` | Runs `ip link` inside namespace `blue`; initially it normally shows the loopback interface. |
| `sudo ip netns exec red ip link` | Runs `ip link` inside namespace `red`. |
| `sudo ip link add veth-blue type veth peer name veth-red` | Creates a virtual Ethernet pair named `veth-blue` and `veth-red`. |
| `sudo ip link set veth-blue netns blue` | Moves one end of the pair into `blue`. |
| `sudo ip link set veth-red netns red` | Moves the other end into `red`. |
| `sudo ip netns exec blue ip addr add 10.0.0.1/24 dev veth-blue` | Assigns the example address to the interface inside `blue`. |
| `sudo ip netns exec red ip addr add 10.0.0.2/24 dev veth-red` | Assigns the other example address inside `red`. |
| `sudo ip netns exec blue ip link set veth-blue up` | Enables the `blue` veth interface. |
| `sudo ip netns exec red ip link set veth-red up` | Enables the `red` veth interface. |
| `sudo ip netns exec blue ping 10.0.0.2` | Tests connectivity from `blue` to the example address in `red`. Stop with Ctrl+C. |

### Create a bridge and attach namespaces

| Command | What it does |
|---|---|
| `sudo ip netns add ns1` | Creates namespace `ns1`. Repeat for `ns2` and `ns3`. |
| `sudo ip link add mybr0 type bridge` | Creates a Linux bridge named `mybr0` (a virtual switch). |
| `sudo ip link set mybr0 up` | Enables the bridge. |
| `sudo ip addr add 10.1.0.1/24 dev mybr0` | Assigns the example bridge address. |
| `sudo ip link add veth1-ns type veth peer name veth1-br` | Creates a veth pair for namespace 1 and the bridge. Use corresponding `veth2-*` and `veth3-*` names for the other namespaces. |
| `sudo ip link set veth1-ns netns ns1` | Moves the namespace end into `ns1`. |
| `sudo ip link set veth1-br master mybr0 up` | Attaches the host-side veth to bridge `mybr0` and enables it. |
| `sudo ip netns exec ns1 ip addr add 10.1.0.2/24 dev veth1-ns` | Assigns namespace 1 its example address. |
| `sudo ip netns exec ns1 ip link set veth1-ns up` | Enables namespace 1's veth. |
| `sudo ip netns exec ns1 ping 10.1.0.3` | Tests communication from `ns1` to `ns2`. |
| `sudo ip netns exec ns2 ping 10.1.0.4` | Tests communication from `ns2` to `ns3`. |
| `sudo apt-get install bridge-utils` | Installs the package that provides `brctl` on Debian/Ubuntu. **Changes installed packages.** |
| `brctl show` | Displays bridges and their attached interfaces. |
| `brctl showmacs mybr0` | Displays the bridge's learned MAC-address table. |

The lab repeats the veth, move, address, and link-up commands for `ns2` and `ns3`, using the corresponding names and addresses (`10.1.0.3/24`, `10.1.0.4/24`). Follow the command pattern above.

### Clean up the Week 3 network lab

These commands remove the lab's namespaces and bridge. Run them only after the lab, and only if those names belong to this exercise.

```bash
sudo ip netns delete blue
sudo ip netns delete red
sudo ip netns delete ns1
sudo ip netns delete ns2
sudo ip netns delete ns3
sudo ip link delete mybr0
```

> The Week 3 module shows `sudo ip netns delete blue red ns1 ns2 ns3` as one command. `ip netns delete` takes one namespace name, so delete each namespace with a separate command as shown.

## Week 4 — Docker, connection tracking, and eBPF tools

### Docker networking commands

| Command | What it does |
|---|---|
| `docker run -d --name web -p 8080:80 nginx` | Starts an Nginx container in the background, names it `web`, and maps host port 8080 to container port 80. **Creates a container and changes Docker networking.** |
| `docker inspect web \| grep '"IPAddress"'` | Prints container details and filters for the IP-address field. The output format may differ by Docker version/network. |
| `brctl show` | Displays Linux bridges, including Docker's bridge when the default bridge network is in use. |
| `sudo conntrack -L` | Lists connection-tracking entries. May require the `conntrack` tools package and elevated privileges. |
| `watch -n 1 'sudo conntrack -L'` | Repeats the connection listing every second. Stop with Ctrl+C. |
| `docker exec web curl http://8.8.8.8` | Runs `curl` inside the running `web` container. This lab's URL is an example; a network response is not guaranteed. |
| `docker stop web` | Stops the container named `web`. **Changes container state.** |
| `docker rm web` | Removes the stopped `web` container. **Deletes the container**, but not a separately stored image. |

### Inspect loaded eBPF programs

| Command | What it does |
|---|---|
| `bpftool prog list` | Lists eBPF programs currently loaded in the kernel. Results depend on permissions and programs loaded on the system. |
| `sudo apt-get install linux-tools-generic` | Installs Linux tools on Debian/Ubuntu systems. The package containing `bpftool` can vary by distribution/kernel. **Changes installed packages.** |

### Create and compile an eBPF source file

The module uses these setup commands:

| Command | What it does |
|---|---|
| `mkdir -p ~/ebpf-work` | Creates the `ebpf-work` directory in your home folder; `-p` also creates missing parent directories and does not complain if it exists. **Creates a directory.** |
| `cd ~/ebpf-work` | Changes the current shell's directory. |
| `cat > hello.bpf.c << 'EOF'` | Starts writing the following here-document to `hello.bpf.c`. **Creates or overwrites a file.** |
| `sudo apt-get install clang llvm` | Installs Clang and LLVM on Debian/Ubuntu systems. **Changes installed packages.** |
| `clang -O2 -target bpf -c hello.bpf.c -o hello.bpf.o` | Compiles the C source to an eBPF object file. `-O2` optimizes; `-target bpf` selects the eBPF target; `-c` compiles without linking; `-o` names the output. |
| `llvm-objdump -d hello.bpf.o` | Disassembles the object file and displays its instructions. |
| `cat > maps.bpf.c << 'EOF'` | Writes the second example source file. **Creates or overwrites a file.** |

Compiling produces an object file; it does **not** by itself load or attach the program to the kernel. The source also depends on Linux and libbpf headers, which may require additional development packages not listed in these commands.

## Installing tools referenced in Weeks 1–4

Package names and availability vary by Linux distribution. These examples use Debian/Ubuntu `apt-get`; installing software changes your system.

```bash
sudo apt-get install bridge-utils
sudo apt-get install linux-tools-generic
sudo apt-get install clang llvm
```

The modules also mention `strace`, `tcpdump`, `netcat` (`nc`), `conntrack`, `iproute2`, `procps`, `iputils-ping`, and `sysstat` (for `pidstat`). If a command is missing, search your distribution's package manager for the relevant tool instead of assuming the package name is universal.

## Command corrections and cautions

- Use `ps --forest` (or `ps -ef --forest`), not `ps forest`.
- Use `exec 3<&-` to close input descriptor 3 in Bash.
- Delete network namespaces one at a time with `ip netns delete NAME`.
- For packet capture, use an interface that exists on your Linux machine (`ip addr` lists them); `eth0` is only an example.
- The namespace and bridge labs use `sudo` to alter networking. Run them in a disposable Linux environment and clean them up afterward.
- The lab's `killall yes` stops every process named `yes`; if you want to stop only the background job you started, use the job control ID shown by the shell (for example, `kill %1`) instead.

## Further help

Use the Linux manual pages to see options available on your system:

```bash
man ps
man ip
man ip-netns
man ss
man tcpdump
man strace
```

Press `q` to exit a manual page. For a short option summary, many commands support `--help` (for example, `ip --help` or `clang --help`).
