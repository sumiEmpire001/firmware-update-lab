#include <cstdlib>
#include <iostream>
#include "update_session.hpp"

static void check(bool condition, const char* message) {
    if (!condition) { std::cerr << "FAIL: " << message << "\n"; std::exit(1); }
}

int main() {
    using namespace update;
    Manifest manifest; manifest.image_size = 8; manifest.version = 5;
    manifest.signature_valid = true; manifest.digest_valid = true;
    Session session(1024, 4);
    check(session.begin(manifest).state == State::Receiving, "begin valid update");
    check(session.accept_chunk(0, 4).received == 4, "first chunk");
    check(session.accept_chunk(5, 1).error == Error::BadOffset, "out-of-order chunk rejected");
    check(session.accept_chunk(4, 4).received == 8, "resume with correct offset");
    check(session.verify().state == State::Verified, "verify complete image");
    check(session.authorize_ready(false, true).error == Error::NotReady, "unsafe power blocks ready");
    check(session.state() == State::Verified, "not-ready condition does not advance state");
    check(session.authorize_ready(true, true).state == State::Ready, "safe conditions authorize ready");
    check(session.abort().error == Error::WrongState, "ready state cannot be aborted");
    check(session.confirm_install(true).state == State::Idle, "verified boot commits installed version");
    check(session.installed_version() == 5, "installed version updated after boot confirmation");
    check(session.begin(manifest).error == Error::Downgrade, "same version cannot be reinstalled");

    Session failed_boot(1024, 4);
    check(failed_boot.begin(manifest).state == State::Receiving, "begin failed boot scenario");
    check(failed_boot.accept_chunk(0, 8).state == State::Receiving, "receive failed boot image");
    check(failed_boot.verify().state == State::Verified, "verify failed boot image");
    check(failed_boot.authorize_ready(true, true).state == State::Ready, "authorize failed boot image");
    check(failed_boot.confirm_install(false).error == Error::BootNotVerified, "failed boot does not commit version");
    check(failed_boot.installed_version() == 4, "previous version remains authoritative");

    Session downgrade(1024, 5);
    check(downgrade.begin(manifest).error == Error::Downgrade, "downgrade rejected");
    check(downgrade.abort().state == State::Idle, "failed session can be reset");
    Session too_large(4, 1);
    manifest.version = 6; manifest.image_size = 8;
    check(too_large.begin(manifest).error == Error::TooLarge, "size bound");
    check(too_large.abort().state == State::Idle, "abort restores idle state");
    Session bad_signature(8, 1);
    manifest.image_size = 2; manifest.signature_valid = false;
    check(bad_signature.begin(manifest).state == State::Receiving, "begin signature test");
    check(bad_signature.accept_chunk(0, 2).state == State::Receiving, "receive signature test");
    check(bad_signature.verify().error == Error::VerificationFailed, "failed verification latches failure");
    Session incomplete(8, 1);
    manifest.signature_valid = true;
    check(incomplete.begin(manifest).state == State::Receiving, "begin incomplete test");
    check(incomplete.verify().error == Error::NotComplete, "incomplete image not verified");
    check(incomplete.accept_chunk(0, 2).state == State::Receiving, "complete after early verify attempt");
    Session empty_config(0, 0);
    check(empty_config.begin(manifest).error == Error::InvalidManifest, "zero capacity rejected");
    std::cout << "firmware update tests passed\n";
}
