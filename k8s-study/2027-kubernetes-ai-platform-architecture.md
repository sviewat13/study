# 2027 Kubernetes and AI Platform Architecture

*A technical study guide for software engineers transitioning into AI infrastructure, AI systems, and platform engineering.*

## Table of contents

1. [Overall architecture](#1-overall-architecture)
2. [Core infrastructure](#2-first-floor--core-infrastructure)
3. [Operations](#3-second-floor--operations)
4. [Access and security](#4-third-floor--access-and-security)
5. [AI infrastructure](#5-fourth-floor--ai-infrastructure)
6. [Expanded AI platform architecture](#6-what-is-missing-from-the-original-architecture)
7. [Practical AI engineering project](#7-practical-project-ai-powered-test-infrastructure)
8. [Learning priorities](#8-what-should-you-study-first)
9. [Six-month learning roadmap](#9-six-month-learning-roadmap)
10. [Career opportunities](#10-long-term-career-opportunities)
11. [Official documentation](#11-official-documentation)

---

The original image describes a proposed **2027 Kubernetes standard architecture**, organized into four layers. It illustrates how Kubernetes is evolving from a container orchestration platform into a comprehensive infrastructure platform for cloud-native applications, distributed systems, AI workloads, and AI agents.

The newly introduced **AI layer** addresses three important challenges:

- Managing GPUs for AI inference and model training.
- Scheduling AI workloads when computing resources are limited.
- Securely executing untrusted code and autonomous AI agents.

**Important:** This is not an official Kubernetes standard for 2027. It is an opinionated architecture combining widely used and emerging technologies. Not every component is necessary for every deployment.

For an experienced .NET engineer with Azure, AKS, distributed test infrastructure, networking, and security experience, this architecture is particularly relevant to AI Infrastructure Engineer, AI Platform Engineer, and AI Systems Engineer career paths.

## 1. Overall architecture

Think of Kubernetes as the foundation of a four-story building.

```mermaid
flowchart TD
    A["4th floor: AI infrastructure / AI 층<br/>GPU Operator · Kueue · gVisor / Kata"]
    B["3rd floor: Access and security / 입구<br/>Gateway API · Keycloak · Teleport"]
    C["2nd floor: Operations / 운영<br/>Helm · Argo CD · Prometheus · Grafana<br/>Vault · cert-manager"]
    D["1st floor: Core infrastructure / 기반<br/>containerd · Cilium · Istio Ambient · Rook-Ceph"]
    E["Kubernetes"]
    F["Physical servers · VMs · CPU · GPU · Storage"]
    A --> B --> C --> D --> E --> F
```

| Layer | Responsibility |
|---|---|
| AI infrastructure | GPU management, AI workload admission, secure execution |
| Access and security | Incoming traffic, authentication, infrastructure access |
| Operations | Deployment, monitoring, secrets, certificate management |
| Core infrastructure | Container execution, networking, service communication, storage |
| Kubernetes | Orchestration and coordination of workloads |

In practice, these layers interact rather than forming a strict hierarchy. Kubernetes coordinates the system, and additional technologies extend its capabilities. The arrows in this overview indicate conceptual layering, not an actual request path.

## 2. First floor — Core infrastructure

This layer provides the fundamental capabilities needed to run distributed applications.

### 2.1. containerd — Container execution

Kubernetes typically uses a container runtime such as containerd directly rather than requiring Docker Engine.

```mermaid
flowchart TD
    A["Kubelet: requests container creation"] --> B["CRI: Container Runtime Interface"]
    B --> C["containerd: image and container lifecycle"]
    C --> D["runc: OCI runtime"]
    D --> E["Linux kernel: namespaces, cgroups, CPU, memory, networking"]
```

- **Kubelet:** Kubernetes node agent that ensures the requested containers are running.
- **CRI:** Standard interface through which kubelet communicates with a container runtime.
- **containerd:** Manages container images, filesystem preparation, and container lifecycle.
- **runc:** Low-level runtime implementing the Open Container Initiative (OCI) runtime specification; creates and starts isolated processes.
- **Namespaces:** Linux features that give processes isolated views of system resources.
- **cgroups:** Linux mechanisms that account for and control resource usage, such as CPU and memory.

When Kubernetes receives a request to run a .NET application, containerd handles downloading the image, preparing its filesystem, and managing its execution through a lower-level runtime.

**Why learn it?** Understanding containerd helps troubleshoot container startup, image management, resource allocation, and container security problems.

Documentation: [containerd](https://containerd.io/) · [Kubernetes container runtimes](https://kubernetes.io/docs/setup/production-environment/container-runtimes/)

### 2.2. Cilium — High-performance networking using eBPF

Cilium is a networking, security, and observability platform that leverages eBPF to execute networking logic inside the Linux kernel. This is directly related to eBPF and XDP studies.

**eBPF** allows verified programs to run at selected hooks in the operating system kernel. **XDP** is an early packet-processing hook in the Linux networking path.

Imagine an AKS cluster containing a REST API, a Modbus simulator, and a database.

```mermaid
flowchart TD
    A[REST API] --> D[Cilium]
    B[Modbus Simulator] --> D
    C[Database] --> D
    D --> E["Linux kernel + eBPF<br/>Packet processing · Filtering · Load balancing"]
    E --> F[Physical or virtual network interface]
```

Cilium can provide:

- Container-to-container networking.
- Network security policies.
- Service load balancing.
- Network traffic monitoring through Hubble.
- kube-proxy replacement.
- eBPF-based packet processing.

For example, a security policy could allow a Modbus simulator to communicate with a test runner while preventing it from accessing unrelated applications.

**Why is it important for AI?** Distributed AI systems can involve enormous amounts of network communication among GPUs, inference servers, databases, and agents. Efficient networking and observability become increasingly important.

Documentation: [Cilium](https://docs.cilium.io/)

### 2.3. Istio Ambient — Service mesh without per-pod sidecars

A **service mesh** is an infrastructure layer that manages communication between applications without requiring each application to implement all networking and security features itself. It can provide encrypted communication, service identity, traffic routing, access control, and monitoring.

Traditional Istio uses a **sidecar proxy**, an additional container deployed alongside an application. Ambient mode uses a node-level component called **ztunnel** for secure transport and optional waypoint proxies for advanced application-level traffic processing.

```mermaid
flowchart TB
    subgraph Traditional[Traditional Istio]
        direction TB
        T1[Pod A: App + Proxy]
        T2[Pod B: App + Proxy]
        T3[Pod C: App + Proxy]
    end
    subgraph Ambient[Istio Ambient]
        direction TB
        A1[Pod A: App] --> Z[Shared node-level ztunnel]
        A2[Pod B: App] --> Z
        A3[Pod C: App] --> Z
        Z -.-> W[Optional waypoint proxy]
    end
```

Ambient mode can reduce per-pod resource overhead and simplify service mesh adoption.

| Capability | Cilium | Istio Ambient |
|---|---|---|
| Basic pod networking | Yes | No |
| eBPF networking | Yes | Not its primary purpose |
| Network policies | Yes | Service authorization |
| Mutual TLS | Supported in certain configurations | Core capability |
| Advanced HTTP routing | Supported | Supported |
| Service mesh | Supported | Core capability |

There is considerable overlap. Cilium and Istio can coexist, but you do not necessarily need both. Integration requires appropriate configuration.

Documentation: [Istio Ambient](https://istio.io/latest/docs/ambient/)

### 2.4. Rook-Ceph — Distributed storage

Containers are normally temporary. When a container is destroyed, its writable filesystem may disappear. If a container is storing a 100 GB AI model or critical database, persistent storage is needed.

- **Ceph:** Distributed storage system that combines storage devices across multiple servers.
- **Rook:** Kubernetes operator that automates the deployment and management of storage systems such as Ceph.
- **Persistent Volume (PV):** Kubernetes resource representing storage that can persist independently of a pod's lifecycle, subject to its configuration and reclaim policy.

```mermaid
flowchart TD
    A[AI model] --> P[Kubernetes persistent volumes]
    B[Database] --> P
    C[Test results] --> P
    P --> R[Rook-Ceph]
    R --> S1[Server A: disks]
    R --> S2[Server B: disks]
    R --> S3[Server C: disks]
```

Ceph supports block, file, and object storage with configurable redundancy.

For Azure, Azure Disk, Azure Files, and Azure Blob Storage may be easier to operate. Rook-Ceph is particularly valuable when building on-premises or private-cloud infrastructure.

Documentation: [Rook](https://rook.io/docs/rook/latest-release/Getting-Started/intro/) · [Ceph](https://docs.ceph.com/)

---

## 3. Second floor — Operations

This layer makes infrastructure manageable. Without these tools, engineers would spend substantial time manually deploying applications, managing credentials, renewing certificates, and investigating failures.

| Technology | Purpose | Simple analogy |
|---|---|---|
| Helm | Kubernetes package management | NuGet for Kubernetes applications |
| Argo CD | Automated deployment through GitOps | Synchronizes deployments with Git |
| Prometheus | Metrics collection and querying | Infrastructure health recorder |
| Grafana | Visualization and dashboards | Infrastructure control panel |
| Vault | Secrets management | Digital security vault |
| cert-manager | Certificate lifecycle management | Automatic certificate administrator |

### 3.1. Helm and Argo CD

**Helm** packages Kubernetes deployment configurations into reusable packages called charts. Instead of manually maintaining ten YAML files for a Modbus simulator, create one Helm chart and configure it using a values file.

Example `values.yaml` (illustrative; the chart templates must reference these values):

```yaml
replicaCount: 10

image:
  repository: modbus-simulator
  tag: "1.7.0"

resources:
  limits:
    cpu: "2"
    memory: "2Gi"

service:
  port: 502
```

**Argo CD** implements GitOps, a deployment methodology in which Git represents the desired state of infrastructure.

```mermaid
flowchart TD
    G["Git repository: Helm charts and deployment configuration"] --> A["Argo CD: compare desired and actual state"]
    A --> K[AKS cluster]
    K --> D[Development]
    K --> T[Test]
    K --> P[Production]
```

If you change the replica count from 10 to 50 in Git, Argo CD can synchronize the Kubernetes deployment automatically when automated synchronization is enabled.

**Helm generates deployment configuration; Argo CD manages application deployment lifecycle.**

Documentation: [Helm](https://helm.sh/docs/) · [Argo CD](https://argo-cd.readthedocs.io/)

### 3.2. Prometheus and Grafana

Prometheus collects and stores time-series metrics. Grafana allows engineers to visualize and query those metrics.

An AI infrastructure engineer must monitor more than CPU and memory.

Example AI infrastructure dashboard (all data illustrative, not measured benchmarks):

| Metric | Example value |
|---|---:|
| GPU utilization | 87% |
| GPU memory | 64 / 80 GB |
| Inference throughput | 4,820 tokens/s |
| Time to first token (p95) | 340 ms |

Example throughput over time:

| Time | Tokens/s |
|---|---:|
| 10:00 | 1,800 |
| 10:05 | 2,400 |
| 10:10 | 2,100 |
| 10:15 | 3,800 |
| 10:20 | 3,200 |
| 10:25 | 4,600 |
| 10:30 | 4,100 |
| 10:35 | 5,200 |
| 10:40 | 4,820 |

Example GPU utilization by node:

| GPU | Utilization |
|---|---:|
| GPU 0 | 94% |
| GPU 1 | 87% |
| GPU 2 | 76% |
| GPU 3 | 32% |

Important AI metrics:

- GPU utilization and memory consumption.
- Inference latency and tokens per second.
- Time to first token (TTFT): elapsed time before the first output token arrives.
- p95 latency: 95% of measured requests complete the measured operation at or below this value.
- Request queue length.
- Cost per inference.

Documentation: [Prometheus](https://prometheus.io/docs/) · [Grafana](https://grafana.com/docs/)

### 3.3. Vault and cert-manager

These technologies are relevant to authentication, authorization, and HTTPS work.

**HashiCorp Vault** manages sensitive information such as database passwords, API keys, service credentials, and encryption keys. It can issue short-lived credentials through supported integrations.

**cert-manager** automates certificate issuance and renewal inside Kubernetes.

```mermaid
flowchart TD
    A["Certificate authority: Let's Encrypt, Vault PKI, enterprise CA"] --> B["cert-manager: request, issue, renew"]
    B --> C[Kubernetes TLS Secret]
    C --> D[.NET REST API]
    C --> E[AI gateway]
```

Applications must support reloading updated certificates or be restarted appropriately. In Azure, Key Vault and AKS Workload Identity can replace some functionality otherwise implemented using Vault.

Documentation: [Vault](https://developer.hashicorp.com/vault/docs) · [cert-manager](https://cert-manager.io/docs/)

---

## 4. Third floor — Access and security

This layer controls how users, applications, and engineers access infrastructure.

### 4.1. Gateway API — Entrance for application traffic

Traditionally, Kubernetes uses Ingress resources to route incoming HTTP requests. Gateway API provides a more expressive and extensible way to configure traffic routing.

```mermaid
flowchart TD
    A[External clients] --> G["Gateway: HTTPS, TLS, routing"]
    G -->|/api| B[REST API]
    G -->|/ai| C[LLM server]
    G -->|/admin| D[Admin portal]
```

Gateway API is a specification. An implementation such as Cilium, Istio, or Envoy Gateway is still required.

The **Gateway API Inference Extension** is designed to optimize routing for generative AI model serving, allowing inference-aware routing based on factors beyond ordinary HTTP load balancing.

Documentation: [Gateway API](https://gateway-api.sigs.k8s.io/) · [Gateway API Inference Extension](https://gateway-api-inference-extension.sigs.k8s.io/)

### 4.2. Keycloak — Identity and access management

Keycloak is an open-source identity provider supporting:

- OpenID Connect (OIDC): an identity layer on top of OAuth 2.0.
- OAuth 2.0: a framework for delegated authorization.
- SAML: XML-based exchange of authentication and authorization information.
- LDAP and Active Directory integration.
- Single sign-on and role-based access.

```mermaid
sequenceDiagram
    participant U as User or client application
    participant K as Keycloak
    participant A as ASP.NET Core REST API
    U->>K: Authenticate / request token using appropriate flow
    K-->>U: Access token (JWT in this example)
    U->>A: Authorization: Bearer access_token
    A->>A: Validate token and enforce authorization
    A-->>U: Authorized response or rejection
```

A JWT access token may contain identity, roles, scopes, and expiration information. The API must validate the token and enforce its own authorization rules.

Keycloak is comparable to Microsoft Entra ID in many identity-provider scenarios, although their capabilities and operational models differ. For on-premises products, Keycloak can also provide a self-hosted OIDC authentication test environment.

Documentation: [Keycloak](https://www.keycloak.org/documentation)

### 4.3. Teleport — Secure infrastructure access

Keycloak primarily handles application and user identities. Teleport specializes in securing access to infrastructure.

Imagine an engineering team needing access to 20 Azure VMs, three Kubernetes clusters, databases, and internal applications. Instead of distributing permanent SSH keys and credentials to every engineer, Teleport can provide centralized access management with short-lived credentials and auditing.

| Technology | Primary responsibility |
|---|---|
| Gateway API | Where incoming application traffic goes |
| Keycloak | Who the user or application is |
| Teleport | Which infrastructure resources an operator can access |
| Vault | How sensitive credentials are stored and issued |
| cert-manager | How TLS certificates are issued and renewed |

Documentation: [Teleport](https://goteleport.com/docs/)

---

## 5. Fourth floor — AI infrastructure

Traditional Kubernetes primarily manages CPU, memory, networking, and storage. AI introduces additional requirements:

- Expensive GPU resources.
- Large model files and substantial GPU memory requirements.
- Distributed model training and high-throughput inference.
- Resource contention between users and teams.
- Secure execution of AI-generated code.

### 5.1. NVIDIA GPU Operator — GPU infrastructure management

Imagine a Kubernetes cluster with four GPU servers. Manually installing NVIDIA drivers, configuring container runtimes, installing device plugins, monitoring GPU health, and maintaining compatible components would be difficult.

GPU Operator automates much of this management.

```mermaid
flowchart TD
    K[Kubernetes control plane] --> O[NVIDIA GPU Operator]
    O --> D[GPU drivers]
    O --> T[Container toolkit]
    O --> P[Device plugin]
    O --> M[GPU monitoring]
    O --> N1[GPU node A: 2 GPUs]
    O --> N2[GPU node B: 2 GPUs]
    O --> N3[GPU node C: 2 GPUs]
    O --> N4[GPU node D: 2 GPUs]
```

Once configured, GPU resources can be requested using Kubernetes YAML.

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: ai-inference
spec:
  containers:
    - name: inference-server
      image: my-inference-server:latest
      resources:
        limits:
          nvidia.com/gpu: 2
```

This requests two NVIDIA GPU resources for the container. Kubernetes can schedule it onto an eligible node with sufficient advertised resources. The image name is a placeholder, and the cluster must have a configured GPU stack.

| Technology | Responsibility |
|---|---|
| CUDA | Enables general-purpose computation using NVIDIA GPUs |
| NVIDIA Device Plugin | Advertises GPUs to Kubernetes |
| NVIDIA Container Toolkit | Enables containers to access GPUs |
| DCGM | GPU health and performance management |
| MIG (Multi-Instance GPU) | Partitions supported GPUs into isolated GPU instances |
| GPU Operator | Automates management of the GPU software stack |

The GPU Operator does not perform model inference itself. An inference engine such as vLLM is still required.

Documentation: [NVIDIA GPU Operator](https://docs.nvidia.com/datacenter/cloud-native/gpu-operator/)

### 5.2. Kueue — AI workload queue management

Pronounced like the English word *queue*.

Imagine a company with eight GPUs, but three engineering teams want to use them simultaneously.

| Team | Workload | Required GPUs |
|---|---|---:|
| Team A | Model training | 4 |
| Team B | Model evaluation | 3 |
| Team C | Fine-tuning | 4 |
| **Total** | | **11** |

Only eight GPUs are available. Who should be allowed to start working?

Kueue provides workload admission, resource quotas, priorities, and resource-sharing mechanisms. The Kubernetes scheduler still performs actual pod placement in the usual workflow.

```mermaid
flowchart TD
    A[Team A: 4 GPUs] --> Q[Kueue: admission and quota management]
    B[Team B: 3 GPUs] --> Q
    C[Team C: 4 GPUs] --> Q
    Q -->|Admitted| S[Kubernetes scheduler]
    Q -->|Waiting| W[Pending workloads]
    S --> N[Eligible GPU nodes]
    N -.->|Capacity released| Q
```

#### Example workload scheduling scenarios

The following table replaces the original interactive simulator with equivalent static examples. It assumes sequential allocation with jobs that do not fit skipped, adequate eligible node capacity, and no other constraints.

| Capacity | Priority order | Admitted | Waiting | Allocated |
|---:|---|---|---|---:|
| 4 GPUs | A, B, C | A | B, C | 4 / 4 |
| 4 GPUs | C, A, B | C | A, B | 4 / 4 |
| 8 GPUs | A, B, C | A, B | C | 7 / 8 |
| 8 GPUs | C, A, B | C, A | B | 8 / 8 |
| 12 GPUs | A, B, C | A, B, C | None | 11 / 12 |
| 12 GPUs | C, A, B | C, A, B | None | 11 / 12 |

Actual Kueue behavior depends on queue configuration, quotas, workload priorities, and scheduling constraints.

#### Application to automated testing

Kueue is not limited to AI. It is useful for batch processing, scientific computing, performance benchmarking, and automated testing.

Suppose you have 100 automated test jobs but enough computing resources for only 20 concurrent tests. Kueue could help control:

- How many tests are admitted concurrently, through resource quotas and workload requests.
- Which release-validation jobs have higher priority.
- How much capacity each engineering team receives.
- How unused capacity is shared.

You can experiment with Kueue using CPU-based Kubernetes test workloads without purchasing GPUs.

Documentation: [Kueue](https://kueue.sigs.k8s.io/)

### 5.3. gVisor and Kata Containers — Secure AI execution

Imagine an AI agent generates Python code to analyze test results. The program could read files, access the network, create processes, or consume resources. How can it execute without exposing infrastructure unnecessarily?

The answer is **sandboxing**: a restricted execution environment that limits what a program can access.

```mermaid
flowchart TB
    subgraph Traditional[Traditional container: runc]
        A1[Application] --> K1[Host kernel]
        K1 --> H1[Hardware]
    end
    subgraph GVisor[gVisor: runsc]
        A2[Application] --> G[User-space application kernel]
        G --> K2[Host kernel]
        K2 --> H2[Hardware]
    end
    subgraph Kata[Kata Containers]
        A3[Application] --> GK[Guest Linux kernel inside lightweight VM]
        GK --> HV[Hypervisor]
        HV --> K3[Host virtualization stack]
        K3 --> H3[Hardware]
    end
```

- **Traditional containers:** Share the host operating system kernel and rely on namespaces and cgroups for isolation.
- **gVisor:** Originally developed at Google, introduces a separate application kernel that handles many application system calls, reducing direct exposure to the host kernel.
- **Kata Containers:** Uses lightweight virtual machines with separate guest kernels, adding a hardware virtualization-based isolation boundary.

| Feature | Traditional container | gVisor | Kata |
|---|---|---|---|
| Isolation mechanism | OS-level | Application kernel | Hardware virtualization |
| Separate guest kernel | No | Emulated application kernel | Yes |
| Startup overhead | Low | Generally low | Generally higher |
| Memory overhead | Low | Low to moderate | Generally higher |
| Linux compatibility | High | Some limitations | Generally high |
| Untrusted code execution | Requires careful controls | Good candidate | Good candidate |
| AI agent sandboxing | Requires careful controls | Suitable | Suitable |

Neither gVisor nor Kata provides absolute security. You still need network restrictions, resource limits, filesystem isolation, credential isolation, and appropriate security policies. Performance and compatibility vary by workload and configuration.

#### Why Kata is relevant to test infrastructure

Kata is worth investigating when you want to run multiple isolated Linux test environments on one eligible Azure worker node instead of repeatedly provisioning independent VMs.

```mermaid
flowchart TD
    A[Azure AKS worker node] --> K[Kubernetes + containerd + Kata runtime]
    K --> V1[Lightweight VM: test environment A]
    K --> V2[Lightweight VM: test environment B]
    K --> V3[Lightweight VM: test environment C]
    K --> V4[Lightweight VM: test environment D]
```

Microsoft provides Kata-based pod sandboxing in AKS on supported configurations. Verify availability and requirements for your node type, region, and AKS version before implementation.

**Important limitation:** Kata is not a direct replacement for a complete Windows, Ubuntu, Debian, ARM64, and AMD64 test VM matrix. It is better suited to isolated Linux container workloads. Full OS installation, Windows services, different kernel versions, or system-level behavior may still require conventional VMs.

Documentation: [gVisor](https://gvisor.dev/) · [Kata Containers](https://katacontainers.io/) · [AKS documentation](https://learn.microsoft.com/en-us/azure/aks/)

---
## 6. What is missing from the original architecture?

The original image provides a good infrastructure overview, but it does not include everything required to build a production AI platform. In particular, it is missing the actual model-serving and application layers.

| Missing technology | Purpose |
|---|---|
| vLLM | High-performance LLM inference |
| KServe | Kubernetes-native model deployment and serving |
| llm-d | Distributed LLM inference infrastructure |
| PyTorch | Model training and computation |
| Ray | Distributed AI and Python computation |
| Kubeflow | Machine learning workflows |
| MLflow | Experiment tracking and model management |
| Qdrant / pgvector | Vector search for RAG applications |
| OpenTelemetry | Distributed tracing and observability |
| KEDA / HPA | Workload autoscaling |
| Kyverno / OPA | Infrastructure security policy enforcement |

KServe and the Gateway API Inference Extension are particularly interesting because they help integrate scalable model serving into Kubernetes-native infrastructure.

### Expanded AI platform architecture

```mermaid
flowchart TD
    A["Application layer<br/>AI agents · RAG applications · .NET / Python APIs"]
    B["AI model and inference layer<br/>vLLM · KServe / llm-d · PyTorch / Ray"]
    C["Access and identity layer<br/>Gateway API · Keycloak / Entra · Teleport"]
    D["AI resource management<br/>GPU Operator · Kueue · KEDA / HPA"]
    E["Operations and security<br/>Helm / Argo CD · Prometheus / Grafana<br/>Vault / cert-manager"]
    F["Runtime and infrastructure<br/>containerd / Kata · Cilium / Istio<br/>Ceph / Cloud Storage"]
    K[Kubernetes]
    H["CPU / GPU · Memory / Storage · Physical network"]
    A --> B --> C --> D --> E --> F --> K --> H
```

| Layer | Primary purpose |
|---|---|
| Application | Business functionality |
| AI model and inference | Model execution and distributed computing |
| Access and identity | Traffic routing and identity |
| AI resource management | GPU allocation, admission and scaling |
| Operations and security | Deployment, monitoring and credentials |
| Runtime and infrastructure | Networking, isolation and persistence |

This is a suggested conceptual architecture, not an official Kubernetes reference architecture or a requirement to install every component. The ordering represents a conceptual stack rather than a literal data flow.

---

## 7. Practical project: AI-powered test infrastructure

Rather than studying every technology independently, build an **AI-powered test infrastructure management platform**.

An engineer already experienced with Azure VMs, Kubernetes, industrial simulators, REST APIs, and automated testing can apply AI technologies to a familiar problem domain.

```mermaid
flowchart TD
    U["Software engineer: Run the Modbus regression tests and analyze failures"]
    U --> A["AI agent: .NET / Python<br/>Planning · Tool calling · Result analysis"]
    A --> L[LLM server: vLLM]
    A --> R[Knowledge base: RAG / Qdrant]
    A --> E[Execution tools: Azure / Kubernetes APIs]
    E --> P[Deterministic authorization and approval policies]
    P --> M["Test environment manager<br/>Provisioning · Scheduling · Monitoring · Cleanup"]
    M --> V["Azure VMs: full-platform testing<br/>Windows · Ubuntu · Debian · AMD64 / ARM64"]
    M --> K["AKS: containerized workloads<br/>Modbus simulators · Linux test jobs<br/>Kata sandboxes · AI inference"]
    V --> S["Persistent results and observability<br/>Prometheus · Grafana · Azure Blob Storage · Test reports"]
    K --> S
    S -.-> A
```

### Responsibilities

| Component | Responsibility |
|---|---|
| AI agent | Interpret requests, plan workflows, invoke approved tools, analyze results |
| LLM inference server | Execute language models |
| RAG knowledge base | Retrieve relevant documentation, prior failures, and troubleshooting knowledge |
| Execution tools | Expose controlled operations through Azure and Kubernetes APIs |
| Test environment manager | Provision environments, schedule work, monitor status, and clean up |
| Azure VMs | Full OS, architecture, installer, and platform-specific validation |
| AKS | Containerized simulators, Linux test jobs, sandboxes, and inference workloads |
| Observability and storage | Collect metrics, logs, and test reports independently of temporary environments |

### Example workflow

1. The engineer requests a regression test run and failure analysis.
2. The AI agent interprets the request and retrieves relevant documentation through RAG (retrieval-augmented generation).
3. It generates a test plan and requests the necessary computing resources through approved tools.
4. The environment manager provisions Azure VMs or Kubernetes jobs, depending on test requirements. Kueue can manage admission for supported Kubernetes workloads.
5. Test runners execute the approved operations.
6. Logs, metrics, and reports are collected in persistent storage.
7. The agent analyzes failures and recommends potential fixes.
8. The environment manager cleans up temporary infrastructure while retaining the required results.

Privileged operations should remain behind deterministic access policies and approval mechanisms rather than giving the AI agent unrestricted infrastructure access. The execution layer should enforce authorization regardless of what the model requests.

This single project covers AI agents, LLM inference, RAG, distributed systems, cloud infrastructure, security, observability, and platform engineering.

---

## 8. What should you study first?

The following scores represent the original explanation's subjective learning priorities for an experienced .NET and Azure engineer transitioning into AI engineering. They are not industry adoption statistics or employment forecasts.

| Technology | Suggested priority (out of 100) |
|---|---:|
| Kubernetes internals | 100 |
| vLLM / LLM inference | 100 |
| AI agent engineering | 100 |
| GPU architecture / CUDA | 95 |
| Cilium / eBPF | 95 |
| Kueue | 90 |
| Kata / gVisor | 90 |
| Prometheus / Grafana | 85 |
| Helm / Argo CD | 85 |
| Gateway API | 80 |
| KServe / llm-d | 80 |
| Keycloak / OIDC | 75 |
| Istio Ambient | 65 |
| Vault / cert-manager | 65 |
| Teleport | 50 |
| Rook-Ceph | 50 |

## 9. Six-month learning roadmap

Assuming approximately one hour of study per day.

| Month | Topics | Hands-on project |
|---|---|---|
| 1 | Kubernetes internals, containerd, Linux networking, CNI | Build a local Kubernetes cluster |
| 2 | eBPF, XDP, Cilium, Hubble | Build a secure simulator network |
| 3 | GPU architecture, CUDA fundamentals, GPU Operator, vLLM | Deploy a self-hosted LLM |
| 4 | Kueue, KServe, Gateway API, inference performance | Build a shared inference platform |
| 5 | AI agents, tool calling, RAG, gVisor, Kata | Build a sandboxed AI agent |
| 6 | Helm, Argo CD, observability, security and integration | Complete the AI test infrastructure platform |

You do not need to become a CUDA kernel programmer or AI model researcher to begin this career transition. Initially, focus on understanding how AI workloads execute and how to deploy, scale, secure, monitor, and optimize them.

The roadmap assumes access to appropriate hardware or cloud resources for the GPU exercises. It is a suggested plan, not a guarantee that all topics can be mastered in six months.

---

## 10. Long-term career opportunities

The original image essentially describes the convergence of three engineering fields:

```mermaid
flowchart TD
    S["Software engineering<br/>.NET · Python · Distributed systems"]
    I["Infrastructure engineering<br/>Kubernetes · Cloud · Networking"]
    A["Artificial intelligence<br/>LLMs · GPUs · Agents"]
    S --> P[AI Systems and Platform Engineering]
    I --> P
    A --> P
```

| Career path | Primary focus | Suggested fit for this background |
|---|---|---|
| AI Research Scientist | Developing new models and algorithms | Lower |
| ML Engineer | Training and deploying models | Good |
| AI Application Engineer | RAG, agents, AI applications | Very good |
| AI Infrastructure Engineer | GPUs, Kubernetes, networking | Excellent |
| AI Platform Engineer | Shared enterprise AI platforms | Excellent |
| AI Systems Engineer | Inference, distributed computing, performance | Excellent |
| AI Security Engineer | AI isolation, identity, workload security | Very good |

**Recommendation:** Target AI Systems Engineering or AI Platform Engineering, with a specialization in agentic AI infrastructure.

The advantage is that you would not be abandoning existing software engineering expertise and starting over. You would be extending it into GPU computing, distributed AI inference, intelligent automation, and secure execution environments.

These infrastructure skills are likely to remain useful even as individual AI models, frameworks, and agent development tools change over the next ten years. That is a career judgment, not a guaranteed prediction.

---

## 11. Official documentation

These links provide starting points for further study. This document is a conversion of the prior explanation, not a fresh audit of project versions, cloud availability, or compatibility.

| Area | Documentation |
|---|---|
| Kubernetes | [Kubernetes documentation](https://kubernetes.io/docs/) |
| Container runtime | [containerd](https://containerd.io/) · [Kubernetes runtimes](https://kubernetes.io/docs/setup/production-environment/container-runtimes/) |
| Networking | [Cilium](https://docs.cilium.io/) · [Istio Ambient](https://istio.io/latest/docs/ambient/) |
| Storage | [Rook](https://rook.io/docs/rook/latest-release/Getting-Started/intro/) · [Ceph](https://docs.ceph.com/) |
| GitOps and deployment | [Helm](https://helm.sh/docs/) · [Argo CD](https://argo-cd.readthedocs.io/) |
| Observability | [Prometheus](https://prometheus.io/docs/) · [Grafana](https://grafana.com/docs/) · [OpenTelemetry](https://opentelemetry.io/docs/) |
| Secrets and certificates | [Vault](https://developer.hashicorp.com/vault/docs) · [cert-manager](https://cert-manager.io/docs/) |
| Gateway | [Gateway API](https://gateway-api.sigs.k8s.io/) · [Inference Extension](https://gateway-api-inference-extension.sigs.k8s.io/) |
| Identity and access | [Keycloak](https://www.keycloak.org/documentation) · [Teleport](https://goteleport.com/docs/) |
| GPU management | [NVIDIA GPU Operator](https://docs.nvidia.com/datacenter/cloud-native/gpu-operator/) · [CUDA](https://docs.nvidia.com/cuda/) |
| Workload admission | [Kueue](https://kueue.sigs.k8s.io/) |
| Sandboxing | [gVisor](https://gvisor.dev/) · [Kata Containers](https://katacontainers.io/) |
| Inference | [vLLM](https://docs.vllm.ai/) · [KServe](https://kserve.github.io/website/) · [llm-d](https://llm-d.ai/) |
| AI computation | [PyTorch](https://pytorch.org/docs/) · [Ray](https://docs.ray.io/) |
| ML workflows | [Kubeflow](https://www.kubeflow.org/docs/) · [MLflow](https://mlflow.org/docs/latest/) |
| Retrieval | [Qdrant](https://qdrant.tech/documentation/) · [pgvector](https://github.com/pgvector/pgvector) |
| Autoscaling | [KEDA](https://keda.sh/docs/) · [Kubernetes HPA](https://kubernetes.io/docs/tasks/run-application/horizontal-pod-autoscale/) |
| Security policies | [Kyverno](https://kyverno.io/docs/) · [OPA](https://www.openpolicyagent.org/docs/) |
| Azure | [AKS documentation](https://learn.microsoft.com/en-us/azure/aks/) |

---

*Format note: The original interactive visualizations have been converted to Mermaid diagrams and static Markdown tables so the guide remains readable as a standalone file. Mermaid diagrams render in compatible Markdown viewers; other viewers display their source code. All example metrics and workload allocations are illustrative.*
