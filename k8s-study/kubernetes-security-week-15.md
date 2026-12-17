# Kubernetes Study Guide — Week 15: etcd, Certificates, kubeconfig, and RBAC

**Audience:** Kubernetes learner · **Time:** 1 hour/day · **Plan:** Month 4, Week 3

## Goal

Understand the cluster datastore, practice safe etcd snapshot concepts, inspect certificate validity, manage kubeconfig context awareness, and apply least-privilege RBAC.

| Day | Focus |
|---|---|
| 1 | etcd and snapshot purpose |
| 2 | Snapshot backup and verification |
| 3 | Restore concepts and recovery planning |
| 4 | Certificates and expiration |
| 5 | kubeconfig and contexts |
| 6 | Role, RoleBinding, and authorization checks |
| 7 | Review and security cleanup |

## Safety

Do not copy etcd credentials or kubeconfig files into chat or source control. Do not run restore commands against a cluster you care about. Restore replaces cluster state and is a destructive operation; practice only with a disposable kubeadm VM cluster and a documented recovery plan. Paths and certificate locations vary by distribution.

This continues the Week 13 Hyper-V kubeadm lab: `ubuntu1` (`192.168.250.11`) is the single control plane with stacked etcd; `ubuntu2` and `ubuntu3` are workers. Run control-plane and etcd inspection only on `ubuntu1`. The lab is not HA. Do not perform the restore exercise on these VMs: use a separate clone or disposable cluster, since restore replaces cluster state.

## Day 1 — etcd concepts

etcd stores Kubernetes API data. A snapshot is one part of recovery; also preserve encryption configuration, certificates, manifests, and version details securely. A backup is useful only if it can be restored and validated.

On a kubeadm control plane, inspect the static Pod manifest and etcd configuration locally. Do not expose credentials or edit manifests:

```bash
sudo ls -l /etc/kubernetes/manifests
```

## Day 2 — Understand and Practice an etcd Snapshot

**Goal:** Learn what a snapshot captures, find the connection details kubeadm configured, and understand how a backup is saved and checked.

**Important safety boundary:** Inspect your current Week 13 cluster on ubuntu1, but do not use it as the restore practice target. The snapshot command below is a template, not a ready-to-run command. Perform an actual save/restore rehearsal only on a separate disposable clone or cluster with no data you need. **Never run restore against the working Week 13 VMs.**

### Step 1: Understand what the snapshot is

An etcd snapshot is a point-in-time copy of the Kubernetes API database: for example, Deployments, Services, RBAC objects, and Secret objects. It does not contain application files stored in PersistentVolumes. It may also require the original encryption-at-rest key/configuration, certificates, and compatible version/topology information to recover the cluster.

Think of the snapshot as a backup of Kubernetes' **cluster records**, not as a full copy of every VM or every application's data.

### Step 2: Inspect the kubeadm etcd configuration

**Where: ubuntu1 only**, in its Ubuntu terminal. Restore the kubeconfig environment for this shell and confirm the target:

```bash
export KUBECONFIG="$HOME/.kube/week13.conf"
hostname
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
```

Expect `ubuntu1` and `https://192.168.250.11:6443`. Inspect the etcd static Pod manifest without editing or copying it:

```bash
sudo grep -nE 'image:|--listen-client-urls|--cert-file|--key-file|--trusted-ca-file|--data-dir|hostNetwork:' /etc/kubernetes/manifests/etcd.yaml
```

This shows the etcd image/version and configured endpoint, TLS file paths, data directory, and host-network setting, if present. Path names in the manifest may be container paths mounted from the host; note the corresponding hostPath volume mappings before using them with a host-side `etcdctl`. **Never print or share private key contents.** If the manifest uses different arguments, follow those actual values and the matching etcd documentation; do not assume the example paths below.

### Step 3: Understand the snapshot command's parts

The general command shape is:

```bash
ETCDCTL_API=3 etcdctl \
  --endpoints=https://ETCD_ENDPOINT:2379 \
  --cacert=/actual/path/to/etcd-ca.crt \
  --cert=/actual/path/to/client.crt \
  --key=/actual/path/to/client.key \
  snapshot save /separate/backup/storage/etcd-snapshot.db
```

This block contains **example placeholders** (`ETCD_ENDPOINT` and the paths). Do not paste or execute it unchanged. Replace each value only after identifying the actual endpoint, host-visible certificate paths, and an existing protected backup destination in a disposable lab.

