#include "workcontrol.h"
#include "huffcdic.h"
#include <stdexcept>
#include <algorithm>
namespace qbc { namespace {
void require(bool b){if(!b)throw std::runtime_error("Invalid HUFF/CDIC data or resource limit");}
uint32_t be(std::string_view s,size_t p,unsigned n=4){require(p<=s.size()&&n<=s.size()-p);uint32_t v=0;while(n--)v=(v<<8)|static_cast<unsigned char>(s[p++]);return v;}
uint32_t upper(uint32_t v,unsigned n){require(n>=1&&n<=32&&uint64_t(v)<(uint64_t(1)<<n));return uint32_t(((uint64_t(v)+1)<<(32-n))-1);}
}
HuffCdic::HuffCdic(const std::vector<std::string_view>& records){
 require(records.size()>=2);auto h=records[0];require(h.substr(0,4)=="HUFF"&&be(h,4)==24);auto a=be(h,8),b=be(h,12);require(a>=24&&b>=24&&a<=h.size()&&1024<=h.size()-a&&b<=h.size()&&256<=h.size()-b);
 for(unsigned i=0;i<256;++i){fast[i]=be(h,a+4*i);unsigned n=fast[i]&31;require(n!=0);if(fast[i]&128)upper(fast[i]>>8,n);}
 for(unsigned n=1;n<=32;++n){auto lo=be(h,b+8*(n-1)),hi=be(h,b+8*(n-1)+4);require(uint64_t(lo)<(uint64_t(1)<<n));minCode[n]=uint32_t(uint64_t(lo)<<(32-n));maxCode[n]=upper(hi,n);}
 uint32_t total=0,bits=0;
 for(size_t j=1;j<records.size();++j){auto r=records[j];require(r.substr(0,4)=="CDIC"&&be(r,4)==16);auto t=be(r,8),k=be(r,12);require(t>0&&t<=1048576&&k<=16);if(j==1){total=t;bits=k;}require(t==total&&k==bits&&phrases.size()<total);size_t count=std::min<size_t>(size_t(1)<<bits,total-phrases.size());require(count<=(r.size()-16)/2);for(size_t i=0;i<count;++i){checkpoint();size_t p=16+be(r,16+2*i,2);require(p>=16+2*count);auto len=be(r,p,2);require((len&32767)<=r.size()-p-2);phrases.push_back({r.substr(p+2,len&32767),bool(len&32768)});}}
 require(phrases.size()==total);
}
void HuffCdic::expand(std::string_view data,std::string& out,size_t limit,std::vector<bool>& active,unsigned depth,size_t& budget) const {
 require(depth<=64&&data.size()<=64u*1024*1024);size_t pos=0,end=data.size()*8;
 while(pos<end){checkpoint();uint32_t code=0;for(unsigned j=0;j<32&&pos+j<end;++j)code|=uint32_t((static_cast<unsigned char>(data[(pos+j)/8])>>(7-(pos+j)%8))&1)<<(31-j);auto f=fast[code>>24];unsigned n=f&31;uint32_t max;
 if(f&128)max=upper(f>>8,n);else{while(n<=32&&code<minCode[n])++n;require(n<=32);max=maxCode[n];}
 if(n>end-pos)break;
 require(code<=max&&budget>0);--budget;auto index=(max-code)>>(32-n);require(index<phrases.size()&&!active[index]);pos+=n;auto p=phrases[index];if(p.literal){require(p.bytes.size()<=limit-out.size());out.append(p.bytes);}else{active[index]=true;expand(p.bytes,out,limit,active,depth+1,budget);active[index]=false;}}
}
std::string HuffCdic::decode(std::string_view data,size_t limit) const {require(limit<=64u*1024*1024);std::string out;std::vector<bool> active(phrases.size());size_t budget=std::min<size_t>(64u*1024*1024,limit*16+65536);expand(data,out,limit,active,0,budget);return out;}
}
