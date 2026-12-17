# Kubernetes Study Guide — Week 16: Helm, Kustomize, CRDs, and Operators

**Audience:** Kubernetes learner · **Time:** 1 hour/day · **Plan:** Month 4, Week 4

## Goal

Compare common packaging and customization tools, understand how CRDs extend the API, and explain how operators reconcile custom resources.

| Day | Focus |
|---|---|
| 1 | Helm charts and release lifecycle |
| 2 | Inspect a chart before install |
| 3 | Kustomize bases and overlays |
| 4 | CRDs and custom resources |
| 5 | Operators and reconciliation |
| 6 | Choose a tool for a scenario |
| 7 | Review and cleanup |

## Lab setup and safety

Use Linux, Docker, `kubectl`, Helm, and a disposable kind cluster `week16`; create it only if absent and verify context `kind-week16` before continuing. Create namespace `week16`. Install Helm following its official instructions. `kubectl` includes Kustomize support through `kubectl kustomize` and `kubectl apply -k`.

Charts and operators can install cluster-wide resources, webhooks, and CRDs. Inspect rendered manifests and documentation before installing third-party software. This guide uses a simple local manifest for Kustomize; avoid installing an operator unless you have a disposable cluster and understand its scope.

```bash
kind get clusters
kubectl config current-context
mkdir -p ~/k8s-study/week16/base ~/k8s-study/week16/overlays/dev
cd ~/k8s-study/week16
kubectl create namespace week16
```

Continue only when the current context is `kind-week16`.

## Day 1 — Helm concepts

A Helm **chart** packages templates and default values. A Helm **release** is one installed instance of a chart, with its own release name, values, and revision history. The same chart can create multiple releases with different names or values.

### Hands-on: Create, render, upgrade, roll back, and uninstall a local chart

**Where:** Run these commands in the Linux/WSL terminal that has Helm, kubectl, and the disposable `kind-week16` context. Do not run them against your kubeadm lab. This exercise creates a local chart and a short-lived release in namespace `week16`.

First verify tools, context, namespace, and that the local chart directory does not already exist:

```bash
helm version
kubectl config current-context
kubectl get namespace week16
test ! -e hello-chart && echo 'Chart directory is available'
```

Continue only if the context is `kind-week16`, the `week16` namespace exists, and the chart directory is available. If `hello-chart` already exists, stop and inspect it or choose a different chart directory and substitute that name below.

Create a starter chart. This only writes chart files locally; it does not contact the cluster:

```bash
cd ~/k8s-study/week16
helm create hello-chart
```

Inspect the chart metadata/default replica value and render the Kubernetes YAML without installing it:

```bash
sed -n '1,80p' hello-chart/Chart.yaml
grep -n 'replicaCount' hello-chart/values.yaml
helm template hello-demo ./hello-chart --namespace week16
```

The directory `hello-chart` is the **chart**. `helm template` prints the resources Helm would render; it does not create them in the cluster.

Now install one instance of that chart, named `hello-demo`. This instance is a **release**:

```bash
helm install hello-demo ./hello-chart --namespace week16 --wait --timeout=180s
helm list --namespace week16
helm status hello-demo --namespace week16
```

Expect `hello-demo` to appear as a deployed release, with its rendered Deployment and Service in `week16`.

Upgrade this release to two replicas, inspect its revision history, then roll back to revision 1:

```bash
helm upgrade hello-demo ./hello-chart --namespace week16 --set replicaCount=2 --wait --timeout=180s
helm history hello-demo --namespace week16
kubectl -n week16 get deployments,pods
helm rollback hello-demo 1 --namespace week16 --wait --timeout=180s
kubectl -n week16 get deployments,pods
```

Expect a new Helm revision after the upgrade, then one replica after rollback to revision 1. A rollback reapplies a previous chart revision; it is not a general undo for external side effects or application data changes.

Remove only this exercise's release:

```bash
helm uninstall hello-demo --namespace week16
helm list --namespace week16
```

Expect `hello-demo` no longer to appear. The chart directory remains on disk; uninstall removes the release's managed resources, not the local chart files or the namespace.

**Done when:** You can explain the difference between a chart and a release, show that rendering does not install, and identify install, upgrade, history, rollback, and uninstall in the release lifecycle.

## Day 2 — Inspect before install

If using a chart repository, follow its official setup guide, then inspect chart metadata, values, and rendered output before installation:

```bash
helm show chart REPOSITORY/CHART
helm show values REPOSITORY/CHART
helm template week16-release REPOSITORY/CHART --namespace week16
```

Treat these as command patterns; replace placeholders only with a trusted chart and pinned version. Do not install a chart solely because `helm template` succeeds.

## Day 3 — Kustomize Bases and Overlays

**Goal:** Build one reusable base manifest, customize it for a development environment, preview the combined YAML, and apply only after checking the result.

### What Kustomize does

Kustomize combines ordinary Kubernetes YAML files and applies declared changes, called **transformations** or **patches**. It does not use Helm-style template placeholders.

- A **base** holds shared resources and settings.
- An **overlay** points to a base and adds environment-specific settings, such as a namespace, labels, or a patch.
- `kubectl kustomize` renders the result locally. It does not change the cluster.
- `kubectl apply -k` renders and sends the result to the API server.

Today's example has a base ConfigMap with `MODE: base`; the dev overlay changes it to `MODE: dev` and adds an `environment: dev` label.

### Step 1: Verify where kubectl will send changes

**Where:** Your Linux/WSL terminal for the disposable **kind week16** cluster, not a Hyper-V VM or Windows PowerShell.

```bash
cd ~/k8s-study/week16
kubectl config current-context
kubectl get namespace week16
```

Continue only if the context is `kind-week16` and namespace `week16` exists. Stop if the context or namespace differs. This lab applies one ConfigMap only.

### Step 2: Check the folders before creating files

The setup creates `base/` and `overlays/dev/`. Check whether the target files already exist before overwriting anything:

```bash
ls -la base overlays/dev
```

If `base/kustomization.yaml`, `base/configmap.yaml`, or `overlays/dev/kustomization.yaml` already contains work you need, inspect it and choose a different practice directory instead of replacing it.

### Step 3: Create the base

The base directory describes a generic ConfigMap. From `~/k8s-study/week16`, create `base/kustomization.yaml`:

```bash
cat > base/kustomization.yaml <<'EOF'
apiVersion: kustomize.config.k8s.io/v1beta1
kind: Kustomization
resources:
  - configmap.yaml
EOF
```

Create the resource it references, `base/configmap.yaml`:

```bash
cat > base/configmap.yaml <<'EOF'
apiVersion: v1
kind: ConfigMap
metadata:
  name: app-settings
data:
  MODE: base
EOF
```

The `resources` entry tells Kustomize to include `configmap.yaml` when it builds this base. These commands create local files only; they do not contact Kubernetes.

### Step 4: Preview the base

Still in `~/k8s-study/week16`, run:

```bash
kubectl kustomize base
```

The output should contain a ConfigMap named `app-settings` with `MODE: base`. It may also contain a generated name suffix if the base is later changed to use `configMapGenerator`; this example defines a plain ConfigMap, so no generated hash is expected.

### Step 5: Create a dev overlay

The overlay reuses the base and customizes it. Create `overlays/dev/kustomization.yaml`:

```bash
cat > overlays/dev/kustomization.yaml <<'EOF'
apiVersion: kustomize.config.k8s.io/v1beta1
kind: Kustomization
namespace: week16
resources:
  - ../../base
commonLabels:
  environment: dev
patches:
  - target:
      version: v1
      kind: ConfigMap
      name: app-settings
    patch: |-
      - op: replace
        path: /data/MODE
        value: dev
EOF
```

Here `../../base` is a relative path from `overlays/dev` to the shared base. The overlay sets the namespace, adds an environment label, and patches the ConfigMap's data value from `base` to `dev`.

### Step 6: Render and review the overlay

```bash
kubectl kustomize overlays/dev
```

Before applying, confirm the rendered output shows:

- `kind: ConfigMap` and `metadata.name: app-settings`.
- `metadata.namespace: week16`.
- The label `environment: dev`.
- `data.MODE: dev`, not `base`.

If the output is missing a change or reports an error, fix the local YAML and render it again. **Rendering does not create or modify any cluster resource.**

### Step 7: Validate, apply, and verify

Perform a server-side dry run. This asks the API server to validate the rendered ConfigMap without persisting it:

```bash
kubectl apply --dry-run=server -k overlays/dev
```

Continue only if validation succeeds and the context still reads `kind-week16`:

```bash
kubectl config current-context
kubectl apply -k overlays/dev
kubectl -n week16 get configmap app-settings -o yaml
```

Expect `configmap/app-settings created`, then a ConfigMap showing namespace `week16`, label `environment: dev`, and `MODE: dev`. `apply -k` is the step that changes the cluster; the preceding render and dry run only inspect/validate.

### Step 8: Clean up only this exercise's ConfigMap

The `week16` namespace is shared by this week's exercises, so do not delete the namespace here. From `~/k8s-study/week16`, remove the resource represented by this overlay:

```bash
kubectl config current-context
kubectl delete -k overlays/dev
kubectl -n week16 get configmap app-settings
```

Expect the deletion to report `configmap "app-settings" deleted`, followed by NotFound from the final check. The local YAML files remain. If the ConfigMap existed before this exercise or contains data you need, do not delete it.

**Done when:** You can explain which YAML belongs to the base and which changes come from the overlay, identify the render versus apply steps, and verify the applied ConfigMap before scoped cleanup.

## Day 4 — CRDs

A **CustomResourceDefinition (CRD)** adds a resource type to the Kubernetes API. A **custom resource (CR)** is an instance of that type. A CRD defines schema and scope; installing it expands the API surface and may trigger controllers or admission webhooks.

### Hands-on: Define and create a small custom resource

**Where:** Your Linux/WSL terminal for the disposable `kind-week16` cluster, not a Hyper-V VM or the production/work cluster. This exercise creates a temporary cluster-scoped CRD and a namespaced custom resource. Continue only if this is your disposable context.

#### Step 1: Verify the context and namespace

```bash
kubectl config current-context
kubectl get namespace week16
```

Expect `kind-week16` and namespace `week16`. Stop if either is different. Check that the practice CRD name is not already in use:

```bash
kubectl get crd gadgets.demo.example.com
```

If it exists, inspect it; do not overwrite or delete unfamiliar cluster-wide resources.

#### Step 2: Write the CRD manifest

From `~/k8s-study/week16`, create `gadget-crd.yaml`:

```bash
cd ~/k8s-study/week16
nano gadget-crd.yaml
```

Paste only the following YAML, using spaces (not tabs), then save with Ctrl+O, Enter and exit with Ctrl+X:

```yaml
apiVersion: apiextensions.k8s.io/v1
kind: CustomResourceDefinition
metadata:
  name: gadgets.demo.example.com
spec:
  group: demo.example.com
  scope: Namespaced
  names:
    plural: gadgets
    singular: gadget
    kind: Gadget
    shortNames:
      - gdg
  versions:
    - name: v1
      served: true
      storage: true
      schema:
        openAPIV3Schema:
          type: object
          properties:
            spec:
              type: object
              properties:
                message:
                  type: string
                replicas:
                  type: integer
                  minimum: 1
                  maximum: 5
              required:
                - message
```

This defines a new namespaced API kind named `Gadget`, served as `gadgets.demo.example.com/v1`. The schema requires a text `spec.message` and restricts `spec.replicas` to integers from 1 through 5.

#### Step 3: Validate and register the type

Preview API validation, then create the CRD only in this disposable kind cluster:

```bash
kubectl apply --dry-run=server -f gadget-crd.yaml
kubectl apply -f gadget-crd.yaml
kubectl wait --for=condition=Established crd/gadgets.demo.example.com --timeout=60s
kubectl api-resources --api-group=demo.example.com
```

Expect the API resource list to include `gadgets`, namespaced scope. The CRD is cluster-scoped even though its custom resources are namespaced; treat deletion of the CRD as a cluster-wide operation.

#### Step 4: Create an instance of the new API type

Create `gadget.yaml`:

```bash
nano gadget.yaml
```

Paste, save, and exit:

```yaml
apiVersion: demo.example.com/v1
kind: Gadget
metadata:
  name: sample
  namespace: week16
spec:
  message: hello from my custom resource
  replicas: 2
```

Validate and apply, then inspect the stored object:

```bash
kubectl apply --dry-run=server -f gadget.yaml
kubectl apply -f gadget.yaml
kubectl -n week16 get gadgets
kubectl -n week16 get gadget sample -o yaml
```

Expect the API to accept the `Gadget` and return its `spec`. The CRD defines a type and schema; this custom resource is an instance of that type.

#### Step 5: Observe the important limitation

This exercise installed **no controller/operator** for `Gadget`. Kubernetes stores and validates the object, but nothing creates two application Pods or performs the requested operation. A CRD alone does not reconcile desired state. Day 5 demonstrates a controller loop and explains how an operator adds application-specific behavior.

#### Step 6: Clean up only the practice objects

Verify `kind-week16` again. Delete the namespaced custom resource first, then the cluster-scoped CRD you created:

```bash
kubectl config current-context
kubectl -n week16 delete gadget sample
kubectl delete crd gadgets.demo.example.com
kubectl get crd gadgets.demo.example.com
```

Expect the CR and then CRD to be deleted; the final get should report NotFound. Do not delete any other CRDs. If this CRD pre-existed the exercise, do not delete it.

**Done when:** You can distinguish a CRD from a custom resource and explain why the `Gadget` object remains descriptive without a controller.

## Day 5 — Operators

An **operator** is a controller that watches custom resources and performs application-specific actions to move actual state toward the requested state. A CRD defines and validates the API; the operator supplies the behavior.

### How the API server, controllers, operators, hooks, and webhooks fit together

