# Kubernetes Security Study Guide — Week 1

**Audience:** Kubernetes beginner  
**Time:** 60 minutes per day for 7 days  
**Long-term goal:** CKA → CKS  
**Week 1 goal:** Understand the basic architecture and become comfortable inspecting a Linux environment.  
**Prepared:** October 19, 2026

## How this fits your schedule

Your plan gives Month 1 a Linux foundation focus and also includes a seven-day introduction to Kubernetes, Linux, networking, containers, and YAML. This guide follows that seven-day introduction. Days 4–6 are previews; you will revisit these subjects in more depth later in Month 1.

You do not need a Kubernetes cluster this week. The hands-on work uses Linux and, on Day 5, Docker. Read the explanations, run the exercises, and explain the results in your own words. Reference answers appear near the end.

| Day | Topic | Evidence of completion |
|---|---|---|
| 1 | Why Kubernetes exists and its components | Explain how a desired application becomes a running workload |
| 2 | Files, permissions, and editing | Create a script and a private practice file |
| 3 | Processes, services, and logs | Inspect a process and locate service logs |
| 4 | IP addresses, ports, DNS, HTTP | Start a local server and diagnose connectivity |
| 5 | Container fundamentals | Run, inspect, stop, and remove a web container |
| 6 | YAML fundamentals | Read and correct a small Kubernetes manifest |
| 7 | Review and practical challenge | Repeat core tasks without a walkthrough |

## Before you begin

### Choose one terminal environment

Use **Ubuntu or Debian in WSL2**, or an Ubuntu/Debian Linux VM. Run the Bash commands below inside that Linux environment, not in PowerShell. Work under your Linux home directory so file permissions behave predictably.

Check your environment:

```bash
cat /etc/os-release
whoami
pwd
ps -p 1 -o comm=
```

The last command reports the name of process 1. If it is `systemd`, the service exercises can run as written. If it is not, use the alternative on Day 3. WSL supports systemd, but whether it is enabled depends on the distribution and configuration. [S3]

### Prepare your workspace

```bash
mkdir -p ~/k8s-study/week01
cd ~/k8s-study/week01
```

For a personal Ubuntu/Debian lab, install missing tools:

```bash
sudo apt-get update
sudo apt-get install -y nano curl iproute2 python3 python3-yaml
```

These commands install an editor, HTTP client, networking utilities, Python, and a YAML parser. If the tools are already installed, skip installation. Initial setup may take a separate session; keep the daily lesson to one hour.

Day 5 requires a working Docker installation. If using Windows, install Docker Desktop using its official instructions, select Linux containers, and enable integration for your WSL distribution. On a Linux VM, use the Docker Engine instructions for your distribution. See [S6] and [S7]. Do not install both approaches just for this guide.

### Daily rhythm

- **10 minutes:** Recall yesterday’s lesson without notes.
- **15 minutes:** Read today’s explanation.
- **30 minutes:** Complete the lab or written exercise.
- **5 minutes:** Record one thing learned, one failure, and its explanation.

---

## Day 1 — What Kubernetes does

### Learning objectives

- Distinguish a container image, a container, a Pod, and a node.
- Describe the control plane and worker nodes.
- Understand desired state and reconciliation.

### Lesson

Imagine an API packaged as a container. Starting one copy is straightforward. Running several copies across machines raises more questions: where should they run, what happens when one fails, and how do you update them?

Kubernetes manages containerized workloads using a declared desired state. For example, you ask for three application replicas. Controllers repeatedly compare that intention with the observed state and act to reduce differences. This ongoing process is called **reconciliation**.

Kubernetes cannot automatically repair every application problem. A repeatedly crashing application may need its configuration or code fixed. An unavailable machine can only be replaced by workloads elsewhere if resources and other requirements permit it.

| Term | Beginner explanation |
|---|---|
| Image | Packaged application files and runtime dependencies |
| Container | A running instance created from an image |
| Pod | Kubernetes workload unit containing one or more closely related containers |
| Node | A machine that can run Pods |
| Cluster | A Kubernetes system with a control plane and nodes |
| Deployment | A resource commonly used to manage replicated, replaceable application Pods |
| Service | A resource providing a stable way to reach selected workloads |

