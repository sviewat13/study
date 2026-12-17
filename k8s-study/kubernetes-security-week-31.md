# Kubernetes Security Study Guide — Week 31: Minimal Images, Scanning, SBOMs, and Signatures

**Audience:** Kubernetes security learner · **Time:** 1 hour/day · **Plan:** Month 8, Week 3

## Goal

Understand image attack surface and provenance, and build a repeatable workflow for image scanning, software bills of materials, and signature verification.

| Day | Focus |
|---|---|
| 1 | Image layers, tags, and provenance |
| 2 | Minimal image tradeoffs |
| 3 | Vulnerability scanning |
| 4 | SBOM concepts |
| 5 | Image signature verification |
| 6 | Supply-chain policy |
| 7 | Review |

## Safety and setup

Use only images and registries you are authorized to inspect. Scanners and signing tools differ; follow the official documentation for the selected versions. Do not publish proprietary image metadata or credentials.

## Day 1 — Image identity

Tags are mutable names; digests identify content. Record registry/repository, tag, digest, build source, and build time. Prefer pinned digests for reproducibility where your update workflow supports them; maintain a process to refresh patched images.

## Day 2 — Image size and attack surface

Smaller production images can reduce packages and attack surface, but minimal does not automatically mean secure. Check supported updates, non-root operation, shell/debug needs, CA certificates, and reproducible build practices. Use multi-stage builds to avoid carrying build tools into runtime images.

## Day 3 — Scan responsibly

Use a trusted scanner against an authorized local image:

```bash
docker image ls
```

Install/run a scanner only using official instructions. Interpret severity, affected package, fixed version, exploitability, and whether the package is in the runtime path. A scanner finding is evidence to triage, not an automatic proof of exploitability; no findings is not proof of safety.

## Day 4 — SBOM

An SBOM lists components and versions in an artifact. Compare SBOM formats (such as SPDX and CycloneDX), generation time, image digest association, and how updates are tracked. An SBOM supports inventory and response; it does not certify the image.

## Day 5 — Signature and provenance

A signature verifies that an artifact was signed by a trusted identity and was not altered after signing, subject to trust policy. Verify image digest, signer identity, certificate/issuer, and policy. Follow the selected tool’s official verification guide; do not accept a signature merely because one exists.

## Day 6 — Release gate

Design a pipeline: build → test → scan → generate SBOM → sign → verify provenance and policy → deploy by immutable reference → monitor/update. Define exception ownership and expiry rather than silently ignoring findings.

## Day 7 — Review

Write a one-page artifact record containing digest, SBOM reference, scan results, signer identity, verification result, and remediation decision.

## Check yourself

1. Why is a tag weaker than a digest for identifying exact content?
2. Does an SBOM prove an image is safe?
3. What does signature verification establish?

**Answers:** Tags can move. No; it inventories components. It checks integrity and signer trust against policy.

## References

- [Kubernetes images](https://kubernetes.io/docs/concepts/containers/images/)
- [SPDX](https://spdx.dev/)
- [CycloneDX](https://cyclonedx.org/)
- [Sigstore documentation](https://docs.sigstore.dev/)
