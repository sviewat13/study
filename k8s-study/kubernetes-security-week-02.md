# Kubernetes Security Study Guide — Week 2

**Audience:** Kubernetes beginner  
**Time:** 60 minutes a day for 7 days  
**Long-term goal:** CKA → CKS  
**Week 2 goal:** Understand basic IP addressing, routing, TCP ports, DNS, HTTP, and TLS, and investigate connectivity with `ip`, `ss`, and `curl`.  
**Prepared:** October 19, 2026

## How this fits your schedule

Month 1 of your study plan builds the Linux and networking foundation needed for later container and Kubernetes work. Week 1 introduced these topics; this guide gives you more practice diagnosing them. You do not need Docker or a Kubernetes cluster this week.

| Day | Topic | Evidence of completion |
|---|---|---|
| 1 | Network interfaces, IP addresses, and routes | Identify an address and the default route in your Linux environment |
| 2 | TCP ports and listening sockets | Find a local TCP listener and explain its address and port |
| 3 | DNS and name resolution | Resolve a name and distinguish DNS lookup from connectivity |
| 4 | HTTP requests, responses, and status codes | Use `curl` to inspect a response and explain its status |
| 5 | HTTPS and TLS basics | Inspect an HTTPS connection without bypassing certificate checks |
| 6 | A repeatable connectivity troubleshooting method | Diagnose a local web-server problem layer by layer |
| 7 | Review and practical challenge | Repeat the key checks without following the command blocks |

## Before you begin

### Choose a terminal environment

Use the same Ubuntu or Debian environment from Week 1: WSL2 or a Linux VM. Run these Bash commands inside Linux, not in Windows PowerShell. Network details differ between Linux, WSL, VMs, VPNs, and managed networks; your output will not necessarily match examples.

### Prepare your workspace and tools

```bash
mkdir -p ~/k8s-study/week02
cd ~/k8s-study/week02
command -v ip ss curl getent
```

If a command is missing on Ubuntu or Debian, install only the package that provides it:

```bash
sudo apt-get update
sudo apt-get install -y iproute2 curl libc-bin
```

`ip` and `ss` are in `iproute2`; `getent` is normally available through the system C library tools. Do not install anything if the commands already work.

### Daily rhythm

- **10 minutes:** Recall yesterday’s topic without notes.
- **15 minutes:** Read today’s explanation.
- **30 minutes:** Run the lab and write down what you observe.
- **5 minutes:** Answer the check-yourself questions.

Commands that contact external sites require internet access. If a network, proxy, or DNS policy blocks them, record the error and continue with the local labs; do not change network or certificate settings just to force a result.

---

## Day 1 — Network interfaces, IP addresses, and routes

### Learning objectives

- Identify the network interfaces and IP addresses visible to Linux.
- Explain what a route does.
- Recognize the default route without changing network configuration.

### Lesson

A **network interface** is a connection point through which a machine sends or receives network traffic. It may be physical, virtual, or loopback. An **IP address** identifies an endpoint in an IP network. An address alone does not tell you whether a remote application is listening or reachable.

A **route** tells the system where to send packets for a destination. A default route is used when no more specific route matches. The route table and interface addresses are observations of the current environment; do not edit them for this exercise.

`127.0.0.1` is an IPv4 loopback address: traffic sent there stays within the local network environment. `::1` is the IPv6 loopback address. In a container, `127.0.0.1` refers to that container’s own network environment, not automatically to its host.

### Lab — inspect addresses and routes

```bash
ip -br addr
ip route
```

Look for:

- An interface named `lo`, which is the loopback interface.
- One or more non-loopback interfaces, which may have names such as `eth0`, `ens...`, or `wlan...`.
- An IPv4 address ending in `/number` or an IPv6 address ending in `/number`. The suffix is the prefix length, which describes the network portion of the address.
- A route beginning with `default`, if one is configured.

Optional: display the IPv6 route table too:

```bash
ip -6 route
```

Do not assume a particular interface name or address. WSL, VPNs, and VMs can add virtual interfaces and routes.

### Check yourself

1. What is the difference between an IP address and a route?
2. What does `127.0.0.1` refer to?
3. Does seeing an IP address prove that a web server is listening?

**Done when:** You can point out the loopback interface, one other interface if present, and the default route if configured.

---

## Day 2 — TCP ports and listening sockets

### Lesson

TCP provides a connection-oriented way for applications to exchange data. A **port** identifies an application endpoint within a host. A server commonly opens a **listening socket** on a port so clients can attempt to connect.

The port number alone is not enough to describe a listener: the address it binds to matters too. A service bound to `127.0.0.1` is reachable through loopback in that network environment; a listener bound to `0.0.0.0` accepts IPv4 connections addressed to any local IPv4 interface, subject to firewall and network configuration. `0.0.0.0` is a bind address, not a destination to browse to.