### Core components

| Component | Main responsibility |
|---|---|
| API server | Receives Kubernetes API requests |
| etcd | Stores cluster state |
| Scheduler | Selects a suitable node for an unassigned Pod |
| Controller manager | Runs controllers that reconcile desired and observed state |
| kubelet | Node agent that works to keep assigned Pods running |
| Container runtime | Runs containers; examples include containerd and CRI-O |

The first four are control-plane components. The kubelet and runtime operate on nodes. Small development clusters may combine roles on one machine. Docker is useful for learning containers, but Docker Engine is not required on every Kubernetes node. [S1]

### Exercise — no installation required

Create `day01-notes.md` using a text editor. Write answers to these prompts:

1. Your API needs three replicas. What desired state would you declare?
2. Which component chooses a node for a new Pod?
3. Which component runs on the node and helps keep that Pod running?
4. If you delete a Pod managed by a Deployment, why might another appear?
5. Does an image become a different image every time you start a container?

Then explain the journey from a requested Deployment to running containers in five sentences. You only need the high-level sequence today.

**Security connection:** API access and access to stored cluster state are powerful privileges. Later you will learn how to restrict them.

**Done when:** You can explain Pod versus node and desired versus observed state without reading the table.

---

## Day 2 — Linux files and permissions

### Lesson

Linux organizes files in a directory tree beginning at `/`. Your home directory is commonly `/home/yourname`; `~` is a shell shortcut for your home directory.

| Path | Typical purpose |
|---|---|
| `/etc` | System configuration |
| `/var/log` | Many system and application log files |
| `/tmp` | Temporary files |
| `/home` | Regular users’ home directories |

Permissions are recorded for the **owner**, **group**, and **others**. For regular files, `r` allows reading, `w` allows writing, and `x` allows execution. For directories, these letters have different meanings: listing names, modifying entries, and traversing the directory respectively. Directory permissions also affect file access.

Common numeric values are `r=4`, `w=2`, and `x=1`. Therefore `600` gives the owner read/write access and gives the group and others no access; `700` also gives the owner execute permission.

### Lab

```bash
cd ~/k8s-study/week01
mkdir -p day02
cd day02
printf 'First Linux study note\n' > notes.txt
pwd
ls -l
cat notes.txt
cp notes.txt notes-backup.txt
mv notes-backup.txt notes-copy.txt
```

`>` writes output to a file, replacing its previous contents. `>>` appends. Practice appending:

```bash
printf 'Permissions matter for configuration files.\n' >> notes.txt
cat notes.txt
```

Edit the file:

```bash
nano notes.txt
```

Add a sentence. In Nano, press **Ctrl+O**, **Enter** to save, then **Ctrl+X** to exit.

Create a private practice file using dummy data:

```bash
printf 'training-value-only\n' > private.txt
chmod 600 private.txt
ls -l private.txt
```

Expected permission prefix: `-rw-------`. Your username, timestamp, and file size will differ. This does not encrypt the file, and privileged users may still access it.

Create a small script:

```bash
cat > hello.sh <<'EOF'
#!/bin/sh
echo "Hello from my Kubernetes study lab"
EOF
chmod 700 hello.sh
./hello.sh
```

`#!/bin/sh` selects an interpreter. `./hello.sh` runs the script in your current directory. The script should print the greeting.

### Check yourself

1. What is the difference between `>` and `>>`?
2. What does `chmod 600 private.txt` allow?
3. Why should making a sensitive file writable by everyone not be your first fix for a permission error?

**Security connection:** Credentials and private keys should have restrictive access. Learn to inspect ownership and permissions before changing them.

**Done when:** You can create, copy, rename, edit, and inspect a file and explain `600`.

---

## Day 3 — Processes, services, and logs

### Lesson

A **process** is a running program with a process ID, or PID. A **service** is a managed background workload. On many Linux systems, systemd manages services.

`systemctl` inspects and controls systemd units. `journalctl` reads the journal. Starting a service now and enabling it for future startup are different actions. You do not need to enable anything for this lab. [S4, S5]

### Lab A — inspect a process

