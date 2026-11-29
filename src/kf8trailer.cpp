#include "kf8trailer.h"
#include <stdexcept>
namespace qbc {
std::string_view stripKf8Trailer(std::string_view r, uint16_t flags){
 auto fail=[](){throw std::runtime_error("Invalid MOBI trailing data");};
 for(unsigned bits=flags>>1;bits;bits>>=1){
  if(!(bits&1))continue;
  uint32_t size=0; unsigned count=0; bool end=false;
  while(count<4 && count<r.size()){
   auto b=static_cast<unsigned char>(r[r.size()-1-count]);
   size|=uint32_t(b&127)<<(7*count++);
   if(b&128){end=true;break;}
  }
  if(!end||size<count||size>r.size())fail();
  r.remove_suffix(size);
 }
 if(flags&1){if(r.empty())fail();size_t n=(static_cast<unsigned char>(r.back())&3)+1;if(n>r.size())fail();r.remove_suffix(n);}
 return r;
}
}
