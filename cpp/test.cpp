#include <cassert>
#include "update_session.hpp"
int main(){update::Session s(1024);update::Manifest m;m.image_size=8;m.version=2;m.signature_valid=true;m.digest_valid=true;
 assert(s.begin(m).state==update::State::Receiving);assert(s.accept_chunk(0,4).received==4);
 assert(s.accept_chunk(5,1).error==update::Error::BadOffset);assert(s.accept_chunk(4,4).received==8);
 assert(s.verify().state==update::State::Verified);assert(s.authorize_ready(false,true).state==update::State::Verified);assert(s.authorize_ready(true,true).state==update::State::Ready);
 update::Session bad(4);m.image_size=8;assert(bad.begin(m).state==update::State::Failed);
 update::Session sig(8);m.image_size=2;m.signature_valid=false;sig.begin(m);sig.accept_chunk(0,2);assert(sig.verify().state==update::State::Failed);
 update::Session gap(8);m.signature_valid=true;gap.begin(m);assert(gap.accept_chunk(1,1).error==update::Error::BadOffset);
 update::Session empty(8);empty.begin(m);assert(empty.accept_chunk(0,0).error==update::Error::EmptyChunk);}
