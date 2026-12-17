# Kubernetes Security Study Guide — Week 3

**Audience:** Kubernetes beginner  
**Time:** 60 minutes a day for 7 days  
**Long-term goal:** CKA → CKS  
**Week 3 goal:** Understand container images, container lifecycle, storage, and networking by running and inspecting Docker containers.  
**Prepared:** October 19, 2026

## How this fits your schedule

Month 1 of your study plan builds the Linux, container, and Kubernetes foundation. Week 1 introduced running a container; this guide expands that practice to images, container state, volumes, and networking. Docker is used as a convenient lab tool. Kubernetes nodes are not necessarily running Docker Engine; Kubernetes uses a CRI-compatible runtime such as containerd or CRI-O.

You do not need a Kubernetes cluster this week. Use a Linux terminal in WSL2 or a Linux VM with Docker available. Docker Desktop can provide the Docker engine for WSL2.

| Day | Topic | Evidence of completion |
|---|---|---|
| 1 | Images, tags, layers, and digests | Inspect a local image and distinguish its tag from its image ID |
| 2 | Container lifecycle and isolation | Create, inspect, stop, restart, and remove a named practice container |
| 3 | Container processes, logs, and configuration | Inspect a container’s process, logs, environment, and published ports |
| 4 | Bind mounts and named volumes | Demonstrate which data persists when a container is removed |
| 5 | Container networking and published ports | Explain container-to-host port mapping and test it locally |
| 6 | Build a small image and review safer defaults | Build and run a local image with a non-root process |
| 7 | Review and practical challenge | Rebuild and run a containerized web page, then clean up only lab resources |

## Before you begin

### Confirm Docker is available

Run these commands in your Linux terminal:

```bash
docker version
docker info
```

`docker version` should show both client and server sections. If it cannot connect to the daemon, start Docker Desktop or check the Docker Engine setup for your Linux environment. Do not change Docker socket permissions to bypass an access error; access to the Docker daemon can grant broad control over the host.

If the `docker` command is missing or the daemon is unavailable, use the official installation instructions for your environment rather than running an unverified installation script:

- [Docker Desktop on Windows](https://docs.docker.com/desktop/setup/install/windows-install/)
- [Docker Engine on Ubuntu](https://docs.docker.com/engine/install/ubuntu/)
- [Docker Engine on Debian](https://docs.docker.com/engine/install/debian/)

### Prepare your workspace

```bash
mkdir -p ~/k8s-study/week03
cd ~/k8s-study/week03
```

The labs use Docker Hub images and need registry access the first time an image is downloaded. A proxy or organization policy may affect access. Use only the specifically named practice containers and volumes in this guide; do not run broad cleanup commands such as `docker system prune`.

### Daily rhythm

- **10 minutes:** Recall yesterday’s topic without notes.
- **15 minutes:** Read today’s explanation.
- **30 minutes:** Run the lab and record what you observe.
- **5 minutes:** Answer the check-yourself questions.

---

## Day 1 — Container images, tags, layers, and digests

### Learning objectives

- Explain the difference between an image and a container.
- Inspect image metadata and history.
- Understand why a mutable tag is not the same as an immutable digest.

### Lesson

A **container image** is a packaged filesystem and metadata used to create containers. Images are built from layers, which can be shared by multiple images. A **container** is a created runtime instance with its own state and configuration.

An image reference commonly looks like `nginx:stable-alpine`:

- `nginx` is the repository name.
- `stable-alpine` is the tag.
- If no tag is specified, Docker generally assumes `latest`.

A tag is a convenient name, but it can be moved to point to a different image over time. A digest identifies image content by a content-derived value and is suitable when an exact image reference is needed. This week, use tags for learning; later security work will cover image verification and supply-chain practices. A tag name alone is not proof that an image is secure.

### Lab — pull and inspect an image

```bash
docker pull nginx:stable-alpine
docker image ls nginx
docker image inspect nginx:stable-alpine
docker image history nginx:stable-alpine
```

Observe the repository, tag, image ID, size, and layer history. Some output is large; inspect the fields that answer a question rather than trying to memorize the full JSON.

To display the content digest recorded locally, use:

```bash
docker image inspect --format '{{json .RepoDigests}}' nginx:stable-alpine
```

The exact digest depends on the image version and platform. An empty value can occur if the local image was built locally or its repository digest was not recorded.

### Check yourself

1. Does an image itself run as a process?
2. Why can the same tag refer to different image content at different times?
3. What information does an image digest provide that a convenient tag does not?

**Done when:** You can point out a tag, image ID, and any available repository digest in the inspection output.

---

## Day 2 — Container lifecycle and state

### Lesson

`docker run` creates and starts a container from an image. The container has a writable layer for runtime changes, separate from the image’s read-only layers. Stopping a container stops its main process but does not remove the container. Removing a container does not remove the image.

Containers are isolated using operating-system features, but they are not virtual machines: they share the host kernel. Treat container access and configuration as security-relevant, especially when granting access to privileged devices, host paths, or the Docker daemon.

### Lab — create, inspect, stop, restart, and remove

Confirm that port 8082 is available, then run:

```bash
docker run -d --name week3-lifecycle -p 127.0.0.1:8082:80 nginx:stable-alpine
docker ps --filter name=week3-lifecycle
docker inspect --format '{{.State.Status}}' week3-lifecycle
curl --max-time 3 http://127.0.0.1:8082/
```

The mapping publishes host loopback port 8082 to container port 80. It makes the web server reachable at `http://127.0.0.1:8082` from the same machine, if no other configuration blocks it.

Stop, inspect, and restart the same container:

```bash
docker stop week3-lifecycle
docker ps --filter name=week3-lifecycle
docker ps -a --filter name=week3-lifecycle
docker inspect --format '{{.State.Status}}' week3-lifecycle
docker start week3-lifecycle
curl --max-time 3 http://127.0.0.1:8082/
```

While stopped, the container should be absent from `docker ps` but present in `docker ps -a`. Remove only this named practice container:

```bash
docker stop week3-lifecycle
docker rm week3-lifecycle
docker ps -a --filter name=week3-lifecycle
docker image ls nginx
```

The container should be gone; the image should still be present.

### Check yourself

1. What is the difference between stopping and removing a container?
2. Does removing the container also remove the image?
3. What does `-p 127.0.0.1:8082:80` map?

**Done when:** You can explain the container’s running and stopped states, and verify that its image remains after container removal.

---

## Day 3 — Container processes, logs, and configuration

### Lesson

A container typically runs a main process. When that process exits, the container stops. Docker can show the container’s configured command, environment, state, and logs. Logs commonly contain the main process’s standard output and standard error; they are not necessarily a complete application audit trail.

`docker exec` starts an additional process inside a running container. It is useful for inspection, but it should not replace inspecting logs and configuration. Avoid putting passwords or other secrets directly into command lines or environment variables in real deployments; command history and inspection output can expose them.

### Lab — inspect a running web container

```bash
docker run -d --name week3-inspect -p 127.0.0.1:8084:80 nginx:stable-alpine
curl --max-time 3 http://127.0.0.1:8084/
docker ps --filter name=week3-inspect
docker logs --tail 20 week3-inspect
docker top week3-inspect
docker port week3-inspect
docker inspect --format '{{.State.Status}} {{.Config.Image}}' week3-inspect
```

NGINX may write its access log in a way that sends it to the container’s standard output, but exact output depends on the image and request timing. Make the HTTP request before checking logs.

Start a simple command inside the running container:

```bash
docker exec week3-inspect nginx -v
```

This runs `nginx -v` inside the existing container and prints the installed NGINX version. It does not replace the container’s main process.

Clean up the named lab container:

```bash
docker stop week3-inspect
docker rm week3-inspect
```

### Check yourself

1. Which command displays a container’s logs?
2. What is the difference between `docker exec` and starting a new container?
3. Why should secrets not be casually placed in environment variables?

**Done when:** You can use container status, logs, process, port, and configuration inspection to describe what a running container is doing.

---

## Day 4 — Bind mounts and named volumes

### Lesson

Container writable-layer changes generally belong to that container and are lost when it is removed. To keep data independently of a container, mount storage:

- A **bind mount** maps a specific host path into a container. It is useful for local development and sharing files, but the container can access that host path.
- A **named volume** is managed by Docker and can be mounted into different containers. It is commonly used for container data that should outlive a container.

Mounting a host path into a container grants access to that path. Use only a dedicated practice directory, and mount it read-only when the container only needs to read it.

### Lab A — serve a read-only bind-mounted page

Create a page in the dedicated workspace:

```bash
mkdir -p ~/k8s-study/week03/site
cd ~/k8s-study/week03
printf 'Served from a bind mount\n' > site/index.html
```

Start NGINX with that directory mounted read-only:

```bash
docker run -d --name week3-bind -p 127.0.0.1:8085:80 --mount type=bind,source="$PWD/site",target=/usr/share/nginx/html,readonly nginx:stable-alpine
curl --max-time 3 http://127.0.0.1:8085/
```

The response should contain `Served from a bind mount`. The host file remains in `~/k8s-study/week03/site` when the container is removed.

Remove the lab container:

```bash
docker stop week3-bind
docker rm week3-bind
```

### Lab B — keep a file in a named volume

Create a dedicated named volume:

```bash
docker volume create week3-data
docker run -d --name week3-volume-a --mount source=week3-data,target=/usr/share/nginx/html nginx:stable-alpine
```

Write a practice file into that mounted volume from inside the container:

```bash
docker exec week3-volume-a sh -c 'printf "Persisted in a named volume\n" > /usr/share/nginx/html/week3.txt'
docker stop week3-volume-a
docker rm week3-volume-a
```

Mount the same volume in a new container and verify the file:

```bash
docker run -d --name week3-volume-b -p 127.0.0.1:8086:80 --mount source=week3-data,target=/usr/share/nginx/html nginx:stable-alpine
curl --max-time 3 http://127.0.0.1:8086/week3.txt
```

It should return `Persisted in a named volume`. After verifying, stop and remove the lab container and the specific named volume created above:

```bash
docker stop week3-volume-b
docker rm week3-volume-b
docker volume rm week3-data
```

Only remove `week3-data` if you created it for this exercise and no longer need it. Volume removal deletes the data stored in that volume.

### Check yourself

1. What is one difference between a bind mount and a named volume?
2. Why does the read-only option help in Lab A?
3. What happened to the named-volume file when the first container was removed?

**Done when:** You can demonstrate that a named volume survives its container and explain why a mount grants access to data.

---

## Day 5 — Container networking and published ports

### Lesson

Containers use network interfaces and addresses provided by the container runtime. On a typical Docker bridge network, containers can communicate with one another on that network. Publishing a port maps a port on the Docker host to a port in a container.

In `127.0.0.1:8087:80`, the fields mean:

1. `127.0.0.1` — host bind address.
2. `8087` — host port.
3. `80` — container port.

Binding to `127.0.0.1` limits access to the host’s loopback interface; binding to all host interfaces may expose the service more broadly. Network reachability also depends on firewalls, routing, the runtime, and the host environment.

### Lab — inspect a published port

Start a named NGINX container:

```bash
docker run -d --name week3-network -p 127.0.0.1:8087:80 nginx:stable-alpine
docker port week3-network
docker inspect --format '{{json .NetworkSettings.Ports}}' week3-network
```

Test the host-side endpoint:

```bash
curl --max-time 3 http://127.0.0.1:8087/
```

The `curl` command connects to host loopback port 8087. Docker forwards traffic to port 80 in the container.

You can inspect Docker networks without changing them:

```bash
docker network ls
docker network inspect bridge
```

The default `bridge` network’s details vary by system. Do not assume the displayed subnet or gateway will match another computer. User-created bridge networks provide container-name-based DNS between attached containers; the default bridge has different name-resolution behavior.

Clean up:

```bash
docker stop week3-network
docker rm week3-network
```

### Check yourself

1. Which port does the host client connect to in the example?
2. Which port does NGINX listen on inside its container?
3. Why is `127.0.0.1:8087:80` usually a safer learning default than publishing on every host interface?

**Done when:** You can describe the host-to-container port mapping and verify it with `docker port` and `curl`.

---

## Day 6 — Build a small image and review safer defaults

### Lesson

A `Dockerfile` describes how to build an image. `docker build` executes its instructions and produces a local image. Keep the build context small and avoid copying credentials, private keys, or unrelated files into an image.

Running a process as a non-root user reduces its privileges inside the container. It does not remove all container risks or make an image automatically secure. For production, also consider image provenance, vulnerability management, filesystem permissions, capabilities, resource limits, and the runtime environment.

### Lab — build and run a non-root static web server

Create a dedicated build directory:

```bash
mkdir -p ~/k8s-study/week03/custom-web
cd ~/k8s-study/week03/custom-web
```

Create `index.html`:

```bash
printf 'Hello from my Week 3 image\n' > index.html
```

Create a file named `Dockerfile` with this content:

```dockerfile
FROM nginxinc/nginx-unprivileged:stable-alpine
COPY index.html /usr/share/nginx/html/index.html
```

Build the image:

```bash
docker build -t week3-custom-web:1.0 .
docker image inspect --format '{{.Config.User}}' week3-custom-web:1.0
```

The base image is designed to run NGINX without root privileges. The displayed user value may be represented as a numeric UID or username depending on image metadata. The Dockerfile inherits the base image’s non-root user.

Run and verify it:

```bash
docker run -d --name week3-custom-web -p 127.0.0.1:8088:8080 week3-custom-web:1.0
curl --max-time 3 http://127.0.0.1:8088/
docker inspect --format '{{.State.Status}} {{.Config.Image}}' week3-custom-web
```

The non-root NGINX image listens on container port 8080 by default, so the host port 8088 maps to container port 8080. The response should contain `Hello from my Week 3 image`.

Remove the lab container after verifying:

```bash
docker stop week3-custom-web
docker rm week3-custom-web
```

The built image and its build files remain. Keep the image for Day 7; do not remove images you did not create for this exercise.

### Check yourself

1. What does a Dockerfile describe?
2. Why run an application as a non-root user when possible?
3. Does using a non-root user alone prove the image is secure?

**Done when:** You can build a local image, run it, verify its response, and explain the non-root setting.

---

## Day 7 — Review and practical challenge

### Challenge — attempt without earlier command blocks

Use only your `~/k8s-study/week03` workspace and the image you built on Day 6:

1. Explain the difference between an image and a container.
2. Inspect the custom image and identify its tag and image ID.
3. Run a container with a host-loopback port mapping that does not conflict with another lab.
4. Use `docker ps`, `docker inspect`, and `docker logs` or `docker top` to investigate it.
5. Stop and restart the container; confirm that stopping does not remove it.
6. Create a dedicated host directory and serve a file through a read-only bind mount.
7. Explain how a named volume can retain data after a container is removed.
8. Describe the host address, host port, and container port in a port mapping.
9. Verify that the application runs with a non-root user, using image and container inspection.
10. Remove only the practice containers and named volume you created. Keep your workspace files and custom image for future learning.

### Readiness checklist

- [ ] I can distinguish an image from a container.
- [ ] I understand that tags can move and that a digest identifies specific image content.
- [ ] I can inspect image metadata and history.
- [ ] I can create, inspect, stop, restart, and remove a named container.
- [ ] I can inspect logs, processes, state, configuration, and published ports.
- [ ] I can explain the difference between a bind mount and a named volume.
- [ ] I can verify that a named volume persists after its container is removed.
- [ ] I can explain host bind address, host port, and container port.
- [ ] I know that access to Docker is security-sensitive and avoid broad permission changes.
- [ ] I can build and run a local image with a non-root process.

Repeat any lab that you cannot explain without relying on copied output.

---

## Reference answers

### Day 1

1. No. An image is a template; a container is a runtime instance created from it.
2. A tag is a human-readable pointer that can be updated to refer to new content.
3. A digest identifies the content by a specific immutable content reference rather than a mutable tag name.

### Day 2

1. Stopping ends the container’s running process but preserves the stopped container; removing deletes that container object.
2. No. The image remains unless removed separately.
3. It maps host loopback port 8082 to port 80 inside the container.

### Day 3

1. `docker logs` displays the container’s captured standard output and standard error.
2. `docker exec` starts an additional process in an existing running container; `docker run` creates and starts a new container.
3. Environment variables and command details can be exposed through inspection, process visibility, or logs; use an appropriate secret-management mechanism for real applications.

### Day 4

1. A bind mount refers to a specific host path; a named volume is managed by Docker.
2. It lets NGINX read the site content without allowing it to modify the host-mounted directory through that mount.
3. It remained in the Docker-managed volume and was visible after mounting the same volume into a new container.

### Day 5

1. The host client connects to `127.0.0.1:8087`.
2. NGINX listens on port 80 inside the container.
3. Loopback binding limits the service to the local host interface instead of exposing it on all host interfaces.

### Day 6

1. It describes steps and configuration used to build a container image.
2. It reduces the process’s privileges if the application is compromised or behaves unexpectedly.
3. No. It is one useful control, not a complete security assessment.

---

## Troubleshooting quick reference

| Symptom | What it may mean | Next check |
|---|---|---|
| Cannot connect to Docker daemon | Docker Desktop or Engine is stopped, or the selected context is wrong | Check Docker startup and `docker context ls`; do not loosen socket permissions |
| Image pull fails | Registry, DNS, internet, or proxy access may be unavailable | Record the exact error and check the approved network/proxy configuration |
| Container name already in use | A previous lab container still exists | Inspect with `docker ps -a --filter name=<lab-name>` and reuse or remove only your named lab container |
| `Address already in use` | Another process or container is using the host port | Select a different host port and update the URL consistently |
| Container exits immediately | Its main process failed or completed | Inspect `docker ps -a`, `docker logs <lab-name>`, and `docker inspect <lab-name>` |
| Bind mount path error | The source directory may not exist or may not be shared with Docker Desktop | Confirm the exact dedicated path and Docker Desktop file-sharing configuration |
| Page is unexpected | The path, mount target, image default, or published port may differ from expectations | Check the mount, `docker port`, and the requested URL |
| Named-volume data appears missing | The new container may not have mounted the same volume at the same target | Compare the volume name and mount target with `docker inspect` |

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

The lessons above are sufficient for the week. Use these references for clarification rather than reading every page in full.

- [Docker: What is an image?](https://docs.docker.com/get-started/docker-concepts/the-basics/what-is-an-image/) — image and layer concepts.
- [Docker: What is a container?](https://docs.docker.com/get-started/docker-concepts/the-basics/what-is-a-container/) — container lifecycle and runtime basics.
- [Docker: Storage](https://docs.docker.com/engine/storage/) — bind mounts and volumes.
- [Docker: Networking overview](https://docs.docker.com/engine/network/) — Docker networks and connectivity.
- [Docker: Port publishing](https://docs.docker.com/get-started/docker-concepts/running-containers/publishing-ports/) — host-to-container port mappings.
- [Dockerfile reference](https://docs.docker.com/reference/dockerfile/) — build instructions.
- [Kubernetes: Container runtimes](https://kubernetes.io/docs/setup/production-environment/container-runtimes/) — runtime and CRI context for Kubernetes.

**Next:** Continue Month 1 with YAML, Kubernetes architecture, `kubectl`, and local cluster setup.
