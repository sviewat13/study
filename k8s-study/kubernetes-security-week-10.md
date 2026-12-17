# Kubernetes Study Guide — Week 10: Ingress, Gateway API, and NetworkPolicy

**Audience:** Kubernetes beginner · **Time:** 1 hour/day · **Plan:** Month 3, Week 2

## Goal and daily outcomes

Understand how HTTP/HTTPS traffic enters your Kubernetes cluster (north-south routing) using Ingress and Gateway API, and how to control traffic between Pods using NetworkPolicy. This week teaches you the difference between **declaring what you want** (manifest) and **having something actually do it** (controller/enforcement).

| Day | Focus |
|---|---|
| 1 | Ingress concept: object vs. controller |
| 2 | Read and apply an Ingress manifest |
| 3 | Gateway API: a newer alternative to Ingress |
| 4 | NetworkPolicy concept: what it does and doesn't do |
| 5 | Test policy support on your cluster |
| 6 | Debug denied and allowed traffic |
| 7 | Review and synthesis |

## Lab safety and prerequisites

Use Linux, Docker, `kubectl`, and a disposable kind cluster `week10`; create it with `kind create cluster --name week10` only if absent. Verify the current context is `kind-week10` before proceeding; otherwise stop and inspect contexts. Create namespace `week10`.