```mermaid
flowchart LR
   User["You / kubectl"] -->|"1. Apply the Gadget CRD"| API["Kubernetes API server"]
   API -.->|"Uses the definition to serve Gadget objects"| CRD["CRD: gadgets.demo.example.com"]
   User -->|"2. Create a Gadget object"| API
   Helm["Helm client"] -->|"Submits a pre-upgrade hook Job"| API
   API -->|"Calls before saving a matching write"| Admission["Admission webhook (optional)"]
   API -->|"Calls when CRD version conversion is needed"| Conversion["CRD conversion webhook (optional)"]
   API -->|"Watch events for Gadget objects"| Operator["Gadget operator (hypothetical)"]
   Operator -->|"Create or update a Deployment"| API
   API -->|"Deployment watch events"| Controller["Built-in Deployment controller"]
   Controller -->|"Create or update a ReplicaSet"| API
```

1. Apply the CRD first. It is a definition, not a running component. The dashed arrow shows that the API server uses it to make `Gadget` objects available through the Kubernetes API.
2. Create a `Gadget` object once the type is available. The API server validates and stores the object, but that alone does not start an application.
3. A `Gadget` operator, if installed, watches for changes to `Gadget` objects through the API server. It could respond by creating a Deployment through that same API. It does not call the Deployment controller directly.
4. The built-in Deployment controller sees the new Deployment and creates a ReplicaSet. A separate built-in ReplicaSet controller then creates the Pods. Built-in controllers typically run in the control plane; an operator is usually installed separately and runs in a Pod.

**Helm hook (client side):** Helm reads the chart's `helm.sh/hook: pre-upgrade` annotation and submits the hook Job before applying the regular upgrade resources. Helm decides *when* to submit it; Kubernetes runs the Job in Pods. The API server does not interpret the Helm annotation as a trigger.

**Admission webhook (API server side):** If configured for the request, the API server calls a webhook endpoint before saving the object. A mutating webhook can propose changes; a validating webhook can reject the request. This can apply to writes from Helm, `kubectl`, or a controller. The webhook is commonly served by Pods behind a Kubernetes Service, not run inside the API server.

**CRD conversion webhook (API server side):** This is a separate callback configured in a CRD that needs custom conversion between API versions. The API server can call it to translate a `Gadget` between versions, even when serving a read. It does not decide whether a write is allowed. Neither webhook is required for the `Gadget` lab.

### Hands-on: Watch a built-in controller reconcile a Deployment

Kubernetes' Deployment and ReplicaSet controllers use the same general reconciliation pattern as an operator, but for built-in resources. The Deployment controller manages ReplicaSets, and the ReplicaSet controller keeps the requested number of Pods running. This lab demonstrates that pattern without installing an operator or granting extra cluster permissions.

#### Step 1: Verify the disposable cluster

**Where:** Linux/WSL terminal, not a Hyper-V VM or production cluster.

```bash
kubectl config current-context
kubectl get namespace week16
```

Continue only if context is `kind-week16` and namespace `week16` exists. Confirm the practice name is unused:

```bash
kubectl -n week16 get deployment reconcile-demo
```

If it exists, inspect it and do not overwrite unfamiliar resources.

#### Step 2: Declare the desired state

Create a Deployment with two replicas:

```bash
kubectl -n week16 create deployment reconcile-demo --image=nginx:stable-alpine --replicas=2
kubectl -n week16 rollout status deployment/reconcile-demo --timeout=180s
kubectl -n week16 get deployment,replicaset,pods -l app=reconcile-demo -o wide
```

Expect a Deployment with two available replicas, one ReplicaSet, and two Ready Pods. The Deployment's `spec.replicas: 2` is desired state; the Pod list is observed state.

#### Step 3: Observe reconciliation after a Pod disappears

Get the Pod names:

```bash
kubectl -n week16 get pods -l app=reconcile-demo
```

Choose exactly one Pod from the output and substitute its full name below:

```bash
kubectl -n week16 delete pod POD_NAME
kubectl -n week16 get pods -l app=reconcile-demo --watch
```

Watch until two Ready Pods are present, then press Ctrl+C to stop the watch. Expect Kubernetes to create a replacement Pod with a different name because the Deployment still requests two replicas. Do not delete both Pods.

#### Step 4: Change desired state and observe again

Scale the Deployment to three replicas:

```bash
kubectl -n week16 scale deployment/reconcile-demo --replicas=3
kubectl -n week16 rollout status deployment/reconcile-demo --timeout=120s
kubectl -n week16 get deployment,pods -l app=reconcile-demo -o wide
```

Expect three Ready replicas. The Deployment controller saw desired replicas differ from actual replicas and created another Pod.

#### Step 5: Connect this to the operator pattern

Draw this loop in your notes:

```text
User declares desired state
        ↓
Controller observes desired and actual state
        ↓
Controller creates/updates resources
        ↓
Controller checks again and converges
```

A custom operator uses this pattern for a custom resource and application-specific tasks such as backups, failover, or database upgrades. The Day 4 `Gadget` had no operator, so it was stored but did not cause Pods or other actions. Consider what would happen if an operator is unavailable, has overly broad RBAC, or receives an invalid custom resource.

#### Step 6: Clean up only the practice Deployment

Verify the context and delete only your named Deployment:

```bash
kubectl config current-context
kubectl -n week16 delete deployment reconcile-demo
kubectl -n week16 get pods -l app=reconcile-demo
```

Expect the Deployment's Pods to terminate and no matching Pods to remain. Do not delete the `week16` namespace because other Week 16 exercises use it.

**Done when:** You can explain desired versus observed state, describe how the built-in controller responds to a missing replica, and distinguish that controller from a custom operator.

## Day 6 — Tool selection exercise

Choose and justify:

- Repeatable packaged install with parameters: Helm.
- Small environment-specific edits to plain YAML: Kustomize.
- A new Kubernetes API type with automated application operations: CRD plus controller/operator.

For any tool, inspect generated resources, RBAC, hooks, CRDs, and namespace/cluster scope before applying.

## Day 7 — Review and cleanup

Inspect resources created by your practice and remove only those you own. Use `helm list -n week16` before uninstalling a lab release. Remove namespace `week16` only after verifying context; do not delete shared CRDs or cluster-scoped resources.

## Check yourself