```bash
cd ~/k8s-study/week01
sleep 300 &
study_pid=$!
printf 'Practice process PID: %s\n' "$study_pid"
ps -p "$study_pid" -o pid,ppid,comm,args
kill "$study_pid"
```

`&` starts the command in the background. `$!` gives the most recent background process PID. `kill` normally sends a termination signal; it does not always mean forcing immediate termination. A shell job notification such as `Terminated` is expected here.

### Lab B — systemd service, if available

First check:

```bash
ps -p 1 -o comm=
```

If it reports `systemd`, create a temporary training service:

```bash
sudo systemd-run --unit=k8s-week1-demo /bin/sh -c 'echo "Week 1 training service started"; sleep 300'
systemctl status k8s-week1-demo --no-pager
sudo journalctl -u k8s-week1-demo -n 20 --no-pager
sudo systemctl stop k8s-week1-demo
```

This transient service does not install a permanent unit file. Inspect it before five minutes elapse. While running, expect `active (running)`; the journal should include the training message. A unit may disappear after it stops. If you repeat the exercise immediately and the name is still in use, use a new training unit name consistently.

Useful read-only inspection commands:

```bash
systemctl list-units --type=service --state=running --no-pager
sudo journalctl -b -n 20 --no-pager
```

### Alternative when systemd is unavailable

Complete Lab A and practice file-based logs:

```bash
cd ~/k8s-study/week01
printf 'INFO training application started\nERROR example configuration missing\n' > training.log
tail -n 2 training.log
grep 'ERROR' training.log
```

Read the WSL systemd guide [S3]. You can enable it later or use a systemd-enabled Linux VM; the alternative does not replace future service practice. Do not change WSL configuration merely to finish today’s hour.

### Check yourself

1. What does a PID identify?
2. Which command shows service status? Which reads journal entries?
3. Does `systemctl enable` necessarily start a service immediately?

**Security connection:** Logs are evidence. Record the actual error before changing settings.

**Done when:** You can inspect and stop your practice process and explain where service logs are found.

---

## Day 4 — Networking: address, port, DNS, HTTP

### Lesson

- **IP address:** Identifies a network interface/addressable endpoint in a network context.
- **Port:** Helps identify a transport endpoint, such as a TCP listener.
- **DNS:** Resolves names to records such as IP addresses.
- **HTTP:** An application protocol for requests and responses.
- **TLS:** Provides an encrypted, authenticated channel when certificates are correctly validated; HTTPS uses TLS.

`127.0.0.1` is a loopback address. It refers to the local network environment. A container’s loopback usually refers to that container, not its host. `0.0.0.0` as a listening address means all local IPv4 interfaces; it is not the address you normally enter as a remote destination.

### Lab — two terminals in the same Linux environment

In **Terminal A**:

```bash
mkdir -p ~/k8s-study/week01/day04
cd ~/k8s-study/week01/day04
printf 'Week 1 networking works\n' > index.html
python3 -m http.server 8080 --bind 127.0.0.1
```

Leave it running. `python3 -m` runs a Python module as a program. This starts a small HTTP server on loopback, port 8080.

In **Terminal B**:

```bash
curl http://127.0.0.1:8080/
curl -I http://127.0.0.1:8080/
ss -ltn 'sport = :8080'
```

Expected results:

- The first command prints `Week 1 networking works`.
- The second returns HTTP headers, normally including `200 OK`.
- `ss` shows a listening TCP socket on `127.0.0.1:8080`.

In `ss -ltn`, `-l` means listening, `-t` TCP, and `-n` numeric addresses/ports. Filtering by port is optional. To use a state filter, the accepted state name is `listening`, not `listen`:

```bash
ss -tn state listening 'sport = :8080'
```

Inspect name resolution and HTTPS:

```bash
getent ahosts kubernetes.io
curl -I --max-time 15 https://kubernetes.io/
```

DNS results and HTTP status may vary; a redirect is not automatically a failure. These two commands require external connectivity. The local exercise does not.

Now press **Ctrl+C** in Terminal A. Repeat in Terminal B:

```bash
curl --max-time 3 http://127.0.0.1:8080/
ss -ltn 'sport = :8080'
```

