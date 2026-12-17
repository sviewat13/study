# Kubernetes Security Certification Study Plan

**Starting point:** Kubernetes beginner  
**Study commitment:** 1 hour a day, approximately 7 hours a week  
**Recommended duration:** 9 months, with flexibility to extend to 10–12 months  
**Certification path:** CKA → CKS  
**Plan prepared:** October 18, 2026

## 1. Certification goal and realistic timeline

Aim to pass the Certified Kubernetes Administrator (CKA) exam around month 6, then the Certified Kubernetes Security Specialist (CKS) exam around month 9. These are planning estimates; practical readiness should determine your exam dates.

At one hour a day, six months provides approximately 180 study hours and nine months approximately 270 hours. A beginner should allow time for troubleshooting and repeating labs.

| Certification | What it demonstrates | Role in this plan |
|---|---|---|
| Kubernetes and Cloud Native Security Associate (KCSA) | Beginner security knowledge; multiple-choice exam; no prerequisites | Optional earlier security credential |
| Certified Kubernetes Administrator (CKA) | Practical Kubernetes administration | Required before CKS |
| Certified Kubernetes Security Specialist (CKS) | Practical Kubernetes security | Final target |

You must pass CKA before attempting CKS. Both CKA and CKS are two-hour practical command-line exams. KCSA is optional and does not replace the CKA prerequisite.

## 2. Daily and weekly routine

Use the same sequence for every day in the weekly guides. Read the day’s goal first, then move from explanation to practice and evidence. A day is complete when you can show what you did and explain why the result is correct, not just when the commands have run.

| Daily time | Step | What to do |
|---|---|---|
| 5 minutes | Recall | Without notes, summarize the previous topic or repeat one small task. On Day 1, write what you already know and what you expect to learn. |
| 10 minutes | Understand | Read the day’s concept. Write a plain-language explanation of the main idea and identify the Kubernetes resource, component, or Linux/network behavior involved. |
| 30 minutes | Practice | Follow the day’s hands-on task. If the day is conceptual or review-focused, produce an artifact instead: a diagram, manifest, command sequence, threat model, troubleshooting record, or timed task result. |
| 10 minutes | Verify and explain | Compare the result with the expected state. Use an observable check such as resource status, output, a positive/negative test, or a documented limitation. Explain what the evidence proves and what it does not prove. |
| 5 minutes | Record | Note the result, one thing that failed or surprised you, its cause, and what you will repeat. |

### A simple structure for each day

Use these prompts when a daily section is brief or does not include every step explicitly:

1. **Goal:** What should I understand or be able to do by the end of this session?
2. **Explain:** What is the concept, and how would I describe it without copying the guide?
3. **Hands-on:** What will I create, inspect, change, troubleshoot, or document?
4. **Verify:** What evidence confirms the result? What negative case or limitation should I check?
5. **Teach back:** Can I explain the steps, the reason for them, and one likely failure without looking at the instructions?

For safety-sensitive tasks, confirm the cluster context, namespace, and target before making changes. Use a disposable lab where the guide calls for one; never improvise destructive actions on a shared or production cluster.

Each week:

- Four days: learn and practice new topics.
- Two days: repeat tasks, deliberately introduce failures, and troubleshoot.
- One day: review or catch up.

Avoid using the whole hour for videos. Occasionally reserve two consecutive hours for a full mock exam, combining two days’ study time if necessary. The actual CKA and CKS exams also require a two-hour block, plus check-in time.

## 3. Months 1–6: Kubernetes foundation and CKA

Each month below contains four core study weeks. Use extra calendar days for review, missed sessions, and repeating difficult labs.

### Month 1: Linux, containers, and lab setup

- [ ] Week 1: Linux files, permissions, processes, services, and logs.
- [ ] Week 2: IP addresses, ports, DNS, HTTP/TLS; practice `curl` and `ss`.
- [ ] Week 3: Container images, containers, volumes, and networking.
- [ ] Week 4: YAML, Kubernetes architecture, `kubectl`, and local cluster setup.

**Milestone:** Build and run a container, deploy it to Kubernetes, and inspect its logs.

