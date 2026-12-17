# Kubernetes Study Guide — Week 18: Broken Services, DNS, and Network Policies

**Audience:** Kubernetes learner · **Time:** 1 hour/day · **Plan:** Month 5, Week 2

## Goal

Diagnose application connectivity by separating DNS, Service selection, backend readiness, ports, and NetworkPolicy/CNI enforcement.

| Day | Focus |
|---|---|
| 1 | Connectivity troubleshooting layers |
| 2 | Service selectors and EndpointSlices |
| 3 | DNS diagnosis |
| 4 | Port and targetPort mismatch |
| 5 | NetworkPolicy behavior and CNI caveats |
| 6 | Combined break/fix lab |
| 7 | Review challenge |

## Lab setup

Use Linux, Docker, `kubectl`, and a disposable kind cluster `week18`; create it with `kind create cluster --name week18` only if absent. Verify context `kind-week18` before proceeding and stop if it differs. Create namespace `week18`. Policy enforcement is CNI-dependent. Do not claim a policy works until allowed and denied traffic has been tested on a plugin that enforces it.

```bash
mkdir -p ~/k8s-study/week18
cd ~/k8s-study/week18
kubectl config current-context
kubectl create namespace week18
```

Continue only in context `kind-week18`.

## Day 1 — Trace the request path

For client → Service → Pod, check in order:

1. Client Pod is running and can make requests.
2. Service DNS resolves.
3. Service selector matches ready Pod labels.
4. EndpointSlice has usable backends.
5. `port`/`targetPort` matches the application listener.
6. Policies and CNI allow the flow.

Do not start by changing the CNI or disabling policies.

### Hands-on: Follow a request from the client to Nginx

