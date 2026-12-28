# C++ companion: firmware update admission state machine

Portable C++11 state machine that validates update admission before a platform-specific flash writer is invoked. It enforces a hard image-size bound, a version strictly newer than the supplied installed version, contiguous non-empty chunks, complete receipt, externally supplied signature/digest verification results and explicit power/storage readiness before READY.

A failed or abandoned session can be explicitly aborted back to IDLE; READY cannot be aborted. The installed version is supplied by the caller and must come from trusted persistent platform state. Signature and digest flags must be produced by a trusted verifier over the actual image bytes.

This is not cryptography, OTA transport, flash writing, bootloader slot selection, secure boot, rollback or power-fail recovery. Never treat caller-provided booleans as cryptographic proof. Use vendor OTA/security APIs on the target Arduino/ESP32 board. Host CMake/CTest checks do not prove board compatibility or hardware safety. No device is tested.