### Month 2: Everyday Kubernetes

- [ ] Week 1: Pods, namespaces, labels, and selectors.
- [ ] Week 2: Deployments, replicas, rolling updates, and rollbacks.
- [ ] Week 3: Services, DNS, and application connectivity.
- [ ] Week 4: ConfigMaps, Secrets, health probes, resource requests, and limits.

**Milestone:** Deploy an application, expose it, configure it, update it, and roll it back.

### Month 3: Networking, storage, and scheduling

- [ ] Week 1: Pod networking, Services, endpoints, and DNS troubleshooting.
- [ ] Week 2: Ingress, Gateway API, and NetworkPolicy.
- [ ] Week 3: PersistentVolumes, PersistentVolumeClaims, and StorageClasses.
- [ ] Week 4: Scheduling, taints, tolerations, affinity, and autoscaling.

**Milestone:** Deploy a persistent application and diagnose connectivity, storage, and scheduling failures.

### Month 4: Cluster administration

- [ ] Week 1: Build a cluster with `kubeadm`; understand control-plane components and high availability.
- [ ] Week 2: Node maintenance, draining nodes, and cluster upgrades.
- [ ] Week 3: etcd backup/restore, certificates, kubeconfig, and role-based access control (RBAC).
- [ ] Week 4: Helm, Kustomize, custom resource definitions (CRDs), and operators.

**Milestone:** Build a small cluster, maintain a node, and practice restoring a backup.

### Month 5: Troubleshooting

- [ ] Week 1: Pending Pods, crashing Pods, and image failures.
- [ ] Week 2: Broken Services, DNS, and network policies.
- [ ] Week 3: Failed nodes and control-plane components.
- [ ] Week 4: Storage, permissions, and resource problems.

**Milestone:** Diagnose unfamiliar failures using events, logs, resource inspection, and node tools.

### Month 6: CKA preparation

- [ ] Week 1: Review every objective in the current CKA curriculum and identify gaps.
- [ ] Week 2: Complete timed labs mixing administration topics.
- [ ] Week 3: Take a mock exam, then practice the tasks you missed.
- [ ] Week 4: Take another mock, review weak areas, and attempt CKA if ready.

**Milestone:** Complete administration tasks under time pressure without following a walkthrough.

**Decision point:** If common tasks still require step-by-step instructions, add another month of practice before taking CKA. Shift the security phase accordingly.

## 4. Months 7–9: Kubernetes security and CKS

Start this phase after completing the administration foundation. Pass CKA before attempting CKS.

### Month 7: Access and cluster hardening

- [ ] Week 1: Threat modeling and CIS benchmark checks.
- [ ] Week 2: Least-privilege RBAC and service accounts.
- [ ] Week 3: NetworkPolicy, TLS, API access, and node exposure.
- [ ] Week 4: Host hardening, seccomp, and AppArmor.

**Milestone:** Restrict a workload’s permissions and connectivity, then verify both allowed and denied actions.

### Month 8: Workloads and supply chain

- [ ] Week 1: Pod Security Standards and admission controls.
- [ ] Week 2: Secrets, non-root containers, read-only filesystems, and Linux capabilities.
- [ ] Week 3: Small images, vulnerability scanning, software bills of materials (SBOMs), and artifact signatures.
- [ ] Week 4: Isolation techniques and Pod-to-Pod encryption.

**Milestone:** Harden an application and document how you validated each protection.

### Month 9: Detection and CKS preparation

- [ ] Week 1: Kubernetes audit logging and runtime detection.
- [ ] Week 2: Investigate suspicious activity and repair weaknesses.
- [ ] Week 3: Complete timed security labs and a mock exam.
- [ ] Week 4: Fix weak areas and attempt CKS if ready.

**Milestone:** Investigate and correct security problems independently under time pressure.

### Optional months 10–12

Use additional time for difficult security topics, broader troubleshooting practice, or an exam retake. Repeat the labs that exposed weaknesses rather than restarting the entire course.

## 5. Lab environment

Use the existing three-node Hyper-V lab for Week 13 onward when exercises require node access, kubeadm, etcd, or host administration:

| Hyper-V VM | Static IP | Week 13 role |
|---|---|---|
| `ubuntu1` | `192.168.250.11` | kubeadm control plane |
| `ubuntu2` | `192.168.250.12` | Worker 1 |
| `ubuntu3` | `192.168.250.13` | Worker 2 |

The VMs use the internal `K8sLab` switch, gateway/NAT `192.168.250.1`, and subnet `192.168.250.0/24`. Keep these addresses and hostnames consistent with the Week 13 guide. The three VMs share one physical laptop, so this is not host-level high availability. This initial topology has one control plane; it is not an HA control plane.

Some later weekly guides intentionally use disposable kind clusters for isolated API-object or security exercises. Follow each guide's lab setup and context checks; do not silently substitute the kubeadm cluster for a disposable cluster, especially for destructive or cluster-wide tasks.

For NetworkPolicy practice, ensure your cluster’s network plugin enforces policies. Test both permitted and blocked traffic.

Use one small application throughout the plan, such as a simple API and database. Gradually add:

- Persistent storage and application configuration.
- Health probes, resource requests, and limits.
- Service accounts and least-privilege permissions.
- Network restrictions and TLS.
- Hardened containers and image checks.
- Audit logging and runtime detection.

Keep manifests, troubleshooting notes, and verification commands together so you can rebuild the lab.

## 6. Learning resources

### Free starting resources

- [Introduction to Kubernetes — LFS158](https://training.linuxfoundation.org/training/introduction-to-kubernetes/)
- [Kubernetes Basics](https://kubernetes.io/docs/tutorials/kubernetes-basics/)
- [Kubernetes documentation](https://kubernetes.io/docs/)

### Structured courses

- **CKA preparation:** Kubernetes Fundamentals — LFS258.
- **CKS preparation:** Kubernetes Security Essentials — LFS260.

Choose one main course for each phase and use documentation to fill gaps. Near each exam, use the included simulator if your purchased package provides one.

### Official certification references

- [CKA requirements and curriculum](https://training.linuxfoundation.org/certification/certified-kubernetes-administrator-cka/)
- [CKS requirements and curriculum](https://training.linuxfoundation.org/certification/certified-kubernetes-security-specialist/)
- [KCSA requirements](https://training.linuxfoundation.org/certification/kubernetes-and-cloud-native-security-associate-kcsa/)
- [CKA, CKAD, and CKS FAQ](https://docs.linuxfoundation.org/tc-docs/certification/faq-cka-ckad-cks)

Certification requirements, curricula, exam versions, and packages can change. Recheck the official pages before purchasing and before the final preparation month.

## 7. Your first week

| Day | One-hour task |
|---|---|
| 1 | Learn what Kubernetes solves and how a cluster is organized. |
| 2 | Practice Linux file navigation, permissions, and editing. |
| 3 | Practice processes, `systemctl`, and `journalctl`. |
| 4 | Practice ports, DNS, `curl`, and `ss`. |
| 5 | Run a container; inspect its logs and configuration. |
| 6 | Practice YAML indentation, lists, and key/value pairs. |
| 7 | Review and repeat the week’s tasks without instructions. |

## 8. Progress tracker

| Checkpoint | Target | Completed date | Notes / gaps |
|---|---|---|---|
| Container and first Kubernetes deployment | End of month 1 | | |
| Application deployment and rollback | End of month 2 | | |
| Networking, storage, and scheduling labs | End of month 3 | | |
| Cluster maintenance and backup restore | End of month 4 | | |
| Independent troubleshooting | End of month 5 | | |
| CKA readiness and exam | Around month 6 | | |
| Access and hardening labs | End of month 7 | | |
| Workload and supply-chain security labs | End of month 8 | | |
| CKS readiness and exam | Around month 9 | | |

### Daily study note template

```text
Date:
Day / topic:
Goal:
My explanation (in my own words):
Hands-on artifact or task:
Expected result:
Evidence / verification:
What the evidence does not prove:
What failed or surprised me, and why:
Teach-back: explain the task without notes:
What I should repeat next time:
```

**Overall target:** CKA around month 6, CKS around month 9, with practical readiness deciding the actual exam dates.