Run these commands in the Linux/WSL shell from Lab setup. Start with `kubectl config current-context` and continue only if it prints `kind-week18`. The namespace `week18` must already exist. Save the [Day 2 manifest](#day-2--service-selector-and-endpoints) as `app.yaml` now; the same Deployment and Service are reused throughout the week.

```bash
kubectl --context kind-week18 apply -f app.yaml
kubectl --context kind-week18 -n week18 rollout status deployment/web --timeout=120s
```

Expect `deployment "web" successfully rolled out`. If rollout times out, inspect `kubectl --context kind-week18 -n week18 get pods -l app=web` before testing the request path.

#### 1. Check that the client Pod is running

If the `client` Pod does not already exist, run the first command to create it. Run the other two commands either way.

```bash
kubectl --context kind-week18 -n week18 run client --image=busybox:1.36 --restart=Never --command -- sleep 3600
kubectl --context kind-week18 -n week18 wait --for=condition=Ready pod/client --timeout=120s
kubectl --context kind-week18 -n week18 exec client -- sh -c 'command -v nslookup; command -v wget'
```

Look for `pod/client condition met` and paths for `nslookup` and `wget`. This verifies that you can run the test tools inside the client. It does not test the Service yet.

#### 2. Check that Service DNS resolves

```bash
kubectl --context kind-week18 -n week18 exec client -- nslookup web
kubectl --context kind-week18 -n week18 get service web
```

Compare the answer for `web` with the Service's `CLUSTER-IP`. In `nslookup` output, the address beside `Server` is the DNS resolver, not the Service address. A matching answer confirms name resolution, even if HTTP later fails.

#### 3. Compare the Service selector with the Pod labels and readiness

```bash
kubectl --context kind-week18 -n week18 describe service web
kubectl --context kind-week18 -n week18 get pods --show-labels
```

Look for `Selector: app=web` on the Service and `app=web` in the Nginx Pods' `LABELS` column. Each healthy Nginx Pod should also show `READY 1/1`. A label match makes a Pod a candidate; it does not make the Pod ready.

#### 4. Check for usable backends in the EndpointSlices

```bash
kubectl --context kind-week18 -n week18 get endpointslices -l kubernetes.io/service-name=web -o yaml
```

In the output, find at least one endpoint with an `addresses` entry and `conditions.ready: true`. Keep one ready address for the next step. If all slices are empty, recheck selection and Pod existence; if addresses are listed but marked `ready: false`, inspect Pod readiness instead.

#### 5. Compare the Service ports with the actual listener

```bash
kubectl --context kind-week18 -n week18 describe service web
kubectl --context kind-week18 -n week18 exec client -- wget -T 5 -O- http://POD_IP:80/
kubectl --context kind-week18 -n week18 exec client -- wget -T 5 -O- http://web:80/
```

Replace `POD_IP` with the ready endpoint address from step 4. Expect Service `Port: 80/TCP`, `TargetPort: 80/TCP`, and HTML containing `Welcome to nginx!` from both requests. The Pod IP test checks one backend listener without using the Service; the `web` test exercises DNS and Service forwarding. If only the Pod IP request works, recheck the Service's endpoints and port mapping before changing the app.

#### 6. Check policy and confirm the tested flow

```bash
kubectl --context kind-week18 -n week18 get networkpolicy
kubectl --context kind-week18 -n week18 exec client -- wget -T 5 -S -O- http://web:80/
```

In a fresh lab namespace, expect `No resources found in week18 namespace.` and `HTTP/1.1 200 OK`. If policies are listed, inspect them with `kubectl --context kind-week18 -n week18 describe networkpolicy`; check whether they isolate `client` egress or `web` ingress. A `200 OK` proves that this request got through, not that the CNI enforces policy. Testing enforcement requires a policy-capable CNI and both an expected-allowed and an expected-denied request, as covered on Day 5. Do not disable policies to make this check pass.

Keep the lab resources for the following days. The client stops after one hour; if it shows `Completed` when you return, delete only that practice Pod with `kubectl --context kind-week18 -n week18 delete pod client` and rerun its creation command.

## Day 2 — Service selector and endpoints

Create `app.yaml` with a Deployment and ClusterIP Service:

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: web
  namespace: week18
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
  namespace: week18
spec:
  type: ClusterIP
  selector:
    app: web
  ports:
    - port: 80
      targetPort: 80
```

Apply and inspect:

```bash
kubectl apply -f app.yaml
kubectl -n week18 rollout status deployment/web --timeout=120s
kubectl -n week18 get pods --show-labels
kubectl -n week18 describe service web
kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web
```

If endpoints are absent, compare exact labels, selector, Pod readiness, and namespace.

## Day 3 — DNS

Use the temporary BusyBox client from Day 1. If it is already running, skip the first command; if it has stopped, follow the Day 1 instructions to recreate it. Then test:

```bash
kubectl -n week18 run client --image=busybox:1.36 --restart=Never -- sleep 3600
kubectl -n week18 wait --for=condition=Ready pod/client --timeout=120s
kubectl -n week18 exec client -- nslookup web
kubectl -n week18 exec client -- cat /etc/resolv.conf
```

Check Service name, namespace, DNS search domain, and cluster DNS Pod/service health. DNS success does not prove TCP connectivity.

## Day 4 — Port mismatch

Compare Service `port`, `targetPort`, named target ports, and container listener. A `containerPort` field is descriptive and does not cause an application to listen. Inspect Pod logs and use a safe debug command available in the image; do not assume an image contains `curl`.

Use a temporary port-forward to separate API-mediated local access from ordinary in-cluster routing:

```bash
kubectl -n week18 port-forward service/web 8093:80
```

## Day 5 — NetworkPolicy

List and inspect policies:

```bash
kubectl -n week18 get networkpolicy
kubectl -n week18 describe networkpolicy
```

Policies select Pods and allow traffic; their enforcement depends on the CNI. Ingress/egress policies are additive, and DNS egress may need explicit allowance when egress is isolated. Verify enforcement using a documented policy-capable lab plugin. Avoid modifying cluster-wide networking on shared infrastructure.

## Day 6 — Combined break/fix

In the disposable lab, break one variable at a time: Service selector, then port mapping, then (only if CNI enforcement is known) a policy rule. Capture error, resource status, events, and endpoint state before restoring the working manifest. Never delete generated EndpointSlices or disable all network policy as a diagnostic shortcut.

## Day 7 — Review and cleanup

Explain how to differentiate DNS failure, no endpoints, refused connection, timeout, and HTTP error. Restore working manifests, verify context, delete namespace `week18`, and optionally remove only the verified kind cluster.

## Check yourself

1. What does an empty EndpointSlice indicate?

   **Answer:** This particular slice has no backend addresses. Look at all slices labeled for the Service before concluding it has no backends. An address with `ready: false` is present, just not normally eligible for traffic.

   **Study note:** An EndpointSlice is a record of backend addresses. Inspect all slices for the Service: no addresses is different from addresses present with `ready: false`, and one empty slice does not rule out populated slices.

   **Simple example:** If every slice for `web` has no endpoint addresses, compare `app=web` with the Pod labels. If a slice has an address marked `ready: false`, check the Pod instead.

   **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web -o yaml` → **Expected output:** `endpoints: [] means no addresses in that slice; ready: false means a listed address is not ready`

   **Key terms:** [EndpointSlice and endpoint](#term-endpointslice-and-endpoint)

2. What does successful Service DNS resolution tell you, and how do you check backend health separately?

   **Answer:** **DNS** is the system that translates a name such as `web` into an IP address. The **ClusterIP** is the Service's internal address, not the address of an individual application Pod. A **backend** is a Pod that can receive requests for the Service. The name can resolve even when no backend is ready. Look in the Service's **EndpointSlices**, which publish backend addresses and readiness, then send an HTTP request from the intended client to verify the application responds.

   **Study note:** For the lab's ClusterIP Service, DNS can return a stable Service address even when no Pod is serving. Check endpoint readiness and make an HTTP request from the lab client to learn whether a backend answers.

   **Key terms:** [Service](#term-service), [Backend and client](#term-backend-and-client), [DNS](#term-dns)

   **Worked example:** `nslookup web` returns the same IP shown by `kubectl -n week18 get service web`, but the HTTP request still fails. Stop treating DNS as the first suspect: the name resolved to the right address. Check whether the Service has a ready backend and whether its port leads to a listener.

   **Command:** `kubectl -n week18 exec client -- nslookup web` → **Expected output:** `the answer matches the Service ClusterIP, not a backend health result`

3. Why is an unverified NetworkPolicy test inconclusive?

   **Answer:** The API can store a NetworkPolicy even if the installed CNI does not enforce it. Confirm support and verify that a known-good request works before testing an intended restriction.

   **Study note:** An accepted NetworkPolicy confirms that the API stored it, not that the network plugin applied it. Record a working baseline and compare a flow that should still work with one that should now be blocked.

   **Simple example:** If the client could not reach `web` even before you added the policy, another failed request afterward cannot show that the policy blocked it.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -qO- http://web` → **Expected output:** HTML containing `Welcome to nginx!` before a policy test.

   **Key terms:** [NetworkPolicy](#term-networkpolicy)

## References

- [Debug Services](https://kubernetes.io/docs/tasks/debug/debug-application/debug-service/)
- [DNS debugging](https://kubernetes.io/docs/tasks/administer-cluster/dns-debugging-resolution/)
- [Network Policies](https://kubernetes.io/docs/concepts/services-networking/network-policies/)

## Appendix — 15 Must-Know Questions for Each Day

Try each question before reading the answer below it. Separate DNS, Service selection, endpoints, ports, and policy/CNI behavior when diagnosing connectivity.

### Day 1 — Trace the Request Path

1. What are the main hops from a client Pod to a backend Pod through a Service?

   **Answer:** The **client** is the Pod making the request. **DNS** translates the Service name `web` into its **ClusterIP**, the stable address clients use inside the cluster. The client connects to the Service's `port`. The **dataplane**, the networking components that handle actual traffic, forwards the connection to an eligible backend Pod's IP and `targetPort`, the port where that app should be listening. DNS finds the address; it does not forward the request or check whether the app answers.

   **Study note:** For `http://web`, the client resolves the name to the Service address, then sends to the Service port. The cluster's Service implementation picks an eligible endpoint and forwards to the backend Pod and port; DNS does not forward the HTTP request.

   **Key terms:** [Pod](#term-pod), [Service](#term-service), [Backend and client](#term-backend-and-client)

   **Worked example:** In `http://web:80/`, `web` is the DNS name, `80` is the Service port, and `/` is the HTTP path. The Service can forward port 80 to a Pod listening on 8080 if `targetPort` says 8080. This separates three failures that look like a broken URL: the name might not resolve, TCP might not connect, or HTTP might return an error for `/`.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -qO- http://web:80/` → **Expected output:** `the Nginx page shows this end-to-end request reached a backend`

2. Why check whether the client Pod is Running first?

   **Answer:** The client container must be running to issue a request from inside it. Otherwise, a failed `exec` or missing output tells you about the client, not whether the Service works.

   **Study note:** An HTTP command cannot test the network if your client container never started or lacks that command. Check Pod status and make sure kubectl is executing inside the intended container.

   **Simple example:** If the `client` Pod is still pulling its image, `kubectl exec` cannot run `wget` there yet. That tells you nothing about the `web` Service.

   **Command:** `kubectl -n week18 get pod client` → **Expected output:** `STATUS Running before using kubectl exec`

   **Key terms:** [Pod](#term-pod), [Running](#term-running), [Backend and client](#term-backend-and-client)

3. What question does a DNS lookup answer?

   **Answer:** A lookup checks whether the client's configured resolver can return an address. Compare the result with the Service's ClusterIP before testing the application port.

   **Study note:** A lookup asks whether a name can be translated into an address from this client. For `web`, compare the returned address with the Service's `CLUSTER-IP`.

   **Simple example:** `nslookup web` returning `10.96.0.20` answers what IP the name resolves to from that Pod; compare it with the Service's `CLUSTER-IP`.

   **Command:** `kubectl -n week18 exec client -- nslookup web` → **Expected output:** `Address: 10.96.0.20 (example Service ClusterIP)`

   **Key terms:** [DNS](#term-dns)

4. What does DNS success not prove?

   **Answer:** It does not prove the resolved address is the intended ClusterIP, that the Service has usable backends, or that a request can reach the app. Compare the returned address first, then test the network and application separately.

   **Study note:** A resolved address is like a phone number: it does not tell you whether anyone answers. Next examine the endpoint addresses and try an HTTP request to the correct port.

   **Simple example:** `web` can resolve to its ClusterIP while the Deployment has zero Ready Pods. Try HTTP and check the backends separately.

   **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web` → **Expected output:** `ENDPOINTS <none> may coexist with a successful lookup`

   **Key terms:** [DNS](#term-dns)

5. What does a Service selector match?

   **Answer:** The selector matches Pod labels in the Service's namespace. For example, `app: web` selects Pods with that label regardless of their names.

   **Study note:** For example, `app: web` must appear on the backend Pod itself. A matching backend name or a matching label only on its Deployment object does not count.

   **Simple example:** A Service selecting `app=web` includes a Pod labeled `app=web,tier=frontend`; a Pod labeled `app=api` does not match.

   **Command:** `kubectl -n week18 get pods -l app=web --show-labels` → **Expected output:** `shows Pods matching the label pair in the Service selector`

   **Key terms:** [Service](#term-service), [Service selector](#term-service-selector)

6. What does an EndpointSlice show?

   **Answer:** Service backend addresses and endpoint readiness/conditions.

   **Study note:** Look for backend addresses, ports, and readiness conditions. These are Kubernetes' routing inputs, not proof that an app can answer a request.

   **Simple example:** A slice can list `10.244.1.9`, port `80`, and `ready: true`: one backend Kubernetes can normally use for this Service.

   **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web -o yaml` → **Expected output:** `10.244.1.9, port 80, ready: true (illustrative endpoint)`

   **Key terms:** [EndpointSlice and endpoint](#term-endpointslice-and-endpoint)

7. Why must a backend Pod be Ready?

   **Answer:** Unready Pods are normally excluded from ready Service endpoints.

   **Study note:** A Pod can be running while its readiness check fails during startup. A normal Service generally leaves unready endpoints out of routing so clients do not hit an app before it can serve.

   **Simple example:** While a new Nginx Pod fails readiness, an older Ready Pod can keep serving normal traffic through `web`.

   **Command:** `kubectl -n week18 get pods -l app=web` → **Expected output:** `compare READY 0/1 for a warming Pod with READY 1/1 for a usable backend`

   **Key terms:** [Pod](#term-pod), [Readiness](#term-readiness), [Backend and client](#term-backend-and-client)

8. What is the difference between Service `port` and `targetPort`?

   **Answer:** Service `port` is the client-facing Service port; `targetPort` is the Pod's application port.

   **Study note:** `port` is what clients use at the Service; `targetPort` is where the app receives the forwarded connection. They can differ, such as Service `80` routing to Pod `8080`.

   **Simple example:** With `port: 80` and `targetPort: 8080`, the client requests `http://web:80` while the app listens on `8080`.

   **Command:** `kubectl -n week18 get svc web -o jsonpath='{.spec.ports[0].port}->{.spec.ports[0].targetPort}'` → **Expected output:** `80->8080 in the hypothetical mapping`

   **Key terms:** [Service](#term-service), [Port and listener](#term-port-and-listener)

9. What does a connection refusal often indicate?

   **Answer:** The address was reached but no process accepted that port, or a device actively rejected it.

   **Study note:** A refusal is usually returned promptly because something rejected the connection. It may be the target port with no listener, but confirm that you actually reached the expected backend.

   **Simple example:** If `web` forwards to Pod port 81 but Nginx listens on 80, a request can get an immediate refusal. Compare the target and listener to confirm.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://web` → **Expected output:** `Connection refused can occur when the target port has no listener`

   **Key terms:** [Refusal and timeout](#term-refusal-and-timeout)

10. What can a timeout indicate?

    **Answer:** A dropped/blocked path, nonresponsive endpoint, or policy/routing issue; gather evidence to distinguish them.

    **Study note:** A timeout means no usable response arrived before the client gave up. It can come from a policy drop, routing trouble, or even a slow application; the symptom alone cannot distinguish them.

    **Simple example:** A request that times out while the same app responds from another lab client could indicate a difference in policy or routing; compare both paths.

    **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://web` → **Expected output:** `a timeout indicates no timely response, not a confirmed policy drop`

    **Key terms:** [Refusal and timeout](#term-refusal-and-timeout)

11. Where does NetworkPolicy fit in the request path?

    **Answer:** It may permit or block the Pod-to-Pod ingress/egress flow.

    **Study note:** Check the source's egress (outgoing traffic) and the backend's ingress (incoming traffic). When both directions are isolated, both must allow the connection.

    **Simple example:** The `client` Pod's egress can allow TCP 80, but `web` can still reject the flow at the policy layer if the backend's ingress does not allow it.

    **Command:** `kubectl -n week18 get networkpolicy -o yaml` → **Expected output:** `inspect client egress and backend ingress rules for the same connection`

    **Key terms:** [NetworkPolicy](#term-networkpolicy)

12. Why does CNI policy support matter?

    **Answer:** A NetworkPolicy object alone doesn't ensure enforcement; the plugin must implement it.

    **Study note:** CNI means Container Network Interface. The installed networking implementation connects Pods, but not every implementation enforces standard Kubernetes NetworkPolicies.

    **Simple example:** The policy object may appear in `kubectl get networkpolicy`, yet the same request still succeeds if the lab's network plugin does not enforce it.

    **Command:** `kubectl -n week18 get networkpolicy` → **Expected output:** `a policy is listed even if the networking plugin does not enforce it`

    **Key terms:** [NetworkPolicy](#term-networkpolicy), [CNI](#term-cni)

13. Why diagnose one layer at a time?

    **Answer:** It narrows the failing layer and avoids unrelated changes.

    **Simple example:** First confirm the name resolves. If it does, check endpoints next instead of changing DNS and the Service selector together.

    **Command:** `kubectl -n week18 exec client -- nslookup web` → **Expected output:** `if the returned address is correct, test HTTP or inspect endpoints next instead of editing DNS`

    **Study note:** Start with name resolution, then check selection, readiness, port mapping, and the request. A successful earlier check narrows the problem but says nothing definitive about later checks.

14. Why avoid changing CNI settings as the first troubleshooting step?

    **Answer:** It can disrupt the whole cluster and obscure a selector/port issue.

    **Study note:** Cluster networking configuration can affect every namespace. A wrong selector on one Service is much more local, so first collect evidence about the exact failing request.

    **Simple example:** If `web` selects `app=www` but the Pods say `app=web`, correct that Service mismatch; changing cluster-wide networking would not fix the label.

    **Command:** `kubectl -n week18 get svc web -o jsonpath='{.spec.selector}'` → **Expected output:** `{"app":"www"} would point to a local selector mismatch if Pods are app=web`

    **Key terms:** [CNI](#term-cni)

15. What evidence should you record before a fix?

    **Answer:** Context, namespace, status, Events, selector/endpoints, port mapping, test result, and timestamp.

    **Simple example:** Save `client in week18 -> http://web:80`, the exact error, the DNS result, and the endpoint listing so you can repeat the same test later.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://web:80` → Record this exact command and any error it prints, such as `Connection refused`.

    **Study note:** Write down the source Pod, namespace, destination and port, and exact DNS or HTTP output. Also capture endpoint and readiness state so you can compare after your change.

### Day 2 — Service Selectors and EndpointSlices

1. What is a Service selector?

   **Answer:** A **Service** gives clients a stable name and address for reaching an application. Its **selector** is a rule for choosing backend Pods, the Pods that may receive those requests. The rule matches **labels**, which are key-value tags on Pods. In the lab, `app: web` matches a Pod with the label `app=web`; a Pod named `web` with `app=api` does not match. The selected Pod still needs to be ready for normal traffic.

   **Study note:** The selector is a set of key-value requirements. The Pod must have all specified pairs, though it can also have other labels.

   **Simple example:** A selector with `app=web` and `tier=frontend` does not select a Pod with `app=web,tier=backend`; both pairs matter.

   **Command:** `kubectl -n week18 get svc web -o jsonpath='{.spec.selector}'` → **Expected output:** `{"app":"web"}; every selector pair must match a Pod label`

   **Key terms:** [Service](#term-service), [Service selector](#term-service-selector)

2. Where do you compare a Service selector with Pod labels?

   **Answer:** Compare `.spec.selector` on the Service to `.metadata.labels` on Pods.

   **Study note:** Compare `spec.selector` of the Service with `metadata.labels` on the Pods. If you are fixing a Deployment, check its Pod template labels too so replacements still match.

   **Simple example:** Compare `spec.selector.app: web` on the Service with `metadata.labels.app: www` on the Pod to spot the mismatch.

   **Command:** `kubectl -n week18 get pods --show-labels` → **Expected output:** `compare the LABELS column to the selector in kubectl describe service web`

   **Key terms:** [Labels](#term-labels), [Pod](#term-pod), [Service](#term-service), [Service selector](#term-service-selector)

3. What does an empty EndpointSlice usually suggest?

   **Answer:** Start by comparing the Service selector with the live labels on Pods in its namespace. If they match and the Pods have IPs, inspect all slices and investigate why those addresses have not been published.

   **Study note:** Check all EndpointSlices labeled for the Service and compare the selector with actual Pods. If addresses exist but are unready, investigate readiness rather than rewriting the selector.

   **Key terms:** [EndpointSlice and endpoint](#term-endpointslice-and-endpoint)

   **Worked example:** Run `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web -o yaml`. If every matching slice has `endpoints: []`, compare the Service selector with the Pod labels, including spelling and namespace. If you find an address with `conditions.ready: false`, selection happened; inspect that Pod's readiness or termination state instead.

   **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web -o yaml` → **Expected output:** `endpoints: [] across all slices points you toward selector and Pod existence checks`

4. Why can a selector match a Pod that still isn't a ready endpoint?

   **Answer:** Matching labels make the Pod a candidate. A Pod that fails its readiness check or is terminating can still appear in the EndpointSlice without qualifying for normal Service routing.

   **Study note:** Selection answers whether the Pod belongs to the Service; readiness answers whether it should receive normal traffic now. A warming-up Nginx replacement can be selected before it becomes ready.

   **Simple example:** A Pod has `app=web` but its readiness probe returns `503`. It can appear in a slice without being ready for ordinary traffic.

   **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web -o yaml` → **Expected output:** `a matching Pod's address can be listed with ready: false`

   **Key terms:** [Pod](#term-pod), [Readiness](#term-readiness), [EndpointSlice and endpoint](#term-endpointslice-and-endpoint)

5. How does a Service keep selecting backends when Pod names change?

   **Answer:** The selector uses labels rather than names. A replacement Pod can receive traffic once its labels match and it becomes ready, even though it has a different name.

   **Study note:** A Deployment creates replacement Pods with new names and IPs, but the same template labels. EndpointSlice reconciliation updates the routing records as eligible Pods change.

   **Simple example:** The old `web-abc` Pod is replaced by `web-xyz`; both have `app=web`, so the Service does not need a new selector.

   **Command:** `kubectl -n week18 get pods -l app=web -w` → **Expected output:** `replacement Pod names change, but new Pods still match app=web`

   **Key terms:** [Pod](#term-pod), [Service](#term-service), [Backend and client](#term-backend-and-client), [Service selector](#term-service-selector)

6. What label does the week18 `web` Service select?

   **Answer:** The lab Service selects Pods labeled `app: web`. Compare the key and value with the live Pods; naming a Deployment or Pod `web` does not satisfy the selector by itself.

   **Study note:** Check for the literal pair `app=web` on the lab Pods. A Pod called `web-xyz` could still be excluded if its label is missing or has a different value.

   **Simple example:** In `kubectl -n week18 get pods --show-labels`, look for `app=web` on the Nginx Pod, not just `web` in its name.

   **Command:** `kubectl -n week18 get svc web -o jsonpath='{.spec.selector.app}'` → **Expected output:** `web`

   **Key terms:** [Labels](#term-labels), [Service](#term-service)

7. What does `kubectl describe service web` show?

   **Answer:** It summarizes the selector, Service ports, ClusterIP, and backends. Compare the selector with live Pod labels and use EndpointSlices to check backend conditions in more detail.

   **Study note:** Use `kubectl -n week18 describe service web` to compare the selector, front-door port, target port, and displayed endpoints. Check the EndpointSlices separately when you need per-endpoint readiness.

   **Simple example:** `describe service web` might show `Selector: app=web`, `Port: 80`, `TargetPort: 80`, and `Endpoints: 10.244.1.9:80`.

   **Command:** `kubectl -n week18 describe svc web` → **Expected output:** `Selector: app=web; Port: 80; TargetPort: 80; Endpoints: 10.244.1.9:80 (example IP)`

   **Key terms:** [kubectl](#term-kubectl), [Expanded output and object details](#term-expanded-output-and-object-details), [Service](#term-service)

8. What is an EndpointSlice used for?

   **Answer:** An **EndpointSlice** is a Kubernetes object that lists some of the network destinations for a Service. For a normal selector-based Service, those destinations are backend Pod IPs and ports. A large Service can have multiple slices, so check all slices labeled for that Service. An address marked `ready: false` is a known destination that is not ready for normal routing; an empty `endpoints` list means that slice has no destinations at all.

   **Study note:** A Service can have more than one EndpointSlice, so do not assume the first object lists every backend. Kubernetes groups endpoint addresses and ports into these records for routing.

   **Simple example:** If `web` has many backends, some addresses may be in one slice and the rest in another. Inspect every slice labeled for `web`.

   **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web` → **Expected output:** `lists all slices for this Service, not just the first one`

   **Key terms:** [EndpointSlice and endpoint](#term-endpointslice-and-endpoint)

9. Why is manually editing an EndpointSlice usually wrong?

   **Answer:** The controller regenerates them; fix the Service selector or Pod labels instead.

   **Study note:** For this selector-based Service the controller owns the generated slices. Correct the selector or Pod template, then let the controller publish the resulting endpoints.

   **Simple example:** If you add a backend address by hand to a controller-managed slice, the controller can remove it again because it does not match the actual Service and Pods.

   **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web -o yaml` → **Expected output:** `check ownerReferences to see the Service owns the generated slices`

   **Key terms:** [EndpointSlice and endpoint](#term-endpointslice-and-endpoint)

10. What namespace relationship must match for this Service?

    **Answer:** The Service and selected Pods must be in the same namespace for a normal selector-based Service.

    **Study note:** The Service can select only Pods in its own namespace. A client can be in another namespace and use a qualified name, but that does not change which Pods the Service selects.

    **Simple example:** `web` in `week18` selects matching Pods in `week18`, not a Pod labeled `app=web` in `default`.

    **Command:** `kubectl -n week18 get pods -l app=web` → **Expected output:** `the query lists matching Pods only in week18, the namespace the Service selects from`

    **Key terms:** [Namespace](#term-namespace), [Service](#term-service)

11. What happens to endpoints as Pods are replaced?

    **Answer:** The controller updates endpoint addresses as matching Pods become ready/unready or are replaced.

    **Study note:** During a rollout, old endpoints leave normal routing and new ones become usable as they pass readiness. Seeing membership change during replacement can be normal.

    **Simple example:** A rollout can replace endpoint `10.244.1.9` with `10.244.1.12` while the address clients use for `web` stays the same.

    **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web -w` → **Expected output:** `backend addresses can change as replacement Pods become usable`

    **Key terms:** [Pod](#term-pod), [EndpointSlice and endpoint](#term-endpointslice-and-endpoint)

12. What does `containerPort` declare, and how are the app listener and Service routing configured separately?

    **Answer:** `containerPort` documents the intended port and can give it a name for a Service to reference. The process must bind a socket itself, and the Service's `targetPort` must point at the actual listener.

    **Study note:** `containerPort` is metadata and can name a port for other objects to refer to. The app opens its own socket; the Service must forward to that port independently.

    **Simple example:** Even with `containerPort: 80` in the Pod YAML, an app configured to listen on `8080` needs the Service to target `8080`.

    **Command:** `kubectl -n week18 get deployment web -o jsonpath='{.spec.template.spec.containers[0].ports}'` → **Expected output:** `declared containerPort is metadata, not proof that a socket is open`

    **Key terms:** [Service](#term-service), [Port and listener](#term-port-and-listener)

13. Which command displays labels on Pods?

    **Answer:** Run `kubectl -n week18 get pods --show-labels` and compare the `LABELS` column with the Service selector. Then check `READY` so you do not confuse a matching Pod with a healthy backend.

    **Study note:** `kubectl -n week18 get pods --show-labels` shows the actual labels on each Pod. Use it to find a misspelled value rather than guessing from object names.

    **Simple example:** Run `kubectl -n week18 get pods --show-labels`; an output label of `app=www` explains why `app=web` did not match.

    **Command:** `kubectl -n week18 get pods --show-labels` → **Expected output:** `LABELS shows app=web on the matching Nginx Pods`

    **Key terms:** [Labels](#term-labels), [Pod](#term-pod)

14. What does a Service's `clusterIP` identify?

    **Answer:** The stable virtual Service address clients use inside the cluster.

    **Study note:** A ClusterIP is a virtual address for reaching the Service from the cluster, not the IP assigned to any one Pod. Pod replacements do not require a new Service address.

    **Simple example:** Clients can keep connecting to a ClusterIP such as `10.96.0.20` even after the Pod moves from one IP to another.

    **Command:** `kubectl -n week18 get svc web -o jsonpath='{.spec.clusterIP}'` → **Expected output:** `10.96.0.20 (illustrative stable Service address)`

    **Key terms:** [Service](#term-service), [Pod IP and ClusterIP](#term-pod-ip-and-clusterip)

15. What should you inspect before concluding a Service is broken?

    **Answer:** Context/namespace, selector, Pod labels/readiness, endpoints, ports, and application listener.

    **Study note:** Check the namespace, selector, matching Pod labels and readiness, then the actual target port. This distinguishes a Service configuration problem from a failing app.

    **Simple example:** If `web` has a Ready backend but its target is `81` and Nginx listens on `80`, the issue is the port mapping, not selection.

    **Command:** `kubectl -n week18 describe svc web` → **Expected output:** `compare Selector, Endpoints and TargetPort with the Pods before blaming Service routing`

    **Key terms:** [Service](#term-service)

### Day 3 — DNS Diagnosis

1. What DNS name resolves to the `web` Service in namespace week18?

   **Answer:** Use `web` from a Pod in `week18`, or `web.week18` to specify the namespace. With the default cluster domain, the full name is `web.week18.svc.cluster.local`.

   **Study note:** The short name `web` is convenient for a client in `week18`. From another namespace, use `web.week18` or the fully qualified name with your cluster domain.

   **Simple example:** From a Pod in `week18`, try `web`; from another namespace, try `web.week18` or use the full cluster DNS name.

   **Command:** `kubectl -n week18 exec client -- nslookup web.week18.svc.cluster.local` → **Expected output:** `returns the web ClusterIP in a default-domain cluster`

   **Key terms:** [Namespace](#term-namespace), [Service](#term-service), [DNS](#term-dns)

2. What does `nslookup web` rely on inside a Pod?

   **Answer:** `nslookup` asks a **DNS resolver**, a server that looks up names, for the address of `web`. Inside the Pod, `/etc/resolv.conf` tells it which resolver to ask and what search suffixes to try for short names. In a typical Kubernetes setup, cluster DNS (often CoreDNS) answers Service-name lookups. The command tests name resolution, not whether a web server responds at that address.

   **Study note:** The tool uses the client Pod's resolver configuration, including the nameserver and search suffixes. A lookup on your laptop is not the same test because it uses a different resolver.

   **Key terms:** [Pod](#term-pod), [DNS](#term-dns), [Resolver, search suffix, and full name](#term-resolver-search-suffix-and-full-name)

   **Worked example:** From the same client, compare `nslookup web` with `nslookup web.week18.svc.cluster.local` (use your cluster's configured domain). If the full name works but the short name does not, check the client's namespace and `/etc/resolv.conf` search list. `NXDOMAIN` means a resolver answered that the queried name did not exist; a timeout means the client did not get a timely answer, so check the resolver path as well as the name.

   **Command:** `kubectl -n week18 exec client -- cat /etc/resolv.conf` → **Expected output:** `nameserver and search entries show the resolver configuration used from the client`

3. What does `/etc/resolv.conf` show?

   **Answer:** Resolver/search-domain configuration used by processes in the Pod.

   **Study note:** This file tells you which nameserver IP the Pod will query and which suffixes it can append to short names. It may also show `ndots`, a setting that affects lookup order.

   **Simple example:** `nameserver 10.96.0.10` shows where queries go, while `search week18.svc.cluster.local` shows a suffix the resolver can append to `web`.

   **Command:** `kubectl -n week18 exec client -- cat /etc/resolv.conf` → **Expected output:** `nameserver 10.96.0.10; search week18.svc.cluster.local svc.cluster.local cluster.local (illustrative)`

   **Key terms:** [DNS](#term-dns), [Resolver, search suffix, and full name](#term-resolver-search-suffix-and-full-name)

4. What is the role of CoreDNS?

   **Answer:** It answers cluster DNS queries and resolves Kubernetes Service names.

   **Study note:** CoreDNS provides DNS records for cluster objects such as Services. Once it gives the client an address, the HTTP request follows a separate path.

   **Simple example:** CoreDNS can answer that `web.week18.svc.cluster.local` maps to `10.96.0.20`. It does not handle the HTTP connection to that address.

   **Command:** `kubectl -n week18 exec client -- nslookup web` → **Expected output:** `a cluster DNS answer provides the Service address without sending any HTTP request`

   **Key terms:** [DNS](#term-dns), [CoreDNS](#term-coredns)

5. Why can a Service name resolve when no backend is healthy?

   **Answer:** The DNS record for an ordinary ClusterIP Service describes the Service itself. Its record can stay unchanged while Pods are replaced or become unready. Use EndpointSlice conditions to check backend health instead.

   **Study note:** For a normal ClusterIP Service, the record comes from the Service object, not from a health check. A Service can therefore resolve while it has zero ready backends.

   **Simple example:** Scale the lab Deployment to zero in a hypothetical example: the ClusterIP Service still exists, so its name can still resolve without backends.

   **Command:** `kubectl -n week18 get svc web` → **Expected output:** `CLUSTER-IP remains present even if there are zero ready backends`

   **Key terms:** [Service](#term-service), [Backend and client](#term-backend-and-client)

6. Why can short name `web` work inside week18?

   **Answer:** The Pod's DNS search domains append its namespace/service domain.

   **Study note:** The resolver generally tries the Pod namespace's search suffix, such as `week18.svc.cluster.local`. That can turn the short name into the intended Service name.

   **Simple example:** The client tries a search suffix from its namespace and can resolve `web` as `web.week18.svc.cluster.local`.

   **Command:** `kubectl -n week18 exec client -- nslookup web` → **Expected output:** `the short name resolves for a client in the Service's namespace`

   **Key terms:** [Resolver, search suffix, and full name](#term-resolver-search-suffix-and-full-name)

7. What is the fully qualified Service DNS name?

   **Answer:** With the default cluster domain, it is `web.week18.svc.cluster.local`: `web` is the Service, `week18` is its namespace, and `svc.cluster.local` is the Service DNS suffix.

   **Study note:** In the default cluster domain, `web.week18.svc.cluster.local` names the Service, namespace, and Service DNS zone. The `cluster.local` suffix can differ on another cluster.

   **Simple example:** In a cluster with domain `cluster.local`, use `web.week18.svc.cluster.local` rather than just `web` to name that exact Service.

   **Command:** `kubectl -n week18 exec client -- nslookup web.week18.svc.cluster.local.` → **Expected output:** `a fully qualified query when the cluster domain is cluster.local`

   **Key terms:** [Service](#term-service), [DNS](#term-dns), [Resolver, search suffix, and full name](#term-resolver-search-suffix-and-full-name)

8. How does namespace affect short-name resolution?

   **Answer:** A short name is searched relative to the client's namespace; cross-namespace lookup needs the namespace-qualified name.

   **Study note:** Each namespace normally has its own first search suffix. A client elsewhere might find its own Service called `web`, so compare the returned IP or qualify the name explicitly.

   **Simple example:** If both `qa` and `week18` have a Service called `web`, a Pod in `qa` can find the `qa` Service with the short name.

   **Command:** `kubectl -n qa exec CLIENT_POD -- nslookup web.week18` → **Expected output:** `names the intended namespace from a different client (replace CLIENT_POD)`

   **Key terms:** [Namespace](#term-namespace), [DNS](#term-dns), [Resolver, search suffix, and full name](#term-resolver-search-suffix-and-full-name)

9. What should you check if `nslookup` times out?

   **Answer:** Client Pod state, resolver config, CoreDNS Pod/service health, and DNS egress policy.

   **Study note:** First inspect the resolver address in the client and check whether the DNS service is reachable from that Pod. A timeout is different from `NXDOMAIN`, which means the DNS server replied that the name was not found.

   **Simple example:** If even the full name times out from `client`, check the configured DNS server, its health, and whether policy permits DNS traffic.

   **Command:** `kubectl -n week18 exec client -- cat /etc/resolv.conf` → **Expected output:** `identify the nameserver to investigate if nslookup times out`

   **Key terms:** [DNS](#term-dns), [Resolver, search suffix, and full name](#term-resolver-search-suffix-and-full-name), [Refusal and timeout](#term-refusal-and-timeout)

10. Why check CoreDNS Pods and Service?

    **Answer:** To determine whether the resolver service is available and receiving requests.

    **Study note:** A DNS Service can have an address even when its CoreDNS Pods are unhealthy. Inspect both the Service and usable endpoints so you know the address has somewhere to send queries.

    **Simple example:** The DNS Service can exist at `10.96.0.10`, yet queries may fail if it has no ready CoreDNS endpoints.

    **Command:** `kubectl -n kube-system get svc kube-dns` → **Expected output:** `shows the DNS front door; also check kube-dns EndpointSlices for usable DNS backends`

    **Key terms:** [Pod](#term-pod), [Service](#term-service), [DNS](#term-dns), [CoreDNS](#term-coredns)

11. If DNS fails but direct Pod-IP HTTP works, what layer is implicated?

    **Answer:** Focus first on name resolution because the direct request reached that Pod IP. Check the name, namespace, and resolver from the same client. The direct request bypasses the Service ClusterIP, so it does not validate that path.

    **Study note:** The direct test shows that one client can reach one backend at the tested port without DNS. It points toward name resolution trouble but does not validate the Service's separate forwarding path.

    **Simple example:** If `wget` to the backend Pod IP answers but `nslookup web` times out, check the client's resolver before changing the web listener.

    **Command:** `kubectl -n week18 exec client -- wget -T 5 -qO- http://POD_IP:80` → **Expected output:** `a page response by IP contrasts with a failed lookup (replace POD_IP with a Ready backend IP)`

    **Key terms:** [Pod](#term-pod), [Pod IP and ClusterIP](#term-pod-ip-and-clusterip), [DNS](#term-dns), [HTTP and path](#term-http-and-path)

12. If DNS succeeds but HTTP fails, what layers remain to check?

    **Answer:** Service selector/endpoints, port mapping, app listener, network route, and policy.

    **Study note:** Compare the resolved address, the ready endpoints, and the Service port mapping. Then test the app listener and consider policy if the failing path remains unexplained.

    **Simple example:** If `web` resolves correctly but HTTP fails, compare the Service's `targetPort` and the app listener, then inspect policy if they match.

    **Command:** `kubectl -n week18 describe svc web` → **Expected output:** `after a good lookup, check Endpoints and TargetPort for clues to the HTTP failure`

    **Key terms:** [DNS](#term-dns), [HTTP and path](#term-http-and-path)

13. Why should you record the exact lookup result?

    **Answer:** It distinguishes NXDOMAIN, timeout, wrong address, and successful resolution.

    **Simple example:** Record `NXDOMAIN` separately from `timed out`: the first is a negative reply, and the second means no timely answer arrived.

    **Command:** `kubectl -n week18 exec client -- nslookup web` → **Expected output:** `record whether it returned an address, NXDOMAIN, or a timeout`

    **Study note:** Record the query as typed, source namespace, and exact response. A wrong address, timeout, and negative reply suggest different next checks.

14. Which address does DNS return for a normal ClusterIP Service, and why does that matter?

    **Answer:** DNS returns the Service's ClusterIP rather than choosing a backend Pod IP. The Service address stays the same as backend Pods are replaced or temporarily become unavailable.

    **Study note:** A ClusterIP record returns the Service's virtual address. This explains why the returned IP can stay the same even when backend Pod IPs change.

    **Simple example:** DNS returns the Service's `10.96.0.20`, not a selected backend's `10.244.1.9`; the Service forwarding step happens later.

    **Command:** `kubectl -n week18 get svc web -o jsonpath='{.spec.clusterIP}'` → **Expected output:** `compare this address with the DNS response, not the Pod IP`

    **Key terms:** [Service](#term-service), [Pod IP and ClusterIP](#term-pod-ip-and-clusterip), [DNS](#term-dns)

15. Why not edit cluster DNS settings as the first step?

    **Answer:** The issue may be a wrong name, namespace, or unhealthy CoreDNS Pod; global edits widen impact.

    **Study note:** Before changing the resolver for every workload, test the full name and inspect the failing Pod's resolver settings. A namespace mistake may need only a corrected query.

    **Simple example:** If `web.week18.svc.cluster.local` works but `web` from `qa` does not, qualify the name instead of altering CoreDNS for the cluster.

    **Command:** `kubectl -n week18 exec client -- nslookup web.week18.svc.cluster.local` → **Expected output:** `try the qualified name before touching cluster DNS settings`

    **Key terms:** [Cluster](#term-cluster), [DNS](#term-dns)

### Day 4 — Port and targetPort Mismatch

1. What does Service `port` represent?

   **Answer:** `port` is the port clients use on the Service IP or DNS name. For example, clients can connect to port 80 while the Service forwards to `targetPort: 8080`.

   **Study note:** In `http://web:80`, `80` is the port used at the Service. Check `spec.ports` if the client URL's port differs from what the Service exposes.

   **Simple example:** If the Service exposes `port: 8081`, a client uses `http://web:8081` even when Nginx listens on 80.

   **Command:** `kubectl -n week18 get svc web -o jsonpath='{.spec.ports[0].port}'` → **Expected output:** `80 (the client-facing Service port in the lab)`

   **Key terms:** [Service](#term-service), [Port and listener](#term-port-and-listener)

2. What does `targetPort` represent?

   **Answer:** `targetPort` is where the Service sends traffic on the backend Pod. A **port** is a numbered network destination on an IP address, and a **listener** is the application process waiting for connections there. The Service's own `port` is what clients dial. For example, clients can connect to Service port 80 while `targetPort: 8080` sends traffic to the application's listener on port 8080.

   **Study note:** The Service forwards the request to that port on the chosen backend, which must be listening there. When `targetPort` is omitted, it defaults to the Service's `port`.

   **Key terms:** [Port and listener](#term-port-and-listener)

   **Worked example:** If the application listens on 8080 and the Service has `port: 80` and `targetPort: 80`, a client can resolve `web` and the Service can have ready endpoints while HTTP still fails. Compare the EndpointSlice port and the actual listener. Correcting `targetPort` preserves `http://web:80/` for clients while sending traffic to port 8080 on the Pod.

   **Command:** `kubectl -n week18 get svc web -o jsonpath='{.spec.ports[0].targetPort}'` → **Expected output:** `80 in the lab; 8080 when routing to a backend listening there`

3. What port does the Nginx container listen on by default?

   **Answer:** The lab's default Nginx configuration listens on TCP 80. If you change the image or its configuration, confirm the actual listener before relying on that default.

   **Study note:** The stock Nginx image used in this lab normally serves HTTP on port 80. A custom configuration can change that, so check the actual listener when debugging a modified image.

   **Simple example:** The stock Nginx configuration in the lab serves HTTP on `80`, so a target of `81` does not match it.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -qO- http://POD_IP:80` → **Expected output:** `stock Nginx page if the lab Pod is reachable (replace POD_IP)`

   **Key terms:** [Container](#term-container), [Port and listener](#term-port-and-listener), [Nginx and curl](#term-nginx-and-curl)

4. What is the difference between declaring `containerPort: 80` and opening a listener?

   **Answer:** The field documents a port; it does not bind a socket. If the app listens on 8080, declaring `containerPort: 80` will not make connections to 80 succeed.

   **Study note:** Declaring a port is like writing the number on a label; it does not start a server. Only the app or another process can bind a socket and accept traffic on that port.

   **Simple example:** You can declare `containerPort: 80` on a Pod running only `sleep`; nothing is listening because that process does not open a socket.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://POD_IP:80` → **Expected output:** `a refusal is possible even with containerPort: 80 declared (replace POD_IP)`

   **Key terms:** [Port and listener](#term-port-and-listener)

5. What happens if targetPort points to a port with no listener?

   **Answer:** Traffic reaches the Pod IP/port, but no process accepts it.

   **Study note:** An endpoint can be selected and Ready while forwarding points to the wrong port. The backend may refuse the connection, or the client may time out, depending on handling along the path.

   **Simple example:** Nginx responds at the Pod IP on `80`, but the Service targets `81`. The request through the Service can fail even though the Pod is ready.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://web` → **Expected output:** `can fail if targetPort points to 81 while the app listens on 80`

   **Key terms:** [Port and listener](#term-port-and-listener)

6. What is a named targetPort?

   **Answer:** A symbolic port name declared by the Pod/container, referenced by the Service.

   **Study note:** For example, `targetPort: http` can resolve to a Pod port declared with `name: http`. This lets a common name represent different port numbers across compatible backends.

   **Simple example:** A Service `targetPort: http` can point to the backend declaration `name: http` and `containerPort: 8080`.

   **Expected output:** `kubectl describe svc example: TargetPort: http; Endpoints: 10.244.1.9:8080 when the backend's http port is declared as 8080`

   **Key terms:** [Port and listener](#term-port-and-listener)

7. Why compare Service ports with the actual application configuration?

   **Answer:** The manifest's declared ports do not guarantee the application actually listens there.

   **Study note:** Read what the process is actually configured to bind, including the address as well as the port. An app bound only to `127.0.0.1` cannot receive normal requests sent to the Pod IP.

   **Simple example:** If startup configuration binds the app only to `127.0.0.1:8080`, a request to `POD_IP:8080` will not reach that listener.

   **Expected output:** `app startup log: listening on 127.0.0.1:8080 (a loopback listener will not accept connections to the Pod IP)`

   **Key terms:** [Service](#term-service), [Port and listener](#term-port-and-listener)

8. What can `kubectl describe service` reveal?

   **Answer:** Service port mapping, selector, type, IP, and endpoint summary.

   **Study note:** Compare `Port` (the client-facing number), `TargetPort` (the backend number or name), and `Endpoints`. Correct numbers with no usable endpoints still point to selection or readiness.

   **Simple example:** An output of `Port: 80` and `TargetPort: 81` shows where to look if Nginx actually serves on `80`.

   **Command:** `kubectl -n week18 describe svc web` → **Expected output:** `Port: 80; TargetPort: 81 (illustrative incorrect mapping); inspect Endpoints too`

   **Key terms:** [kubectl](#term-kubectl), [Expanded output and object details](#term-expanded-output-and-object-details), [Service](#term-service)

9. What can Pod logs reveal about a port mismatch?

   **Answer:** Application startup/bind errors, if emitted; logs may not explicitly report Service config.

   **Study note:** Startup logs may report a listening address or an error such as a port already in use. Silence is not proof of either, so verify with an in-cluster request to the expected listener where appropriate.

   **Simple example:** A log entry `listening on :8080` is a clue when the Service forwards to `80`; compare the two before editing either.

   **Command:** `kubectl -n week18 logs deployment/web` → **Expected output:** `an app might print listening on :8080 at startup, which can be compared with TargetPort`

   **Key terms:** [Pod](#term-pod), [Logs and previous instance](#term-logs-and-previous-instance), [Port and listener](#term-port-and-listener)

10. Why might `curl` be unavailable in a minimal image?

    **Answer:** Minimal images ship only what the app needs, so `curl` may not be installed. Use the lab's client Pod for HTTP tests; a missing command in the backend image is not a connectivity failure.

    **Study note:** Small images deliberately omit tools they do not need in production. Use the lab's `client` Pod and an installed HTTP client, such as BusyBox `wget`, rather than changing the server image for a one-off test.

    **Simple example:** If a minimal container prints `curl: not found`, use `wget` from the BusyBox lab client; the missing tool is not a network failure.

    **Command:** `kubectl -n week18 exec client -- wget -T 5 -qO- http://web` → **Expected output:** `use the lab's available HTTP tool instead of assuming curl is installed`

    **Key terms:** [Container image](#term-container-image), [Nginx and curl](#term-nginx-and-curl)

11. What does `kubectl port-forward service/web 8093:80` map?

    **Answer:** The command listens locally on port 8093, looks up Service port 80, and forwards through the Kubernetes API to the corresponding target port on a selected Pod. It does not send the request to the ClusterIP.

    **Study note:** The local client connects to `localhost:8093`. Kubectl selects a backing Pod and forwards to the target of Service port `80`; it is not sending the request through the Service's ClusterIP.

    **Simple example:** Open `http://localhost:8093`; kubectl sends that connection to a chosen backing Pod at the target of Service port `80`.

    **Command:** `kubectl -n week18 port-forward service/web 8093:80` → **Expected output:** `Forwarding from 127.0.0.1:8093 -> 80 (for the lab's current mapping)`

    **Key terms:** [kubectl](#term-kubectl), [Service](#term-service), [Port and listener](#term-port-and-listener), [Port-forward](#term-port-forward)

12. What does a successful port-forward test, and what does it leave untested?

    **Answer:** It shows that a selected Pod responds through the API-mediated tunnel. It does not exercise the ordinary in-cluster path to the ClusterIP; test that separately from the intended client Pod.

    **Study note:** A successful tunnel shows one selected backend answered the forwarded request. It does not test cluster DNS, normal Service routing, or the policy conditions seen by the original client Pod.

    **Simple example:** If localhost port-forward works but `wget http://web` from `client` fails, the tunnel did not prove that cluster DNS or ordinary Service routing works.

    **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://web` → **Expected output:** `run this separate in-cluster test even if the laptop port-forward worked`

    **Key terms:** [Port and listener](#term-port-and-listener), [Port-forward](#term-port-forward)

13. How can EndpointSlice status help separate selection from port issues?

    **Answer:** It confirms whether selected ready Pod addresses exist; it doesn't prove the app listener accepts the target port.

    **Study note:** If a ready address is present, selection worked at least for that backend. Compare its recorded port to the actual listener before blaming the selector.

    **Simple example:** A slice with `10.244.1.9:81` and `ready: true` shows selection succeeded for that backend; check why the port differs from Nginx's `80`.

    **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web -o yaml` → **Expected output:** `ready: true with port: 81 suggests selection works but the port needs checking`

    **Key terms:** [Status](#term-status), [EndpointSlice and endpoint](#term-endpointslice-and-endpoint), [Port and listener](#term-port-and-listener)

14. What does connection refused suggest versus timeout?

    **Answer:** Refused often means reached host/no listener; timeout often means packets are dropped or no response.

    **Study note:** A refusal is an active rejection, often a closed port. A timeout only says the response did not arrive in time, so inspect ports, policy, and app latency rather than assigning a cause from the error alone.

    **Simple example:** An immediate refusal after changing only `targetPort` suggests checking the listener first; a timeout calls for checking other possibilities too.

    **Expected output:** `wget: Connection refused versus wget: download timed out (illustrative outputs; neither alone proves the root cause)`

    **Key terms:** [Refusal and timeout](#term-refusal-and-timeout)

15. What is the safest fix if the app listens on 8080 but Service targets 80?

    **Answer:** Set `targetPort: 8080`, then verify readiness and HTTP response.

    **Study note:** If clients are meant to keep using Service port `80`, change only `targetPort` to `8080` after verifying that listener. Repeat the HTTP request from the original client to confirm the mapping works.

    **Simple example:** Keep the Service `port: 80`, set `targetPort: 8080`, and repeat `wget http://web:80` from the original lab client.

    **Command:** `kubectl -n week18 get svc web -o jsonpath='{.spec.ports[0].port}->{.spec.ports[0].targetPort}'` → **Expected output:** `80->8080 after correcting only the backend target in that scenario`

    **Key terms:** [Service](#term-service)

### Day 5 — NetworkPolicy Behavior and CNI Caveats

1. What does a NetworkPolicy select?

   **Answer:** A **NetworkPolicy** describes which network connections Kubernetes should allow for a set of Pods. Its `podSelector` picks the Pods it governs by matching their labels within the policy's **namespace**, the grouping the policy belongs to. Rules can separately select **peers**, meaning the sources allowed to connect in or the destinations the selected Pods can connect out to. The cluster's networking implementation must support NetworkPolicy for these rules to take effect.

   **Study note:** The policy's top-level `podSelector` identifies governed Pods in its own namespace. An empty selector `{}` covers every Pod there, so a specific lab label makes the exercise easier to control.

   **Simple example:** A policy with `podSelector.matchLabels.app: web` governs the matching Pods in `week18`, not all Pods in the cluster.

   **Command:** `kubectl -n week18 get networkpolicy POLICY -o jsonpath='{.spec.podSelector}'` → **Expected output:** `{"matchLabels":{"app":"web"}} would select the lab web Pods (replace POLICY)`

   **Key terms:** [NetworkPolicy](#term-networkpolicy)

2. What traffic directions can a policy control?

   **Answer:** Ingress governs inbound connections to selected Pods; egress governs outbound connections from them. A Pod can be isolated in one direction without being isolated in the other.

   **Study note:** Ingress means inbound connections and egress means outbound connections. The policy types identify which directions it applies to; a rule in one direction does not open the other.

   **Simple example:** An ingress rule can allow a request *to* Nginx; an egress rule can let the client send a request *from* its Pod.

   **Command:** `kubectl -n week18 get networkpolicy POLICY -o jsonpath='{.spec.policyTypes}'` → **Expected output:** `["Ingress","Egress"] if the policy covers both directions (replace POLICY)`

   **Key terms:** [NetworkPolicy](#term-networkpolicy), [Ingress and egress](#term-ingress-and-egress)

3. What determines whether a policy is enforced after Kubernetes accepts it?

   **Answer:** **CNI** stands for Container Network Interface, a standard used by networking plugins to connect containers to the network. The cluster's networking implementation must also support **NetworkPolicy enforcement**, meaning it actually allows or blocks connections according to the rules. Kubernetes can store the policy even when enforcement is absent. `kubectl get networkpolicy` confirms the rules were stored; compare expected allowed and denied requests to check whether they took effect.

   **Study note:** The API can store the policy regardless of whether the network plugin implements enforcement. Use a documented capable implementation and verify observed behavior in the lab.

   **Simple example:** The same manifest is accepted in two test clusters, but traffic is blocked only in the one configured with a policy-enforcing plugin.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://web` → **Expected output:** `compare outcomes before and after a known policy change to test enforcement`

   **Key terms:** [NetworkPolicy](#term-networkpolicy)

4. What does an ingress policy govern?

   **Answer:** Ingress rules govern new connections arriving at the selected Pods. For example, a rule can allow traffic from the expected client Pods on the backend's application port.

   **Study note:** Ingress rules say which sources and destination ports governed Pods can accept. For example, a policy can allow HTTP to `web` only from the labeled lab client.

   **Simple example:** An ingress policy on `web` can allow TCP port `80` from Pods labeled `role=client` in the same lab namespace.

   **Command:** `kubectl -n week18 describe networkpolicy POLICY` → **Expected output:** `inspect the ingress source selector and TCP port 80 rule (replace POLICY)`

   **Key terms:** [NetworkPolicy](#term-networkpolicy), [Ingress and egress](#term-ingress-and-egress)

5. What does an egress policy govern?

   **Answer:** Egress rules govern new connections initiated by the selected Pods. In the lab, remember that a client may need both DNS access and a permitted path to the application.

   **Study note:** Egress rules say which destinations and ports governed Pods can connect to. A rule allowing HTTP to the app does not automatically allow DNS queries to the resolver.

   **Simple example:** An egress policy on `client` can allow traffic to `web` on `80` while still requiring a separate rule for the DNS resolver.

   **Command:** `kubectl -n week18 describe networkpolicy POLICY` → **Expected output:** `inspect egress destinations for the app and DNS, which are separate flows (replace POLICY)`

   **Key terms:** [NetworkPolicy](#term-networkpolicy), [Ingress and egress](#term-ingress-and-egress)

6. What happens to a Pod selected by an ingress-isolating policy?

   **Answer:** **Ingress** means incoming traffic. A Pod becomes **ingress-isolated** when a NetworkPolicy selects it for ingress, assuming the networking implementation enforces policy. For example, an ingress policy with an empty allow list grants no incoming connections itself; another applicable policy can still allow the labeled client Pods to connect to `web` on port 80. Isolation is directional: it does not automatically restrict connections initiated by `web`.

   **Study note:** Once ingress isolation applies, new inbound connections must match a rule allowed by an applicable ingress policy. Outbound rules are evaluated separately and are not changed by ingress isolation alone.

   **Simple example:** An ingress-isolating policy with no allowed sources prevents ordinary new inbound connections to the selected lab Pod unless another policy allows them.

   **Command:** `kubectl -n week18 get networkpolicy POLICY -o yaml` → **Expected output:** `policyTypes: [Ingress] and ingress: [] describes isolation with no allow rules in that policy (replace POLICY)`

   **Key terms:** [Pod](#term-pod), [NetworkPolicy](#term-networkpolicy), [Ingress and egress](#term-ingress-and-egress)

7. How do allow rules combine when multiple policies select the same Pod?

   **Answer:** Allowed traffic from all applicable policies is combined for each direction. A second policy cannot revoke an allowance just by omitting it. When both ends are isolated, the source's egress and destination's ingress must both allow the connection.

   **Study note:** Allowed traffic is the union of applicable rules for a direction. An empty ingress rule list in one policy does not override an allow rule in another selecting the same Pod.

   **Key terms:** [Pod](#term-pod), [NetworkPolicy](#term-networkpolicy)

   **Worked example:** Suppose `web` allows ingress from the intended client, but that client is egress-isolated. Allowing DNS egress lets it resolve `web`; it does not let it connect to the app. Confirm the application's egress flow is allowed too. In the policy-capable lab, compare an expected-allowed request and an expected-denied request with otherwise equivalent DNS, port, and backend conditions.

   **Command:** `kubectl -n week18 get networkpolicy -o yaml` → **Expected output:** `compare the allow rules from every policy selecting the same Pod, not just the policy named deny-all`

8. Why can DNS fail after egress isolation?

   **Answer:** **Egress** means outgoing traffic. An **egress-isolated** client can initiate only the connections permitted by its applicable egress rules. Looking up `web` requires the client to contact a DNS resolver, usually on UDP or TCP port 53. If the rules allow HTTP but do not allow traffic to the configured resolver, `nslookup web` may time out before any HTTP connection is attempted. Compare the client's resolver settings with the policy instead of assuming the Service has no backends.

   **Study note:** A client usually resolves a name before making an HTTP connection. When egress is isolated, check whether traffic to the configured resolver is allowed, including required DNS transports for the setup.

   **Simple example:** After egress isolation, `wget http://web` can fail because `nslookup web` no longer receives an answer, even if HTTP to the backend is allowed.

   **Command:** `kubectl -n week18 exec client -- nslookup web` → **Expected output:** `a timeout after egress isolation prompts you to check whether DNS traffic is allowed`

   **Key terms:** [DNS](#term-dns), [Ingress and egress](#term-ingress-and-egress)

9. What is the default behavior for a Pod not isolated by a policy in a direction?

   **Answer:** It is generally non-isolated for that direction and allows traffic, unless another policy isolates it.

   **Study note:** With no policy isolating the Pod in that direction, standard NetworkPolicy does not restrict that direction. Other controls or routing failures can still stop the connection.

   **Simple example:** An ingress-only policy on `web` does not by itself restrict outbound connections from `web`; other controls can still apply.

   **Command:** `kubectl -n week18 get networkpolicy -o yaml` → **Expected output:** `if no egress-isolating policy selects web, standard NetworkPolicy does not restrict its outbound connections`

   **Key terms:** [Pod](#term-pod), [NetworkPolicy](#term-networkpolicy), [Ingress and egress](#term-ingress-and-egress)

10. Why test both permitted and denied traffic?

    **Answer:** The allowed request is your control: it shows the destination is reachable under the expected conditions. If that request works and a comparable request from an expected-denied client fails, the difference is stronger evidence for policy than a failure alone.

    **Study note:** An allowed flow confirms the app is still reachable where expected. A denied flow helps prove enforcement; if both fail, first verify DNS, endpoints, and the baseline before attributing it to policy.

    **Simple example:** After a working baseline, the labeled client still gets `200` while the unlabeled client no longer connects. That contrast is more useful than one failed request alone.

    **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://web` → **Expected output:** `compare this allowed client's response against the same request from the other lab client`

    **Key terms:** [Connection test](#term-connection-test)

11. Why verify the installed CNI's policy capability first?

    **Answer:** A policy object without enforcement can give a false sense of isolation.

    **Study note:** Look up the installed plugin's capability and configuration rather than using the mere presence of a policy object as evidence. Then check behavior on a known-good lab connection.

    **Simple example:** Before interpreting unchanged traffic, check the lab plugin's NetworkPolicy support and whether policy enforcement is enabled.

    **Command:** `kubectl -n kube-system get daemonsets` → **Expected output:** `can help identify the networking implementation to check against its NetworkPolicy documentation`

    **Key terms:** [NetworkPolicy](#term-networkpolicy), [CNI](#term-cni)

12. Why not disable all policies as a troubleshooting shortcut?

    **Answer:** It can expose workloads and alters cluster-wide security behavior.

    **Study note:** Removing policies can expose traffic for unrelated workloads and wipes out the conditions you intended to diagnose. Examine the source and destination policies for this one flow instead.

    **Simple example:** If only `client -> web` fails, inspect the policies for those Pods. Removing policies for the whole namespace could expose unrelated services.

    **Command:** `kubectl -n week18 get networkpolicy -o yaml` → **Expected output:** `inspect relevant selectors and directions without changing any policy`

    **Key terms:** [NetworkPolicy](#term-networkpolicy)

13. Which command lists policies in week18?

    **Answer:** Run `kubectl -n week18 get networkpolicy` to list the policy objects. Inspect their selectors to see which Pods are affected, then verify behavior with scoped tests.

    **Study note:** Use `kubectl -n week18 get networkpolicy` for the inventory. Inspect the relevant objects' selectors, directions, and rules next; a list of names cannot tell you whether a flow is allowed.

    **Simple example:** `kubectl -n week18 get networkpolicy` might list `allow-web`. Its name is only a starting point; inspect its selectors and rules next.

    **Command:** `kubectl -n week18 get networkpolicy` → **Expected output:** `shows policy names in week18, for example allow-web if you created it`

    **Key terms:** [NetworkPolicy](#term-networkpolicy)

14. What does NetworkPolicy match when a client connects through a Service name?

    **Answer:** Standard NetworkPolicy does not select DNS names or Service objects. Pod and namespace selectors describe the intended peers; when IP-based rules interact with Service address translation, behavior can depend on the network implementation.

    **Study note:** Standard NetworkPolicy does not match a DNS hostname string. Check the actual peers and ports seen on the connection; for IP-based rules, address translation order can vary by implementation.

    **Simple example:** Whether the client types `web` or its address, a standard Pod-selector policy evaluates endpoint labels and ports, not the letters `w-e-b`.

    **Command:** `kubectl -n week18 describe networkpolicy POLICY` → **Expected output:** `look for selectors, IP blocks, and ports rather than a DNS-name matcher (replace POLICY)`

    **Key terms:** [Service](#term-service), [Backend and client](#term-backend-and-client), [NetworkPolicy](#term-networkpolicy)

15. What safe scope should a policy exercise use?

    **Answer:** A disposable namespace/cluster you own; avoid shared/production infrastructure.

    **Study note:** Keep the exercise in a disposable lab and use selectors restricted to the practice Pods. Save the known-good configuration so you can restore it without altering shared policies.

    **Simple example:** Select only Pods labeled for your test in a disposable `week18` namespace rather than trying a broad policy on shared workloads.

    **Command:** `kubectl -n week18 get pods --show-labels` → **Expected output:** `verify the exercise's labels select only the intended practice Pods`

    **Key terms:** [NetworkPolicy](#term-networkpolicy)

### Day 6 — Combined Break/Fix Lab

1. Why break only one variable at a time?

   **Answer:** One change gives you one explanation to test against the known-good baseline. If both the selector and port are wrong, fixing the port alone can appear ineffective because the Service still has no backends.

   **Study note:** If the selector and port change together, a failed request does not tell you which change caused it. Restore and verify the baseline before testing a second field.

   **Worked example:** Record a successful HTTP request and the ready EndpointSlices before changing anything. After a selector mismatch, expect the backend addresses to disappear. Restore the selector and verify HTTP again before testing a port mismatch. If the addresses remain but the request fails during the port test, you have evidence that selection and connectivity are different checks.

   **Command:** `kubectl diff -f web-selector-test.yaml` → **Expected output:** `the only intended manifest change should be the selector for this isolated exercise (use your saved test manifest)`

2. Which is a good first test fault: selector, port, or policy?

   **Answer:** A Service selector mismatch is a controlled, reversible first fault.

   **Study note:** Start with the selector: changing only it can make ready endpoints disappear without removing the Service name or address. Compare the ready endpoint list and HTTP result before and after.

   **Simple example:** Change only the selector from `app=web` to `app=wrong`. The Service can still resolve while the set of ready backends disappears.

   **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web` → **Expected output:** `ENDPOINTS can become <none> after only the selector stops matching`

   **Key terms:** [Port and listener](#term-port-and-listener), [NetworkPolicy](#term-networkpolicy)

3. What evidence should you save before applying a deliberate fault?

   **Answer:** Working manifest, context, Pod labels/readiness, Service and EndpointSlice state, and successful baseline request.

   **Study note:** Save a successful HTTP response from the lab client, the exact Service selector and ports, and current endpoint readiness. The working baseline tells you the failure was introduced during the exercise.

   **Simple example:** Before changing anything, record a successful request to `http://web`, the Service's ports, and its ready endpoint addresses.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -qO- http://web` → **Expected output:** `save a successful baseline page before testing an isolated fault`

   **Key terms:** [Apply](#term-apply)

4. What symptom can a selector mismatch produce?

   **Answer:** Service has no matching backends; requests may fail or time out.

   **Study note:** The Service can still exist and resolve while no matching backend can receive traffic. Compare actual Pod labels before treating this as a DNS problem.

   **Simple example:** With a wrong selector, `nslookup web` can still succeed while `wget http://web` fails because no backend matches.

   **Command:** `kubectl -n week18 exec client -- nslookup web` → **Expected output:** `still returns the Service address even if no Pod matches its selector`

   **Key terms:** [Symptom and root cause](#term-symptom-and-root-cause), [Service selector](#term-service-selector)

5. What will an empty EndpointSlice tell you?

   **Answer:** In the selector experiment, losing the backend addresses after changing only the selector is evidence that selection broke. Restore the selector and confirm that addresses return before using HTTP to test the port.

   **Study note:** Check all slices labeled for `web`, then distinguish no backend addresses from addresses marked unready. The first suggests a selection problem; the second sends you toward Pod readiness.

   **Simple example:** If all slices have zero addresses, check that the selector matches labels. If addresses are present but unready, check why the readiness probe fails.

   **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web -o yaml` → **Expected output:** `distinguish endpoints: [] from a populated endpoint with ready: false`

   **Key terms:** [EndpointSlice and endpoint](#term-endpointslice-and-endpoint)

6. Why test a port mismatch after confirming endpoints exist?

   **Answer:** It separates selection/backend availability from listener/port mapping.

   **Study note:** With no usable endpoints, the request cannot reach any Pod port, so it cannot teach you about a listener mismatch. Start the port exercise with at least one ready backend.

   **Simple example:** Confirm a ready endpoint first; otherwise changing `targetPort` from 80 to 81 cannot isolate the effect of the port change.

   **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web -o yaml` → **Expected output:** `confirm at least one ready address before interpreting a port-only test`

   **Key terms:** [EndpointSlice and endpoint](#term-endpointslice-and-endpoint), [Port and listener](#term-port-and-listener)

7. Why only test a policy fault when CNI enforcement is known?

   **Answer:** Otherwise the result cannot tell whether the CNI enforces the policy semantics.

   **Study note:** If the plugin does not enforce policies, a new policy object may not change traffic. Confirm enforcement with controlled positive and negative checks before drawing a conclusion.

   **Simple example:** If your lab network does not enforce policy, an unchanged HTTP result after creating a policy does not test whether your rules were correct.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://web` → **Expected output:** `unchanged behavior is inconclusive unless policy enforcement was independently verified`

   **Key terms:** [NetworkPolicy](#term-networkpolicy), [CNI](#term-cni)

8. Why avoid deleting generated EndpointSlices?

   **Answer:** Controllers regenerate them; fix the owning Service or Pods instead.

   **Study note:** Generated slices are observations of the desired state, not the source of the selectors. Deleting one may only cause it to be recreated and can interrupt routing during the experiment.

   **Simple example:** Deleting a generated slice for `web` can briefly disrupt routing; the controller may recreate it from the same selector and Pod labels anyway.

   **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web -o yaml` → **Expected output:** `inspect the generated state rather than deleting it`

   **Key terms:** [EndpointSlice and endpoint](#term-endpointslice-and-endpoint)

9. What does a DNS success plus HTTP failure narrow down?

   **Answer:** DNS is working; inspect endpoints, ports, listeners, routing, and policy.

   **Study note:** Name resolution worked for this client and query. Compare its result with the intended Service IP, then inspect ready endpoints, mapping, the listener, and applicable policy.

   **Simple example:** If `nslookup web` returns the expected ClusterIP, look at usable endpoints and the listener rather than assuming a lookup failure.

   **Command:** `kubectl -n week18 describe svc web` → **Expected output:** `if DNS resolved correctly, inspect the Service's endpoints and port mapping next`

   **Key terms:** [DNS](#term-dns), [HTTP and path](#term-http-and-path)

10. What does a DNS failure suggest checking first?

    **Answer:** Resolver config, CoreDNS health/service, namespace/name, and DNS egress allowance.

    **Study note:** Check the exact name, namespace, resolver settings, and DNS reachability. `NXDOMAIN` points toward the queried name or DNS data; a timeout points toward lack of a timely reply.

    **Simple example:** If `web` does not resolve from `default`, try `web.week18` and check whether the Pod's resolver replies before investigating HTTP ports.

    **Command:** `kubectl -n week18 exec client -- nslookup web.week18.svc.cluster.local` → **Expected output:** `record whether the full name returns an address, a negative reply, or a timeout`

    **Key terms:** [DNS](#term-dns)

11. Why record the exact command and output?

    **Answer:** It makes the diagnosis reproducible and ties output to the change.

    **Simple example:** Record `kubectl -n week18 exec client -- wget -O- http://web` along with the exact error so the next attempt uses the same path.

    **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://web` → **Expected output:** `save exit output such as Connection refused along with this exact command`

    **Study note:** Record where the command ran and exactly which host and port it used. `wget http://web` inside the client and a browser on your laptop do not take the same network path.

12. How should the correct manifest be restored?

    **Answer:** Reapply the saved known-good manifest or reverse only the exact deliberate patch.

    **Study note:** Reapply the saved correct lab manifest so the owning objects return to their intended settings. Let Kubernetes update generated EndpointSlices instead of fixing them by hand.

    **Simple example:** Reapply your saved known-good Service manifest with `app=web` and target port `80`, then let the controller update the generated slices.

    **Command:** `kubectl apply -f web.yaml` → **Expected output:** `service/web configured when applying the known-good lab manifest (use its actual saved path)`

    **Key terms:** [Manifest](#term-manifest)

13. What does post-fix verification include?

    **Answer:** Endpoints return, positive request succeeds, and intended negative case behaves as expected.

    **Simple example:** Repeat the same request from `client`, expect the Nginx response, and verify the restored Service has at least one ready endpoint.

    **Command:** `kubectl -n week18 exec client -- wget -T 5 -qO- http://web` → **Expected output:** `the original Nginx response returns after the correct mapping is restored`

    **Study note:** Repeat the original HTTP test from the same client and confirm the restored selector, target port, and endpoint readiness. A successful `kubectl apply` alone is not a connectivity result.

14. Why avoid disabling all NetworkPolicies to diagnose one flow?

    **Answer:** Disabling all policies can expose unrelated workloads and removes the evidence needed to identify the rule affecting the flow. Compare the relevant selectors and test the intended behavior within the lab scope instead.

    **Study note:** Check only the policies that select the involved Pods and the required directions. A blanket change might alter unrelated traffic and would not tell you which rule mattered.

    **Simple example:** If one client cannot reach `web`, compare that client's egress and the backend's ingress rules before touching other policies.

    **Command:** `kubectl -n week18 describe networkpolicy POLICY` → **Expected output:** `review the relevant peer and direction without disabling unrelated protections (replace POLICY)`

    **Key terms:** [NetworkPolicy](#term-networkpolicy)

15. What should you do if the expected break does not occur?

    **Answer:** Stop, inspect current labels, endpoints, events, and assumptions; don't add additional faults blindly.

    **Simple example:** If changing the selector did not break your request, check whether you tested localhost through an open port-forward instead of `web` from the lab client.

    **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://web` → **Expected output:** `retest the original Service path instead of localhost or a Pod IP`

    **Study note:** Check that the edit reached the intended object and that you retested the original path. A port-forward can bypass the very Service routing behavior you wanted to observe.

### Day 7 — Review Challenge

1. What are the main layers in a client-to-Service request?

   **Answer:** Client readiness, DNS, Service selection, ready endpoints, ports, routing, and policy.

   **Study note:** Follow this chain: client command, name resolution, Service address and port, usable endpoint, and backend listener. Policy can affect the DNS lookup as well as the app connection.

   **Simple example:** For `wget http://web`, DNS finds the Service address, forwarding picks a ready backend, and Nginx must listen at the target port; policy can affect the flow.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -S -O- http://web` → **Expected output:** `HTTP/1.1 200 OK indicates this request made it through the layers`

   **Key terms:** [Service](#term-service), [Backend and client](#term-backend-and-client)

2. What is the difference between Pod IP and ClusterIP?

   **Answer:** Pod IP is assigned to a specific Pod; ClusterIP is a stable virtual Service address.

   **Study note:** A Pod IP addresses a particular Pod and can change on replacement. The ClusterIP stays with the Service and gives clients one address for a changing set of backends.

   **Simple example:** `10.244.1.9` might belong to today's Pod; `10.96.0.20` can still identify `web` after that Pod is replaced.

   **Command:** `kubectl -n week18 get pods -l app=web -o wide` → **Expected output:** `the listed Pod IP differs from CLUSTER-IP in kubectl get svc web`

   **Key terms:** [Pod](#term-pod), [Pod IP and ClusterIP](#term-pod-ip-and-clusterip)

3. What does an empty EndpointSlice usually indicate?

   **Answer:** No addresses are recorded in that slice. Compare all slices and distinguish missing addresses from addresses marked unready: the first points you toward selection or publication; the second toward Pod readiness or termination.

   **Study note:** Inspect all slices for the Service, then compare the Service selector with the actual Pod labels. If addresses are present but unready, look at Pod conditions instead.

   **Simple example:** If `web` selects `app=web` but every Pod says `app=www`, no Pods match and the Service has no selected backend addresses.

   **Command:** `kubectl -n week18 get endpointslices -l kubernetes.io/service-name=web` → **Expected output:** `ENDPOINTS <none> across the matching slices warrants checking the selector and Pods`

   **Key terms:** [EndpointSlice and endpoint](#term-endpointslice-and-endpoint)

4. What can you rule out after DNS succeeds, and what do you still need to test?

   **Answer:** If the name resolves to the expected ClusterIP from the intended client, basic name resolution worked for that test. You still need to check ready endpoints, target port, policy, and whether the application returns the expected HTTP response.

   **Study note:** DNS success rules out a failed lookup for that exact client and query, not a lookup of the wrong Service. Verify the returned IP, then test endpoint readiness and an HTTP request at the right port.

   **Simple example:** If the name returns the intended ClusterIP, that lookup worked. Next try HTTP and inspect endpoints and port mapping if it fails.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://web` → **Expected output:** `if the expected address already resolved, this tests the remaining HTTP path`

   **Key terms:** [DNS](#term-dns)

5. What does an HTTP 404 establish, and what does it leave uncertain?

   **Answer:** An HTTP component, such as the backend or a proxy, received the request and returned a response. That is not the same as confirming that the intended backend handled it; check the target, path, and relevant logs.

   **Study note:** An HTTP server replied, so the request reached some server. It may have been a proxy, the wrong backend, or the intended app with a nonexistent path; check headers, app logs, and the URL.

   **Key terms:** [HTTP and path](#term-http-and-path)

   **Worked example:** If the same client gets an HTTP `200` for `/` but `404` for `/missing`, investigate the requested path rather than the Service selector. If it gets a refusal instead, look for the wrong target port or an active rejection; if it times out, check which stage timed out and look for routing, policy, or a slow backend. Neither refusal nor timeout identifies a cause by itself.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -S -O- http://web/missing` → **Expected output:** `HTTP/1.1 404 Not Found shows an HTTP server replied, not that you reached the intended path`

6. How does connection refused differ from timeout?

   **Answer:** Refused usually means an active rejection/no listener; timeout means no timely response.

   **Study note:** Refused means some component returned a rejection; timeout means the client did not get a usable answer before its deadline. Both can have several causes, so compare with known-good traffic.

   **Simple example:** `Connection refused` can arrive immediately when a port is closed. A request that waits until its deadline without an answer has timed out instead.

   **Expected output:** `Connection refused (immediate rejection) versus download timed out (no timely usable response)`

   **Key terms:** [Refusal and timeout](#term-refusal-and-timeout)

7. Why does `containerPort` not prove a process is listening?

   **Answer:** `containerPort` is configuration metadata, not evidence that the process bound a socket. Check the app's listener or test the intended port from the lab client to verify it.

   **Study note:** A process must bind the expected address and port independently of the manifest. Check the app configuration or test its actual listener from a suitable lab client.

   **Simple example:** A Pod can declare `containerPort: 80` yet run a server configured only for `8080`; verify the process, not just the YAML declaration.

   **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://POD_IP:80` → **Expected output:** `test the real socket rather than inferring it from containerPort (replace POD_IP)`

   **Key terms:** [Port and listener](#term-port-and-listener)

8. What is the role of Service selector labels?

   **Answer:** The selector's label pairs determine which Pods are candidates for the Service. Matching the selector is separate from being ready to receive traffic.

   **Study note:** The selector matches key-value tags, not Pod names. A replacement Pod with the same labels can join the Service once it is ready, without editing the Service.

   **Simple example:** The `app=web` label lets a new `web-xyz` Pod join as soon as it becomes Ready, even though the old Pod was called `web-abc`.

   **Command:** `kubectl -n week18 get pods -l app=web --show-labels` → **Expected output:** `both old and replacement Pod names can match app=web during a rollout`

   **Key terms:** [Labels](#term-labels), [Service](#term-service), [Service selector](#term-service-selector)

9. What is the role of targetPort?

   **Answer:** It identifies the Pod's application port receiving Service traffic.

   **Study note:** The Service accepts traffic on its `port`, then sends it to the backend's `targetPort`. For example, `80` can remain the public-facing number within the cluster even after the app moves to `8080`.

   **Simple example:** Set `targetPort: 8080` when the app listens there; keep `port: 80` if clients should continue calling `http://web`.

   **Command:** `kubectl -n week18 get svc web -o jsonpath='{.spec.ports[0].targetPort}'` → **Expected output:** `8080 in an example where the app moved but the Service kept port 80`

   **Key terms:** [Port and listener](#term-port-and-listener)

10. Why can port-forward mislead a Service diagnosis?

    **Answer:** It tunnels through the API server and doesn't exercise the same data path as ordinary Service routing.

    **Study note:** Kubectl tunnels to one chosen Pod, so success there does not confirm that `web` resolves or that ordinary traffic reaches the same Pod via the Service. Retest from the lab client.

    **Simple example:** The laptop tunnel can return Nginx's page while the in-cluster client fails to resolve `web`. Those tests use different paths.

    **Command:** `kubectl -n week18 exec client -- wget -T 5 -O- http://web` → **Expected output:** `this path can fail even when localhost:8093 succeeds through port-forward`

    **Key terms:** [Service](#term-service), [Port and listener](#term-port-and-listener), [Port-forward](#term-port-forward)

11. What can NetworkPolicy restrict?

    **Answer:** NetworkPolicy can restrict which connections selected Pods receive or initiate. For example, an ingress policy can limit a backend port to the intended client Pods.

    **Study note:** Standard NetworkPolicy controls selected Pods' network connections in the ingress or egress direction. It is not an HTTP router and does not match URL paths like `/health`.

    **Simple example:** A policy can allow TCP 80 from a labeled Pod, but it cannot allow `/health` and deny `/admin` on that same connection based on the URL.

    **Command:** `kubectl -n week18 describe networkpolicy POLICY` → **Expected output:** `shows network peers and ports, not individual URL paths (replace POLICY)`

    **Key terms:** [NetworkPolicy](#term-networkpolicy)

12. What determines whether NetworkPolicy is actually enforced?

    **Answer:** Kubernetes stores the policy, but the installed network implementation must implement it. Verify that support for the lab and confirm it with a working control request and a comparable expected-denied request.

    **Study note:** The installed plugin must support and implement the policy. The API accepting a manifest only shows the object was valid enough to save, not that packets are filtered.

    **Simple example:** Seeing `networkpolicy.networking.k8s.io created` confirms submission; a controlled before-and-after test checks whether the plugin filters the traffic.

    **Command:** `kubectl -n week18 get networkpolicy` → **Expected output:** `lists accepted objects, but a controlled traffic test is still needed to verify enforcement`

    **Key terms:** [NetworkPolicy](#term-networkpolicy)

13. Why test both allowed and denied flows?

    **Answer:** You are checking for two regressions: accidentally blocking callers that should work and accidentally allowing callers that should be blocked. Test both against the same destination and port, and record the expected result for each client.

    **Study note:** Use clients that differ only in the policy-relevant condition when practical, such as a label. If the allowed request succeeds and the denied one fails after a working baseline, the contrast is meaningful.

    **Simple example:** Test an allowed labeled client and a comparable unlabeled client. If neither works, check that the target was healthy before treating it as a policy result.

    **Expected output:** `same HTTP test after a healthy baseline: labeled client -> HTTP 200; unlabeled client -> connection times out (illustrative policy comparison)`

    **Key terms:** [Connection test](#term-connection-test)

14. What evidence should precede a CNI change?

    **Answer:** Context, CNI status, Pod/Service/EndpointSlice data, routes, events, and repeatable tests.

    **Study note:** First collect repeatable evidence from the intended client and verify DNS, endpoint readiness, the listener, and applicable policies. Check network plugin health and configuration only when the evidence points there.

    **Simple example:** If the name, ready endpoints, ports and applicable rules all check out but traffic consistently fails from one node, record that pattern before considering a plugin change.

    **Command:** `kubectl -n week18 get pods -o wide` → **Expected output:** `compare the node placement of clients with repeatable failures and successful clients`

    **Key terms:** [CNI](#term-cni)

15. How should you clean up the review lab?

    **Answer:** Verify the kind context, delete only namespace `week18`, and remove only the named disposable cluster if desired.

    **Simple example:** Confirm the current context is the disposable lab; then remove the intended practice objects in `week18` and list them again to verify cleanup.

    **Command:** `kubectl -n week18 get deployment,service,pod` → **Expected output:** `verify the named practice objects are gone after scoped cleanup`

    **Study note:** Verify the current cluster context and remove only the intended disposable lab resources. Afterward, confirm the practice objects are gone without touching workloads in another namespace.

## Glossary

<a id="term-apply"></a>

**Apply:** Submitting declarative settings to the API server. Successful application does not mean the workload has finished starting.

<a id="term-backend-and-client"></a>

**Backend and client:** The client sends the request. A backend is an application instance that can receive it.

<a id="term-cluster"></a>

**Cluster:** A Kubernetes environment made up of the machines that run workloads and the components that control them.

<a id="term-cni"></a>

**CNI:** Container Network Interface is a standard for plugins that connect containers to a network. Policy enforcement is the networking implementation's ability to actually allow or block traffic according to the rules.

<a id="term-connection-test"></a>

**Connection test:** An allowed test checks whether the intended request succeeds. A denied test checks whether a comparable request that should be blocked fails while the destination is known to work.

<a id="term-container"></a>

**Container:** An isolated environment that runs the application's process from a packaged image.

<a id="term-container-image"></a>

**Container image:** A packaged filesystem and startup defaults used to create a container. Downloading it is called pulling it.

<a id="term-coredns"></a>

**CoreDNS:** The DNS software that commonly answers Kubernetes Service-name queries and forwards other name lookups.

<a id="term-dns"></a>

**DNS:** The name lookup system that turns a name such as `web` into an address. A successful lookup is not a successful connection.

<a id="term-endpointslice-and-endpoint"></a>

**EndpointSlice and endpoint:** An EndpointSlice lists some of a Service's backend addresses, ports, and readiness. In a probe or URL question, an endpoint can instead mean an application path such as `/ready`.

<a id="term-expanded-output-and-object-details"></a>

**Expanded output and object details:** `-o wide` adds columns to a resource list. `describe` summarizes one object's settings, current state, and available diagnostic details.

<a id="term-http-and-path"></a>

**HTTP and path:** HTTP is the web request protocol. A path such as `/ready` names what to request. A `404` means an HTTP server or proxy responded that it could not find the requested resource.

<a id="term-ingress-and-egress"></a>

**Ingress and egress:** Ingress is traffic initiated toward a Pod, and egress is traffic initiated by it. Isolation limits new connections in the selected direction to what applicable rules allow.

<a id="term-kubectl"></a>

**kubectl:** The command-line client that reads or changes Kubernetes objects through the API server.

<a id="term-labels"></a>

**Labels:** Key-value tags on objects, such as `app=web`. Tools and controllers use them to identify related objects.

<a id="term-logs-and-previous-instance"></a>

**Logs and previous instance:** Logs are captured process output. With `--previous`, kubectl asks for the last terminated run of the same container within the same Pod.

<a id="term-manifest"></a>

**Manifest:** A declaration of what Kubernetes should create or configure, usually written in YAML.

<a id="term-namespace"></a>

**Namespace:** A named grouping inside one cluster. Many objects have names that only need to be unique within their namespace.

<a id="term-networkpolicy"></a>

**NetworkPolicy:** In networking questions, a NetworkPolicy describes which connections are allowed for selected Pods when the cluster implements those rules.

<a id="term-nginx-and-curl"></a>

**Nginx and curl:** Nginx is the lab's web server. `curl` is a command that can send web requests; it may be missing from images built to run only the server.

<a id="term-pod"></a>

**Pod:** The smallest unit Kubernetes places on a machine; it contains one or more containers that run together.

<a id="term-pod-ip-and-clusterip"></a>

**Pod IP and ClusterIP:** A Pod IP addresses one Pod. A ClusterIP is a stable internal address for a Service whose backends may change.

<a id="term-port-and-listener"></a>

**Port and listener:** A port is a numbered network destination. A listener is a program waiting for connections there. A Service exposes `port` and forwards to `targetPort` on a backend; `containerPort` declares the intended port but does not start a listener.

<a id="term-port-forward"></a>

**Port-forward:** A temporary path from a local port through Kubernetes to a selected Pod. This tests a different path from a normal request to a Service's ClusterIP.

<a id="term-readiness"></a>

**Readiness:** Whether a Pod can receive traffic now. The `READY` count in Pod output shows ready containers; the Pod's `Ready` condition is a separate signal.

<a id="term-refusal-and-timeout"></a>

**Refusal and timeout:** A refusal is an explicit rejection of a connection. A timeout means no expected response arrived before the deadline and does not identify the blocker on its own.

<a id="term-resolver-search-suffix-and-full-name"></a>

**Resolver, search suffix, and full name:** The resolver answers name queries. A search suffix expands `web` into a longer name. A fully qualified name already includes the namespace and cluster domain.

<a id="term-running"></a>

**Running:** A Pod phase indicating it is assigned and its containers have been created, with at least one running or starting or restarting. It does not guarantee readiness.

<a id="term-service"></a>

**Service:** A Kubernetes object that gives clients a stable way to reach an application even when its backend Pods change.

<a id="term-service-selector"></a>

**Service selector:** A rule that matches Pod labels to decide which Pods are candidates to receive traffic for a Service.

<a id="term-status"></a>

**Status:** The part of an object that typically reports observed state or progress, often written by a controller rather than by the user.

<a id="term-symptom-and-root-cause"></a>

**Symptom and root cause:** A symptom is what you observe, such as a failing status. A root cause is the underlying problem that explains it.
