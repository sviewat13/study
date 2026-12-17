# Kubernetes Security Study Guide — Week 27: NetworkPolicy, TLS, API Access, and Node Exposure

**Audience:** Kubernetes security learner · **Time:** 1 hour/day · **Plan:** Month 7, Week 3

## Goal

Map network trust boundaries, limit workload communication, understand TLS roles, and identify unnecessary API/node exposure.

| Day | Focus |
|---|---|
| 1 | Traffic flow and exposure map |
| 2 | NetworkPolicy selectors and default deny |
| 3 | Validate allowed and denied traffic |
| 4 | TLS termination and certificate identity |
| 5 | API server and kubelet exposure |
| 6 | Review and document controls |
| 7 | Cleanup and review |

## Setup and safety

Use a disposable cluster `week27` with a NetworkPolicy-enforcing CNI for behavioral testing. Verify enforcement before relying on results; kind’s default network may not enforce NetworkPolicy. Do not change API server or node firewall settings outside disposable infrastructure.

## Day 1 — Draw the traffic map

For a web app and backend, list callers, destinations, ports, namespace, and whether traffic is ingress or egress. Mark external entry points, API server access, kubelet/node management, DNS, and metrics.

## Day 2 — NetworkPolicy

Study the policy shape:

```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata:
  name: web-ingress
  namespace: week27
spec:
  podSelector:
    matchLabels:
      app: web
  policyTypes: ["Ingress"]
  ingress:
    - from:
        - podSelector:
            matchLabels:
              app: gateway
      ports:
        - protocol: TCP
          port: 8080
```

It selects destination Pods labeled `app: web`, allowing matching source Pods in the same namespace on TCP 8080. Namespace selectors and pod selectors can be combined; placement matters. Policies are additive.

## Day 3 — Test behavior

On the verified policy-capable lab, deploy labeled client and web Pods, apply a policy, then test one allowed and one denied connection. Confirm the CNI, use events/logs and repeat from clean baseline. A successfully created policy object alone proves no packet filtering.

## Day 4 — TLS

TLS protects traffic in transit and authenticates a peer when certificates and hostnames are validated. Identify where TLS terminates (ingress, gateway, application, or external load balancer), where plaintext begins, and how certificates are provisioned/rotated. Avoid disabling verification with `curl -k` as a “fix.”

## Day 5 — API and node exposure

Review API server endpoint access, authentication and authorization, audit policy, firewall/security-group scope, kubelet ports, and node SSH/control access. Managed providers may own some settings. Use provider documentation and read-only inspection; do not probe systems outside your authorization.

## Day 6 — Control validation

For each control, record intended flow, enforced mechanism, test from allowed source, test from denied source, evidence, and owner. Include DNS and required egress so a default-deny policy does not accidentally break essential operations.

## Day 7 — Review

Present your traffic map and explain where TLS terminates, what is blocked, and how you proved it. Remove only namespace `week27` after confirming context.

## Check yourself

1. Does NetworkPolicy always enforce itself?
2. What does TLS certificate validation establish?
3. Why include DNS in egress analysis?

**Answers:** No, CNI support is required. It helps verify peer identity and trust chain. Workloads may require DNS to resolve service names.

## References

- [Network Policies](https://kubernetes.io/docs/concepts/services-networking/network-policies/)
- [Kubernetes security checklist](https://kubernetes.io/docs/concepts/security/security-checklist/)
- [TLS in Kubernetes](https://kubernetes.io/docs/reference/access-authn-authz/certificate-signing-requests/)
