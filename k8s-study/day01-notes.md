# Day 01 Notes: Kubernetes Basics

1. **Your API needs three replicas. What desired state would you declare?**
   Declare a Deployment for the API with `spec.replicas: 3` and a Pod template describing the API container. Kubernetes works to maintain three matching Pod replicas.

2. **Which component chooses a node for a new Pod?**
   The kube-scheduler selects a suitable node for a Pod that has not yet been assigned to one, considering resource requirements and scheduling constraints.

3. **Which component runs on the node and helps keep that Pod running?**
   The kubelet is the node agent. It works with the container runtime to start and maintain the containers in Pods assigned to that node.

4. **If you delete a Pod managed by a Deployment, why might another appear?**
   Deleting a Pod does not change the Deployment's desired replica count. The ReplicaSet controller notices the shortfall and creates a replacement Pod to reconcile the actual state with the desired state. The replacement is a new Pod, not the deleted Pod coming back.

5. **Does an image become a different image every time you start a container?**
   No. An image is an immutable template that can be used to create multiple containers. Each container has its own runtime state and writable layer; starting or changing a container does not change the original image.