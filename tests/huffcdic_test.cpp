#include "huffcdic.h"
#include <cassert>
#include <stdexcept>
void put(std::string& s,size_t p,uint32_t v,unsigned n=4){while(n){s[p+--n]=char(v);v>>=8;}}
int main(){std::string h(1304,0);h.replace(0,4,"HUFF");put(h,4,24);put(h,8,24);put(h,12,1048);for(unsigned i=0;i<256;++i)put(h,24+4*i,0x181);std::string d(26,0);d.replace(0,4,"CDIC");put(d,4,16);put(d,8,2);put(d,12,1);put(d,16,4,2);put(d,18,7,2);put(d,20,0x8001,2);d[22]='A';put(d,23,0x8001,2);d[25]='B';qbc::HuffCdic dec({h,d});assert(dec.decode(std::string(1,char(0xaa)),8)=="ABABABAB");auto fails=[](auto f){try{f();}catch(const std::runtime_error&){return true;}return false;};assert(fails([&]{dec.decode("x",1);}));assert(fails([&]{qbc::HuffCdic bad({h,d.substr(0,23)});}));put(d,20,1,2);d[22]=char(0xff);qbc::HuffCdic cycle({h,d});assert(fails([&]{cycle.decode(std::string(1,char(0xff)),100);}));}
