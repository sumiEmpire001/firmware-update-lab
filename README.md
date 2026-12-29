# Firmware Update Lab

A host-testable C++11 firmware-update admission state machine for Arduino/ESP32 experiments. This project validates whether an update may proceed; it is **not** an OTA implementation and never writes flash.

## Core behavior
- Bounded, nonzero image size and version validation.
- Rejects versions less than or equal to the supplied installed version.
- Requires contiguous, non-empty chunks and complete receipt.
- Requires externally produced signature and digest verification results.
- Requires good power and storage readiness before entering READY.
- Supports explicit abort/recovery before READY; READY cannot be silently reset.

## Host tests
```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Safety and platform limits
The installed version must come from trusted persistent platform state; the state machine itself does not persist it. Verification flags must be supplied by a trusted cryptographic verifier and must cover the actual image bytes. The example is a logic-only demonstration. It does not implement signatures, hashing, transport, flash writes, A/B slots, secure boot, rollback, watchdog recovery or power-fail safety. Use the vendor secure-boot/OTA facilities on the exact board and test interrupted updates on hardware before any deployment. No device has been tested.
