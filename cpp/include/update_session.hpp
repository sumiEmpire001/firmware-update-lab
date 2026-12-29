#pragma once
#include <cstddef>
#include <cstdint>

namespace update {
enum class State { Idle, Receiving, Verified, Ready, Failed };
enum class Error { None, InvalidManifest, TooLarge, Downgrade, BadOffset, EmptyChunk,
                   Overflow, NotComplete, VerificationFailed, NotReady, WrongState,
                   BootNotVerified };
struct Manifest {
    std::uint32_t image_size;
    std::uint32_t version;
    bool signature_valid;
    bool digest_valid;
    Manifest() : image_size(0), version(0), signature_valid(false), digest_valid(false) {}
};
struct Result { State state; Error error; std::uint32_t received; };

class Session {
public:
    explicit Session(std::uint32_t max_size, std::uint32_t installed_version = 0)
        : max_(max_size), installed_(installed_version), received_(0),
          state_(State::Idle), manifest_() {}

    Result begin(const Manifest& manifest) {
        if (state_ != State::Idle) return result(Error::WrongState);
        if (max_ == 0 || manifest.image_size == 0 || manifest.version == 0)
            return fail(Error::InvalidManifest);
        if (manifest.image_size > max_) return fail(Error::TooLarge);
        if (manifest.version <= installed_) return fail(Error::Downgrade);
        manifest_ = manifest;
        received_ = 0;
        state_ = State::Receiving;
        return result(Error::None);
    }

    Result accept_chunk(std::uint32_t offset, std::size_t length) {
        if (state_ != State::Receiving) return result(Error::WrongState);
        if (length == 0) return result(Error::EmptyChunk);
        if (offset != received_) return result(Error::BadOffset);
        if (length > static_cast<std::size_t>(manifest_.image_size - received_))
            return fail(Error::Overflow);
        received_ += static_cast<std::uint32_t>(length);
        return result(Error::None);
    }

    Result verify() {
        if (state_ != State::Receiving) return result(Error::WrongState);
        if (received_ != manifest_.image_size) return result(Error::NotComplete);
        // These flags must come from a trusted platform signature and digest verifier.
        if (!manifest_.signature_valid || !manifest_.digest_valid)
            return fail(Error::VerificationFailed);
        state_ = State::Verified;
        return result(Error::None);
    }

    Result authorize_ready(bool power_good, bool storage_ready) {
        if (state_ != State::Verified) return result(Error::WrongState);
        if (!power_good || !storage_ready) return result(Error::NotReady);
        state_ = State::Ready;
        return result(Error::None);
    }

    // Call only after the platform confirms the newly flashed image booted and passed health checks.
    // A failed boot confirmation leaves the previously installed version unchanged.
    Result confirm_install(bool boot_verified) {
        if (state_ != State::Ready) return result(Error::WrongState);
        if (!boot_verified) return fail(Error::BootNotVerified);
        installed_ = manifest_.version;
        received_ = 0;
        manifest_ = Manifest();
        state_ = State::Idle;
        return result(Error::None);
    }

    // Explicitly abandon an incomplete/failed session. Does not change installed version.
    Result abort() {
        if (state_ == State::Ready) return result(Error::WrongState);
        state_ = State::Idle;
        received_ = 0;
        manifest_ = Manifest();
        return result(Error::None);
    }

    State state() const { return state_; }
    std::uint32_t received() const { return received_; }
    std::uint32_t installed_version() const { return installed_; }

private:
    Result result(Error error) const { Result r = {state_, error, received_}; return r; }
    Result fail(Error error) { state_ = State::Failed; return result(error); }

    std::uint32_t max_, installed_, received_;
    State state_;
    Manifest manifest_;
};
}
