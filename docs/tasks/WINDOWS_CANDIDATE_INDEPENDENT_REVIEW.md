TWISTED TRACKER — Windows Candidate Independent Review

The Windows candidate at 0be9230, implementation a62ecdf, has received provisional engineering acceptance for native validation.

Approve the proposed Windows-only workflow in principle, subject to owner authorisation.

Retain JUCE 8.0.4 and the pinned ASIO SDK 2.3.4.

Requirements:

1. Verify the ASIO licensing requirements and obtain the official SDK from an authorised source.
2. Do not redistribute SDK source files or ASIO-enabled packages without satisfying the applicable licensing terms.
3. Apply the proposed Windows-only workflow after owner approval.
4. Preserve all existing macOS workflows and packages.
5. Complete appropriate sanitizer regression.
6. Retain the Linux bit-exact reference comparisons.
7. Submit the additional cross-platform DSP tolerance methodology to DSP-Lab.
8. Complete native Windows validation of NEW-043.
9. Verify VST3 hosting, ATTACH, DETACH, keyboard focus and audio device selection.
10. Verify ASIO compilation and the distribution gate.
11. Prepare one consolidated Windows testing package.
12. Provide the download link, native test evidence and incremental owner checklist.

Do not distribute a Windows package that fails its mandatory gates.

Do not rebuild macOS unnecessarily.

Do not introduce unrelated features or merge to main.

Continue all independent approved work without stopping for routine decisions. Escalate only the outstanding licensing, SDK sourcing and packaging authorisations.