`ss` displays socket information. In `ss -ltn`, `-l` selects listening sockets, `-t` selects TCP, and `-n` keeps addresses and ports numeric. In a filter such as `sport = :8080`, `sport` means source port; for a listening socket, it is the local port.

### Lab — inspect listeners before starting a server

```bash
ss -ltn
ss -ltn 'sport = :8080'
```

If nothing is listening on port 8080, the filtered command may show only its header or no socket rows. That is normal. If a listener is present, inspect the local address and port shown in the output.

You may also inspect TCP connections with:

```bash
ss -tn
```

This displays TCP sockets with numeric addresses and ports; it is not limited to listeners.

### Check yourself

1. What does a listening socket indicate?
2. In `127.0.0.1:8080:80`, which port is on the host and which is inside the container?
3. Does a listening socket guarantee that a remote client can reach it?

**Done when:** You can use `ss -ltn` to look for a listener and explain why its bind address matters.

---

## Day 3 — DNS and name resolution

### Lesson

**DNS** is a distributed naming system. Applications use DNS to look up records associated with names, including addresses. A successful name lookup does not prove that the destination is reachable, that a port is open, or that an application will return a useful response.

The `getent` command looks up names using the system’s configured name-service mechanisms. This makes it a useful first check for the same general resolver path applications use. `getent hosts` may return IPv4, IPv6, or both, depending on the system and available records.

### Lab — compare a name lookup with an IP-literal test

```bash
getent hosts example.com
getent ahosts example.com
```

The returned addresses can vary. If the lookup fails, record the exact error. Possible causes include unavailable internet access, DNS configuration, a VPN, or a proxy/network policy. Do not edit `/etc/resolv.conf` as a troubleshooting shortcut.

Now test an HTTP request to the name:

```bash
curl -I --max-time 10 https://example.com/
```

The request involves more than DNS: it also needs a network path, a TCP connection, a TLS handshake, and an HTTP response. A failure does not by itself identify which step failed.

Compare with a local numeric address:

```bash
curl -I --max-time 3 http://127.0.0.1:8080/
```

If you have not started a local server, a connection failure is expected. This uses a numeric address, so it does not need DNS.

### Optional resolver inspection

On systems using `systemd-resolved`, this may show resolver configuration:

```bash
resolvectl status
```

The command may not exist or the system may use a different resolver setup. That is not a reason to reconfigure the machine.

### Check yourself

1. What question does `getent hosts example.com` answer?
2. If a name resolves, does that prove port 443 is reachable?
3. Why can a request to `127.0.0.1` work even when DNS is unavailable?

**Done when:** You can describe the difference between name resolution and a connection test.

---

## Day 4 — HTTP requests, responses, and status codes

### Lesson

HTTP is an application protocol in which a client sends a request and a server returns a response. A response includes a **status code** and may include headers and a body.

Common status-code groups:

| Range | General meaning |
|---|---|
| `1xx` | Informational |
| `2xx` | Request succeeded |
| `3xx` | Redirection |
| `4xx` | Problem with the request or access, from the server’s perspective |
| `5xx` | Server-side failure while handling the request |

A `404` means an HTTP server responded that it could not find the requested resource. It is different from a connection refusal: refusal usually means no TCP connection was accepted at that address and port.

### Lab — start a local HTTP server

Use two terminals in the same Linux environment.

In **Terminal A**:

```bash
mkdir -p ~/k8s-study/week02/web
cd ~/k8s-study/week02/web
printf 'Week 2 HTTP lab works\n' > index.html
python3 -m http.server 8080 --bind 127.0.0.1
```

Leave the server running. It listens only on loopback port 8080. Python prints request lines in Terminal A when a client connects. Stop it at the end of the exercise with `Ctrl+C`.

In **Terminal B**:

```bash
curl --max-time 3 http://127.0.0.1:8080/
curl -I --max-time 3 http://127.0.0.1:8080/
ss -ltn 'sport = :8080'
```

Expected observations:

- The first `curl` prints `Week 2 HTTP lab works`.
- `curl -I` sends an HTTP `HEAD` request and displays response headers, commonly including a `200` status. A server can handle `HEAD` differently from `GET`.
- `ss` should show a TCP listener on `127.0.0.1:8080`.

Request a path that does not exist:

```bash
curl -i --max-time 3 http://127.0.0.1:8080/not-found
```

The server normally returns `404`. `-i` includes response headers along with the body. The response proves that the TCP connection and HTTP exchange worked, even though that particular resource was not found.

### Check yourself