| Part | Meaning |
|---|---|
| `ETCDCTL_API=3` | Use the etcd v3 API for the command. |
| `etcdctl` | The etcd command-line client; use a version compatible with the etcd server. |
| `--endpoints` | The HTTPS address of the etcd client endpoint. On kubeadm, `127.0.0.1:2379` is often used from the control-plane host when etcd is configured with host networking, but verify the manifest first. |
| `--cacert` | CA certificate used to verify etcd's TLS certificate. |
| `--cert` and `--key` | Client certificate and private key used to authenticate to etcd. Protect the key. |
| `snapshot save` | Ask etcd to save a consistent snapshot. |
| final file path | Destination for the snapshot; choose protected storage separate from the node and preferably outside the host/failure domain. |

The snapshot contains sensitive cluster information. Encrypt it, restrict access, and do not store the only copy on ubuntu1 or on the same laptop that hosts the VMs.

### Step 4: Perform a save only in a disposable lab

If you have made a separate disposable clone for backup practice, first confirm its identity and that the backup destination is mounted and protected. Use the actual etcd version, endpoint, host certificate paths, and destination discovered in that clone. Then adapt the template above and run it **on that clone's control-plane node only**.

Do not install an arbitrary `etcdctl` package or use a client from another version without checking compatibility. Depending on the distribution, the matching `etcdctl`/`etcdutl` binaries may be available from the etcd image or an approved matching package. Follow the version-specific etcd instructions. If you have not created a separate disposable clone, stop after inspection and write down the command structure; that completes the conceptual exercise without touching live state.

### Step 5: Verify the snapshot file

On the disposable lab, use the matching etcd tooling to inspect snapshot status (for current etcd releases, `etcdutl snapshot status` is the preferred verification command):

```bash
etcdutl --write-out=table snapshot status /separate/backup/storage/etcd-snapshot.db
```

Replace the example path with the actual saved snapshot path. Record the reported hash, revision, key count, and size if shown. This verifies snapshot metadata/integrity checks available to the tool; it does **not** prove you can restore a working Kubernetes cluster. Only a restore rehearsal in a separate disposable environment proves that the documented recovery process works.

### Day 2 evidence to record

Write down the etcd server version, configured endpoint, certificate **paths only**, snapshot location and checksum/status, where the independent copy is stored, and whether a restore was actually tested. Do not record private key contents or credentials. If you only inspected ubuntu1 and did not create a disposable clone, explicitly record: **"Snapshot procedure reviewed; no snapshot or restore performed on the working cluster."**

## Day 3 — Plan an etcd Restore (No Restore Commands Today)

**Goal:** Write a recovery plan that another administrator could follow if the control plane and its etcd data were lost. Today is a planning exercise. **Do not run restore commands or change `/var/lib/etcd` on the working Week 13 cluster.** Restoring etcd replaces cluster state.

### Step 1: State the failure scenario

Imagine `ubuntu1` and its etcd data are lost, but you have an etcd snapshot from before the failure. In this lab, ubuntu2 and ubuntu3 are workers, not control planes; they do not contain another etcd member that can take over. Existing worker containers may continue running for a while, but Kubernetes API operations and scheduling cannot continue normally without the control plane.

Write one sentence describing what failed and what you want to recover, for example: “The control-plane VM was lost; restore the Kubernetes API state from the latest verified snapshot on a replacement disposable control-plane VM.” Do not use the working ubuntu1 as the test restore target.

### Step 2: Decide whether a usable backup exists

Use the evidence recorded on Day 2. Find:

- Snapshot file location and checksum/status result.
- When it was taken and what cluster state it represents.
- Whether a separate protected copy exists outside ubuntu1 and its physical host.
- Whether a restore was successfully tested, and in which disposable environment.

If the snapshot exists only on ubuntu1, has no verification evidence, or its restore has never been tested, mark the scenario **NO-GO: recovery capability not proven**. Do not claim that a file's presence alone proves recovery is possible.

### Step 3: Inventory what the restore depends on

On **ubuntu1**, these are read-only inspections. Re-enable the Week 13 kubeconfig in this shell if needed:

```bash
export KUBECONFIG="$HOME/.kube/week13.conf"
hostname
kubectl config view --minify -o jsonpath='{.clusters[0].cluster.server}{"\n"}'
kubectl -n kube-system get pods -o wide
kubectl -n kube-flannel get pods -o wide
sudo grep -nE 'image:|--data-dir|hostPath:|mountPath:|--listen-client-urls|--cert-file|--key-file|--trusted-ca-file' /etc/kubernetes/manifests/etcd.yaml
kubeadm version -o short
```

