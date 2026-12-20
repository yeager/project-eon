# Training adjustment release

The two adjustment callbacks redraw through $2423c and then read the live
button word at $24328 or $24386. When bit 0 is clear they return at
$24334 or $24392 to the dispatcher at $22390. A held button instead takes
the VBL-dependent repeat path. The release adapter requires the existing
selection, click dispatch, redraw and a later actual host left-button-up
receipt. It checks the current resource, displayed value and cursor against
the redraw. It neither writes memory nor advances a timer or dispatcher.

The code windows $242ca (6 bytes), $24328 (22) and $24386 (22) are
SHA-256 checked. The last two hashes are
`453c1955b7ec1a9f8af225f667b466458560110febd9829d1945f76dd070efe4` and
`a07744636c60bc2a93a2dea20f6dfbe25c5c29aca23ec977f4685c1338447678`.
The helper stops at the dispatcher. It does not establish a new mode
receipt or claim original execution. Repeat redraws retain the initial
click identity and their separate pulse identity.

The test helper is intended for a live fixture immediately after the host
release is admitted. No release is synthesized by the adapter. Runtime
integration and a live host regression remain necessary to establish
reachability through the application.
