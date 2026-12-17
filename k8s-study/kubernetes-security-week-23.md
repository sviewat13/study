# Kubernetes Study Guide — Week 23: CKA Mock Exam and Recovery

**Audience:** Kubernetes administrator candidate · **Time:** 1 hour/day · **Plan:** Month 6, Week 3

## Goal

Take one timed mock exam, analyze misses, and convert each miss into a targeted repeat exercise.

| Day | Focus |
|---|---|
| 1 | Prepare a clean environment and task strategy |
| 2 | Timed mock session, part 1 |
| 3 | Timed mock session, part 2 |
| 4 | Score and classify misses |
| 5 | Repair the top two knowledge gaps |
| 6 | Repeat missed tasks from a clean state |
| 7 | Record readiness and next actions |

## Before the mock

Use a reputable mock/simulator or create tasks from the current CKA curriculum. Follow its documented time limit and environment. Do not use a live/shared cluster. Confirm documentation access rules for your intended exam; mock allowances may not match the real exam.

## Test strategy

- Read each task fully; identify context, namespace, object, and acceptance criteria.
- Mark tasks that are blocked and move on if the mock allows.
- Use concise commands and verify with `get`, `describe`, status, logs, or functional test.
- Avoid broad deletes and unreviewed command reuse.
- Reserve time to revisit incomplete tasks.

## Post-mock error analysis

Classify every miss:

- Knowledge gap (did not know the concept).
- Command gap (knew concept, not syntax).
- Context/namespace error.
- YAML/schema issue.
- Troubleshooting path was inefficient.
- Verification was missing.
- Time management.

For each miss, write a one-sentence root cause, a correct procedure, and a verification command. Do not only reread the answer; reproduce the task.

## Daily plan

Day 1: prepare task set and environment. Days 2–3: split the mock into timed sessions if you have one hour daily; keep one continuous exam-length session for later readiness practice. Day 4: score objectively. Days 5–6: retry weak tasks without looking at solutions. Day 7: decide whether you need another practice week before a second mock.

## Check yourself

1. Why distinguish concept errors from command errors?
2. What makes a mock result useful?
3. Should one high score override repeated failures in a core task?

**Answers:** They require different practice. A timed, reproducible attempt with recorded errors and verification. No; readiness should be consistent across required objectives.

## References

- [CKA certification and curriculum](https://training.linuxfoundation.org/certification/certified-kubernetes-administrator-cka/)
- [Official exam FAQ](https://docs.linuxfoundation.org/tc-docs/certification/faq-cka-ckad-cks)