**Critical distinctions:**
- **Ingress object exists in Kubernetes** (you can create it anytime)
- **Ingress controller is optional software** (may not be installed; cluster won't enforce routes without it)
- **NetworkPolicy object exists in Kubernetes** (you can create it anytime)
- **NetworkPolicy enforcement depends on CNI** (may not be enforced; cluster won't block traffic without it)

Do not install cluster-wide controllers or replace a CNI on a shared cluster for this beginner exercise. Use a disposable cluster and official installation documentation if you later choose to add a controller.

```bash
mkdir -p ~/k8s-study/week10
cd ~/k8s-study/week10
kubectl config current-context
kubectl create namespace week10
```

Continue only when the context is `kind-week10`.

## Day 1 — Ingress resource versus controller

### The Core Concept

**Ingress is a Kubernetes resource (manifest) that describes HTTP/HTTPS routing rules.** It answers: "How should HTTP traffic with hostname `web.example.com` and path `/api` route into my cluster?"

**An Ingress controller is a program (optional) that reads Ingress objects and implements them.** It answers: "I read that Ingress rule; I configured my load balancer or proxy to forward matching traffic to the backend Service."

### The Critical Distinction

Think of it like ordering food:

- **Ingress object** = written recipe or order ("I want a burger")
- **Ingress controller** = actual chef/restaurant that makes it ("OK, I'll cook it")

**Creating the recipe (Ingress) does NOT automatically create the food (HTTP routing).** You need the chef (controller).

```
Without controller:
┌─────────────────────────────────────────────────────────┐
│ User requests: http://web.example.com/api               │
│                                                         │
│ ❌ No one is listening                                  │
│ ❌ No proxy/LB configured                               │
│ ❌ Request fails (connection refused)                   │
└─────────────────────────────────────────────────────────┘

With controller:
┌─────────────────────────────────────────────────────────┐
│ User requests: http://web.example.com/api               │
│         │                                               │
│         ↓                                               │
│ ┌───────────────────────────────────────────────────┐   │
│ │ Ingress Controller (e.g., nginx-ingress)          │   │
│ │ - Reads Ingress object                            │   │
│ │ - Configures proxy rules                          │   │
│ │ - Listens on port 80/443                          │   │
│ └───────────────────────────────────────────────────┘   │
│         │                                               │
│         ↓                                               │
│ ┌───────────────────────────────────────────────────┐   │
│ │ Service: web (ClusterIP: 10.96.x.x)               │   │
│ │   → Pod 1 (10.244.0.5)                            │   │
│ │   → Pod 2 (10.244.0.6)                            │   │
│ └───────────────────────────────────────────────────┘   │
│         │                                               │
│         ↓                                               │
│ ✓ Response received by user                            │
└─────────────────────────────────────────────────────────┘
```

### How to inspect whether a controller exists

**Check for IngressClass resources:**
```bash
kubectl get ingressclass
```

**Output if controller exists:**
```
NAME             CONTROLLER                    PARAMETERS   AGE
nginx            k8s.io/ingress-nginx          <none>       10m
```

**Output if no controller:**
```
No resources found
```

An IngressClass is a Kubernetes object that represents an installed Ingress controller. No IngressClass = no controller.

**Check for controller Pods:**
```bash
kubectl get pods -A | grep -i ingress
```

**Output if controller exists:**
```
ingress-nginx    ingress-nginx-controller-7c59f6f68b-wk4cp   1/1   Running   0   10m
```

**Output if no controller (nothing returns):**
```
(empty)
```

Controller Pods run in their own namespace (usually `ingress-nginx` or `kube-ingress`). System Pods (`kube-system`, `local-path-storage`) are NOT Ingress controllers.

### Hands-on: Verify your cluster

```bash
# Check for IngressClass
kubectl get ingressclass
# Expected: "No resources found" (your kind cluster has no controller)

# List all Pods
kubectl get pods -A
# Expected: Only system Pods like kube-system, coredns, etcd, etc.

# Search specifically for ingress Pods
kubectl get pods -A | grep ingress
# Expected: (empty—nothing found)

# Verify your context
kubectl config current-context
# Expected: kind-week10
```

**Conclusion:** Your fresh kind cluster has **no Ingress controller**. You can create Ingress objects, but they won't route traffic without a controller.

## Day 2 — Read an Ingress manifest

### Understanding Ingress Components

An Ingress manifest declares:
1. **Which hostnames to match** (e.g., `web.example.com`)
2. **Which URL paths to match** (e.g., `/api`, `/static`)
3. **Which backend Service to forward to** (e.g., `web` Service on port 80)

### Anatomy of an Ingress

Here's a basic example:

```yaml
apiVersion: networking.k8s.io/v1
kind: Ingress
metadata:
  name: web
  namespace: week10
spec:
  ingressClassName: nginx          # Which controller to use (if one exists)
  rules:
    - host: web.example.test       # Match this hostname
      http:
        paths:
          - path: /                # Match all paths under /
            pathType: Prefix       # Prefix = /api, /api/users, etc.
            backend:
              service:
                name: web          # Route to Service named "web"
                port:
                  number: 80       # Service port
```

**What each field means:**

| Field | Example | Meaning |
|-------|---------|---------|
| `ingressClassName` | `nginx` | Use the nginx controller (must be installed) |
| `host` | `web.example.test` | Only match requests with `Host: web.example.test` header |
| `path` | `/api` | Only match URLs starting with `/api` |
| `pathType` | `Prefix` | `/api` matches `/api`, `/api/users`, `/api/users/123` |
| `backend.service.name` | `web` | Forward to Service named "web" |
| `backend.service.port.number` | `80` | Service listens on port 80 |

### Multi-rule Ingress (routing different hosts/paths to different Services)

```yaml
apiVersion: networking.k8s.io/v1
kind: Ingress
metadata:
  name: multi-tenant
  namespace: week10
spec:
  ingressClassName: nginx
  rules:
    # Rule 1: api.example.com → api Service
    - host: api.example.com
      http:
        paths:
          - path: /
            pathType: Prefix
            backend:
              service:
                name: api-service
                port:
                  number: 8080
    
    # Rule 2: web.example.com → web Service
    - host: web.example.com
      http:
        paths:
          - path: /
            pathType: Prefix
            backend:
              service:
                name: web-service
                port:
                  number: 80
    
    # Rule 3: web.example.com /admin → admin Service
    - host: web.example.com
      http:
        paths:
          - path: /admin
            pathType: Prefix
            backend:
              service:
                name: admin-service
                port:
                  number: 3000
```

**Traffic flow with this Ingress:**
```
Request: http://api.example.com/v1/users
  → Matched by rule 1 (host = api.example.com)
  → Routed to Service: api-service:8080

Request: http://web.example.com/
  → Matched by rule 2 (host = web.example.com)
  → Routed to Service: web-service:80

Request: http://web.example.com/admin/dashboard
  → Matched by rule 3 (host = web.example.com, path starts with /admin)
  → Routed to Service: admin-service:3000
```

### Hands-on: Create a test Ingress

First, create a backend Service and Deployment:

**app.yaml:**
```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: web
  namespace: week10
spec:
  replicas: 2
  selector:
    matchLabels:
      app: web
  template:
    metadata:
      labels:
        app: web
    spec:
      containers:
      - name: nginx
        image: nginx:stable-alpine
        ports:
        - containerPort: 80
---
apiVersion: v1
kind: Service
metadata:
  name: web
  namespace: week10
spec:
  selector:
    app: web
  ports:
  - port: 80
    targetPort: 80
  type: ClusterIP
```

Apply the Service and Deployment:
```bash
kubectl apply -f app.yaml
kubectl -n week10 rollout status deployment/web
kubectl -n week10 get services
kubectl -n week09 get pods -o wide
```

Expected output:
```
NAME   TYPE        CLUSTER-IP      EXTERNAL-IP   PORT(S)   AGE
web    ClusterIP   10.96.25.44     <none>        80/TCP    2m

NAME                  READY   STATUS    RESTARTS   AGE   IP
web-6658b6d66d-abc    1/1     Running   0          2m    10.244.0.5
web-6658b6d66d-xyz    1/1     Running   0          2m    10.244.0.6
```

Now create an Ingress for this Service:

**ingress.yaml:**
```yaml
apiVersion: networking.k8s.io/v1
kind: Ingress
metadata:
  name: web
  namespace: week10
spec:
  ingressClassName: nginx          # ⚠️ No nginx controller on your cluster!
  rules:
    - host: web.example.test
      http:
        paths:
          - path: /
            pathType: Prefix
            backend:
              service:
                name: web
                port:
                  number: 80
```

Apply it:
```bash
kubectl apply -f ingress.yaml
kubectl -n week10 get ingress
kubectl -n week10 describe ingress web
```

**Expected output:**
```
NAME   CLASS    HOSTS              ADDRESS   PORTS   AGE
web    nginx    web.example.test   <none>    80      1m
```

**Notice:** `ADDRESS` is `<none>`. This means:
- The Ingress object was created successfully ✓
- But no Ingress controller is running to assign it an external IP ✗
- The routing rules are just sitting there, unused ✗

### The Key Lesson

Creating an Ingress does NOT automatically provide HTTP routing. The Ingress is just a **configuration file**. To make it work, you need:

1. An installed Ingress controller (e.g., nginx-ingress, Traefik)
2. The controller reads the Ingress object
3. The controller configures itself to forward traffic
4. The controller gets an external IP (or LoadBalancer)
5. Users point DNS to that IP
6. Requests route through the controller to your Services

**Without step 1–4, the Ingress is ignored.**

## Day 3 — Gateway API: a newer alternative to Ingress

### Why Gateway API?

Ingress has limitations:
- Tightly coupled to one controller
- Can't express complex routing rules
- Infrastructure and application teams can't separate concerns

**Gateway API solves this** by separating **infrastructure ownership** from **application routing**.

### Gateway API Concepts

Three main resources:

| Resource | Owned by | Defines |
|----------|----------|---------|
| **GatewayClass** | Infrastructure team | "Here's the nginx-gateway controller available" |
| **Gateway** | Infrastructure team | "Listen on port 80 at example.com" |
| **HTTPRoute** | Application team | "Route /api to my Service" |

Think of it like delegating work:
```
┌─────────────────────────────────────────────────────┐
│ Infrastructure Team                                 │
│ - Creates GatewayClass (what controllers exist)     │
│ - Creates Gateway (physical entry point)            │
└─────────────────────────────────────────────────────┘
              ↓
┌─────────────────────────────────────────────────────┐
│ Application Team                                    │
│ - Creates HTTPRoute (my app's routing rules)        │
│ - References Gateway by name                        │
│ - "Please attach my routes to that gateway"        │
└─────────────────────────────────────────────────────┘
```

### Gateway API Example

**Infrastructure team creates GatewayClass and Gateway:**

```yaml
# Note: This requires the Gateway API CRDs to be installed
# Check: kubectl api-resources | grep gateway

apiVersion: gateway.networking.k8s.io/v1
kind: GatewayClass
metadata:
  name: nginx
spec:
  controllerName: k8s.io/ingress-nginx

---
apiVersion: gateway.networking.k8s.io/v1
kind: Gateway
metadata:
  name: main-gateway
  namespace: week10
spec:
  gatewayClassName: nginx          # Use the nginx GatewayClass
  listeners:
  - name: http
    port: 80
    protocol: HTTP
    hostname: "*.example.test"      # Wildcard hostname
```

**Application team creates HTTPRoute:**

```yaml
apiVersion: gateway.networking.k8s.io/v1beta1
kind: HTTPRoute
metadata:
  name: web-route
  namespace: week10
spec:
  parentRefs:
  - name: main-gateway             # Attach to the gateway above
    namespace: week10
  hostnames:
  - "web.example.test"
  rules:
  - matches:
    - path:
        type: PathPrefix
        value: /
    backendRefs:
    - name: web
      port: 80
```

**Different paths to different Services:**

```yaml
apiVersion: gateway.networking.k8s.io/v1beta1
kind: HTTPRoute
metadata:
  name: api-routes
  namespace: week10
spec:
  parentRefs:
  - name: main-gateway
    namespace: week10
  hostnames:
  - "api.example.test"
  rules:
  # Rule 1: /api → api-service
  - matches:
    - path:
        type: PathPrefix
        value: /api
    backendRefs:
    - name: api-service
      port: 8080
  
  # Rule 2: /graphql → graphql-service
  - matches:
    - path:
        type: PathPrefix
        value: /graphql
    backendRefs:
    - name: graphql-service
      port: 4000
  
  # Rule 3: / → catch-all to web-service
  - backendRefs:
    - name: web-service
      port: 80
```

### Advantages over Ingress

| Aspect | Ingress | Gateway API |
|--------|---------|------------|
| **Separation of concerns** | Infrastructure and app mixed | Clear separation |
| **Complex routing** | Limited | Much more flexible |
| **Cross-namespace** | Hard | Natural/built-in |
| **Traffic weights** | Not standard | Built-in (canary deployments) |
| **Standardization** | Many incompatible variants | Industry standard (SIG-NETWORK) |

### Hands-on: Check if Gateway API is available

**Check for Gateway API CRDs:**
```bash
kubectl api-resources | grep gateway
```

**Output if installed:**
```
gatewayclasses                                gateway.networking.k8s.io/v1                 false        GatewayClass
gateways                                      gateway.networking.k8s.io/v1                 false        Gateway
httproutes                                    gateway.networking.k8s.io/v1beta1            false        HTTPRoute
```

**Output if NOT installed (your kind cluster):**
```
(empty—nothing found)
```

To check for a specific resource:
```bash
kubectl get gatewayclasses
# Expected: error: the server doesn't have a resource type "gatewayclasses"
```

**Conclusion:** Your fresh kind cluster does **not** have Gateway API installed. To use it, you'd need to install the Gateway API CRDs and a compatible controller.

### When to use Gateway API vs. Ingress

- **Use Ingress** if: You need simple host/path routing and your cluster has an Ingress controller
- **Use Gateway API** if: You need complex routing, cross-namespace support, or are building a production platform

## Day 4 — NetworkPolicy model

### The Core Concept

A **NetworkPolicy is a Kubernetes firewall rule** that selects Pods and defines what traffic is allowed to/from them. It answers: "Which Pods can talk to which other Pods?"

**Critical distinction:** NetworkPolicy is like declaring a firewall rule in Kubernetes. But **the actual firewall enforcement depends on your network plugin (CNI).** Some CNIs enforce it; some ignore it.

```
Without NetworkPolicy enforcement:
┌──────────────┐         ┌──────────────┐
│   Pod A      │ ←→ ✓ Can talk freely to anyone
│  (database)  │
└──────────────┘
     ↑
     │ Anyone can connect!
     ↓
┌──────────────┐
│   Pod B      │
│  (attacker)  │
└──────────────┘

With NetworkPolicy enforcement:
┌──────────────┐
│   Pod A      │ ← NetworkPolicy: only accept from Pod C
│  (database)  │
└──────────────┘
     ↑ (traffic blocked)
     ✗ Denied
     ↓
┌──────────────┐
│   Pod B      │
│  (attacker)  │
└──────────────┘

     ✓ Allowed
     ↓
┌──────────────┐
│   Pod C      │
│ (authorized) │
└──────────────┘
```

### NetworkPolicy Syntax

**Selecting which Pods to protect:**

```yaml
spec:
  podSelector:
    matchLabels:
      app: database    # Protect Pods labeled "app: database"
```

**Defining allowed traffic:**

```yaml
spec:
  policyTypes:
    - Ingress              # Control incoming traffic
    - Egress               # Control outgoing traffic
  
  ingress:
    - from:
      - podSelector:
          matchLabels:
            role: client   # Allow traffic FROM Pods labeled "role: client"
      ports:
      - protocol: TCP
        port: 5432         # Only allow TCP port 5432
  
  egress:
    - to:
      - podSelector:
          matchLabels:
            role: logger   # Allow traffic TO Pods labeled "role: logger"
      ports:
      - protocol: TCP
        port: 9200
```

### NetworkPolicy Examples

#### Example 1: Simple allow-from rule

**Scenario:** Protect a database Pod. Only allow connections from app Pods.

```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: allow-app-to-db
  namespace: week10
spec:
  podSelector:
    matchLabels:
      app: database          # Protect database Pods
  policyTypes:
    - Ingress
  ingress:
    - from:
      - podSelector:
          matchLabels:
            app: webserver   # Allow from webserver Pods
      ports:
      - protocol: TCP
        port: 5432           # Database port
```

**Effect:**
```
webserver Pod → (allowed) → database Pod ✓
attacker Pod → (denied)    → database Pod ✗
other Pod    → (denied)    → database Pod ✗
```

#### Example 2: Default deny all (then allow specific)

**Scenario:** Block all traffic by default, then selectively allow.

```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: default-deny-all
  namespace: week10
spec:
  podSelector: {}            # Applies to ALL Pods in this namespace
  policyTypes:
    - Ingress
    - Egress
  # No ingress or egress rules = everything denied
```

Then create specific allow policies:

```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: allow-dns
  namespace: week10
spec:
  podSelector: {}            # All Pods
  policyTypes:
    - Egress
  egress:
    - to:
      - namespaceSelector:
          matchLabels:
            name: kube-system   # Allow to kube-system namespace
      ports:
      - protocol: UDP
        port: 53               # DNS port
```

**Effect:**
```
All Pods in week10 can query DNS (port 53 to kube-system) ✓
All other traffic is denied ✗
```

#### Example 3: Multi-namespace policies

**Scenario:** Allow traffic from a Pod in namespace A to a Pod in namespace B.

```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: allow-from-other-ns
  namespace: week10
spec:
  podSelector:
    matchLabels:
      app: web
  policyTypes:
    - Ingress
  ingress:
    - from:
      - namespaceSelector:
          matchLabels:
            name: week09       # Allow from week09 namespace
      podSelector:
        matchLabels:
          role: client         # But only from Pods labeled "role: client"
      ports:
      - protocol: TCP
        port: 80
```

**Effect:**
```
Pod (role: client) in week09 namespace → (allowed) → web Pod in week10 ✓
Pod (role: other) in week09 namespace  → (denied)   → web Pod in week10 ✗
Pod (role: client) in other namespace  → (denied)   → web Pod in week10 ✗
```

#### Example 4: Both ingress and egress

**Scenario:** Protect an app. Allow incoming from frontend, allow outgoing to database and logging.

```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: app-traffic
  namespace: week10
spec:
  podSelector:
    matchLabels:
      app: backend
  policyTypes:
    - Ingress
    - Egress
  ingress:
    - from:
      - podSelector:
          matchLabels:
            app: frontend
      ports:
      - protocol: TCP
        port: 8080
  egress:
    - to:
      - podSelector:
          matchLabels:
            app: database
      ports:
      - protocol: TCP
        port: 5432
    - to:
      - podSelector:
          matchLabels:
            app: logger
      ports:
      - protocol: TCP
        port: 9200
    # Allow DNS for any namespace (required for Service discovery)
    - to:
      - namespaceSelector: {}
      ports:
      - protocol: UDP
        port: 53
```

**Effect:**
```
frontend Pod → (allowed) → backend Pod ✓
other Pod    → (denied)   → backend Pod ✗

backend Pod → (allowed) → database Pod ✓
backend Pod → (allowed) → logger Pod ✓
backend Pod → (denied)  → unknown Pod ✗
```

### Important: Policy Logic Rules

1. **Policies are additive:** If ANY policy allows traffic, it's allowed. Deny-only policies don't exist.
2. **No policy = everything allowed:** You must explicitly deny or create allow rules.
3. **Empty podSelector = all Pods:** `podSelector: {}` matches every Pod in that namespace.
4. **Namespace isolation requires infrastructure:** Kind's default CNI does NOT enforce policies.

### Hands-on: Inspect existing policies

```bash
# List all NetworkPolicies in week10
kubectl -n week10 get networkpolicy

# Detailed view
kubectl -n week10 describe networkpolicy <policy-name>

# YAML view
kubectl -n week10 get networkpolicy <policy-name> -o yaml
```

### The Critical Lesson

**A NetworkPolicy object can be created on any Kubernetes cluster.** But enforcement depends on your CNI:
- **Calico, Cilium, Weave:** Enforce policies ✓
- **Flannel, kindnet (kind default):** Ignore policies ✗

Creating a policy that selects Pods does NOT guarantee traffic is blocked—it depends on your network plugin!

## Day 5 — Verify policy support, do not assume

### Why "Verify" and Not "Assume"?

Just because you **can create** a NetworkPolicy doesn't mean it's **enforced**. Think of it like this:

```
Real-world analogy:
- You write a law: "Speed limit 55 mph"
- Without police enforcement: Everyone drives 80 mph
- With enforcement: Everyone drives 55 mph

Kubernetes:
- You create a NetworkPolicy: "Only Pod A can talk to Pod B"
- Without CNI enforcement: Pod A and C can both talk to Pod B
- With enforcement: Only Pod A can talk to Pod B
```

### How to Check Your CNI's Network Policy Support

**Step 1: Identify your CNI**

```bash
kubectl get pods -n kube-system -o wide | grep -E 'flannel|weave|cilium|calico|kindnet'
```

**Output shows which CNI plugin is running:**

```
kindnet-xyz                    1/1   Running   kube-system    # kind default (does NOT enforce)
weave-net-abc                  1/1   Running   kube-system    # Weave (DOES enforce)
calico-xyz                     1/1   Running   kube-system    # Calico (DOES enforce)
cilium-xyz                     1/1   Running   kube-system    # Cilium (DOES enforce)
flannel-xyz                    1/1   Running   kube-system    # Flannel (does NOT enforce)
```

**Step 2: Check the CNI documentation**

| CNI | Enforces Policies? | Notes |
|-----|-------------------|-------|
| kindnet | ❌ NO | Kind's default; doesn't support policies |
| Flannel | ❌ NO | Simple overlay; no network policy support |
| Weave | ✅ YES | Enforces by default |
| Calico | ✅ YES | Advanced policy engine |
| Cilium | ✅ YES | eBPF-based enforcement |

**Your kind cluster uses `kindnet`, which does NOT enforce NetworkPolicy.**

### Hands-on: Verify what happens with your CNI

**Step 1: Create test Pods**

```yaml
# test-pods.yaml
apiVersion: v1
kind: Pod
metadata:
  name: client
  namespace: week10
  labels:
    app: client
spec:
  containers:
  - name: busybox
    image: busybox:1.36
    imagePullPolicy: Never
    command: ["sleep", "3600"]

---
apiVersion: v1
kind: Pod
metadata:
  name: server
  namespace: week10
  labels:
    app: server
spec:
  containers:
  - name: nginx
    image: nginx:stable-alpine
    imagePullPolicy: Never
    ports:
    - containerPort: 80
```

Apply:
```bash
kubectl apply -f test-pods.yaml
kubectl -n week10 wait --for=condition=Ready pod/client pod/server --timeout=60s
```

**Step 2: Test connectivity WITHOUT a policy**

```bash
# From client Pod, try to reach server Pod
kubectl -n week10 exec client -- wget -S -O- -T 2 http://server

# Expected (no policy yet): Connection succeeds ✓
```

**Step 3: Create a DENY-ALL policy**

```yaml
# deny-all.yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: default-deny-ingress
  namespace: week10
spec:
  podSelector: {}
  policyTypes:
    - Ingress
  # No ingress rules = all traffic denied
```

Apply:
```bash
kubectl apply -f deny-all.yaml
```

**Step 4: Test connectivity WITH the policy**

```bash
kubectl -n week10 exec client -- wget -S -O- -T 2 http://server
```

**Possible outcomes:**

**Outcome A (kindnet - does NOT enforce):**
```
Connecting to server (10.244.0.5:80)
HTTP/1.1 200 OK
[connection succeeds]
```
Conclusion: ❌ Policy is NOT enforced. All traffic still allowed!

**Outcome B (Calico/Cilium - DOES enforce):**
```
wget: bad address 'server'
# or timeout/connection refused
```
Conclusion: ✅ Policy IS enforced. Traffic blocked!

### Hands-on: Create an allow rule and test

If your policy was enforced in Step 4, add this allow rule:

```yaml
# allow-client.yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: allow-client-to-server
  namespace: week10
spec:
  podSelector:
    matchLabels:
      app: server
  policyTypes:
    - Ingress
  ingress:
    - from:
      - podSelector:
          matchLabels:
            app: client
      ports:
      - protocol: TCP
        port: 80
```

Apply:
```bash
kubectl apply -f allow-client.yaml
kubectl -n week10 exec client -- wget -S -O- -T 2 http://server
```

**Expected (if enforced):**
```
Connecting to server (10.244.0.5:80)
HTTP/1.1 200 OK
[connection succeeds]
```

### Important Caveats

1. **DNS may bypass policies:** Many policies need explicit DNS egress rules (port 53 UDP to kube-system)
2. **Pod-to-Pod ≠ all communication:** Policies control Linux network layer; app-level proxies bypass policies
3. **Order doesn't matter:** NetworkPolicy is not like firewall rules. All matching policies are evaluated together
4. **Labels are the selector:** If a Pod doesn't have the matching label, it's not selected by the policy
5. **Empty selectors are powerful:** `podSelector: {}` selects ALL Pods in the namespace

### Troubleshooting NetworkPolicy

| Symptom | Likely Cause |
|---------|--------------|
| Policy created but traffic not blocked | CNI doesn't enforce (kindnet, Flannel) |
| DNS fails inside Pods | No egress rule for DNS (port 53 UDP) |
| Traffic allowed when it should be denied | Pod doesn't match the selector (check labels) |
| Cross-namespace traffic fails | `namespaceSelector` not configured or wrong |

## Day 6 — Debug denied and allowed traffic

### Debugging Workflow

When traffic is denied, work through these steps systematically:

```
1. Is the Pod selector correct?
   ├─ Check Pod labels
   └─ Check policy podSelector matches
   
2. Is the rule direction correct?
   ├─ Check policyTypes (Ingress? Egress?)
   └─ Check from/to in the rule
   
3. Is the port correct?
   ├─ Check target container port
   └─ Check policy port rules
   
4. Is the CNI enforcing?
   ├─ Check CNI type (kindnet = no enforcement)
   └─ Try simple allow-all test
   
5. Is DNS working?
   ├─ Check DNS egress rule (port 53 UDP)
   └─ Test direct IP vs. hostname
```

### Hands-on Debugging Example

**Scenario:** You created this policy to protect a database, but you can't reach it from your app Pod.

```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: protect-db
  namespace: week10
spec:
  podSelector:
    matchLabels:
      app: database
  policyTypes:
    - Ingress
  ingress:
    - from:
      - podSelector:
          matchLabels:
            role: app
      ports:
      - protocol: TCP
        port: 5432
```

**Problem:** App Pod can't connect to database Pod.

#### Debug Step 1: Check what Pods exist and their labels

```bash
kubectl -n week10 get pods -L app,role
```

**Output:**
```
NAME       READY   STATUS    APP         ROLE
app-prod   1/1     Running   app         client     ← Label mismatch!
db-main    1/1     Running   database    (none)
```

**Finding:** The app Pod is labeled `role: client`, but the policy expects `role: app`. Labels must match exactly!

**Fix:**
```bash
kubectl -n week10 label pod app-prod role=app --overwrite
# or recreate the Pod with correct labels
```

#### Debug Step 2: Check if the policy is even applied

```bash
kubectl -n week10 describe networkpolicy protect-db
```

**Output:**
```
Name:         protect-db
Namespace:    week10
Pod Selector: app=database
Policy Types: Ingress
Ingress:
  From: Pod Selector: role=app
  Ports: TCP port 5432
```

**Finding:** Policy is correctly configured. Next check: does your CNI enforce it?

#### Debug Step 3: Verify CNI enforcement

```bash
# Check if policy actually blocks anything (kindnet doesn't)
kubectl get pods -n kube-system | grep kindnet
```

**Output:**
```
kindnet-vqqjr   1/1   Running
```

**Finding:** You're using `kindnet` (kind's default), which does NOT enforce policies. This is why traffic isn't blocked even though the policy exists!

**In a production cluster with Calico/Cilium:** The traffic would be blocked after fixing the labels.

#### Debug Step 4: Test with direct IP (bypasses DNS)

If DNS is failing, try the Pod's direct IP:

```bash
# Get database Pod's IP
kubectl -n week10 get pod db-main -o wide
# Output: 10.244.0.5

# Test from app Pod using direct IP
kubectl -n week10 exec app-prod -- nc -zv 10.244.0.5 5432
```

**If this fails:** IP/port misconfiguration or policy denying

**If this succeeds:** DNS or DNS policy issue

#### Debug Step 5: Check if DNS policy is missing

Many policies fail because they don't include DNS egress. Add this rule:

```yaml
egress:
  - to:
    - namespaceSelector:
        matchLabels:
          name: kube-system
    ports:
    - protocol: UDP
      port: 53
```

### Common Debugging Scenarios

#### Scenario 1: "I can reach the server IP directly but not the hostname"

**Likely cause:** Missing DNS egress rule

**Fix:** Add egress rule for DNS (port 53 UDP to kube-system)

```yaml
spec:
  policyTypes:
    - Ingress
    - Egress
  egress:
    # Allow queries to DNS
    - to:
      - namespaceSelector:
          matchLabels:
            name: kube-system
      ports:
      - protocol: UDP
        port: 53
    # Allow traffic to database
    - to:
      - podSelector:
          matchLabels:
            app: database
      ports:
      - protocol: TCP
        port: 5432
```

#### Scenario 2: "I created a policy but traffic still goes through"

**Likely cause:** Your CNI doesn't enforce (kindnet, Flannel)

**Verification:**
```bash
# Check CNI
kubectl get pods -n kube-system -o wide | grep -E 'kindnet|flannel|calico|cilium'

# If kindnet or flannel: no enforcement ✗
# If calico or cilium: enforcement enabled ✓
```

**Fix:** Use a policy-enforcing CNI (Calico, Cilium) on a non-shared cluster

#### Scenario 3: "Policy works for some Pods but not others"

**Likely cause:** Labels don't match the selector

**Verification:**
```bash
# Check labels on all Pods
kubectl -n week10 get pods -o wide -L app,role,tier

# Compare with policy selectors
kubectl -n week10 get networkpolicy -o yaml
```

**Fix:** Add/update labels to match the policy selector, or create multiple policies

#### Scenario 4: "Traffic from a different namespace is blocked"

**Likely cause:** Cross-namespace selector misconfigured

**Verification:**
```bash
# Check target namespace labels
kubectl get ns week09 --show-labels

# Check policy's namespaceSelector
kubectl -n week10 get networkpolicy -o yaml
```

**Fix:** Ensure namespace has matching label:
```bash
kubectl label ns week09 name=week09
```

And policy references it correctly:
```yaml
ingress:
  - from:
    - namespaceSelector:
        matchLabels:
          name: week09
```

### Hands-on: Create and debug a broken policy

**Create a policy with incorrect selector:**

```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: broken-policy
  namespace: week10
spec:
  podSelector:
    matchLabels:
      app: wrong-label-name   # This doesn't exist!
  policyTypes:
    - Ingress
  ingress:
    - from:
      - podSelector:
          matchLabels:
            role: admin
      ports:
      - protocol: TCP
        port: 80
```

**Debug it:**
```bash
# Apply and check
kubectl apply -f broken-policy.yaml
kubectl -n week10 get networkpolicy

# Check which Pods are selected
kubectl -n week10 get pods -l app=wrong-label-name
# Output: No resources found

# Find what labels exist
kubectl -n week10 get pods -L app,role

# Fix the policy with correct labels
```

### Checklist for debugging NetworkPolicy issues

- [ ] Are Pod labels correct? (`kubectl get pods -L <key>`)
- [ ] Does the policy selector match those labels?
- [ ] Is `policyTypes` set correctly (Ingress, Egress, or both)?
- [ ] Are `from`/`to` rules pointing to the right Pods/namespaces?
- [ ] Is the port number correct?
- [ ] Is the CNI policy-aware? (Calico/Cilium yes, kindnet/Flannel no)
- [ ] Are there DNS egress rules if needed? (port 53 UDP)
- [ ] Are namespace labels correct for cross-namespace policies?

## Day 7 — Review and synthesis

### Key Distinctions to Remember

#### Ingress: Object vs. Controller

| Aspect | Ingress Object | Ingress Controller |
|--------|----------------|-------------------|
| **What** | A Kubernetes manifest describing routing rules | Software that reads Ingress objects and configures a real proxy |
| **Where** | Stored in Kubernetes etcd | Runs in a Pod (e.g., nginx-ingress) |
| **Created by** | You (kubectl apply) | Infrastructure team (helm/operator) |
| **Without it** | Rules exist but do nothing | No HTTP routing happens |
| **Verify presence** | `kubectl get ingress` | `kubectl get ingressclass` + `kubectl get pods -n ingress-nginx` |

#### Gateway API: More powerful separation

| Component | Purpose | Owned by |
|-----------|---------|----------|
| **GatewayClass** | Describes a controller implementation available in the cluster | Infrastructure team |
| **Gateway** | Defines the entry point (IP, port, hostname) | Infrastructure team |
| **HTTPRoute** | Defines application routing rules | Application team |

Benefits: Infrastructure and application teams work independently; more flexible routing.

#### NetworkPolicy: Object vs. Enforcement

| Aspect | NetworkPolicy Object | Enforcement |
|--------|----------------------|-------------|
| **What** | A Kubernetes manifest describing firewall rules | Actual packet filtering by the CNI |
| **Where** | Stored in Kubernetes etcd | Implemented in kernel/eBPF by CNI |
| **Created by** | You (kubectl apply) | CNI plugin (Calico, Cilium, etc.) |
| **Without it** | Rules exist but traffic flows anyway | No traffic is blocked |
| **Verify presence** | `kubectl get networkpolicy` | Test with actual traffic; check CNI documentation |

### The Big Picture: External vs. Internal Traffic

```
External Users
    │
    ├─ Requests HTTP/HTTPS
    │
    ↓
┌──────────────────────────────────┐
│ Ingress Controller (nginx-ingress)│ ← Handles EXTERNAL traffic
│ - Listens on port 80/443          │   (north-south)
│ - Routes by hostname/path         │
└──────────────────────────────────┘
    │
    ├─ Routes to Service
    │
    ↓
┌──────────────────────────────────┐
│ Kubernetes Service               │
│ (ClusterIP, LoadBalancer)        │
└──────────────────────────────────┘
    │
    ├─ Distributes to Pods
    │
    ↓
┌──────────────────────────────────┐
│ Pod A ←→ Pod B ←→ Pod C          │ ← NetworkPolicy controls this
│ (INTERNAL Pod-to-Pod traffic)    │   (east-west)
└──────────────────────────────────┘
```

**Ingress/Gateway API:** Controls traffic **entering** the cluster
**NetworkPolicy:** Controls traffic **between** Pods inside the cluster

### Hands-on: Final comprehensive example

Create a complete scenario:

```yaml
# Namespace
---
apiVersion: v1
kind: Namespace
metadata:
  name: week10-final
---

# Backend database with Pods
apiVersion: apps/v1
kind: Deployment
metadata:
  name: database
  namespace: week10-final
spec:
  replicas: 1
  selector:
    matchLabels:
      app: database
  template:
    metadata:
      labels:
        app: database
    spec:
      containers:
      - name: postgres
        image: postgres:15-alpine
        imagePullPolicy: Never
        env:
        - name: POSTGRES_PASSWORD
          value: secret
        ports:
        - containerPort: 5432
---

# Backend API server
apiVersion: apps/v1
kind: Deployment
metadata:
  name: api
  namespace: week10-final
spec:
  replicas: 1
  selector:
    matchLabels:
      app: api
  template:
    metadata:
      labels:
        app: api
        tier: backend
    spec:
      containers:
      - name: api
        image: nginx:stable-alpine
        imagePullPolicy: Never
        ports:
        - containerPort: 8080
---

# Frontend web server
apiVersion: apps/v1
kind: Deployment
metadata:
  name: frontend
  namespace: week10-final
spec:
  replicas: 1
  selector:
    matchLabels:
      app: frontend
  template:
    metadata:
      labels:
        app: frontend
        tier: frontend
    spec:
      containers:
      - name: web
        image: nginx:stable-alpine
        imagePullPolicy: Never
        ports:
        - containerPort: 80
---

# Services
apiVersion: v1
kind: Service
metadata:
  name: database
  namespace: week10-final
spec:
  selector:
    app: database
  ports:
  - port: 5432
  type: ClusterIP
---
apiVersion: v1
kind: Service
metadata:
  name: api
  namespace: week10-final
spec:
  selector:
    app: api
  ports:
  - port: 8080
  type: ClusterIP
---
apiVersion: v1
kind: Service
metadata:
  name: frontend
  namespace: week10-final
spec:
  selector:
    app: frontend
  ports:
  - port: 80
  type: ClusterIP
---

# NetworkPolicy: Protect database
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: protect-database
  namespace: week10-final
spec:
  podSelector:
    matchLabels:
      app: database
  policyTypes:
    - Ingress
  ingress:
    - from:
      - podSelector:
          matchLabels:
            app: api  # Only API Pods can access
      ports:
      - protocol: TCP
        port: 5432
---

# NetworkPolicy: Protect API
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: protect-api
  namespace: week10-final
spec:
  podSelector:
    matchLabels:
      app: api
  policyTypes:
    - Ingress
    - Egress
  ingress:
    - from:
      - podSelector:
          matchLabels:
            app: frontend  # Only frontend can reach API
      ports:
      - protocol: TCP
        port: 8080
  egress:
    - to:
      - podSelector:
          matchLabels:
            app: database  # API can reach database
      ports:
      - protocol: TCP
        port: 5432
    - to:  # Allow DNS
      - namespaceSelector:
          matchLabels:
            name: kube-system
      ports:
      - protocol: UDP
        port: 53
```

**Apply and test:**
```bash
kubectl apply -f complete-example.yaml
kubectl -n week10-final get pods
kubectl -n week10-final get networkpolicy
```

**Expected traffic (if enforced by CNI):**
- Frontend → API ✓ (allowed)
- Frontend → Database ✗ (denied—not in rule)
- API → Database ✓ (allowed)
- Database → API ✗ (denied—no egress rule)

**On your kind cluster (kindnet):**
- All traffic flows ✓ (no enforcement)

### Cleanup

```bash
# Verify context
kubectl config current-context

# Remove only the practice namespace
kubectl delete namespace week10
kubectl delete namespace week10-final

# Optionally delete the cluster (only if this is your lab cluster)
kind delete cluster --name week10
```

## Check yourself

### Questions

1. **Ingress object vs. controller:** What's the difference? Can you have one without the other?
2. **Gateway API advantage:** Why would you use Gateway API instead of Ingress?
3. **NetworkPolicy enforcement:** You created a policy that denies all traffic. Why might it still flow?
4. **Label matching:** You created a NetworkPolicy but it's not protecting your Pods. What would you check first?
5. **Cross-namespace traffic:** How do you allow Pods in namespace A to reach Pods in namespace B?
6. **DNS in policies:** Why do many policies need explicit egress rules for port 53?

### Answers

1. **Ingress object** is metadata (configuration). **Controller** is software that implements it. You can have the object without the controller (it just does nothing), but you can't have enforcement without the controller.

2. **Gateway API** provides separation between infrastructure (Gateway) and application teams (HTTPRoute). It also supports more complex routing, traffic splitting, and rate limiting. Ingress mixes concerns.

3. **NetworkPolicy enforcement** requires a CNI that supports it (Calico, Cilium). Kind's default `kindnet` doesn't enforce policies. Traffic flows regardless of the policy object.

4. **Check the Pod labels.** Policies select Pods using labels. If the label doesn't match, the Pod isn't selected and the policy doesn't apply.

5. **Use `namespaceSelector` to select the source/destination namespace, then `podSelector` to narrow it to specific Pods.** The target namespace must be labeled.

6. **Policies control all traffic, including DNS queries.** Without an egress rule for DNS (port 53 UDP to kube-system), Pods can't resolve Service names, and connections fail even if allowed.

## References

- [Kubernetes Ingress](https://kubernetes.io/docs/concepts/services-networking/ingress/)
- [Gateway API](https://gateway-api.sigs.k8s.io/)
- [NetworkPolicy](https://kubernetes.io/docs/concepts/services-networking/network-policies/)
- [Ingress Controllers List](https://kubernetes.io/docs/concepts/services-networking/ingress-controllers/)
- [CNI Comparison](https://landscape.cncf.io/guide#networking)
