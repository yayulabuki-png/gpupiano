# Documentation, research provenance, build numbering and announcement policy

**Applies to every future change and every build.** This policy is part of the engineering workflow, not optional release-note guidance.

## 1. Record everything that affects the engineering decision

Every investigation, implementation, experiment, correction, failed attempt, reverted approach, test, and build must be recorded in the repository. Never silently overwrite a previous conclusion. Correct an error with a dated correction entry that links to the original entry.

For each engineering change, record:

1. Problem statement
2. Evidence before the change
3. Research provenance (full citation, DOI/URL, exact finding used, assumptions)
4. Design decision
5. Implementation (files, symbols, before/after)
6. Verification (commands, metrics with units, pass/fail)
7. Outcome and remaining risks
8. User-facing result (build number, Actions URL, acceptance label)

Update the appropriate specialist document as well as the chronological log.

## 2. Research source register

[RESEARCH.md](RESEARCH.md) is the canonical bibliography. Each material source must carry enough detail to reproduce the research trail.

## 3. Mandatory build numbering

Every GitHub Actions build receives its immutable Actions run number as candidate build number.

- PR diagnostics: `candidate-build-<run_number>` with explicit **NOT APPROVED FOR LISTENING OR MUSICAL USE**
- Main-branch engineering builds: `build-<run_number>`
- Formal product versions: semantic `vMAJOR.MINOR.PATCH` only after all gates + user acceptance

Never reuse, renumber, or skip a run. Never overwrite a previous tag or artifact.

## 4. Repository-front-page announcement

After each build starts, update the README announcement board. When it ends, replace the status with the final runner result and the explicit FAILED / NOT APPROVED label (or final accepted status after Gate F).

## 5. Acceptance language

Until the user explicitly accepts a final listening build, all outputs are engineering candidates and must be marked **FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**. A green compile, passing unit tests, finite/nonzero samples, or real-time benchmark is only evidence for that narrow test.

## 6. Current documentation map

- [Development log](DEVELOPMENT_LOG.md)
- [Research bibliography](RESEARCH.md)
- [Architecture](ARCHITECTURE.md)
- [Current status](STATUS.md)
- [Production course integration audit](PRODUCTION_COURSE_INTEGRATION_AUDIT.md)
