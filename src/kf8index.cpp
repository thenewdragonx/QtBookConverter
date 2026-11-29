#include "kf8index.h"
#include <stdexcept>
namespace qbc { namespace {
void require(bool b){if(!b)throw std::runtime_error("Invalid KF8 index structure");}
unsigned u(std::string_view s,size_t p,size_t n){require(p<=s.size()&&n<=s.size()-p);unsigned v=0;while(n--)v=(v<<8)|static_cast<unsigned char>(s[p++]);return v;}
}
Kf8TagTable parseTagx(std::string_view s){
 require(s.substr(0,4)=="TAGX");auto len=u(s,4,4), controls=u(s,8,4);
 require(len>=12&&len<=s.size()&&(len-12)%4==0&&controls>0&&controls<=255);
 Kf8TagTable t{controls,{}};unsigned ends=0,used=0;
 for(size_t p=12;p<len;p+=4){Kf8Tag a{u(s,p,1),u(s,p+1,1),u(s,p+2,1),u(s,p+3,1)!=0};
 require(u(s,p+3,1)<=1);if(a.end){++ends;used=0;}else{require(ends<controls&&a.values&&a.mask&&!(used&a.mask));used|=a.mask;}t.tags.push_back(a);}
 require(ends==controls);return t;
}
std::vector<std::string_view> indexEntries(std::string_view s){
 require(s.substr(0,4)=="INDX");auto header=u(s,4,4), idxt=u(s,20,4), count=u(s,24,4);
 require(header>=28&&header<=idxt&&idxt<=s.size()&&s.substr(idxt,4)=="IDXT");
 require(count<=(s.size()-idxt-4)/2);std::vector<std::string_view> out;
 size_t prev=header;for(unsigned i=0;i<count;++i){size_t a=u(s,idxt+4+2*i,2),b=i+1<count?u(s,idxt+6+2*i,2):idxt;require(a>=prev&&a<b&&b<=idxt);out.push_back(s.substr(a,b-a));prev=b;}return out;
}
std::string assembleSkeleton(std::string_view s,const std::vector<Kf8Fragment>& fs){
 constexpr size_t limit=64u*1024*1024;require(s.size()<=limit);size_t total=s.size(),prev=0;for(auto f:fs){require(f.offset>=prev&&f.offset<=s.size()&&f.bytes.size()<=limit-total);total+=f.bytes.size();prev=f.offset;}
 std::string out;out.reserve(total);prev=0;for(auto f:fs){out+=s.substr(prev,f.offset-prev);out+=f.bytes;prev=f.offset;}out+=s.substr(prev);return out;
}
}

#include <bit>
#include <limits>
namespace qbc {
uint32_t readVwi(std::string_view s,size_t& pos){
 uint32_t v=0; for(unsigned i=0;i<5;++i){require(pos<s.size());unsigned b=static_cast<unsigned char>(s[pos++]);require(v<=(UINT32_MAX-(b&127))/128);v=v*128+(b&127);if(b&128)return v;}require(false);return 0;
}
Kf8DecodedEntry decodeIndexEntry(std::string_view s,const Kf8TagTable& t){
 require(!s.empty());size_t len=static_cast<unsigned char>(s[0]);require(len<=s.size()-1&&t.controls<=s.size()-1-len);
 Kf8DecodedEntry out{std::string(s.substr(1,len)),{}};size_t base=1+len,p=base+t.controls,control=0;
 struct Pending{unsigned id,arity,count;bool byteCount;};std::vector<Pending> pending;
 for(auto a:t.tags){if(a.end){++control;continue;}require(control<t.controls&&a.mask&&a.mask<=255&&a.values);unsigned bits=static_cast<unsigned char>(s[base+control])&a.mask;if(!bits)continue;
 bool bytes=bits==a.mask&&std::popcount(a.mask)>1;unsigned count=bytes?readVwi(s,p):(bits>>std::countr_zero(a.mask));pending.push_back({a.id,a.values,count,bytes});}
 require(control==t.controls);
 for(auto a:pending){std::vector<uint32_t> vals;if(a.byteCount){require(a.count<=s.size()-p);size_t end=p+a.count;while(p<end)vals.push_back(readVwi(s.substr(0,end),p));require(vals.size()%a.arity==0);}else{require(a.count<= (s.size()-p)/a.arity);for(size_t i=0;i<size_t(a.count)*a.arity;++i)vals.push_back(readVwi(s,p));}out.values.emplace_back(a.id,std::move(vals));}
 // IDXT may include zero alignment padding.
 while(p<s.size())require(s[p++]==0);
 return out;
}
}
