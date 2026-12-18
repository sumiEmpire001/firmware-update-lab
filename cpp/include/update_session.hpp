#pragma once
#include <cstddef>
#include <cstdint>
namespace update {
enum class State { Idle, Receiving, Verified, Ready, Failed };
enum class Error { None, InvalidManifest, TooLarge, BadOffset, EmptyChunk, Overflow, NotComplete, VerificationFailed, WrongState };
struct Manifest { std::uint32_t image_size;std::uint32_t version;bool signature_valid;bool digest_valid;Manifest():image_size(0),version(0),signature_valid(false),digest_valid(false){} };
struct Result { State state;Error error;std::uint32_t received; };
class Session {
 public:
  explicit Session(std::uint32_t max_size):max_(max_size),received_(0),state_(State::Idle),manifest_(){}
  Result begin(const Manifest& m){
    if(state_!=State::Idle)return result(Error::WrongState);
    if(m.image_size==0||m.version==0)return fail(Error::InvalidManifest);
    if(m.image_size>max_)return fail(Error::TooLarge);
    manifest_=m;received_=0;state_=State::Receiving;return result(Error::None);
  }
  Result accept_chunk(std::uint32_t offset,std::size_t length){
    if(state_!=State::Receiving)return result(Error::WrongState);
    if(length==0)return result(Error::EmptyChunk);
    if(offset!=received_)return result(Error::BadOffset);
    if(length>static_cast<std::size_t>(manifest_.image_size-received_))return fail(Error::Overflow);
    received_+=static_cast<std::uint32_t>(length);return result(Error::None);
  }
  Result verify(){
    if(state_!=State::Receiving)return result(Error::WrongState);
    if(received_!=manifest_.image_size)return result(Error::NotComplete);
    if(!manifest_.signature_valid||!manifest_.digest_valid)return fail(Error::VerificationFailed);
    state_=State::Verified;return result(Error::None);
  }
  Result authorize_ready(bool power_good,bool storage_ready){
    if(state_!=State::Verified)return result(Error::WrongState);
    if(!power_good||!storage_ready)return result(Error::WrongState);
    state_=State::Ready;return result(Error::None);
  }
  State state()const{return state_;}
 private:
  Result result(Error e)const{Result r={state_,e,received_};return r;}
  Result fail(Error e){state_=State::Failed;return result(e);}
  std::uint32_t max_,received_;State state_;Manifest manifest_;
};
}