Record values, **not credential contents**:

| Recovery detail | What to record |
|---|---|
| Cluster topology | kubeadm with stacked etcd; one control-plane node in this lab |
| Kubernetes and etcd versions | Versions from the node and etcd image/configuration |
| etcd data directory | Actual data directory indicated by the manifest's `--data-dir` and volume mapping |
| Snapshot | Protected location, date, checksum, revision/status, and tested/not-tested result |
| Encryption at rest | Whether enabled; where its configuration and required decryption key are securely held |
| PKI and kubeadm configuration | Secure locations/backup plan for needed certificates and cluster configuration; never put private keys in the worksheet |
| Network and add-ons | API endpoint, Pod/Service CIDRs, and CNI name/version needed to rebuild connectivity |
| Application data | Separate backup/restore plan for PV data, databases, and external services; etcd does not contain those files |

If any value is unknown, record **unknown** and identify how to find it in the official version-specific procedure. Do not guess paths or credentials.

### Step 4: Write the recovery sequence in plain language

Read the [etcd disaster recovery guide](https://etcd.io/docs/) and the Kubernetes [etcd operations guide](https://kubernetes.io/docs/tasks/administer-cluster/configure-upgrade-etcd/) for the exact etcd version and topology. Summarize the sequence without copying a command block:

1. Isolate the recovery environment so it cannot contact or impersonate the working cluster.
2. Obtain the verified snapshot, required keys/configuration, certificates, and compatible tooling.
3. Stop the API server and etcd processes **in the disposable recovery environment** before replacing its etcd state.
4. Restore the snapshot using the version-specific etcd procedure into the planned data directory; update the disposable kubeadm/static-Pod configuration if the restore procedure requires it.
5. Start etcd and the control plane in the documented order, then install/configure the matching CNI.
6. Restore application persistent data separately. Recreating Kubernetes objects from etcd does not recreate files in a PV.

These are planning checkpoints, not a universal executable procedure. Exact restore mechanics vary by etcd version and whether membership/topology changes. Do not paste these steps as shell commands or improvise against ubuntu1.

### Step 5: Define evidence that recovery worked

Specify checks and expected outcomes for the disposable recovery environment:

```text
API server readiness endpoint reports ready.
Expected node objects and namespaces appear; nodes become Ready after CNI setup.
Expected non-sensitive Deployment/Service objects exist.
CoreDNS resolves a test Service name.
A test client reaches a test application through its Service.
Persistent-volume/application data is checked using a separate restore procedure.
No production or working-lab endpoint was contacted.
```

Do not print Secret values to prove that Secrets exist. Check object existence or validate the dependent application with a safe test instead.

### Step 6: Plan rollback and record your decision

For a restore rehearsal, rollback means discarding or reverting **only the disposable recovery VMs** and retaining the protected source snapshot. It does not mean restoring old etcd data over the current working cluster. Record who decides to stop, how the isolated test environment is cleaned up, and where the original snapshot remains protected.

Create a private Week 15 notes directory on **ubuntu1** (it is okay if the directory already exists):

```bash
mkdir -p "$HOME/k8s-study/week15"
chmod 700 "$HOME/k8s-study/week15"
nano "$HOME/k8s-study/week15/restore-plan.md"
```

Include the failure scenario, backup evidence, dependencies from Step 3, recovery sequence, validation checks, rollback/cleanup plan, and blockers. Never store passwords, tokens, private keys, or the contents of kubeconfig files in this document.

**Decision rule:** If you have not verified a snapshot and tested a restore in a separate disposable cluster, write **NO-GO: recovery not proven**. Do not perform a restore on ubuntu1, ubuntu2, or ubuntu3 for this exercise.

**Done when:** Your written plan identifies what etcd can recover, what must be backed up separately, the version-specific restore procedure to consult, validation evidence, and a safe rollback boundary. No restore was performed on the working cluster.

## Day 4 — Certificate validity

Kubeadm-managed certificates can be inspected with:

```bash
sudo kubeadm certs check-expiration
```

This is read-only. Output paths and certificate ownership can vary. Do not print private key contents. Certificate renewal changes cluster credentials and should be performed only in the planned disposable lab or according to an approved procedure.

## Day 5 — kubeconfig hygiene

```bash
kubectl config current-context
kubectl config get-contexts
kubectl config view --minify
```

Inspect locally; do not share credentials, tokens, client certificate data, or private endpoints. Context selection controls where commands go. Use explicit `--context` and `-n` for operational clarity when appropriate.

## Day 6 — Least-privilege RBAC

Create a Role allowing read-only Pod listing in the practice namespace:

```yaml
apiVersion: rbac.authorization.k8s.io/v1
kind: Role
metadata:
  name: pod-reader
  namespace: week15
rules:
  - apiGroups: [""]
    resources: ["pods"]
    verbs: ["get", "list", "watch"]
```

Save as `rbac.yaml`, then add a ServiceAccount and RoleBinding in the same file:

```yaml
---
apiVersion: v1
kind: ServiceAccount
metadata:
  name: reader
  namespace: week15
---
apiVersion: rbac.authorization.k8s.io/v1
kind: RoleBinding
metadata:
  name: pod-reader
  namespace: week15
subjects:
  - kind: ServiceAccount
    name: reader
    namespace: week15
roleRef:
  apiGroup: rbac.authorization.k8s.io
  kind: Role
  name: pod-reader
```

Apply and inspect permissions:

```bash
kubectl config current-context
kubectl apply -f rbac.yaml
kubectl -n week15 get role,rolebinding,serviceaccount
kubectl auth can-i list pods --as=system:serviceaccount:week15:reader -n week15
kubectl auth can-i delete pods --as=system:serviceaccount:week15:reader -n week15
```

Continue only in your disposable lab context. The first check should be allowed and the second denied, subject to your own permission to impersonate the ServiceAccount. Use namespace-scoped Roles when cluster-wide access is unnecessary. Do not grant `cluster-admin` for convenience.

## Day 7 — Review and cleanup

Explain etcd backup/restore, certificate expiry, context sensitivity, and Role versus ClusterRole. Delete only the week15 lab namespace after verifying the current context. Preserve backups until you have explicitly decided they are no longer needed; securely remove only your own lab snapshot.

## Check yourself

1. Why must a snapshot be tested by restore?
2. Is kubeconfig safe to share?
3. What is the difference between Role and ClusterRole?

**Answers:** A backup may be incomplete or unusable. No; it can contain credentials. Role is namespaced; ClusterRole is cluster-scoped or reusable across namespaces through bindings.

## References

- [Operating etcd clusters for Kubernetes](https://kubernetes.io/docs/tasks/administer-cluster/configure-upgrade-etcd/)
- [etcd disaster recovery](https://etcd.io/docs/)
- [Certificate management with kubeadm](https://kubernetes.io/docs/tasks/administer-cluster/kubeadm/kubeadm-certs/)
- [RBAC](https://kubernetes.io/docs/reference/access-authn-authz/rbac/)

## Appendix — Week 15 Review Questions

Try answering these without looking at the suggested answers. Use your lab topology in your explanations. **Do not run restore or credential-copy operations on the working Week 13 cluster.**

1. What kinds of Kubernetes information does etcd store, and why is it important to protect access to it?
2. Is an etcd snapshot the same as a backup of application files in a PersistentVolume? Explain.
3. If a snapshot is saved only on ubuntu1's virtual disk, what failure could make that backup unavailable too?
4. What information should you record with an etcd snapshot so you can plan a compatible recovery?
5. Why should a restore be practiced on a separate disposable cluster rather than on the working cluster?
6. During restore testing, why should etcd use an isolated data directory and the test cluster be isolated from the live cluster?
7. What does `kubeadm certs check-expiration` do? Does it renew certificates?
8. Why should you never paste or commit a kubeconfig file, private key, or etcd client credential?
9. In the Day 6 RBAC example, which action should the `reader` ServiceAccount be allowed to perform, and which should be denied?
10. What is the scope difference between a Role and a ClusterRole? What does a RoleBinding do?
11. Why is `kubectl config current-context` a useful check before applying or deleting resources?
12. If `kubectl auth can-i` returns "yes" for a ServiceAccount, what does that prove, and what does it not prove?
13. An etcd snapshot file exists and has a nonzero size. Is that enough to call the cluster recoverable? What additional evidence would you want?
14. Why should the Week 15 restore exercise not be performed on the current three-VM lab?

<details>
<summary>Suggested answers</summary>

1. etcd stores Kubernetes API state, including resource definitions and sensitive objects such as Secrets. Access to it can expose or alter much of the cluster's state.
2. No. The snapshot backs up Kubernetes control-plane state in etcd. Application data on persistent volumes needs its own backup process.
3. Loss or corruption of ubuntu1, its virtual disk, or the physical host can remove both the cluster and the only copy of the snapshot. Keep backups on separate protected storage, preferably in a separate failure domain.
4. Record the snapshot location and checksum, etcd and Kubernetes versions, topology, encryption-at-rest configuration/key dependencies, certificates/configuration needed for recovery, and the tested restore procedure.
5. Restore replaces etcd state. Testing against the working cluster could overwrite or desynchronize its live cluster data.
6. A separate data directory prevents overwriting the original data. Network isolation prevents the restored test control plane from confusing or affecting the live cluster.
7. It reports expiration information for kubeadm-managed certificates. It is an inspection command and does not renew them.
8. These files can grant access to the cluster or decrypt/trust its data. Anyone who obtains the credentials may gain unauthorized access.
9. Listing/reading Pods in the `week15` namespace should be allowed; deleting Pods should be denied by the example Role.
10. A Role grants namespaced permissions. A ClusterRole is cluster-scoped and can also be reused in namespaces through a RoleBinding. A RoleBinding associates a subject, such as a ServiceAccount, with a Role or ClusterRole in a namespace.
11. It confirms which cluster kubectl commands will target, helping prevent accidental changes to another context. Also verify the API server address when context names could be ambiguous.
12. It shows the authorization decision for that specific verb/resource/scope check. It does not prove that the workload has a usable token, can reach the API over the network, or that the operation will otherwise succeed.
13. No. Verify snapshot integrity/status and, most importantly, successfully restore it in a separate disposable environment and confirm the expected API objects and cluster health.
14. The working lab has important live control-plane/etcd state, and restore is destructive. Use a separate clone or disposable cluster with a documented recovery plan.

</details>

## Appendix — Five Questions for Each Study Day

Answer each day's questions without looking at the answer key. The restore questions are conceptual: **do not run restore commands against the working Week 13 cluster.**

### Day 1 — etcd concepts

1. What role does etcd play in a Kubernetes cluster?
2. Name two kinds of Kubernetes information stored in etcd.
3. If etcd is unavailable, can the API server reliably read or save cluster state?
4. Why should access to etcd be restricted to trusted cluster components and administrators?
5. Why is an etcd snapshot only one part of a complete disaster-recovery plan?

### Day 2 — Snapshot backup and verification

1. What does `etcdctl snapshot save` create?
2. Why should a snapshot be stored somewhere other than the control-plane VM?
3. What do the endpoint, CA, client certificate, and client key options provide to `etcdctl`?
4. What can snapshot-status verification tell you, and what does it not prove?
5. Why should snapshot commands and paths be checked against the etcd version and configuration actually used by the cluster?

### Day 3 — Restore concepts and recovery planning

1. Why is restoring etcd onto the working cluster destructive?
2. Why should a restore rehearsal use a separate disposable cluster and isolated data directory?
3. Name three details to record so a snapshot can be selected and restored correctly.
4. After a restore, what Kubernetes-level checks would help confirm that recovery worked?
5. Does an etcd snapshot restore application files stored on persistent volumes?

### Day 4 — Certificates and expiration

1. What does `kubeadm certs check-expiration` report?
2. Does that command renew certificates?
3. Why should private keys and certificate contents not be pasted into chat or source control?
4. What is the difference between a leaf certificate and a certificate authority (CA) certificate?
5. Why should certificate renewal follow the procedure for the cluster's distribution and topology?

### Day 5 — kubeconfig and contexts

1. What three things does a kubectl context associate?
2. What does `kubectl config current-context` tell you?
3. Why should you verify the API server address as well as the context name?
4. Why is `kubectl config view --minify` safer for focused inspection than printing every context?
5. Why should an admin kubeconfig be protected like a credential rather than treated as an ordinary config file?

### Day 6 — Least-privilege RBAC

1. What namespace and resource does the example `pod-reader` Role apply to?
2. Which Pod actions should the example reader be allowed to perform?
3. Why should deleting Pods be denied to a read-only Pod viewer?
4. What does a RoleBinding connect?
5. What does `kubectl auth can-i` test, and what does it not prove about an application Pod?

### Day 7 — Review and security cleanup

1. Why must etcd restore practice be isolated from the working cluster?
2. What is the difference between a Role and a ClusterRole?
3. Why verify the current kubectl context before deleting a practice namespace?
4. What should you confirm before securely removing a lab snapshot?
5. If you have not tested restoring a backup, what should you conclude about recovery readiness?

<details>
<summary>Suggested answers</summary>

**Day 1**

1. etcd is Kubernetes' consistent key-value datastore and stores the cluster's API state.
2. Examples include Deployments, Pods, RBAC objects, configuration, and Secrets.
3. No. The API server depends on etcd to retrieve and persist cluster state; loss of etcd access impairs cluster management.
4. etcd access can expose or alter sensitive cluster state; access is close to administrative control over the cluster.
5. An etcd snapshot is a copy of Kubernetes' API database, not the whole cluster. It stores objects such as Deployments, Services, RBAC rules, and Secret objects, but not the files inside application PersistentVolumes. For example, restoring etcd may recreate a database Deployment and its PVC, while the database's actual records are still missing if the volume was not backed up separately. Recovery may also need the encryption configuration/key used to read encrypted Secrets, certificates and kubeadm configuration, plus compatible Kubernetes/etcd version and topology information.

  Keep an encrypted snapshot somewhere separate from the node it protects. If it is stored only on ubuntu1, a failure of ubuntu1's disk can take out both the cluster data and its backup. Storing it elsewhere on the same laptop protects against some VM/disk failures, but not a laptop failure; stronger protection uses separate, access-controlled storage, preferably in another failure domain.

  A snapshot file existing is not proof that recovery will work: it could be incomplete, corrupt, incompatible, or missing required keys/configuration. Test the restore procedure in a separate disposable cluster, then verify the API becomes ready and expected objects are present. Never test a restore by overwriting the working cluster.

**Day 2**

1. A point-in-time snapshot of the etcd keyspace.
2. A node, VM, or host failure could destroy both etcd and a backup stored only there.
3. They identify the etcd endpoint and provide TLS trust and client authentication to connect securely.
4. It can report snapshot metadata such as status, revision, key count, or size, depending on the tool/version. It does not prove a full cluster restore will succeed.
5. Endpoints, credentials, command flags, and restore formats depend on the actual etcd setup and version; guessing can produce an invalid backup or damage data.

**Day 3**

1. Restore replaces etcd state and can overwrite or desynchronize the live cluster's current state.
2. It prevents test data from overwriting production/lab data and prevents the test control plane from interfering with the live cluster.
3. Examples: snapshot path/checksum, etcd and Kubernetes versions, topology, encryption-at-rest configuration/key dependencies, and certificate/configuration locations.
4. Check API readiness, nodes, expected API objects, system Pods, and application/DNS/Service behavior without exposing Secret values.
5. No. Persistent-volume application data needs its own backup and restore plan.

**Day 4**

1. Expiration information for kubeadm-managed certificates it can inspect.
2. No; it is a read-only inspection command.
3. They can provide authentication, signing, or decryption access to the cluster.
4. A leaf certificate identifies a particular component or client; a CA certificate is a trust/signing authority for certificates in its chain.
5. Paths, ownership, renewal behavior, and control-plane layout vary; incorrect renewal can interrupt API or component communication.

**Day 5**

1. A cluster, a user/credentials, and optionally a default namespace.
2. The context kubectl will use by default.
3. Context names can be reused or misleading; the server address confirms which API endpoint is targeted.
4. It shows the selected context's configuration rather than unrelated clusters and users. Still avoid exposing credential data; do not use `--raw` when sharing output.
5. It contains credentials that may grant powerful or cluster-admin access.

**Day 6**

1. Pods in the `week15` namespace.
2. `get`, `list`, and `watch` Pods.
3. Deletion changes cluster state and can disrupt workloads; it is not needed for read-only inspection.
4. It associates a user, group, or ServiceAccount subject with a Role or ClusterRole in a namespace.
5. It checks authorization for a specified verb/resource/scope. It does not prove a Pod has a usable token, can reach the API, or that the full request will succeed.

**Day 7**

1. Restore replaces cluster state; isolation prevents damage to the working cluster.
2. A Role grants namespaced permissions; a ClusterRole grants cluster-wide permissions or can be reused through a namespaced RoleBinding.
3. To avoid deleting resources from the wrong cluster.
4. Confirm the snapshot is no longer needed, a separate verified copy/retention requirement is met, and removal targets only your lab file.
5. Recovery is unproven until a restore has been successfully tested in a separate disposable environment.

</details>