Normally the connection is refused and the listener disappears. If a listener remains, inspect which process owns it; another server may be using that port.

### Check yourself

1. What is the difference between the address and port in `127.0.0.1:8080`?
2. Is an HTTP `404` the same as a TCP connection refusal?
3. Why does a local HTTP test not prove DNS or TLS is working?

**Security connection:** Bind a practice server only where it needs to be reachable. More exposure is not a solution to every connectivity problem.

**Done when:** You can distinguish a listening-port problem, a DNS problem, and an HTTP response.

---

## Day 5 — Run and inspect a container

### Lesson

An image packages application files and dependencies. A container runs processes created from that image with isolation mechanisms. Linux containers share the kernel of their Linux host; Docker Desktop supplies a Linux environment for Linux containers.

Starting a container does not automatically make its web port reachable through your host. Publishing a port creates a mapping. Here, host port `8080` maps to container port `80`. Binding the host side to `127.0.0.1` limits it to loopback rather than all host interfaces. [S2]

### Prerequisite check

```bash
docker version
```

You need both client and server information. If the daemon cannot be reached, start Docker Desktop or check your Linux Docker installation before continuing. On WSL, check the selected distribution’s integration in Docker Desktop. If installation consumes the session, finish this lab on the review day.

### Lab

Make sure the Day 4 Python server is stopped, then run:

```bash
docker run -d --name week1-web -p 127.0.0.1:8080:80 nginx:stable-alpine
docker ps
curl http://127.0.0.1:8080/
docker logs --tail 20 week1-web
docker port week1-web
docker inspect --format '{{.State.Status}}' week1-web
```

The first run downloads the image if necessary and needs internet access. `stable-alpine` is a moving learning tag; later you will learn immutable image digests and supply-chain verification. Its name alone does not prove it is secure.

| Command part | Meaning |
|---|---|
| `docker run` | Create and start a container |
| `-d` | Run detached from the terminal |
| `--name week1-web` | Assign a recognizable name |
| `-p 127.0.0.1:8080:80` | Map host loopback port 8080 to container port 80 |
| `nginx:stable-alpine` | Image name and tag |

Expect an NGINX HTML page, a `running` state, and a port mapping. Logs vary; make the HTTP request before checking access logs.

Stop and inspect:

```bash
docker stop week1-web
docker ps
docker ps -a --filter name=week1-web
curl --max-time 3 http://127.0.0.1:8080/
```

The container should disappear from the running list but remain in `docker ps -a`. The HTTP request should fail if nothing else is listening on that port.

Restart, verify, then remove only this practice container:

```bash
docker start week1-web
curl http://127.0.0.1:8080/
docker stop week1-web
docker rm week1-web
```

### Troubleshooting

| Symptom | First thing to inspect |
|---|---|
| Cannot connect to Docker daemon | Docker startup, selected context, WSL integration, or Linux socket permissions |
| Port already allocated | Day 4 server or another process using port 8080 |
| Container name already in use | `docker ps -a --filter name=week1-web`; reuse or remove your old practice container |
| Image download fails | Internet, DNS, registry access, or proxy settings |
| Container exits immediately | `docker logs week1-web` and `docker inspect week1-web` |

Do not make the Docker socket world-writable to bypass an access problem. Docker access is powerful; use the official installation guidance for your environment.

### Check yourself

1. Which number is the host port in `127.0.0.1:8080:80`?
2. Does stopping a container delete it? Does removing it delete its image?
3. Is the runtime on a Kubernetes node necessarily Docker Engine?

**Done when:** You can run, inspect, stop, restart, and remove this practice container.

---

## Day 6 — YAML and your first manifest

### Lesson

YAML represents structured data. Kubernetes manifests often use YAML to describe API objects.

- A **mapping** contains key/value pairs: `name: training-web`.
- A **sequence** is a list, commonly written with `-`.
- Indentation expresses nesting. Use spaces, not tabs, for indentation.
- Kubernetes field names are case-sensitive.
- Well-formed YAML is not necessarily a valid Kubernetes object.

### Lab — create a manifest without applying it