1. What is a Helm release?

   **Answer:** A release is one named installation of a chart. In the lab, `hello-demo` is the release, `./hello-chart` is the package, and `week16` is the namespace. `helm history hello-demo -n week16` shows changes to that installation, not to every installation of the chart.

   **Study note:** The chart is the reusable recipe and the release is one installation made from it. Installing the same chart again under a different name creates a separate release.

   **Simple example:** Install one chart as `hello-dev` and again as `hello-qa`: one package, two independently tracked releases.

   **Command:** `helm list -n week16` → **Expected output:** `NAME: hello-dev, hello-qa (after installing both releases)`

   **Key terms:** [Helm](#term-helm), [Release](#term-release)

2. How do a CRD and a controller divide responsibility for custom resources?

   **Answer:** A CRD registers a new API type so Kubernetes can validate and store instances. A controller watches those instances and acts on their desired state. In this lab, creating a `Gadget` does not create a workload on its own.

   **Study note:** In the lab the CRD gives Kubernetes a form for storing `Gadget` objects. Filing the form stores a request; only a controller, which is a separate program, could carry it out.

   **Simple example:** The CRD allows you to save `kind: Gadget`; a controller could read a Gadget asking for two workers and create a Deployment for them.

   **Command:** `kubectl -n week16 get gadget sample -o jsonpath='{.spec.replicas}'` → **Expected output:** `1 (the requested count, not a running Pod count)`

   **Key terms:** [CRD](#term-crd), [Custom resource](#term-custom-resource), [Controller](#term-controller)

3. Why inspect rendered manifests before installation?

   **Answer:** Rendering shows what the chosen values turn into before installation. Review the objects, permissions, hooks, and scope, and inspect CRDs separately if they are not included in the render. A preview does not prove the API will accept everything or that the app will work.

   **Study note:** A manifest describes an object Kubernetes should create. Rendering fills in the actual settings so you can spot an unexpected permission or Service before installing.

   **Simple example:** You expect only a Deployment, but the preview also shows a ClusterRoleBinding. Review that grant before installing.

   **Command:** `helm template hello-demo ./hello-chart -n week16` → **Expected output:** `kind: Deployment; inspect all YAML documents for additional kinds`

   **Key terms:** [Rendering](#term-rendering), [Manifest](#term-manifest)

## References

- [Helm documentation](https://helm.sh/docs/)
- [Kustomize](https://kubernetes.io/docs/tasks/manage-kubernetes-objects/kustomization/)
- [Custom resources](https://kubernetes.io/docs/concepts/extend-kubernetes/api-extension/custom-resources/)
- [Operator pattern](https://kubernetes.io/docs/concepts/extend-kubernetes/operator/)

## Appendix — 15 Must-Know Questions for Each Day

Try answering each question before reading the answer below it. Treat chart installs, CRDs, operators, and cluster-scoped cleanup as changes that require context and scope checks.

### Day 1 — Helm Concepts

1. What is a Helm chart?

   **Answer:** A chart is a reusable package that describes how to install an application on Kubernetes. In `hello-chart`, `Chart.yaml` identifies the package, `values.yaml` provides defaults, and `templates/` contains the files Helm turns into Kubernetes objects. The chart exists on disk before anything is installed in the cluster.

   **Study note:** Look at the chart directory: `Chart.yaml` identifies the package, `values.yaml` supplies defaults, and `templates/` contains the files Helm turns into Kubernetes objects.

   **Simple example:** A web chart can ship a Deployment template, a Service template, and defaults for their image and port in one directory.

   **Command:** `helm show all ./hello-chart` → **Expected output:** `chart metadata, default values, and README when provided`

   **Key terms:** [Helm](#term-helm), [Chart](#term-chart)
2. What is a Helm release?

   **Answer:** Think of a release as the installation Helm can update independently. Run `helm list -n week16`: look for `hello-demo` in the release-name column and the chart package in the chart column. Two installations of the same package can have different values and revision histories.

   **Study note:** Two releases can use the same chart version but different replica counts. `helm list -n week16` lists the installations, not a catalog of all available chart packages.

   **Simple example:** Upgrading `hello-demo` changes that installation; another release made from the same chart is not automatically upgraded.

   **Command:** `helm status hello-demo -n week16` → **Expected output:** `NAME: hello-demo; STATUS: deployed`

   **Key terms:** [Helm](#term-helm), [Release](#term-release)
3. How would you install the same chart twice without resource collisions?

   **Answer:** Use distinct release names within a namespace, or use separate namespaces for independent installs. Review the rendered names first: hard-coded names and cluster-scoped resources can still collide even when the releases are in different namespaces.

   **Study note:** Separate namespaces avoid conflicts between namespaced objects. They cannot prevent a conflict between two charts that both try to create a cluster-wide CRD with the same name.

   **Simple example:** If the chart uses the release name in object names, releases `blue` and `green` can produce Services `blue-web` and `green-web` instead of both claiming `web`.

   **Command:** `helm template blue ./hello-chart -n week16` → **Expected output:** `metadata.name: blue-hello-chart (if the template uses the release name)`

   **Key terms:** [Chart](#term-chart)
4. What do chart templates do?

   **Answer:** A template describes an object with fields Helm fills in. For example, a Deployment template can set `spec.replicas` from `replicaCount`; if the value is 2, the rendered YAML tells Kubernetes to run two replicas. Kubernetes receives the rendered number, not the template expression.

   **Study note:** If a template reads `replicaCount` and the value is 2, Kubernetes receives `replicas: 2`. Kubernetes does not see or evaluate the template expression.

   **Simple example:** A template that reads `.Values.replicaCount` can render `replicas: 3` when that value is set to three.

   **Command:** `helm template hello-demo ./hello-chart --set replicaCount=3` → **Expected output:** `spec.replicas: 3`

   **Key terms:** [Chart](#term-chart), [Chart template](#term-chart-template)
5. What are a chart's default values used for?

   **Answer:** Defaults let a chart work without requiring the installer to supply every setting. For example, a default of one replica is used unless the install overrides it. A value has no effect merely because it appears in a values file: a template must actually use it.

   **Study note:** Defaults let the chart work when you supply no overrides. A value affects the deployment only if a template reads it and puts it into an object.

   **Simple example:** If `values.yaml` says `replicaCount: 1` and you supply nothing else, a template that reads that setting produces one replica.

   **Command:** `helm template hello-demo ./hello-chart` → **Expected output:** `spec.replicas: 1 (for a chart default of one)`

   **Key terms:** [Chart](#term-chart), [Values](#term-values)
6. How can a user override chart defaults?

   **Answer:** Use a values file for repeatable configuration and `--set` for small overrides. For example, a chart that accepts `replicaCount` can render a different replica count without editing its templates.

   **Study note:** A values file is easy to review and reuse. `--set replicaCount=2` is convenient for a quick trial; confirm the Deployment actually renders with two replicas.

   **Simple example:** Putting `replicaCount: 2` in `dev-values.yaml` and passing `-f dev-values.yaml` overrides the chart's default for that key.

   **Command:** `helm template hello-demo ./hello-chart -f dev-values.yaml` → **Expected output:** `spec.replicas: 2 (if the file sets replicaCount: 2)`

   **Key terms:** [Chart](#term-chart)
7. What is the difference between chart version and application version?

   **Answer:** The chart version identifies the set of Helm files and default settings used to install the application. The application version identifies the version of the software being installed. They can differ; for example, chart version `2.1.0` could install application version `5.4.0`.

   **Study note:** A chart can introduce a different Service or probe without changing the app version. Inspect the rendered `image` field to learn what software the container will run.

   **Simple example:** A chart can go from `0.2.0` to `0.2.1` to fix a Service template while still packaging the same app version `1.4.0`.

   **Command:** `helm show chart ./hello-chart` → **Expected output:** `version: 0.2.1; appVersion: 1.4.0 (illustrative values)`

   **Key terms:** [Chart](#term-chart), [Chart version](#term-chart-version), [Application version](#term-application-version)
8. What does `helm install` do?

   **Answer:** Helm renders the chart with the supplied values, sends the resulting resources to Kubernetes, and records a new release. Scheduling and application startup happen separately, so check those outcomes after installation.

   **Study note:** Installation creates a release record and sends its objects to Kubernetes. Starting the containers is separate, so check the workload after the command returns.

   **Simple example:** `helm install hello-demo ./hello-chart -n week16` creates a release and submits the chart's rendered resources to that namespace.

   **Command:** `helm install hello-demo ./hello-chart -n week16 --wait --timeout=180s` → **Expected output:** `STATUS: deployed`

   **Key terms:** [Helm](#term-helm)
9. What does `helm upgrade` do?

   **Answer:** An upgrade updates an existing release, for example by applying a new chart version or changed values. Helm records another release revision, so history can show what changed and give you a rollback target.

   **Study note:** An upgrade modifies the existing installation. If you change the replica count, check that the new release revision exists and the Deployment reaches the intended number of ready copies.

   **Simple example:** If revision 1 deployed one replica, an upgrade with a value of two can record revision 2 and update the Deployment to two replicas.

   **Command:** `helm upgrade hello-demo ./hello-chart -n week16 --set replicaCount=2 --wait --timeout=180s` → **Expected output:** `REVISION: 2 (when upgrading revision 1)`

   **Key terms:** [Helm](#term-helm)
10. What information does `helm history` provide?

    **Answer:** `helm history hello-demo -n week16` lists revision numbers, statuses, and descriptions for that release. After the lab upgrade, you can use it to identify the earlier revision to roll back to. A revision number is a release history entry, not the chart version or the Deployment's replica count.

    **Study note:** History is a timeline for one installation. A revision number identifies one recorded change; it is not the chart version or the number of Pods.

    **Simple example:** A history listing might show revision 1 as superseded and revision 2 as deployed, telling you which configuration is current.

    **Command:** `helm history hello-demo -n week16` → **Expected output:** `1 superseded; 2 deployed`

    **Key terms:** [Helm](#term-helm), [Revision and history](#term-revision-and-history)
11. What does `helm rollback` attempt to restore?

    **Answer:** A rollback reapplies an earlier release revision's recorded configuration and manifests and records the rollback as a new revision. In the lab, that can restore the earlier replica count. It does not rewind a database, undo an external operation performed by a hook, or prove the restored app is healthy.

    **Study note:** Rolling back from two replicas to one restores a previous declaration. It does not recover a database or undo external work already performed by a Job.

    **Simple example:** If revision 2 changed the image from `v1` to `v2`, rolling back to revision 1 reapplies the older image setting as a new revision.

    **Command:** `helm rollback hello-demo 1 -n week16 --wait` → **Expected output:** `Rollback was a success! (history records a new revision)`

    **Key terms:** [Helm](#term-helm), [Rollback](#term-rollback)
12. What does `helm uninstall` remove?

    **Answer:** The resources associated with that release, subject to hooks, retention policies, and resource-specific behavior. It does not necessarily remove CRDs installed separately.

    **Study note:** Check the release name and namespace before uninstalling. Separately inspect leftovers such as retained volumes, hook Jobs, or CRDs; they may be intentionally preserved.

    **Simple example:** Uninstalling a release can remove its Deployment and Service while leaving a PVC configured to be retained.

    **Command:** `helm uninstall hello-demo -n week16 --dry-run` → **Expected output:** `preview of uninstalling hello-demo, without deletion`

    **Key terms:** [Helm](#term-helm), [Uninstall](#term-uninstall)
13. Why should a chart version be pinned for a repeatable deployment?

    **Answer:** An exact chart version prevents new repository releases from changing your templates and defaults between runs. Keep the values file with the version pin; the same chart can still produce different output with different inputs.

    **Study note:** Pinning means selecting an exact package version rather than whatever is newest. Keep the values file too, since it changes the resources produced by that package.

    **Simple example:** An install pinned to chart `0.2.1` does not silently pick `0.3.0` when a colleague repeats it next month.

    **Command:** `helm show chart REPOSITORY/CHART --version 0.2.1` → **Expected output:** `version: 0.2.1 (substitute an available chart)`

    **Key terms:** [Chart](#term-chart), [Chart version](#term-chart-version), [Version pinning](#term-version-pinning), [Deployment](#term-deployment)
14. Where does Helm keep release information?

    **Answer:** By default, Helm stores release revisions in Kubernetes Secrets in the release namespace. That is why `helm history hello-demo -n week16` can find the release from another workstation with access to the same cluster. Treat access to release metadata carefully: it can contain values supplied to the chart.

    **Study note:** Helm usually stores revision records as Secrets in the release namespace. These records may contain configuration values, so give only authorized users access to them.

    **Simple example:** With the default storage driver, Helm stores release records in Secrets in the release namespace; these are separate from the running app's Deployment.

    **Command:** `kubectl -n week16 get secrets -l owner=helm,name=hello-demo` → **Expected output:** `sh.helm.release.v1.hello-demo.v1`

    **Key terms:** [Helm](#term-helm), [Release](#term-release)
15. What should you verify after a successful Helm install to establish application health?

    **Answer:** Check that the intended workloads become ready and that a representative application request or task succeeds. Helm can report installation success without testing the behavior users depend on, even when resource readiness was checked.

    **Study note:** Verify three things separately: the API accepted the objects, the workload became ready, and a representative request or task actually succeeded.

    **Simple example:** After installing `hello-demo`, confirm its Pods become Ready, then send a request and check for the expected response.

    **Command:** `kubectl -n week16 get deployment,pods -l app.kubernetes.io/instance=hello-demo` → **Expected output:** `READY 1/1 for a healthy single-replica installation`

    **Key terms:** [Helm](#term-helm)

### Day 2 — Inspect a Chart Before Install

1. What does `helm show chart` display?

   **Answer:** `helm show chart` displays the chart's metadata, including its package version, application version, and description. Use it to confirm that you selected the intended package, but render the chart to see the actual objects and image references it produces.

   **Study note:** This is like reading the package label. Check the name and version there, then render the chart to inspect what it would actually create.

   **Simple example:** `helm show chart ./hello-chart` can tell you the chart version is `0.2.1` without creating any cluster objects.

   **Command:** `helm show chart ./hello-chart` → **Expected output:** `name: hello-chart; version: 0.1.0 (typical scaffold default)`

   **Key terms:** [Helm](#term-helm), [Chart](#term-chart)
2. What does `helm show values` display?

   **Answer:** `helm show values` prints the chart's default values. Use them to find the settings you can override, then render with your own values to see which manifests actually change.

   **Study note:** Use the output to find default settings and their expected structure. Override one setting, render again, and compare the result to see what it controls.

   **Simple example:** If `helm show values` lists `service.port: 80`, use that key when writing an override file rather than guessing `httpPort`.

   **Command:** `helm show values ./hello-chart` → **Expected output:** `replicaCount: 1; service.port: 80 (shown as nested YAML)`

   **Key terms:** [Helm](#term-helm), [Values](#term-values)
3. What does `helm show readme` provide?

   **Answer:** It prints the chart's README when one is packaged. Use it to find prerequisites and supported settings, then verify what the templates actually render for your configuration.

   **Study note:** The README can explain prerequisites and supported install choices, but the rendered output is what tells you how your particular values will be used.

   **Simple example:** A chart README might explain that `ingress.enabled` is optional and list the values to set before enabling it.

   **Command:** `helm show readme REPOSITORY/CHART` → **Expected output:** `chart-specific options and usage if the chart includes a README`

   **Key terms:** [Helm](#term-helm)
4. What does `helm template` do?

   **Answer:** Run `helm template hello-demo ./hello-chart --namespace week16` to see the concrete YAML, including names, replicas, ports, and other values that the templates filled in. Nothing is installed.

   **Study note:** Rendering produces ordinary Kubernetes YAML, such as a Deployment with a concrete replica count. It does not start the application or create an installed release.

   **Simple example:** `helm template hello-demo ./hello-chart` can print a Deployment with `replicas: 1` even when there is no such Deployment in your cluster.

   **Command:** `helm template hello-demo ./hello-chart -n week16` → **Expected output:** `kind: Deployment; namespace may be omitted in the rendered resource`

   **Key terms:** [Helm](#term-helm), [Chart template](#term-chart-template)
5. How does `helm template` differ from `helm install`?

   **Answer:** Use `helm template` to review the proposed objects before changing the cluster. Use `helm install` when you are ready to create the objects and record a release that Helm can later upgrade or uninstall.

   **Study note:** Use the preview to catch a wrong port or unexpected permission. Installing is the point at which Helm sends changes to the cluster and records the release.

   **Simple example:** Printing a Service manifest with `helm template` leaves the cluster untouched; `helm install` submits that Service and records a release.

   **Command:** `helm list -n week16` → **Expected output:** `a template-only run adds no release row`

   **Key terms:** [Helm](#term-helm), [Chart template](#term-chart-template)
6. Why might the API server reject an object that rendered successfully?

   **Answer:** Rendering means Helm produced YAML; it does not mean Kubernetes accepts that YAML. For example, a chart can render a `Gadget` even though the cluster has not registered the `Gadget` type, or an **admission policy** (a rule the API server checks before accepting a change) can reject a privileged Pod. A **server-side dry run** sends a request to the API server for validation without saving the object. It still cannot show whether a container starts or serves requests.

   **Study note:** The API server may not recognize a rendered resource type or may reject a setting under its rules. Server-side dry run checks acceptance without saving objects.

   **Simple example:** A template can emit a well-formed `Gadget` manifest, but the server cannot accept it if no CRD has registered that kind.

   **Command:** `kubectl apply --dry-run=server -f gadget.yaml` → **Expected output:** `no matches for kind "Gadget" if its CRD is not installed (use a saved Gadget manifest)`

   **Key terms:** [Rendering](#term-rendering), [API server](#term-api-server)
7. How do you render a chart using a values file?

   **Answer:** Use `helm template RELEASE CHART --values FILE` to render with a specific values file. For example, after setting `replicaCount: 2`, find `spec.replicas` in the rendered Deployment and confirm it is 2. Reviewing the output catches values that are misspelled or not used by a template.

   **Study note:** After supplying a values file, inspect the generated field you intended to change. An unchanged field can mean the key was misspelled or the chart never reads it.

   **Simple example:** If `dev-values.yaml` sets two replicas, `helm template hello-demo ./hello-chart -f dev-values.yaml` lets you confirm that number in the generated Deployment.

   **Command:** `helm template hello-demo ./hello-chart --values dev-values.yaml` → **Expected output:** `replicas: 2 (with that override file)`

   **Key terms:** [Chart](#term-chart), [Values](#term-values), [Rendering](#term-rendering)
8. Why should you inspect the complete rendered output?

   **Answer:** The summary might mention a Deployment but omit a hook Job, RoleBinding, or another resource that matters during install. Review the render with the intended values, include CRDs when relevant, and inspect dependencies and hook behavior. Rendering still cannot show what a running Job or controller will create later.

   **Study note:** Think of the render as a list of changes. Also review separately packaged CRDs and what hooks or controllers can do after starting, which YAML alone cannot show.

   **Simple example:** If you examine only the rendered Deployment, you might miss a second document containing a Service of type `LoadBalancer`.

   **Command:** `helm template hello-demo ./hello-chart --include-crds` → **Expected output:** `multiple YAML documents if the chart ships multiple resources`

   **Key terms:** [Rendering](#term-rendering)
9. What security-sensitive fields should you look for in rendered manifests?

   **Answer:** Ask what access each setting gives the workload. A `hostPath` mount exposes a path on the node, a privileged container gains broad access, and a `LoadBalancer` Service may make an endpoint reachable beyond the cluster. Review Secret handling, capabilities, and security contexts too; a setting should match a documented need.

   **Study note:** A host-path mount lets a container see files from the machine running it; a privileged container gains much broader access. Look for a reason for each privilege.

   **Simple example:** If a simple web Pod requests `privileged: true`, stop and check whether it really needs broad access to the node.

   **Command:** `helm template hello-demo ./hello-chart -f review-values.yaml` → **Expected output:** `securityContext: privileged: true (if the review values and chart enable it)`

   **Key terms:** [Rendering](#term-rendering), [Manifest](#term-manifest)
10. Why inspect Role, ClusterRole, and binding resources?

    **Answer:** Read the permission rules and then follow the binding to its subject, often a ServiceAccount. For example, a RoleBinding can grant Secret reads in one namespace; a ClusterRoleBinding can grant them across namespaces. A ClusterRole by itself does not tell you who gets its permissions.

    **Study note:** A role defines what can be done; a binding names who can do it. Check both to find out whether a ServiceAccount can read one namespace or many.

    **Simple example:** A Role allowing a lab ServiceAccount to read ConfigMaps in `week16` is narrower than a ClusterRoleBinding granting it that access across the cluster.

    **Command:** `kubectl -n week16 get role,rolebinding -o yaml` → **Expected output:** `a RoleBinding shows both subjects and the referenced role`

    **Key terms:** [RBAC](#term-rbac), [Role, ClusterRole, and binding](#term-role-clusterrole-and-binding)
11. What is a Helm hook, and why should you inspect it?

    **Answer:** A hook is a chart resource marked with a `helm.sh/hook` annotation so Helm runs it at a particular lifecycle step. For example, a Job annotated `helm.sh/hook: pre-upgrade` can check whether a dependency is reachable before Helm updates the Deployment. Helm waits for the Job: success lets the upgrade proceed; failure stops it before the regular updates. Review what the Job runs, its permissions, and its cleanup policy. Hook resources are not managed like ordinary release resources, and a rollback does not undo external changes a hook made.

    **Study note:** Imagine a Job marked `pre-upgrade` checks whether an app can contact its database. Helm waits for the Job; if it fails, Helm does not apply the ordinary upgrade changes.

    **Simple example:** A `pre-upgrade` hook Job can check a dependency before the new Deployment is applied. If the Job fails, Helm stops that upgrade before updating the ordinary resources.

    **Command:** `helm get hooks hello-demo -n week16` → **Expected output:** `helm.sh/hook: pre-upgrade (if the installed chart defines that hook)`

    **Key terms:** [Helm](#term-helm), [Helm hook](#term-helm-hook)
12. Why check chart dependencies and version constraints?

    **Answer:** A dependency can add resources, permissions, or behavior, and incompatible constraints can affect rendering or installation.

    **Study note:** A dependency is a chart pulled into another chart. It can add its own objects and permissions, so inspect the specific dependency version you plan to deploy.

    **Simple example:** A web chart may depend on a database chart; updating that dependency could change its defaults even if your web templates are unchanged.

    **Command:** `helm dependency list ./hello-chart` → **Expected output:** `dependency name, version constraint, repository, and status`

    **Key terms:** [Chart](#term-chart), [Dependencies and version constraints](#term-dependencies-and-version-constraints)
13. Why pin the chart version in an install plan?

    **Answer:** Use the same exact version for review and installation. If you reviewed version `2.1.0`, installing an unpinned chart later could deploy different permissions or resources from the ones you approved.

    **Study note:** Review and install the same package version. Otherwise a repository update can substitute a newer chart with changes you did not review.

    **Simple example:** Write `--version 0.2.1` in an install plan for a repository chart so review and installation refer to the same package version.

    **Command:** `helm template hello-demo REPOSITORY/CHART --version 0.2.1` → **Expected output:** `renders only the requested chart version, if available`

    **Key terms:** [Chart](#term-chart), [Chart version](#term-chart-version), [Version pinning](#term-version-pinning)
14. What does `helm lint` check, and what does it not prove?

    **Answer:** It checks chart structure and common issues; it does not prove the live API accepts resources or that the application works.

    **Study note:** Lint is a chart health check, not a cluster rehearsal. It can catch common chart mistakes without proving that the API will accept the objects or the app can start.

    **Simple example:** `helm lint` can flag chart or template problems, but a chart that passes lint can still reference a container image that does not exist.

    **Command:** `helm lint ./hello-chart` → **Expected output:** `1 chart(s) linted, 0 chart(s) failed (not a runtime health check)`

    **Key terms:** [Helm](#term-helm), [Lint](#term-lint)
15. What should you verify before running `helm install`?

    **Answer:** Context, namespace, chart source/version, values, rendered objects, RBAC, hooks, CRDs, images, and expected application behavior.

    **Study note:** First confirm where the install would go. Then check the chart and values, what resources they produce, and which permissions or shared resources would be affected.

    **Simple example:** Before installing, check that your context is the lab cluster and that the rendered Service is `ClusterIP`, as you intended.

    **Command:** `kubectl config current-context` → **Expected output:** `kind-week16 (when using the practice cluster)`

    **Key terms:** [Helm](#term-helm), [Running](#term-running)

### Day 3 — Kustomize Bases and Overlays

1. What is a Kustomize base?

   **Answer:** A base is the shared set of ordinary Kubernetes manifests plus a `kustomization.yaml` that tells Kustomize what to include. In the lab, the base defines the ConfigMap once so each environment does not need its own copy of the whole object.

   **Study note:** A base is the shared starting point. The lab's ConfigMap can live there once so you do not need a complete copy for every environment.

   **Simple example:** Put the shared `web` Deployment in the base once so both dev and prod start from the same definition.

   **Command:** `kubectl kustomize base` → **Expected output:** `kind: ConfigMap; name: app-settings (the common input in the lab)`

   **Key terms:** [Kustomize](#term-kustomize), [Base and overlay](#term-base-and-overlay)
2. What is an overlay?

   **Answer:** An overlay points at a base and describes only what differs for an environment. The dev overlay can change the ConfigMap's name or data without editing the shared base, so a different overlay can reuse the same starting point.

   **Study note:** An overlay describes what differs. Dev can change one setting while inheriting everything else from the shared resource files.

   **Simple example:** A dev overlay can keep the base Deployment but reduce its replica count from three to one.

   **Command:** `kubectl kustomize overlays/dev` → **Expected output:** `metadata.namespace: week16 and the dev overlay labels`

   **Key terms:** [Base and overlay](#term-base-and-overlay)
3. What does `kustomization.yaml` tell Kustomize?

   **Answer:** `kustomization.yaml` is a build recipe, not an application object you create in the cluster. It tells Kustomize which files or directories to load and which changes to make, such as adding a name prefix or patching one data field.

   **Study note:** `kustomization.yaml` tells Kustomize which input files to load and which changes to make. It is the build recipe, not the object created in the cluster.

   **Simple example:** A `kustomization.yaml` that lists `deployment.yaml` and `service.yaml` tells Kustomize which resources to combine.

   **Command:** `kubectl kustomize base` → **Expected output:** `one rendered YAML document per resource defined for this simple base`

   **Key terms:** [YAML](#term-yaml), [Kustomize](#term-kustomize)
4. How does an overlay refer to a base?

   **Answer:** List the base directory under `resources`, for example `../../base`. Kustomize loads its resources first, then applies the overlay's changes to the combined output.

   **Study note:** The relative path starts at the overlay directory. `../../base` goes up two directories and loads the Kustomize configuration in `base`.

   **Simple example:** If the tree has `base/` and `overlays/dev/`, add `../../base` to the dev overlay's `resources` list to include it.

   **Command:** `kubectl kustomize overlays/dev` → **Expected output:** `includes app-settings from ../../base without copying its manifest`

   **Key terms:** [Base and overlay](#term-base-and-overlay)
5. What does `kubectl kustomize overlays/dev` do?

   **Answer:** It builds the dev overlay and prints the resulting YAML without changing the cluster. Inspect the output to confirm which resources and fields would be applied.

   **Study note:** Printing the built YAML does not change Kubernetes. Read the resulting names and namespaces first so you can fix surprises without touching live objects.

   **Simple example:** The preview might show `metadata.name: dev-web`; it prints that YAML without creating `dev-web` in the cluster.

   **Command:** `kubectl kustomize overlays/dev` → **Expected output:** `kind: ConfigMap; inspect the printed name before applying`

   **Key terms:** [Kustomize](#term-kustomize), [Base and overlay](#term-base-and-overlay), [kubectl](#term-kubectl)
6. What does `kubectl apply -k overlays/dev` do?

   **Answer:** `kubectl apply -k overlays/dev` first builds the overlay, then sends the resulting objects to the current cluster. By contrast, `kubectl kustomize overlays/dev` only prints them. Check the context and review the rendered names and namespaces before applying.

   **Study note:** `-k` points kubectl at a directory rather than one ready-made YAML file. Applying sends the built resources to the cluster selected by your context.

   **Simple example:** Applying the dev overlay can create the rendered `dev-web` Deployment or update it if it already exists.

   **Command:** `kubectl apply -k overlays/dev` → **Expected output:** `configmap/app-settings created (or configured/unchanged on a repeat run)`

   **Key terms:** [Base and overlay](#term-base-and-overlay), [kubectl](#term-kubectl), [Apply](#term-apply), [Kustomize directory flag](#term-kustomize-directory-flag)
7. How does Kustomize customize plain YAML without template placeholders?

   **Answer:** Kustomize reads ordinary resource manifests and applies structured transformations and patches. An overlay can change a Deployment's image while leaving the base Deployment valid on its own.

   **Study note:** The shared file can already be valid Kubernetes YAML. Kustomize updates specific fields after reading it instead of filling placeholders embedded in the file.

   **Simple example:** The base keeps `replicas: 3` as plain YAML; a dev overlay patch changes the resulting field to `1` without template variables.

   **Command:** `kubectl kustomize overlays/dev` → **Expected output:** `spec.replicas: 1 for a Deployment patched to one replica in a custom overlay`

   **Key terms:** [Chart template](#term-chart-template), [YAML](#term-yaml), [Kustomize](#term-kustomize)
8. How can an overlay change a base Deployment's image?

   **Answer:** Use the overlay's `images` field for an image name, tag, or digest change, or use a patch when the change is more specific. Render the overlay to confirm the intended container received the new image.

   **Study note:** The image is the package a container starts from. Verify the `image` field in the rendered Deployment after adding an image override so you know which container changed.

   **Simple example:** An `images` override can turn `nginx:1.26` in the base into `nginx:1.27` in the output without editing the shared Deployment.

   **Command:** `kubectl kustomize overlays/dev` → **Expected output:** `image: nginx:1.27 if the overlay supplies an images override for nginx`

   **Key terms:** [Base and overlay](#term-base-and-overlay), [Deployment](#term-deployment), [Container image](#term-container-image)
9. What does the `namespace` transformer do?

   **Answer:** The transformer can put applicable namespaced objects, such as ConfigMaps and Deployments, into a namespace in the rendered output. It does not create that namespace or turn a cluster-scoped object into a namespaced one. Check `metadata.namespace` before applying.

   **Study note:** A namespace is a grouping for objects. The transformer sets applicable objects' namespace in the output, but does not create the namespace or relocate cluster-wide objects.

   **Simple example:** Setting `namespace: week16` makes a namespaced Deployment render for `week16`; it does not create the Namespace object by itself.

   **Command:** `kubectl -n week16 get configmap app-settings` → **Expected output:** `NAME: app-settings (after the lab overlay is applied)`

   **Key terms:** [Transformer](#term-transformer), [Namespace](#term-namespace)
10. What are patches used for?

    **Answer:** A patch changes selected fields of an existing object. For example, a dev overlay can change a Deployment to one replica while keeping the base image, labels, and ports. Render the result to confirm the patch matched the resource you intended.

    **Study note:** For a dev-only replica change, patch that field rather than copying the whole Deployment. Shared settings remain in one place and future changes are easier to review.

    **Simple example:** A patch can change just the dev Deployment's replica count while leaving its labels, container name, and port alone.

    **Command:** `kubectl diff -k overlays/dev` → **Expected output:** `a Deployment patch can show - replicas: 3 and + replicas: 1`

    **Key terms:** [Patch](#term-patch)
11. What does `commonLabels` do in the example?

    **Answer:** In this exercise `commonLabels` adds shared labels to the rendered ConfigMap. In workloads, it can also modify selectors. That matters because changing an existing Deployment's selector is not allowed, and a Service selector must still match the Pod labels it routes to.

    **Study note:** A label is a key-value tag such as `app=demo`. When common labels also change a selector, check that a Service still selects the intended Pods.

    **Simple example:** The shared `app: web` label can appear on generated resources and in relevant selectors. Check that a rendered Service selector still matches the Pod labels.

   **Command:** `kubectl kustomize overlays/dev` → Look for `environment: dev` under `metadata.labels`.

    **Key terms:** [Labels](#term-labels)
12. Why should you review rendered output before applying an overlay?

    **Answer:** To catch unintended resource, label, namespace, image, security, or scope changes before they affect the cluster.

    **Study note:** A small edit can affect multiple generated objects. Inspect output names, selectors, namespaces, and images before applying a change across an environment.

    **Simple example:** If you expected `dev-web` but the preview says `prod-web`, catch the wrong overlay or prefix before applying it.

    **Command:** `kubectl diff -k overlays/dev` → **Expected output:** `compare rendered changes with live resources before applying the overlay`

    **Key terms:** [Rendering](#term-rendering), [Base and overlay](#term-base-and-overlay), [Apply](#term-apply)
13. Why might a generated ConfigMap name have a hash suffix?

    **Answer:** A generated ConfigMap's name can include a hash that changes when its content changes. When Kustomize updates a reference in a Deployment's Pod template to the new name, that template change triggers a rollout. An app with no updated reference does not restart merely because a new ConfigMap exists.

    **Study note:** The hash suffix changes when generated ConfigMap content changes. A workload rolls out only when its Pod template changes, such as when it starts referencing the new name.

    **Simple example:** Changing a generated ConfigMap's `MODE` value can produce a new hashed name; a rewritten Deployment reference can then trigger a rollout.

    **Command:** `kubectl kustomize overlays/dev` → **Expected output:** `name: app-settings-<hash> when configMapGenerator is used and hashing is enabled`

    **Key terms:** [Hash suffix](#term-hash-suffix), [ConfigMap](#term-configmap)
14. How can separate overlays represent dev and production configurations?

    **Answer:** Keep a shared base and create distinct overlays with only the environment-specific differences.

    **Study note:** Keep common settings in the base and differences in dev and production overlays. Render both to confirm an environment-specific override did not leak into the other.

    **Simple example:** Use one replica and a test image in `overlays/dev`, but three replicas and the stable image in `overlays/prod`.

    **Command:** `kubectl kustomize overlays/prod` → **Expected output:** `spec.replicas: 3 if a separate production overlay sets that count`

    **Key terms:** [Base and overlay](#term-base-and-overlay)
15. How does Kustomize's output differ from Helm's release tracking?

    **Answer:** Kustomize builds manifests; `kubectl apply -k` applies them. Neither action records a Helm release or revision history. To restore an earlier Kustomize configuration, apply the known-good base and overlay from version control.

    **Study note:** Kustomize builds manifests but does not track installations. To restore an older configuration, find the approved source revision and inspect the YAML it produces.

    **Simple example:** Kustomize can print `replicas: 2`; it does not create a release revision you can inspect with `helm history`.

    **Command:** `helm history hello-demo -n week16` → **Expected output:** `no release was added by applying a Kustomize overlay`

    **Key terms:** [Helm](#term-helm), [Release](#term-release), [Kustomize](#term-kustomize)

### Day 4 — CRDs and Custom Resources

1. What is a CustomResourceDefinition (CRD)?

   **Answer:** A CustomResourceDefinition extends the Kubernetes API with a new type. The lab's `gadgets.demo.example.com` CRD tells the API server how to accept `Gadget` objects, including their scope and fields. Registering the type does not create a Gadget or run application code.

   **Study note:** The CRD is the type definition, not a Gadget instance. Register `gadgets.demo.example.com` first, then create a separately named object of that type.

   **Simple example:** Before registering `gadgets.demo.example.com`, the API server does not recognize `kind: Gadget`; afterward it can accept valid Gadgets.

   **Command:** `kubectl get crd gadgets.demo.example.com` → **Expected output:** `NAME: gadgets.demo.example.com`

   **Key terms:** [CRD](#term-crd)
2. What is a custom resource (CR)?

   **Answer:** A custom resource is an object of the type registered by a CRD. In the lab, `Gadget` is the kind, and each Gadget object has its own name and specification.

   **Study note:** Think of a custom resource as a filled-in form. Two Gadgets can use the same schema but have different names and fields.

   **Simple example:** `demo-gadget` in `week16` is one object of kind `Gadget`, like an individual entry made from a form.

   **Command:** `kubectl -n week16 get gadget sample` → **Expected output:** `NAME: sample`

   **Key terms:** [Custom resource](#term-custom-resource)
3. What is the difference between registering a CRD and creating a custom resource instance?

   **Answer:** Registering the CRD makes a new kind available through the API. After that kind is discoverable, a separate manifest can create a named instance with its own settings.

   **Study note:** Registering makes `kind: Gadget` recognizable to the API. Creating an instance submits an actual object, which is why the commands to list definitions and objects differ.

   **Simple example:** Register the `Gadget` type once, then create both `demo-gadget` and `spare-gadget` without creating a second CRD.

   **Command:** `kubectl -n week16 get gadgets` → **Expected output:** `sample and a second named instance can share the same registered kind`

   **Key terms:** [CRD](#term-crd), [Custom resource](#term-custom-resource)
4. What handles application operations after a custom resource is stored?

   **Answer:** A controller watches the custom resource, compares its desired state with what exists, and takes action when needed. The CRD provides the API and validation, not that application-specific logic.

   **Study note:** The API server stores the requested setting. A separate controller has to read the object and turn its settings into work; storage alone does not run a workload.

   **Simple example:** If `demo-gadget` requests two workers, storing the object does not start them; an installed operator can create the Deployment.

   **Command:** `kubectl -n week16 get gadget sample -o yaml` → **Expected output:** `spec is present even though the lab installs no Gadget operator`

   **Key terms:** [Custom resource](#term-custom-resource)
5. What does a CRD's schema describe?

   **Answer:** Each CRD version can define a schema with field types, validation rules, and defaults. For example, a schema can require an integer field, but it does not make a controller act on that field.

   **Study note:** A schema gives rules for fields. Accepting an integer like `replicas: 3` only proves the value is allowed; it does not create three Pods.

   **Simple example:** A schema that declares `spec.size` as an integer can reject `size: large` as the wrong type.

   **Command:** `kubectl explain gadget.spec.replicas` → **Expected output:** `FIELD: replicas <integer>`

   **Key terms:** [Schema](#term-schema), [CRD](#term-crd)
6. What is the difference between a namespaced and cluster-scoped custom resource?

   **Answer:** A namespaced `Gadget` belongs to one namespace, so the same object name could be used in another namespace. Its CRD is a cluster-scoped definition, shared across namespaces. The scope of the definition and the scope it declares for instances are separate.

   **Study note:** Two namespaces can each have a Gadget with the same name. They both use the same CRD, which is registered at cluster scope.

   **Simple example:** A namespaced Gadget called `demo` could exist in both `dev` and `qa`; a cluster-scoped kind would not get separate names that way.

   **Command:** `kubectl api-resources --api-group=demo.example.com` → **Expected output:** `gadgets; NAMESPACED: true; KIND: Gadget`

   **Key terms:** [Custom resource](#term-custom-resource), [Namespace](#term-namespace), [Cluster scope](#term-cluster-scope), [Cluster](#term-cluster)
7. What does `kubectl get crd` show?

   **Answer:** `kubectl get crd` lists the registered custom type definitions in the current cluster, including `gadgets.demo.example.com` if the lab CRD is installed. It does not list Gadget objects. To see the instances, run `kubectl get gadgets.demo.example.com -n week16`. The definition can appear even if that second command finds no instances.

   **Study note:** `kubectl get crd` asks which custom types exist. `kubectl get gadgets.demo.example.com -n week16` asks which actual objects exist in the lab namespace.

   **Simple example:** `kubectl get crd` can list `gadgets.demo.example.com` even when no Gadget instances exist.

   **Command:** `kubectl get crd` → **Expected output:** `gadgets.demo.example.com can be listed with zero Gadget instances`

   **Key terms:** [CRD](#term-crd), [kubectl](#term-kubectl)
8. What does `kubectl api-resources` help you discover?

   **Answer:** `kubectl api-resources` is a discovery list: it shows resource names, API groups, kinds, and whether each type is namespaced. After registering the lab CRD, look for `gadgets` in group `demo.example.com`. Use `-o wide` to see advertised verbs; that does not mean your identity has permission to use every verb.

   **Study note:** Discovery helps when you do not know the resource name, API group, or scope. Finding a type there does not grant permission to read or change it.

   **Simple example:** `kubectl api-resources` can show that `gadgets` is the resource name and whether it is namespaced.

   **Command:** `kubectl api-resources --api-group=demo.example.com` → **Expected output:** `NAME: gadgets; APIVERSION: demo.example.com/v1`

   **Key terms:** [API discovery](#term-api-discovery), [kubectl](#term-kubectl)
9. How can `kubectl explain` help with a custom resource?

   **Answer:** If the cluster publishes the schema, `kubectl explain gadgets.spec --api-version=demo.example.com/v1` describes the fields and their types. Use it to check what you can put in a Gadget manifest; it describes the API, not whether a controller acted on the object.

   **Study note:** `kubectl explain` describes the fields you can submit, like instructions for filling out a form. It does not report whether a controller acted on an object.

   **Simple example:** `kubectl explain gadget.spec` can show documented fields so you know which keys to use in a new Gadget manifest.

   **Command:** `kubectl explain gadget.spec` → **Expected output:** `fields include message and replicas`

   **Key terms:** [Custom resource](#term-custom-resource), [kubectl](#term-kubectl)
10. What does the `spec` of a custom resource usually represent?

    **Answer:** `spec` usually describes what the user wants, such as a replica count or a backup schedule. A controller reads it as input; storing it is not proof that the desired state has been reached.

    **Study note:** Read `spec` as the request. It can still say three replicas even if there is no program running that will create any replicas.

    **Simple example:** `spec.size: 2` describes the size you want; it is not evidence that two workers are already running.

    **Command:** `kubectl -n week16 get gadget sample -o jsonpath='{.spec.replicas}'` → **Expected output:** `the requested number, such as 1`

    **Key terms:** [Custom resource](#term-custom-resource), [Spec](#term-spec)
11. What does the `status` of a custom resource usually represent?

    **Answer:** `status` usually reports what the controller observed, such as how many replicas are ready or why a backup failed. For example, `spec` may request three replicas while `status` reports only two ready. The lab Gadget has no operator updating status, so storing it does not produce that feedback by itself.

    **Study note:** Read `status` as reported progress. It can show two ready replicas while `spec` asks for three, or be stale if nobody is updating it.

    **Simple example:** An operator might report `Ready=False` in a condition while it waits for storage, even though the requested size is unchanged.

    **Command:** `kubectl -n week16 get gadget sample -o jsonpath='{.status.conditions}'` → **Expected output:** `no output for the lab Gadget if no controller sets status`

    **Key terms:** [Custom resource](#term-custom-resource), [Status](#term-status)
12. Why can deleting a CRD be dangerous?

    **Answer:** Removing a CRD can delete all custom resource instances of that type and remove the API type from the cluster.

    **Study note:** Deleting a single Gadget removes one object. Deleting the CRD removes the type and can affect its objects across every namespace.

    **Simple example:** Deleting the Gadget CRD can remove a Gadget in `dev` and another in `qa`, even if you only meant to clean up `dev`.

    **Command:** `kubectl get gadgets -A` → **Expected output:** `lists Gadget instances across namespaces before any CRD cleanup`

    **Key terms:** [CRD](#term-crd)
13. What is a CRD conversion webhook used for?

    **Answer:** A conversion webhook translates the same object between API versions. For example, if `v1` and `v2` use different field names, the API server can ask the webhook to present a stored object in the version a client requested. Conversion does not perform application upgrades or replace a data migration plan.

    **Study note:** A webhook is a service the API server can call. Conversion translates an object between two API representations, such as old and new field names.

    **Simple example:** An older client asks for `v1` with `size`; a conversion webhook can translate the same Gadget from a newer representation that uses a different field.

    **Command:** `kubectl -n week16 get gadgets.v2.demo.example.com sample -o yaml` → **Expected output:** `apiVersion: demo.example.com/v2 if a hypothetical CRD serves v2 and converts as needed`

    **Key terms:** [CRD](#term-crd), [Conversion webhook](#term-conversion-webhook), [API version](#term-api-version)
14. Why inspect a CRD's scope and versions before installing it?

    **Answer:** A CRD may be cluster-wide, have multiple versions, or trigger controllers and webhooks with broad effects.

    **Study note:** Scope tells you whether instances belong to a namespace. Versions tell you which shapes clients can request. Review both before changing a type other software uses.

    **Simple example:** A CRD with `scope: Cluster` is not confined to `week16`; check that the API version your manifests use is also served.

    **Command:** `kubectl get crd gadgets.demo.example.com -o yaml` → **Expected output:** `scope: Namespaced; versions includes v1`

    **Key terms:** [CRD](#term-crd), [API version](#term-api-version)
15. Why should cluster-wide CRDs not be casually tested on a shared cluster?

    **Answer:** It changes cluster-wide API behavior and can affect resources belonging to other teams or applications.

    **Study note:** A test object can be confined to the disposable lab namespace, but the API definition is shared across the cluster. That is why cluster choice matters.

    **Simple example:** Two teams cannot register separate definitions with the identical CRD name in different namespaces; the definition is cluster-wide.

    **Command:** `kubectl get crd gadgets.demo.example.com -o jsonpath='{.metadata.name}'` → **Expected output:** `gadgets.demo.example.com (one cluster-wide definition)`

    **Key terms:** [CRD](#term-crd), [Cluster scope](#term-cluster-scope), [Cluster](#term-cluster)

### Day 5 — Operators and Reconciliation

1. What is a Kubernetes controller?

   **Answer:** A controller repeatedly checks whether reality matches a declaration. In the lab, the Deployment declares two replicas. The Deployment controller manages a ReplicaSet, and the ReplicaSet controller creates a replacement when one of its Pods disappears. Neither needs you to recreate the missing Pod by hand.

   **Study note:** A controller is a program that watches Kubernetes objects. The ReplicaSet controller in the lab notices a missing Pod and creates another to restore the requested count.

   **Simple example:** If one of two replicas disappears, the ReplicaSet controller can ask the API server to create a replacement without a manual `kubectl run`.

   **Command:** `kubectl -n week16 get pods -l app=reconcile-demo --watch` → **Expected output:** `a new Pod name appears after a practice replica is removed`

   **Key terms:** [Controller](#term-controller)
2. What does reconciliation mean?

   **Answer:** Reconciliation means observe, compare, act, then observe again. If the desired count is two and only one Pod remains, the controller works to restore the count. If two already exist, the next check does not need to create another one.

   **Study note:** Reconciliation is a loop: observe, compare, act, repeat. If two replicas already exist, the next pass does not create a third merely because it ran again.

   **Simple example:** With one Pod present and two requested, the controller creates one; the next pass sees two and makes no additional Pod.

   **Command:** `kubectl -n week16 get replicaset -l app=reconcile-demo` → **Expected output:** `DESIRED 2, CURRENT 2, READY 2 after convergence`

   **Key terms:** [Reconciliation](#term-reconciliation)
3. What additional capability does an operator typically provide over a plain CRD?

   **Answer:** A CRD gives Kubernetes a way to store a request. An operator adds the logic to fulfill it. For example, a database CRD can store a backup schedule; a database operator can actually schedule backups, track their results, and report failures.

   **Study note:** The CRD can store a backup schedule. The operator adds the application knowledge to launch a backup at the right time and report whether it worked.

   **Simple example:** A database CRD stores a backup schedule; the operator can turn that schedule into actual backup Jobs and report their results.

   **Command:** `kubectl -n week16 get jobs` → **Expected output:** `a backup Job can appear if a separately installed database operator creates it`

   **Key terms:** [CRD](#term-crd), [Operator](#term-operator)
4. What is the usual direction of information flow between `spec` and `status`?

   **Answer:** A user or another tool writes `spec` to say what should happen. The controller writes `status` to report what has happened. For example, setting `spec.replicas` to 3 does not instantly make three Pods ready; watch the reported readiness catch up.

   **Study note:** You write `spec` to request a change; the controller updates `status` to report progress. Compare them when a change has been saved but does not appear to be working.

   **Simple example:** You set `spec.size: 2`. The operator might report one ready worker in `status` until the second one finishes starting.

   **Command:** `kubectl -n week16 get deployment reconcile-demo` → **Expected output:** `READY 1/2 while the other requested Pod starts`

   **Key terms:** [Spec](#term-spec), [Status](#term-status)
5. What should a controller do when actual state differs from desired state?

   **Answer:** The controller should take the next safe step toward the requested state and then verify the result. If a child object already exists from an earlier attempt, it should check or update it rather than blindly create another. A temporary API failure should be retryable.

   **Study note:** The controller takes a step then checks again. If a child resource already exists, it should inspect or update it rather than assume it must create another.

   **Simple example:** If a Gadget requests two workers but its Deployment requests one, the operator can update the Deployment to two.

   **Command:** `kubectl -n week16 get deployment reconcile-demo -o jsonpath='{.spec.replicas}'` → **Expected output:** `2 after scale is requested, even before both Pods are ready`

   **Key terms:** [Controller](#term-controller), [Desired and actual state](#term-desired-and-actual-state)
6. Why should reconciliation be repeatable and idempotent?

   **Answer:** A controller can receive the same event twice or restart after doing only part of its work. Idempotent means retrying does not repeat a harmful side effect. For example, if the desired backup Job already exists, the next pass should recognize it rather than launch a second Job for the same backup.

   **Study note:** Idempotent means safe to repeat without creating duplicate effects. A restarted backup controller should recognize a Job created for that request rather than create another.

   **Simple example:** If the operator checks twice and finds the expected Service already exists, neither check should create an extra Service.

   **Command:** `kubectl -n week16 get service web` → **Expected output:** `repeated reads show the same Service rather than duplicates (hypothetical operator-managed web app)`

   **Key terms:** [Reconciliation](#term-reconciliation), [Idempotent](#term-idempotent)
7. What happens to custom resources if the operator is unavailable?

   **Answer:** A **custom resource** is a Kubernetes object of an added type, such as a `DatabaseBackup` object that says when backups should run. A **CRD** (CustomResourceDefinition) registers that type so Kubernetes knows how to accept and store those objects. An **operator** is a separate program that watches the objects and does the application-specific work they request, such as starting a backup Job. That ongoing process is called **reconciliation**: compare what was requested with what has happened and act if they differ.

   **Study note:** The operator is usually a separate Pod. If it goes offline, the API can still save a schedule change, but existing status is not evidence that the new schedule ran.

   **Simple example:** If the operator Pod stops, `kubectl get gadgets` can still show stored Gadgets, but new requests may wait without being acted on.

   **Command:** `kubectl -n week16 get gadgets` → **Expected output:** `sample remains readable without a running operator`

   **Key terms:** [Custom resource](#term-custom-resource), [Operator](#term-operator)

   **What happens during an outage:** If the operator stops but the Kubernetes API and CRD are still available, the object stays stored and you can normally still read or edit it. Changing the schedule from midnight to 2 a.m. updates the request in `spec`, but the stopped operator cannot act on it. The `status` field may still show the last backup the operator reported, and already-running workloads do not automatically stop. When the operator returns, it can read the current request and resume reconciliation; check for fresh status or a new backup Job to verify that it did.
8. What can keep working when an operator is unavailable, and what can stop?

   **Answer:** Already-running Pods and built-in controllers can often keep working. Operator-specific work, such as coordinating failover or applying a new custom resource setting, may stop until the operator returns.

   **Study note:** Built-in controllers can continue maintaining app Pods while an operator is unavailable. Application-specific work, such as backup or recovery coordination, can still pause.

   **Simple example:** Existing web Pods may keep serving while the operator is down, but a new backup or failover that depends on that operator may not happen.

   **Command:** `kubectl -n week16 get pods` → **Expected output:** `existing app Pods can remain Running while an operator Pod is down`

   **Key terms:** [Operator](#term-operator)
9. Why does an operator need RBAC permissions?

   **Answer:** The operator calls the API as a ServiceAccount. It may need to list and watch custom resources, update their status, or create a child Job. Without the required permissions those calls fail; grant only the actions and scopes it actually needs.

   **Study note:** The operator uses an identity called a ServiceAccount. RBAC is Kubernetes' permission system and decides whether that identity can watch objects, create Jobs, or update status.

   **Simple example:** If its ServiceAccount can read Gadgets but cannot create Deployments, the operator can see the request but cannot start the requested workload.

   **Command:** `kubectl -n week16 get role,rolebinding -o yaml` → **Expected output:** `inspect whether the hypothetical operator's role allows create on deployments`

   **Key terms:** [Operator](#term-operator), [RBAC](#term-rbac)
10. Why inspect an operator's ClusterRole before installing it?

    **Answer:** A ClusterRole defines permissions, but bindings determine who receives them and at what scope. For example, a rule that reads Secrets has much broader impact when granted by a ClusterRoleBinding than when granted by a RoleBinding in one namespace. Review both together.

    **Study note:** A ClusterRole defines possible permissions. The binding determines which identity actually gets those permissions and whether they apply in one namespace or cluster-wide.

    **Simple example:** A controller intended for `week16` that can delete Secrets cluster-wide deserves review before you grant that permission.

    **Command:** `kubectl get clusterrole OPERATOR_ROLE -o yaml` → **Expected output:** `inspect rules for broad resources such as secrets and verbs such as delete`

    **Key terms:** [Operator](#term-operator), [RBAC](#term-rbac), [Role, ClusterRole, and binding](#term-role-clusterrole-and-binding)
11. What is a finalizer used for?

    **Answer:** A **finalizer** is a string stored in an object's `metadata.finalizers` list. It means "keep this object until the associated cleanup is done." It is not a script and does not do the cleanup itself. When you request deletion, the API server sets `metadata.deletionTimestamp` to mark the request. The object stays visible while finalizers remain. A **controller**, a program that watches Kubernetes objects and acts on them, does its cleanup and removes its entry. Once no finalizers remain, deletion can finish.

    **Study note:** The finalizer is a string the API checks, not the cleanup code. `deletionTimestamp` shows the delete request was accepted; the controller still needs to finish its work and clear the string.

    **Simple example:** A Gadget with `metadata.finalizers: [demo.example.com/cleanup]` can remain visible after a delete request while its operator cleans up a related resource.

    **Command:** `kubectl -n week16 get gadget sample -o yaml` → **Expected output:** `metadata.finalizers: [demo.example.com/cleanup] if a hypothetical controller adds it`

    **Key terms:** [Finalizer](#term-finalizer)

    **Example:** Imagine a database operator adds `backup.example.com/cleanup` to a custom `DatabaseBackup` object because it also created a temporary copy in external storage. When you delete the object, the operator sees `deletionTimestamp`, removes the temporary copy, then removes its finalizer. Use `kubectl get RESOURCE NAME -n NAMESPACE -o yaml` to inspect both fields. If the operator is offline, the timestamp and finalizer can both remain. Removing the string by hand does not delete the external copy; it only lets Kubernetes stop waiting for that cleanup.
12. Why can a custom resource remain Terminating if its operator is gone?

    **Answer:** A **custom resource** is a stored object of an added Kubernetes type. Its **operator** is a separate program that watches the object and handles application-specific work, including cleanup it registered as a **finalizer** in `metadata.finalizers`. If `metadata.deletionTimestamp` is set but the operator is unavailable, Kubernetes waits for that entry to be cleared. Inspect the operator's Pod and logs once you identify who owns the finalizer. The API server can keep the object visible while the operator is down, but it cannot perform that operator's specific cleanup for it.

    **Study note:** An object can remain `Terminating` while the controller responsible for a finalizer is offline. Restore or investigate that controller rather than assuming removing the string does the cleanup.

    **Simple example:** If `demo-gadget` still has the cleanup finalizer after the operator was removed, the API server can mark it for deletion but cannot perform the operator's cleanup for it.

    **Command:** `kubectl -n week16 get gadget sample -o jsonpath='{.metadata.deletionTimestamp} {.metadata.finalizers}'` → **Expected output:** `a timestamp and a remaining cleanup finalizer in the hypothetical case`

    **Key terms:** [Custom resource](#term-custom-resource), [Operator](#term-operator), [Terminating](#term-terminating)
13. What should happen when a custom resource is invalid?

    **Answer:** Reject invalid shape at the API, such as a string where `replicas` must be an integer. Some problems appear only later, such as a reference to a missing dependency; the controller should report a clear status condition or Event rather than proceed on a guess.

    **Study note:** The API may reject a malformed value immediately. A valid request can still fail because a dependency is missing, so check the controller's reported status and Events.

    **Simple example:** The API can reject `size: large` for an integer field. If a stored value passes the schema but cannot be fulfilled, the operator can report the reason in status.

    **Command:** `kubectl apply --dry-run=server -f invalid-gadget.yaml` → **Expected output:** `spec.replicas must be of type integer (if that manifest uses a string)`

    **Key terms:** [Custom resource](#term-custom-resource)
14. What risks arise when upgrading an operator or its CRDs?

    **Answer:** Schema/API incompatibility, conversion issues, changed permissions, or irreversible data migrations may break existing custom resources.

    **Study note:** The new operator may interpret old fields differently or migrate stored data. Check compatibility and plan recovery separately from restoring a previous chart revision.

    **Simple example:** If the new CRD version renames a field that the old operator reads, check compatibility and conversion before rolling out both changes.

    **Command:** `kubectl get crd gadgets.demo.example.com -o jsonpath='{.status.storedVersions}'` → **Expected output:** `["v1"] in the lab; check stored versions before changing a versioned CRD`

    **Key terms:** [CRD](#term-crd), [Operator](#term-operator)
15. Why are backups and recovery planning important for operator-managed applications?

    **Answer:** Operator automation does not replace backups; application data and cluster state still need recovery plans.

    **Study note:** A backup status tells you something was captured, not that recovery works. Verify which data is included and test restoring it before you need it.

    **Simple example:** A database backup Job can say `Succeeded`; restoring that backup into a disposable database checks whether it is actually usable.

    **Command:** `kubectl -n week16 get job backup-demo` → **Expected output:** `COMPLETIONS 1/1 for a hypothetical backup; test restoring separately`

    **Key terms:** [Operator](#term-operator)

### Day 6 — Choose a Tool for a Scenario

1. Which tool would you use to package a third-party application with configurable values, and why?

   **Answer:** Helm packages templates and defaults into a versioned chart. Teams can install the same chart as separate releases with different values instead of maintaining separate copies of the manifests.

   **Study note:** Use Helm when you want one package with reusable input settings and separately tracked installations. Teams can use different values without copying the templates.

   **Simple example:** A platform team can ship one web chart; each team installs its own release with the replica count and Service settings it needs.

   **Command:** `helm template team-a ./hello-chart --set replicaCount=2` → **Expected output:** `a release-specific name and replicas: 2`

   **Key terms:** [Values](#term-values)
2. Which tool fits small environment-specific changes to plain YAML, and why?

   **Answer:** Kustomize keeps the plain manifests in a shared base and puts only the differences in each overlay. That makes a small configuration change easier to review without introducing templates.

   **Study note:** Use Kustomize when you already have valid manifests and only need environment variations. Shared files stay in the base; overlays show the differences clearly.

   **Simple example:** If the only difference is one replica in dev and three in prod, a small Kustomize patch avoids creating chart templates.

   **Command:** `kubectl kustomize overlays/dev` → **Expected output:** `a dev-only Deployment patch can render replicas: 1 from a base with three`

   **Key terms:** [YAML](#term-yaml)
3. What components are needed to define a new API type and automatically operate it?

   **Answer:** Use a CRD to define what the API accepts and a controller or operator to act on those objects. For example, a new `Gadget` can store a desired replica count, but a controller would have to read it, manage a workload, and report the result.

   **Study note:** The CRD defines what a user can ask for. A controller watches those requests and implements them, such as turning a saved replica setting into a workload update.

   **Simple example:** A `Gadget` CRD lets users submit requests, and an operator watches them and creates the resources that fulfill them.

   **Command:** `kubectl api-resources --api-group=demo.example.com` → **Expected output:** `gadgets is registered; this result does not show whether an operator is running`

   **Key terms:** [API type](#term-api-type)
4. A team wants release history and rollback for a packaged application. Which tool is the likely fit?

   **Answer:** Helm records release revisions and supports rolling back to an earlier revision. Verify the app afterward, since a release rollback does not necessarily reverse application data changes.

   **Study note:** Helm can show what revisions were installed and restore recorded configuration. A rollback does not necessarily reverse data changes made by the application.

   **Simple example:** If an image upgrade breaks `hello-demo`, Helm history can identify the prior revision for an intentional rollback.

   **Command:** `helm history hello-demo -n week16` → **Expected output:** `compare the previous successful revision with the current one before rolling back`

   **Key terms:** [Release](#term-release), [Revision and history](#term-revision-and-history), [Rollback](#term-rollback)
5. A team has one Deployment manifest and needs dev/prod image and replica differences. Which tool is likely simpler?

   **Answer:** Kustomize overlays let dev and production share the Deployment while changing just its image and replica count. Render both overlays to make sure the differences landed in the intended fields.

   **Study note:** Keep the shared Deployment once. Put image and replica changes into separate overlays and render both to confirm the right package and number of copies are selected.

   **Simple example:** Place the Deployment in a base; set the dev image and one replica in one overlay and the stable image and three replicas in another.

   **Command:** `kubectl kustomize overlays/prod` → **Expected output:** `compare the production image and replicas with the dev overlay's output if both exist`

   **Key terms:** [Manifest](#term-manifest), [Deployment](#term-deployment), [Replica](#term-replica), [Container image](#term-container-image)
6. A vendor supplies a chart that installs a CRD and a controller. What must you inspect before installing?

   **Answer:** Review two things separately: what the chart installs and what its controller can do afterward. Check the rendered objects, image sources, hooks, webhooks, and ServiceAccount bindings, then check which CRD versions are compatible and what uninstall leaves behind. A namespaced release can still install a cluster-scoped CRD.

   **Study note:** Review both what the vendor installs today and what its controller can do later. The CRD may be shared cluster-wide and the controller operates with its own permissions.

   **Simple example:** For a database chart, review the CRD's scope and API versions, the operator's RBAC, and any hooks or webhooks before applying it.

   **Command:** `helm template operator-demo REPOSITORY/CHART --include-crds` → **Expected output:** `inspect CRD, controller permissions, hook annotations, and webhook resources if present`

   **Key terms:** [Chart](#term-chart), [CRD](#term-crd), [Controller](#term-controller)
7. What remains to verify after a Helm chart renders successfully?

   **Answer:** Check API acceptance, workload rollout, and application behavior separately. For example, a Deployment can be accepted while its Pods still fail to pull an image. Even a ready Pod needs a representative request to verify the behavior you care about.

   **Study note:** After rendering, check whether the API accepts the objects, whether Pods become ready, and whether the app works. Each result answers a different question.

   **Simple example:** The rendered manifest might show the intended image tag, but only rollout and an app request tell you whether it starts and serves successfully.

   **Command:** `kubectl -n week16 rollout status deployment/DEPLOYMENT_NAME` → **Expected output:** `deployment successfully rolled out (substitute the rendered name and test an app request separately)`

   **Key terms:** [Helm](#term-helm), [Chart](#term-chart), [Rendering](#term-rendering)
8. What is the difference between building and applying a Kustomize overlay?

   **Answer:** Building prints the merged manifests for review. Applying submits them to the configured cluster and can change live resources, so verify the context and namespace before that step.

   **Study note:** Building is a preview; applying is a live API change. Inspect the generated YAML and check which cluster your context selects before applying it.

   **Simple example:** Building prints a `dev-web` Service; applying sends it to the selected cluster and can change live resources.

   **Command:** `kubectl diff -k overlays/dev` → **Expected output:** `the proposed change to app-settings, without writing the overlay to the cluster`

   **Key terms:** [Kustomize](#term-kustomize), [Base and overlay](#term-base-and-overlay), [Apply](#term-apply)
9. Why may a large operator be unnecessary for a simple stateless web service?

   **Answer:** A Deployment can maintain replicas and roll out updates, and a Service can give them a stable endpoint. If that is all the web app needs, an operator adds another component to run, update, and grant permissions to without solving an additional problem.

   **Study note:** A simple stateless app does not rely on one Pod's local data. A Deployment can replace its Pods and a Service can route requests without adding an operator.

   **Simple example:** A static web server that only needs replacement Pods and a steady replica count can use a Deployment and Service without a custom operator.

   **Command:** `kubectl -n week16 get deployment reconcile-demo` → **Expected output:** `READY 2/2 can be maintained by built-in controllers`

   **Key terms:** [Operator](#term-operator), [Stateless application](#term-stateless-application), [Service](#term-service)
10. Why might an operator be useful for a database with backups and failover workflows?

    **Answer:** A database operator can coordinate steps that Kubernetes cannot infer from a replica count, such as taking a consistent backup or selecting a new primary during failover. Check which workflows it actually supports and test recovery; automation is not evidence that a backup can be restored.

    **Study note:** Failover means switching to a healthy instance. A database operator can coordinate promotion and recovery steps that a generic replica counter cannot infer.

    **Simple example:** A database operator can coordinate a backup schedule and promote a healthy standby, which a plain Deployment does not know how to do.

    **Command:** `kubectl -n week16 get jobs` → **Expected output:** `backup-demo and its completion count if a hypothetical database operator schedules it`

    **Key terms:** [Operator](#term-operator), [Failover](#term-failover)
11. What should you check when either tool creates cluster-scoped resources?

    **Answer:** First identify the cluster-scoped resources in the output and who owns them. For example, a CRD might already be shared by applications in other namespaces. Confirm permissions, compatibility, and uninstall behavior before applying something that can affect those users or their data.

    **Study note:** A cluster-scoped resource can have users in other namespaces. Check its ownership and whether changing or uninstalling it affects those users.

    **Simple example:** A ClusterRole called `web-reader` is shared at cluster scope; check who owns it and whether another install already uses that name.

    **Command:** `kubectl get clusterrole web-reader -o yaml` → **Expected output:** `check ownership labels and annotations on this hypothetical cluster-scoped resource`

    **Key terms:** [Cluster scope](#term-cluster-scope), [Cluster](#term-cluster)
12. How can a delivery workflow combine Helm and Kustomize without confusing resource ownership?

    **Answer:** One option is to have Helm manage vendor releases and use Kustomize for separate environment-owned resources. If the pipeline transforms Helm output, review the final manifests and document which tool applies and owns them; applying rendered YAML does not create a Helm release.

    **Study note:** Give each resource a clear owner, or one tool may undo the other's settings. For example, let Helm own a vendor Deployment and Kustomize own a separate lab ConfigMap.

    **Simple example:** Use Helm to own the app Deployment and Kustomize to own a separate namespace-specific ConfigMap; do not have both apply the same Deployment.

    **Command:** `helm get manifest hello-demo -n week16` → **Expected output:** `check that the separately managed ConfigMap is not part of the Helm release`

    **Key terms:** [Helm](#term-helm), [Kustomize](#term-kustomize), [Resource ownership](#term-resource-ownership)
13. What release history does Helm track that Kustomize does not?

    **Answer:** Helm records installed release revisions and their status. Kustomize can rebuild an earlier configuration from version control, but does not tell you which commit was applied to a cluster. Keep that deployment record separately.

    **Study note:** The source history of an overlay shows which files changed. Helm release history instead records versions of a specific installed release and its recorded status.

    **Simple example:** Helm can show revision 1 with the original settings and revision 2 with updated settings; a Kustomize build only shows the overlay as it exists now.

    **Command:** `helm get values hello-demo -n week16 --revision 2` → **Expected output:** `replicaCount: 2 for a revision upgraded with that override`

    **Key terms:** [Helm](#term-helm), [Release](#term-release), [Revision and history](#term-revision-and-history), [Kustomize](#term-kustomize)
14. What is a warning sign when choosing between chart versions or operator versions?

    **Answer:** Be cautious when you cannot tell what version will be installed, which Kubernetes versions it supports, or how its schema changes. For example, if a new operator drops an API version used by stored custom resources, review the migration path before upgrading.

    **Study note:** Look beyond the version number: check supported Kubernetes versions, schema changes, and how existing custom resources or storage will be handled when upgrading.

    **Simple example:** If a chart release lists support for a newer Kubernetes version than your lab runs, verify compatibility before installing that release.

    **Command:** `helm show chart REPOSITORY/CHART --version 0.2.1` → **Expected output:** `kubeVersion: ">=1.30.0" if the chart declares that requirement`

    **Key terms:** [Chart](#term-chart), [Chart version](#term-chart-version), [Operator](#term-operator)
15. How should operational requirements guide your choice of deployment tool?

    **Answer:** Start with what you need to operate: a packaged release suggests Helm, environment-specific patches suggest Kustomize, and continuous application-specific actions suggest an operator. Weigh the permissions, maintenance, recovery, and support each choice adds.

    **Study note:** Choose the tool for the kind of work: packaging, environment differences, or ongoing app operations. Then consider the permissions and maintenance that choice adds.

    **Simple example:** Pick Kustomize for a dev-only replica patch, Helm for packaged installs with history, and an operator when ongoing database operations need automation.

    **Command:** `kubectl -n week16 get deployment,svc` → **Expected output:** `a stateless web app can use built-in resources without an operator`

    **Key terms:** [Deployment](#term-deployment)

### Day 7 — Review and Safe Cleanup

1. What is the difference between uninstalling a Helm release and deleting a CRD?

   **Answer:** A Helm release uninstall removes resources tracked by that release; deleting a CRD removes a cluster-wide API type and can delete all its custom resources.

   **Study note:** Uninstall targets one release and the objects it manages. A CRD deletion removes a cluster-wide type and can remove instances belonging to other releases or teams.

   **Simple example:** Uninstalling `hello-demo` targets one release. Deleting the Gadget CRD can remove Gadget instances belonging to several releases or teams.

   **Command:** `helm uninstall hello-demo -n week16 --dry-run` → **Expected output:** `previews the named release, not a cluster-wide CRD deletion`

   **Key terms:** [Helm](#term-helm), [Release](#term-release), [Uninstall](#term-uninstall), [CRD](#term-crd)
2. What should you check before running `helm uninstall`?

   **Answer:** Confirm context, namespace, release name, ownership, retained data, hooks, and whether shared or cluster-scoped resources are involved.

   **Study note:** Check the exact cluster, namespace, and release name. Then inspect hooks and retained data to understand what may happen when that release is removed.

   **Simple example:** List releases in `week16` and confirm the current context and release name before removing a release with a common name such as `web`.

   **Command:** `helm list -n week16` → **Expected output:** `verify hello-demo is the intended release before uninstalling`

   **Key terms:** [Helm](#term-helm), [Uninstall](#term-uninstall), [Running](#term-running)
3. Why might a chart leave some resources behind after uninstall?

   **Answer:** Helm does not automatically clean up everything related to a release. Hook Jobs have their own cleanup policy, and a chart can mark a resource to keep. A CRD installed from a chart's `crds/` directory is not removed by Helm uninstall. Identify each leftover before treating it as disposable.

   **Study note:** A hook Job, retained object, or CRD can still exist after uninstall. Use its name and ownership information to see why it remains before removing it separately.

   **Simple example:** A chart can leave a PVC behind to preserve data, or leave a hook Job behind according to its cleanup policy.

   **Command:** `kubectl -n week16 get pvc` → **Expected output:** `a kept claim can still appear after its release is removed`

   **Key terms:** [Chart](#term-chart), [Uninstall](#term-uninstall)
4. Why is deleting a CRD not ordinary namespaced cleanup?

   **Answer:** A CRD is the definition for the whole cluster, even if its instances are namespaced. Deleting one `Gadget` in `week16` targets one object; deleting the Gadget CRD removes the API type and deletes its instances across namespaces.

   **Study note:** A namespaced Gadget belongs to one namespace, but the CRD is the type for all namespaces. Removing that type is not local cleanup.

   **Simple example:** Deleting a Gadget in `week16` does not delete a Gadget in `qa`; deleting their CRD can remove both.

   **Command:** `kubectl get gadgets -A` → **Expected output:** `NAMESPACE distinguishes any week16 and qa instances under the same CRD`

   **Key terms:** [CRD](#term-crd), [Namespace](#term-namespace)
5. What does `kubectl delete -k overlays/dev` target?

   **Answer:** It rebuilds the overlay as it exists now and deletes the objects named by the output. It does not look up a saved install inventory. If you changed the overlay's prefix or namespace since applying it, the delete command may target different objects from those you originally created.

   **Study note:** Think of `-k overlays/dev` as "read the instructions in this folder now," not "remember what I installed from this folder." Suppose the overlay starts with a ConfigMap named `settings`:

   **Simple example:**

   **Command:** `kubectl kustomize overlays/dev` → **Expected output:** `metadata.name: test-settings after the test- prefix change; render only, no deletion`

   | What you run | Prefix in the overlay | ConfigMap name Kubernetes sees |
   | --- | --- | --- |
   | `kubectl apply -k overlays/dev` | `dev-` | `dev-settings` |
   | `kubectl delete -k overlays/dev` after editing the prefix | `test-` | `test-settings` |

   The delete command looks for `test-settings`. If it exists in the target namespace, the command can delete it. If it does not exist, kubectl reports that it was not found. Either way, the command does not target the original `dev-settings`.

   Namespaces work the same way: `dev-settings` in namespace `dev` is a different object from `dev-settings` in namespace `test`.

   To preview the current output without changing the cluster, run `kubectl kustomize overlays/dev`. Compare the rendered **kind, name, and namespace** with the objects you intend to remove. If the output does not specify a namespace for a namespaced object, also check the namespace kubectl will use.

   **Key terms:** [Base and overlay](#term-base-and-overlay), [kubectl](#term-kubectl), [Kustomize directory flag](#term-kustomize-directory-flag)
6. Why should you verify the kubectl context before deleting a namespace?

   **Answer:** To avoid deleting resources from another cluster, especially when context names look similar.

   **Study note:** A context selects the cluster and credentials kubectl uses. The same namespace name can exist in a lab and a real cluster, so confirm both identifiers.

   **Simple example:** Both a practice cluster and a shared cluster might have `week16`; the same delete command targets whichever context is active.

   **Command:** `kubectl config current-context` → **Expected output:** `kind-week16 before any namespace cleanup`

   **Key terms:** [Namespace](#term-namespace), [Context](#term-context), [kubectl](#term-kubectl)
7. How can you identify which resources belong to your lab namespace?

   **Answer:** List namespaced resources and inspect labels, owners, and namespace before deleting. Prefer deleting the dedicated practice namespace when its contents are known and disposable.

   **Study note:** Compare the saved manifests with live names, labels, and owners. Inspect the namespace contents rather than assuming every object in it is from the exercise.

   **Simple example:** If the lab notes say you created `reconcile-demo`, compare that name and namespace with the live Deployment and its owned Pods before cleanup.

   **Command:** `kubectl -n week16 get deployment,pods -l app=reconcile-demo` → **Expected output:** `list only the lab Deployment and Pods carrying that label`

   **Key terms:** [Namespace](#term-namespace)
8. Why should snapshots or application data be preserved until you explicitly approve their removal?

   **Answer:** A snapshot may be the only recovery point left once a workload is gone. Before deleting it, check what data it preserves, whether retention rules apply, and whether another tested recovery copy exists. Do not equate deleting a Deployment with deciding to delete its data.

   **Study note:** A snapshot is a point-in-time storage copy. It may be the only way to recover the data even after the workload no longer needs to run.

   **Simple example:** You can remove an app's Deployment while retaining its database snapshot, so a mistaken cleanup does not also eliminate the recovery copy.

   **Command:** `kubectl -n week16 get pvc` → **Expected output:** `app-data Bound in a hypothetical app; investigate retention before removing it`

   **Key terms:** [Snapshot](#term-snapshot)
9. What should you do if an object remains Terminating after cleanup?

   **Answer:** Start with `kubectl get RESOURCE NAME -n NAMESPACE -o yaml`. A `metadata.deletionTimestamp` means deletion was requested; entries under `metadata.finalizers` show which cleanup is still blocking completion. Check Events (diagnostic messages) and the logs of the controller responsible for the remaining entry. For example, restoring an unavailable operator can let it finish cleaning up an external backup. Do not clear the entry just to make the object disappear: clearing it does not do the cleanup.

   **Study note:** Read the deletion timestamp and remaining finalizers in the object's YAML. Use the owning controller's logs to learn which cleanup is unfinished.

   **Simple example:** If a Gadget is stuck with a cleanup finalizer, inspect the finalizer and operator status before changing anything; the operator may still need to finish cleanup.

   **Command:** `kubectl -n week16 get gadget sample -o yaml` → **Expected output:** `inspect metadata.deletionTimestamp and finalizers rather than removing them blindly`

   **Key terms:** [Terminating](#term-terminating)
10. Why should you avoid deleting an operator's CRD while custom resources still matter?

    **Answer:** Deleting the CRD can erase or orphan data and removes the API needed to inspect those custom resources.

    **Study note:** An operator's custom resources contain its application requests and reported state. Removing the definition can erase those records and remove the API used to inspect them.

    **Simple example:** If a database object still contains the settings needed to restore service, keep its CRD installed while you finish the backup and migration.

    **Command:** `kubectl get gadgets -A` → **Expected output:** `review remaining instances before deciding whether the type can be retired`

    **Key terms:** [CRD](#term-crd), [Custom resource](#term-custom-resource), [Operator](#term-operator)
11. What is a safe way to check Helm releases in the practice namespace?

    **Answer:** Confirm the cluster context, then run `helm list -n week16` to identify releases in the practice namespace. Match the exact release name to your lab before running an uninstall. `Gadget` is a custom resource kind used in the Week 16 lab. To list `Gadget` objects, run `kubectl -n week16 get gadgets`, not `helm list`.

    **Study note:** `helm list -n week16` lists releases, not chart packages. Match the release name you originally installed before choosing an uninstall target.

    **Simple example:** After checking that the context is the lab, `helm list -n week16` shows the releases Helm knows about there without removing anything.

    **Command:** `helm list -n week16` → **Expected output:** `NAME, REVISION, STATUS, CHART and APP VERSION for releases in week16`

    **Key terms:** [Helm](#term-helm), [Release](#term-release), [Namespace](#term-namespace)
12. What does `kubectl get crd` show, and why inspect it before cleanup?

    **Answer:** Use it to identify cluster-wide definitions you could accidentally affect during cleanup. A listing of `gadgets.demo.example.com` tells you that the type exists, not who owns it or whether other namespaces contain Gadgets. Establish those separately before considering removal.

    **Study note:** The CRD list describes the types registered to the cluster. It does not tell you which namespaces have instances or who owns them; check that separately.

    **Simple example:** If the CRD list shows `gadgets.demo.example.com`, investigate its instances and ownership before treating it as disposable.

    **Command:** `kubectl get crd` → **Expected output:** `shows registered definitions, not a list of all their instances`

    **Key terms:** [CRD](#term-crd), [kubectl](#term-kubectl)
13. If the lab uses only a Deployment, Service, and ConfigMap in a disposable namespace, what is usually the scoped cleanup target?

    **Answer:** Delete only the dedicated practice namespace after confirming its exact name and contents.

    **Study note:** A Deployment runs Pods, a Service gives them a stable address, and a ConfigMap stores settings. Verify these are disposable before removing the dedicated practice namespace.

    **Simple example:** If `week16` is dedicated to the lab and contains nothing else you need, cleanup can be scoped to that namespace rather than every namespace.

    **Command:** `kubectl -n week16 get deployment,service,configmap` → **Expected output:** `inspect precisely the types used by this lab before cleanup`

    **Key terms:** [ConfigMap](#term-configmap), [Deployment](#term-deployment), [Namespace](#term-namespace), [Service](#term-service)
14. Why is `kubectl delete all --all -A` an unsafe cleanup shortcut?

    **Answer:** `--all` selects all objects of the requested types, and `-A` extends the operation across namespaces. This can remove unrelated workloads, including system components, while still missing resources outside kubectl's `all` category. Use a verified lab namespace or exact resource names instead.

    **Study note:** `-A` means across namespaces and `--all` selects every object of the requested types. The `all` category is not every type, so the command is both overly broad and incomplete.

    **Simple example:** `-A` broadens scope to all namespaces, so a broad delete can hit both your test web app and unrelated workloads; `all` is not an inventory of every resource kind.

    **Command:** `kubectl get all -A` → **Expected output:** `can show both test and shared workloads and does not list every Kubernetes resource kind`

    **Key terms:** [kubectl](#term-kubectl), [Namespace flags and resource category](#term-namespace-flags-and-resource-category)
15. What evidence should you record before declaring Week 16 complete?

    **Answer:** Keep enough evidence to repeat the work: the rendered output you reviewed, proof the app or controller behaved as expected, and a final check showing only your practice resources were removed. Record surprises or unresolved issues and redact credentials and private keys before sharing.

    **Study note:** Save enough evidence to repeat the result: what you rendered, how you checked the app, and how you confirmed cleanup. Redact credentials before sharing.

    **Simple example:** Save the preview that shows the correct objects, a successful app response, and a post-cleanup listing showing the practice objects are gone.

    **Command:** `kubectl -n week16 get deployment reconcile-demo` → **Expected output:** `NotFound after removing that practice Deployment`

## Glossary

<a id="term-api-discovery"></a>

**API discovery:** The list of object types a cluster advertises, including whether each type belongs to a namespace.

<a id="term-api-server"></a>

**API server:** The Kubernetes component that accepts, validates, and serves requests to read or change objects.

<a id="term-api-type"></a>

**API type:** A category of object that the API server understands, such as Deployment or the lab's Gadget.

<a id="term-api-version"></a>

**API version:** A version identifies the shape of an API object. A cluster can accept multiple shapes while storing the object in one designated version.

<a id="term-application-version"></a>

**Application version:** The version of the software the chart is intended to deploy, not the version of the chart itself.

<a id="term-apply"></a>

**Apply:** Submitting declarative settings to the API server. Successful application does not mean the workload has finished starting.

<a id="term-base-and-overlay"></a>

**Base and overlay:** The base holds shared resource definitions. An overlay references the base and adds differences for a particular environment.

<a id="term-chart"></a>

**Chart:** A reusable Helm package containing templates, default settings, and information about the package.

<a id="term-chart-template"></a>

**Chart template:** A file with placeholders and logic that Helm fills in to produce a Kubernetes manifest.

<a id="term-chart-version"></a>

**Chart version:** The version of the packaging. It can change independently of the software inside it.

<a id="term-cluster"></a>

**Cluster:** A Kubernetes environment made up of the machines that run workloads and the components that control them.

<a id="term-cluster-scope"></a>

**Cluster scope:** The object belongs to the whole cluster, not one namespace. Different teams and workloads may share it.

<a id="term-configmap"></a>

**ConfigMap:** A Kubernetes object for non-secret application settings, which a Pod can read as environment variables or files.

<a id="term-container-image"></a>

**Container image:** A packaged filesystem and startup defaults used to create a container. Downloading it is called pulling it.

<a id="term-context"></a>

**Context:** A saved kubectl target that selects the cluster, credentials, and optionally a default namespace.

<a id="term-controller"></a>

**Controller:** A program that watches Kubernetes objects and acts to make the observed state match the desired state.

<a id="term-conversion-webhook"></a>

**Conversion webhook:** A service the API server can call to translate a custom object between versions of its API without changing what it represents.

<a id="term-crd"></a>

**CRD:** A CustomResourceDefinition registers a new object type with Kubernetes, including its fields and scope. It does not run code for that type.

<a id="term-custom-resource"></a>

**Custom resource:** An individual object of a type added to Kubernetes, such as one named Gadget created after its type is registered.

<a id="term-dependencies-and-version-constraints"></a>

**Dependencies and version constraints:** Dependencies are other charts a chart includes. Version constraints specify which versions of those charts are compatible.

<a id="term-deployment"></a>

**Deployment:** A Kubernetes object that declares how to run and update interchangeable copies of an application.

<a id="term-desired-and-actual-state"></a>

**Desired and actual state:** Desired state is what was requested, such as three replicas. Actual state is what exists now, such as two running Pods.

<a id="term-failover"></a>

**Failover:** Switching service to a healthy replacement when the active instance fails, such as promoting a database replica.

<a id="term-finalizer"></a>

**Finalizer:** An entry in an object's metadata that tells the API server to wait for cleanup before finishing deletion. A controller performs the cleanup; the entry is not executable code.

<a id="term-hash-suffix"></a>

**Hash suffix:** A short name ending derived from content. When the content changes, a new suffix can give a generated ConfigMap a new name.

<a id="term-helm"></a>

**Helm:** A package manager that installs and tracks applications on Kubernetes.

<a id="term-helm-hook"></a>

**Helm hook:** A chart resource marked to run at a lifecycle step, such as a Job that checks a dependency before Helm upgrades a release.

<a id="term-idempotent"></a>

**Idempotent:** Safe to repeat without duplicating the effect, such as noticing a backup Job already exists instead of starting it twice.

<a id="term-kubectl"></a>

**kubectl:** The command-line client that reads or changes Kubernetes objects through the API server.

<a id="term-kustomize"></a>

**Kustomize:** A tool that builds Kubernetes YAML from shared files plus targeted changes, without requiring template placeholders.

<a id="term-kustomize-directory-flag"></a>

**Kustomize directory flag:** The `-k` flag tells kubectl to build objects from a Kustomize directory and then apply or delete those objects.

<a id="term-labels"></a>

**Labels:** Key-value tags on objects, such as `app=web`. Tools and controllers use them to identify related objects.

<a id="term-lint"></a>

**Lint:** A preflight check for common chart problems. It does not deploy the application or test it in a cluster.

<a id="term-manifest"></a>

**Manifest:** A declaration of what Kubernetes should create or configure, usually written in YAML.

<a id="term-namespace"></a>

**Namespace:** A named grouping inside one cluster. Many objects have names that only need to be unique within their namespace.

<a id="term-namespace-flags-and-resource-category"></a>

**Namespace flags and resource category:** `-A` spans all namespaces; `--all` selects all objects of the requested types. The `all` category does not include every Kubernetes resource type.

<a id="term-operator"></a>

**Operator:** A controller or collection of controllers that automates application-specific work, such as backups. It usually runs in its own Pod.

<a id="term-patch"></a>

**Patch:** A targeted change to selected resource fields, not a copy of the entire manifest.

<a id="term-rbac"></a>

**RBAC:** Role-based access control decides which user or program can perform which Kubernetes API actions.

<a id="term-reconciliation"></a>

**Reconciliation:** The repeated process of comparing what should exist with what actually exists and taking the next necessary action.

<a id="term-release"></a>

**Release:** One named installation of a Helm chart in a namespace, with its own revision history.

<a id="term-rendering"></a>

**Rendering:** Producing the final YAML from input files and settings. Inspecting that output does not apply it to the cluster.

<a id="term-replica"></a>

**Replica:** One copy of a workload, typically represented by one Pod. The replica count is the number of copies Kubernetes should maintain.

<a id="term-resource-ownership"></a>

**Resource ownership:** Which controller or tool manages an object. Change the owning configuration when a controller would otherwise recreate the same problem.

<a id="term-revision-and-history"></a>

**Revision and history:** A revision is a recorded version of one installed release. History lists those revisions so you can see what changed and identify an earlier version to restore.

<a id="term-role-clusterrole-and-binding"></a>

**Role, ClusterRole, and binding:** A Role defines permissions in a namespace. A ClusterRole defines reusable permissions. A binding grants those permissions to named identities at the binding's scope.

<a id="term-rollback"></a>

**Rollback:** Restoring an earlier release configuration as a new revision. It does not automatically restore data or undo external side effects.

<a id="term-running"></a>

**Running:** A Pod phase indicating it is assigned and its containers have been created, with at least one running or starting or restarting. It does not guarantee readiness.

<a id="term-schema"></a>

**Schema:** The rules for an object's fields, including which fields are required and what types of values they accept.

<a id="term-service"></a>

**Service:** A Kubernetes object that gives clients a stable way to reach an application even when its backend Pods change.

<a id="term-snapshot"></a>

**Snapshot:** A point-in-time copy of storage that may help recover earlier data. Deleting the workload does not establish whether the copy is still needed.

<a id="term-spec"></a>

**Spec:** The part of an object where a user declares the desired settings or state.

<a id="term-stateless-application"></a>

**Stateless application:** An app that does not depend on durable data inside any one running copy. A replacement can serve new requests without recovering that copy's local state.

<a id="term-status"></a>

**Status:** The part of an object that typically reports observed state or progress, often written by a controller rather than by the user.

<a id="term-terminating"></a>

**Terminating:** A display state indicating deletion has been requested but the object has not yet been removed. A remaining finalizer is one possible reason.

<a id="term-transformer"></a>

**Transformer:** A Kustomize step that updates fields across the generated resources, such as their namespace.

<a id="term-uninstall"></a>

**Uninstall:** Removing a named release and the resources Helm manages for it, subject to retention rules and other exceptions.

<a id="term-values"></a>

**Values:** Settings supplied to chart templates. A values file stores overrides in YAML so they can be reused.

<a id="term-version-pinning"></a>

**Version pinning:** Choosing an exact version so a later install does not silently use a newer package.

<a id="term-yaml"></a>

**YAML:** A readable data format that uses indentation to express structure. Kubernetes manifests use it to specify fields and values.