1. What is the difference between `curl -I` and `curl -i`?
2. Is `404` the same as a connection refusal?
3. What does the server’s request line in Terminal A tell you?

**Done when:** You can generate both a successful response and a `404`, and explain what each tells you.

---

## Day 5 — HTTPS and TLS basics

### Lesson

HTTPS is HTTP carried over TLS. TLS helps protect data in transit and authenticate a server when the client validates its certificate and hostname. A successful HTTPS request involves name resolution (unless an IP is used directly), a network path, TCP, a TLS handshake, and HTTP.

`curl` verifies certificates by default using its configured trust store. Do not make `-k` or `--insecure` a routine fix: it disables certificate verification and can hide a genuine trust or interception problem.

### Lab — inspect an HTTPS response

```bash
curl -I --max-time 15 https://example.com/
```

If it succeeds, note the response status and a few headers. A `3xx` redirect is still an HTTP response, not automatically an error.

For connection details, use verbose mode:

```bash
curl -vI --max-time 15 https://example.com/
```

Read the output as a sequence of stages. It may show proxy use, name resolution, an attempted connection, TLS negotiation, certificate verification, and HTTP headers. Exact details depend on the installed `curl` version and environment. Avoid sharing verbose output publicly if it contains internal hostnames, proxy details, or other organization-specific information.

If certificate validation fails, record the message and investigate the system clock, trust store, proxy, or network configuration with an administrator as appropriate. Do not disable validation to declare the test successful.

### Check yourself

1. What does TLS add to an HTTP connection?
2. Why should certificate verification remain enabled?
3. If `curl` receives an HTTP status, what does that establish about the request path?

**Done when:** You can explain that HTTPS tests more layers than a plain HTTP request and can identify a certificate-validation error without bypassing it.

---

## Day 6 — Troubleshoot connectivity layer by layer

### Lesson

Troubleshooting is more reliable when you test one layer at a time and interpret the exact failure. A useful order is:

1. Is the process running?
2. Is the expected address and port listening?
3. Can a client connect to that address and port?
4. Does name resolution work, if using a hostname?
5. Does the application return the expected HTTP response?
6. For HTTPS, does TLS validation succeed?

Not every failure maps perfectly to one layer. Use command output as evidence and avoid changing several things at once.

### Lab — compare three local outcomes

With the Day 4 server still running in Terminal A, run in Terminal B:

**A. Correct address, port, and path**

```bash
curl --max-time 3 http://127.0.0.1:8080/
```

This should return the lab page.

**B. Correct listener, missing path**

```bash
curl -i --max-time 3 http://127.0.0.1:8080/missing
```

This should return an HTTP `404`. The server is reachable and handled the request; the path is missing.

**C. No listener on a different port**

```bash
curl --max-time 3 http://127.0.0.1:8081/
ss -ltn 'sport = :8081'
```

If nothing else is listening on port 8081, `curl` should report a connection failure and `ss` should show no listener there. This is different from an HTTP `404`.

Now stop the server in Terminal A with `Ctrl+C` and repeat the working request. It should fail because the server is no longer listening. Confirm with:

```bash
ss -ltn 'sport = :8080'
```

### A compact diagnosis checklist

When an HTTP request fails, collect observations before making changes:

```bash
ip -br addr
ip route
ss -ltn 'sport = :8080'
getent hosts example.com
curl -v --max-time 10 http://127.0.0.1:8080/
```

Use only the checks relevant to the failing target. For example, `getent` is not needed to test a numeric loopback address.

### Check yourself

1. What does a `404` tell you that a connection refusal does not?
2. If `ss` shows no listener on port 8080, what should you check next?
3. Why should you avoid changing DNS settings when testing `127.0.0.1`?

**Done when:** You can distinguish an application-level missing page from a failure to establish a TCP connection.

---

## Day 7 — Review and practical challenge

### Challenge — attempt without earlier command blocks

Use your Week 2 workspace. Do not copy commands from above until you have attempted each task:

1. Show the network interfaces and configured routes.
2. Create a small HTML or text file in a local web directory.
3. Start Python’s HTTP server on `127.0.0.1` and port 8080.
4. Use `ss` to verify that the intended port is listening.
5. Use `curl` to fetch the page and inspect its response headers.
6. Request a path that does not exist and record the status code.
7. Stop the server and verify that the listener is gone.
8. Resolve `example.com` and explain why this does not prove the HTTPS site is reachable.
9. Make an HTTPS request to `https://example.com/` with a timeout and certificate checks enabled.
10. Write down one example each of a DNS problem, a TCP connection problem, and an HTTP error.

### Readiness checklist

