# ASIO for the Windows build: the owner's steps (licence and SDK)

14 December 2026. Written for the owner (final approval, `docs/tasks/WINDOWS_CANDIDATE_FINAL_APPROVAL.md` s3). Engineering does not
accept or sign anything on the owner's behalf. The sources are Steinberg's own "ASIO SDK Proprietary Licensing FAQ" (Steinberg
developer forum, topic 1044024) and the 2.3.4 SDK's `LICENSE.txt`. Where these and the Licensing Agreement differ, the Agreement
wins. This is not legal advice.

## 1. Which licence
The ASIO SDK is dual-licensed: Steinberg's proprietary ASIO licence, or GPLv3. Twisted Tracker is closed source (a private
repository with no licence), so the **proprietary licence** applies. GPLv3 would only fit if Twisted Tracker itself were released
under GPLv3. The proprietary licence is royalty-free: no application, execution, download, renewal, per-product or per-unit fees.
One agreement covers the licensee, not each product.

## 2. Signing it
1. The agreement is the PDF *Steinberg ASIO Licensing Agreement* inside the SDK package (s3).
2. An individual can sign; no company is needed. As the FAQ says:
   - Company / Organization / Individual: your **full legal name**;
   - Represented by: your full legal name;
   - Title: "Individual Developer";
   - then your address and a technical contact.

   A brand that is not a legal entity, such as Twisted Genetics or Twisted Tracker, is not the licensee: the legally responsible
   person is. If the product later moves to a company, contact Steinberg first; the licence does not transfer by itself.
3. An electronic signature is accepted, as is a scan of a hand-signed copy, if the signature is visible in the PDF.
4. Send the PDF to **sdklicenseagreements@steinberg.de**, the address the FAQ gives for completed ASIO agreements. No other form
   is needed unless Steinberg asks for one.
5. Steinberg countersigns and sends the agreement back. There is no fixed time, and developers on the forum report waiting weeks.
   Do not chase or resend within 30 days. After that, write to the same address with your name, the email you sent from and the
   date you sent it.

## 3. The SDK
- **Version.** The build is pinned to **ASIO SDK 2.3.4 (2025-10-15)**. JUCE 8.0.4, which is retained, does not compile
  Steinberg's newer SDKs, whose interface uses `ASIOInt32`. Steinberg's FAQ points new development to "the current" package at
  steinberg.net/asiosdk, which serves the newer SDK. **Please download the versioned 2.3.4 archive** -
  `https://download.steinberg.net/sdk_downloads/ASIO-SDK_2.3.4_2025-10-15.zip`, as the build has it - from Steinberg's developer
  pages. If only the newer one is offered, stop and tell engineering: that is a compatibility decision (JUCE upgrade or not), not a
  substitution to make quietly.
- **Checking it.** Attach the zip in the development chat, and engineering checks it:
  - the archive's SHA-256, which gets recorded as `ASIO_ZIP_SHA256` in the workflow;
  - that `common/asio.h` and `common/asiosys.h` match the pinned text hashes in `CMakeLists.txt`;
  - that `common/iasiodrv.h` has the 2.3.4 interface; its hash is recorded.
- **Where the build gets it.** Steinberg's FAQ does not address a private repository or CI. Its stated restriction is that the
  SDK is not redistributed as a standalone SDK or toolkit to third parties; check the Agreement itself. Two options:
  - (a) Engineering adds `common/asio.h`, `asiosys.h`, `iasiodrv.h` and the SDK's `LICENSE.txt` to `third_party/asiosdk-2.3.4/` in
    this private repository. This is only possible if you are satisfied the Agreement permits it. It is the reliable route: the
    workflow uses that copy first.
  - (b) Nothing is committed, and the build keeps downloading the versioned archive from Steinberg. That download has given no
    SDK in every build since Test Build 4. The workflow now prints its HTTP status, size and SHA-256, which shows why.

## 4. What may be distributed, and when
- **Internal testing is fine while the agreement is pending.** Steinberg's FAQ allows development and internal testing then, but
  the agreement only takes effect when both sides have signed. Licensing must be complete before any external distribution of an
  ASIO-enabled build, and that includes free betas, demos and trials.
- **This project's rule is stricter.** No ASIO-less Windows package is distributed, and an ASIO-enabled one is not distributed
  until the countersigned agreement is in hand (final approval s10).
- **Who decides.** Whether the owner's own testing counts as internal is the owner's call, with the independent reviewer.
  Engineering does not make it.
