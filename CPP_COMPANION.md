# C++ companion: firmware update admission state machine
Portable C++11 state machine for validating update admission before a platform
specific flash writer is invoked. It enforces bounded image size, contiguous
non-empty chunks, complete receipt, externally supplied signature/digest
verification results, and explicit power/storage readiness before READY.
It DOES NOT implement cryptography, download transport, flash writes, bootloader
slot selection, rollback, anti-rollback storage, or power-fail recovery.
Never treat caller-provided booleans as cryptographic verification unless a
trusted platform verifier produced them. ESP32/Arduino integration must use
the vendor secure-boot/OTA APIs and verify signatures and hashes over the actual
image bytes. No device is tested. Host build: cmake -S . -B build; cmake --build
build; ctest --test-dir build --output-on-failure.