```bash
cd ~/k8s-study/week01
cat > pod.yaml <<'EOF'
apiVersion: v1
kind: Pod
metadata:
  name: training-web
  labels:
    app: training
spec:
  containers:
    - name: web
      image: nginx:stable-alpine
      ports:
        - containerPort: 80
EOF
cat pod.yaml
```

| Field | Meaning |
|---|---|
| `apiVersion` | API group/version used for this object |
| `kind` | Resource type |
| `metadata.name` | Object name |
| `metadata.labels` | Labels for identifying and selecting objects |
| `spec` | Desired configuration |
| `spec.containers` | List of container specifications |
| `containerPort` | Declares a container port; does not itself publish it or create a Service |

Parse it using the package installed in preparation:

```bash
python3 - <<'PY'
from pathlib import Path
import yaml

data = yaml.safe_load(Path('pod.yaml').read_text())
print('Kind:', data['kind'])
print('Name:', data['metadata']['name'])
print('Image:', data['spec']['containers'][0]['image'])
PY
```

Expected output:

```text
Kind: Pod
Name: training-web
Image: nginx:stable-alpine
```

This verifies that the sample parses and selected fields can be read. It does **not** validate the full Kubernetes schema, admission policies, or whether the image can run. No cluster is required and you are not deploying the Pod today.

### Repair exercise

Explain the problem in each fragment before looking at the answers:

**A — incorrect indentation**

```yaml
metadata:
  name: training-web
    labels:
      app: training
```

**B — valid YAML, wrong Kubernetes field name**

```yaml
apiVersion: v1
Kind: Pod
```

**C — wrong data structure for containers**

```yaml
spec:
  containers:
    name: web
    image: nginx:stable-alpine
```

Finally, edit `pod.yaml`: change the Pod name to `week1-web`, the label value to `week1`, and the container name to `frontend`. Parse it again and inspect the results.

**Security connection:** A manifest is a request, not proof of a safe configuration. Later you will add security settings and admission checks.

**Done when:** You can identify a mapping, a sequence, and an indentation error.

---

## Day 7 — Review and practical challenge

Spend **10 minutes** recalling concepts, **35 minutes** completing the challenge, **10 minutes** checking answers, and **5 minutes** recording remaining gaps.

### Challenge — attempt without earlier command blocks

1. Explain image, container, Pod, node, and cluster in your own words.
2. Create `~/k8s-study/week01/review` and a text file inside it.
3. Make that file readable/writable only by its owner. Verify the permissions.
4. Start a background `sleep` process, identify its PID, inspect it, and stop it.
5. Serve a small page on loopback port **8081**, fetch it, and inspect the listener. Stop the server when finished.
6. Explain which tool you would use to investigate a failing systemd service.
7. Write a Pod manifest with a name, label, and one container. Explain which field is a list.
8. If Docker is ready, repeat the Day 5 lifecycle using host port **8082** and container name `week1-review`. Remove only that practice container afterward.

### Readiness checklist

- [ ] I can explain why Kubernetes uses desired state.
- [ ] I can distinguish an image, container, Pod, and node.
- [ ] I can navigate, edit, and inspect Linux files.
- [ ] I can explain owner/group/other permissions and `600`.
- [ ] I can inspect and stop my practice process.
- [ ] I can distinguish service status from service logs.
- [ ] I can find a local TCP listener and test it with `curl`.
- [ ] I can explain host versus container ports.
- [ ] I can read a basic YAML manifest and recognize its list.

If several items still require copying commands without understanding them, spend two or three extra sessions repeating those exercises. You do not need memorized command syntax; you should know what you are trying to inspect and why.

---

## Reference answers

### Day 1

1. A Deployment with a desired replica count of three is a common approach for a replaceable API workload.
2. The scheduler selects a suitable node for an unassigned Pod.
3. The kubelet works with the runtime on that node.
4. The Deployment and its ReplicaSet drive replacement to restore the desired count. A standalone Pod does not gain that behavior merely by existing.
5. No. Multiple containers can be created from the same image, each with its own runtime state.

High-level journey: a client submits a Deployment to the API server; controllers create the corresponding workload objects; the scheduler assigns Pods to nodes; kubelets work with runtimes to start containers; controllers continue reconciling state. These activities are asynchronous rather than one synchronous program call.

