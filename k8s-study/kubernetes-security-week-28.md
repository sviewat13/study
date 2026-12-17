# Kubernetes Security Study Guide — Week 28: Host Hardening, seccomp, and AppArmor

**Audience:** Kubernetes security learner · **Time:** 1 hour/day · **Plan:** Month 7, Week 4

## Goal

Understand node operating-system hardening and apply least-privilege syscall and mandatory-access controls to workloads where the node runtime supports them.

| Day | Focus |
|---|---|
| 1 | Host and container boundary |
| 2 | Linux host hardening checklist |
| 3 | seccomp concepts |
| 4 | RuntimeDefault seccomp profile |
| 5 | AppArmor concepts and support |
| 6 | Validate effective restrictions |
| 7 | Review |

## Safety and prerequisites

Host hardening and AppArmor profile loading require Linux-node access. Managed clusters and kind may restrict or abstract these controls. Do not disable security modules or change host profiles on shared systems. Use a disposable Linux VM and the runtime’s official documentation.

## Day 1 — Host boundary

Containers share the host kernel. A container escape or dangerous host mount can affect the node. Threat-model node access, patching, SSH, runtime socket, kubelet, kernel, audit/logging, and workload privileges.

## Day 2 — Host checklist

Review an OS-specific secure configuration: supported patch level, restricted administrative access, firewall, time synchronization, disk/log capacity, service minimization, runtime and kubelet configuration, and backup/monitoring. Use CIS guidance appropriate to your distro and Kubernetes environment; do not blindly apply settings that can break the cluster.

## Day 3 — seccomp

seccomp filters system calls available to a process. A restrictive profile reduces kernel attack surface but must permit the application’s required calls. Prefer runtime default or a tested profile; do not create a profile that silently breaks app functionality.

## Day 4 — RuntimeDefault

Example Pod security context:

```yaml
spec:
  securityContext:
    seccompProfile:
      type: RuntimeDefault
  containers:
    - name: app
      image: nginx:stable-alpine
```

Apply only in a disposable cluster, then inspect Pod YAML and runtime events. Support depends on Kubernetes/runtime versions.

## Day 5 — AppArmor

AppArmor is a Linux mandatory access control system. Kubernetes can select a loaded AppArmor profile where supported. A profile must be installed on the node and compatible with the runtime; a manifest annotation does not create/load a profile.

Inspect host support with approved read-only OS commands such as `aa-status` where installed. Do not modify profiles on a shared node.

## Day 6 — Validate controls

Record node OS, kernel, runtime, seccomp/AppArmor support, Pod configuration, and application behavior. Verify both that the workload starts and that the intended profile is applied; distinguish API acceptance from runtime enforcement.

## Day 7 — Review

Explain seccomp vs AppArmor, identify their prerequisites, and write a safe rollout/rollback plan. Remove only the lab workload/namespace.

## Check yourself

1. What does seccomp restrict?
2. Does an AppArmor annotation install a profile?
3. Why test application behavior after applying a profile?

**Answers:** System calls. No; the profile must be loaded on the node. Incorrect restrictions can break legitimate app operations.

## References

- [Restrict a container’s access to resources with seccomp](https://kubernetes.io/docs/tutorials/security/seccomp/)
- [Linux kernel security constraints](https://kubernetes.io/docs/concepts/security/linux-kernel-security-constraints/)
- [AppArmor documentation](https://kubernetes.io/docs/tutorials/security/apparmor/)