- [ ] I can distinguish an IP address, a port, a route, and a DNS name.
- [ ] I can explain loopback and why `127.0.0.1` is local to a network environment.
- [ ] I can use `ss -ltn` to inspect TCP listeners.
- [ ] I understand that `sport` in an `ss` filter means source port (the local port for a listener).
- [ ] I can use `getent hosts` to check name resolution.
- [ ] I can use `curl` to inspect a response and recognize common status-code groups.
- [ ] I can distinguish `404` from a connection refusal.
- [ ] I understand that HTTPS uses TLS and that certificate verification should remain enabled.
- [ ] I can troubleshoot from listener and connection checks toward DNS, HTTP, and TLS as applicable.

If any item is difficult, repeat that day’s lab before moving on. The goal is to interpret results, not memorize command output.

---

## Reference answers

### Day 1

1. An IP address identifies an endpoint; a route tells the system where to send traffic for a destination.
2. The local loopback endpoint in the current network environment.
3. No. It only shows an address is configured; it does not establish that a process is listening.

### Day 2

1. A listening socket is waiting for connection attempts on a local address and port.
2. `8080` is the host port; `80` is the container port. The full Docker mapping also specifies the host bind address, `127.0.0.1`.
3. No. Firewalls, routing, address binding, and other network configuration can still prevent remote access.

### Day 3

1. It asks the system resolver for address records associated with `example.com`.
2. No. Name resolution and TCP reachability are separate checks.
3. A numeric loopback address is used directly and does not require resolving a DNS name.

### Day 4

1. `-I` sends a `HEAD` request and displays response headers; `-i` includes headers in the output of the request (normally `GET` unless otherwise specified).
2. No. A `404` is an HTTP response from a server. A refusal normally occurs before an HTTP response can be received.
3. It shows what request the server received, including the requested method and path.

### Day 5

1. TLS provides an encrypted channel and supports server authentication through certificate validation.
2. Verification helps confirm the server identity and trust chain; disabling it can conceal interception or configuration errors.
3. It establishes that the client got far enough to receive an HTTP response, including the HTTP status. It does not prove the response content is what the user intended.

### Day 6

1. `404` proves that an HTTP server replied but did not find the requested resource. A refusal indicates that a TCP connection was not accepted.
2. Check whether the application is running and configured to bind to the expected address and port; inspect its logs if available.
3. A numeric loopback address does not use DNS, so changing DNS would not address a loopback connection problem.

---

## Troubleshooting quick reference

| Symptom | What it may mean | Next check |
|---|---|---|
| `ss` shows no listener | The server may not be running, may use another port, or may be bound elsewhere | Check the process and its startup output |
| `curl` reports connection refused | No process accepted a connection at that address and port, or a network device actively rejected it | Confirm the target address, port, and listener |
| `curl` times out | The connection or response did not complete before the timeout | Check the target, route, firewall/network policy, and whether the server is responding |
| `getent hosts` returns no addresses | Name resolution may have failed or the name may not resolve in this environment | Check the name and resolver/network availability; retain the exact error |
| `curl` returns `404` | An HTTP server responded but the requested path was not found | Check the URL path and application routes |
| `curl` returns a `3xx` | The server is redirecting the request | Inspect the `Location` header; redirects are not automatically failures |
| HTTPS certificate verification fails | The certificate, hostname, trust store, clock, or an intermediary may be involved | Inspect the exact error; do not use `-k` as a fix |
| Address or port output differs from examples | The environment may use different interfaces, routes, or services | Interpret your local output rather than expecting fixed values |

## Study record

```text
Date:
Day/topic:
What I can now explain:
Commands I practiced:
Observed output or error:
How I investigated:
What fixed the result:
How I verified it:
What I will repeat tomorrow:
```

## Official references and optional reading

The lessons above are sufficient for the week. Use these references to clarify a concept rather than reading every page in full.

- [ip manual](https://man7.org/linux/man-pages/man8/ip.8.html) — address and route inspection.
- [ss manual](https://man7.org/linux/man-pages/man8/ss.8.html) — socket inspection and filters.
- [curl man page](https://curl.se/docs/manpage.html) — request options, timeouts, headers, and verbose output.
- [MDN: Overview of HTTP](https://developer.mozilla.org/en-US/docs/Web/HTTP/Overview) — requests and responses.
- [MDN: HTTP response status codes](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Status) — status-code groups and meanings.
- [Cloudflare: What is DNS?](https://www.cloudflare.com/learning/dns/what-is-dns/) — introductory explanation of DNS.
- [curl: TLS certificate verification](https://curl.se/docs/sslcerts.html) — how curl verifies certificates.

**Next:** Continue Month 1 with container images, containers, volumes, and networking. Kubernetes cluster setup comes later in the month.
