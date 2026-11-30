#include "workcontrol.h"
#include "inflate.h"
#include <array>
#include <vector>
#include <stdexcept>
#include <algorithm>
namespace qbc {
namespace {
void need(bool b){if(!b)throw std::runtime_error("Invalid DEFLATE stream or size");}
struct Bits {std::string_view s; size_t pos=0; unsigned get(unsigned n){unsigned v=0;for(unsigned i=0;i<n;++i){need(pos/8<s.size());v|=((static_cast<unsigned char>(s[pos/8])>>(pos%8))&1u)<<i;++pos;}return v;}};
struct Tree {
 std::array<std::vector<int>,16> table;
 explicit Tree(const std::vector<unsigned>& lengths){std::array<unsigned,16> count{},next{};for(auto n:lengths){need(n<=15);if(n)++count[n];}unsigned code=0;for(unsigned n=1;n<=15;++n){code=(code+count[n-1])<<1;need(code+count[n]<=(1u<<n));next[n]=code;if(count[n])table[n].assign(1u<<n,-1);}for(unsigned i=0;i<lengths.size();++i){auto n=lengths[i];if(n)table[n][next[n]++]=int(i);}}
 unsigned read(Bits& b)const{unsigned c=0;for(unsigned n=1;n<=15;++n){c=(c<<1)|b.get(1);if(!table[n].empty()&&table[n][c]>=0)return unsigned(table[n][c]);}throw std::runtime_error("Invalid Huffman code");}
};
}
std::string inflateRaw(std::string_view input,size_t expected){need(expected<=128u*1024*1024);Bits b{input};std::string out;out.reserve(expected);bool last=false;
 constexpr unsigned lb[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
 constexpr unsigned le[]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
 constexpr unsigned db[]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
 do{checkpoint();last=b.get(1);auto type=b.get(2);if(type==0){b.pos=(b.pos+7)&~size_t(7);auto n=b.get(16),inv=b.get(16);need((n^inv)==65535&&n<=expected-out.size());need(n<=input.size()-b.pos/8);out.append(input.substr(b.pos/8,n));b.pos+=size_t(n)*8;continue;}need(type!=3);std::vector<unsigned> l,d;
 if(type==1){l.resize(288);for(unsigned i=0;i<288;++i)l[i]=i<144?8:i<256?9:i<280?7:8;d.assign(32,5);}else{unsigned nl=b.get(5)+257,nd=b.get(5)+1,nc=b.get(4)+4;need(nl<=286);constexpr unsigned order[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};std::vector<unsigned> cl(19);for(unsigned i=0;i<nc;++i)cl[order[i]]=b.get(3);Tree ct(cl);std::vector<unsigned> all;while(all.size()<nl+nd){auto v=ct.read(b);if(v<16)all.push_back(v);else{unsigned n=0,x=0;if(v==16){need(!all.empty());x=all.back();n=b.get(2)+3;}else if(v==17)n=b.get(3)+3;else if(v==18)n=b.get(7)+11;else need(false);need(n<=nl+nd-all.size());all.insert(all.end(),n,x);}}l.assign(all.begin(),all.begin()+nl);d.assign(all.begin()+nl,all.end());}
 need(l[256]!=0);Tree lt(l),dt(d);for(;;){checkpoint();auto v=lt.read(b);if(v==256)break;if(v<256){need(out.size()<expected);out.push_back(char(v));continue;}need(v<=285);unsigned n=lb[v-257]+b.get(le[v-257]);auto k=dt.read(b);need(k<30);unsigned dist=db[k]+b.get(k<4?0:k/2-1);need(dist<=out.size()&&n<=expected-out.size());while(n--)out.push_back(out[out.size()-dist]);}
 }while(!last);need(out.size()==expected&&(b.pos+7)/8==input.size());return out;}
}
