# PAULA PW.10: owner delivery authorisation (Jamie, 29 December 2026, 04:58, as given)

I have reviewed the latest PW.10 report with ChatGPT. The immediate priority is getting PW.10 into my studio for testing, not returning to the prolonged preflight and packaging cycles.

**1. Studio delivery.** I authorise one GitHub-hosted Apple Silicon studio build of PW.10. Use the successful PW.9 studio delivery approach, adapted explicitly for PW.10.
- Apple Silicon only. Reuse compatible compiler caches. No separate exhaustive Mac preflight for this studio candidate. No Intel build. No Windows build.
- No repetition of the completed Linux test suites without a specific engineering reason. No new build infrastructure or testing framework.

Retain compilation, application launch, signing, build identity, DMG integrity and appropriate focused regression checks. Clearly document any native validation that has not been performed. This is an owner studio
beta, not a fully validated production release. Do not silently bypass a genuine compilation failure, crash or project safety defect.

**2. Source and scope.** Deliver the completed PW.10 corrections from the current pw/pw10 branch. Do not include: independent track grid functionality; Drum Lab implementation; experimental exact modulation changes;
unrelated new features. The independent track grid feature remains permanently cancelled.

**3. Outstanding timing defects.** Keep NEW-102 and NEW-103 documented. Do not delay PW.10 delivery for them. Compatibility-preserving corrections can be addressed separately.

**4. Continued development.** Continue the approved Drum Lab development and exact modulation research independently while I conduct studio testing. Neither should delay PW.10 delivery.

**5. Future build policy.** Separate owner studio delivery from production release validation. Routine Apple Silicon studio builds should use proportionate, focused validation. Reserve the exhaustive native test
matrix and universal packaging for appropriate release milestones. Do not weaken production release requirements. Record this distinction in CLAUDE.md and the engineering governance documentation.

**6. Delivery.** Return: PW.10 DMG download link; version and source commit; SHA-256 checksum; application launch confirmation; actual verification results and outstanding limitations; short checklist covering only the
changed functionality. No merge to main or public release. Do not stop for another routine approval. Proceed now.