### Day 2

1. `>` replaces file content; `>>` appends.
2. The owner can read/write; group and others have no permission bits set. This is not encryption.
3. It grants broader access than necessary and may hide an ownership or configuration issue.

### Day 3

1. A PID identifies a process within its PID namespace.
2. `systemctl status UNIT` shows status; `journalctl -u UNIT` reads associated journal entries.
3. No. Enabling configures startup behavior; starting activates now. `enable --now` requests both.

### Day 4

1. `127.0.0.1` is the address; `8080` is the port.
2. No. A `404` means an HTTP server responded that the requested resource was not found. Refusal normally means the connection was rejected before an HTTP response.
3. A numeric loopback address bypasses DNS, and HTTP does not test a TLS handshake or certificate validation.

### Day 5

1. `8080` is the host port; `80` is the container port.
2. Stopping leaves the container available for restart. Removing the container does not remove the image.
3. No. Kubernetes nodes commonly use CRI-compatible runtimes such as containerd or CRI-O.

### Day 6

- **A:** `labels` must align with `name` under `metadata`.
- **B:** Kubernetes expects lowercase `kind`.
- **C:** `containers` must be a list, such as `- name: web`, with `image` aligned under that item.

Corrected fragments:

```yaml
metadata:
  name: training-web
  labels:
    app: training
```

```yaml
apiVersion: v1
kind: Pod
```

```yaml
spec:
  containers:
    - name: web
      image: nginx:stable-alpine
```

## Troubleshooting quick reference

| Problem | Next step |
|---|---|
| Command not found | Check spelling and whether the relevant package is installed |
| `systemctl` reports systemd is not PID 1 | Use Day 3’s alternative and review WSL systemd setup |
| Journal has no entries for your training unit | Run the temporary service, confirm its exact name, then inspect promptly |
| Permission bits behave unexpectedly | Work under the Linux home directory rather than a Windows-mounted path |
| `Address already in use` | Stop your previous practice listener or select an unused port |
| `curl` cannot resolve a hostname | Inspect DNS and network configuration; test local connectivity separately |
| HTTPS certificate validation fails | Inspect time, trust configuration, and any proxy; do not make disabling validation your routine fix |
| `ModuleNotFoundError: yaml` | Install `python3-yaml` in the Ubuntu/Debian environment running `python3`; if inside a virtual environment, use its own package installation |

## Study record

```text
Date:
Day/topic:
What I can now explain:
Commands I practiced:
Observed output or error:
How I investigated:
What fixed it:
How I verified the result:
What I will repeat tomorrow:
```

## Official references and optional reading

The lessons above are sufficient for the week. Use these references for clarification rather than reading every page in full.

- **[S1]** [Kubernetes components](https://kubernetes.io/docs/concepts/overview/components/) — Day 1 architecture reference.
- **[S2]** [Docker: publishing and exposing ports](https://docs.docker.com/get-started/docker-concepts/running-containers/publishing-ports/) — Day 5 networking reference.
- **[S3]** [Microsoft: systemd in WSL](https://learn.microsoft.com/en-us/windows/wsl/systemd) — Day 3 environment support.
- **[S4]** [systemctl manual](https://www.freedesktop.org/software/systemd/man/latest/systemctl.html) — service inspection and control.
- **[S5]** [journalctl manual](https://www.freedesktop.org/software/systemd/man/latest/journalctl.html) — journal filtering.
- **[S6]** [Install Docker Desktop on Windows](https://docs.docker.com/desktop/setup/install/windows-install/) — optional setup before Day 5.
- **[S7]** [Install Docker Engine on Ubuntu](https://docs.docker.com/engine/install/ubuntu/) or [Debian](https://docs.docker.com/engine/install/debian/) — Linux VM alternative.
- [GNU Coreutils manual](https://www.gnu.org/software/coreutils/manual/coreutils.html) — file and permission commands.
- [Kubernetes object management](https://kubernetes.io/docs/concepts/overview/working-with-objects/) — optional Day 6 follow-up.

**Next:** Continue Month 1 with deeper Linux and networking practice. Cluster installation and `kubectl` practice come later in the month.
