#include "kf8indexwriter.h"
#include <bit>
#include <stdexcept>
#include <set>
namespace qbc { namespace {
void need(bool b){if(!b)throw std::runtime_error("Unsupported KF8 index encoding");}
void put(std::string& s,size_t p,uint32_t v){for(int i=3;i>=0;--i){s[p+i]=char(v&255);v>>=8;}}
constexpr size_t cap=65535, limit=64u*1024*1024;
std::string header(){std::string h(192,'\0');h.replace(0,4,"INDX");put(h,4,192);return h;}
}
std::string writeVwi(uint32_t v){std::string s(1,char((v&127)|128));while((v>>=7))s.insert(s.begin(),char(v&127));return s;}
std::string writeTagx(const Kf8TagTable& t){
 need(t.tags.size()<=255*256&&t.controls>0&&t.controls<=255);std::string s(12,'\0');s.replace(0,4,"TAGX");put(s,8,t.controls);std::set<unsigned> ids;
 for(auto a:t.tags){need(a.id<=255&&a.values<=255&&a.mask<=255);if(!a.end){need(ids.insert(a.id).second);need(a.mask!=0);unsigned m=a.mask>>std::countr_zero(a.mask);need((m&(m+1))==0);}for(unsigned v:{a.id,a.values,a.mask,unsigned(a.end)})s+=char(v);}
 put(s,4,uint32_t(s.size()));parseTagx(s);return s;
}
std::string writeIndexEntry(const Kf8DecodedEntry& e,const Kf8TagTable& t){
 writeTagx(t);need(e.label.size()<=255);std::string s(1,char(e.label.size()));s+=e.label;size_t base=s.size();s.resize(base+t.controls,'\0');std::string lengths,values;size_t c=0,seen=0;
 for(auto a:t.tags){if(a.end){++c;continue;}const std::vector<uint32_t>* v=nullptr;for(auto& p:e.values)if(p.first==a.id){need(!v);v=&p.second;}if(!v)continue;++seen;need(!v->empty()&&v->size()%a.values==0&&v->size()<=cap);auto count=v->size()/a.values;unsigned shift=std::countr_zero(a.mask),max=a.mask>>shift;std::string data;for(auto n:*v)data+=writeVwi(n);unsigned bits;
 if(max>1&&count>=max){bits=a.mask;lengths+=writeVwi(uint32_t(data.size()));}else{need(count<=max);bits=unsigned(count)<<shift;}s[base+c]=char(static_cast<unsigned char>(s[base+c])|bits);values+=data;need(values.size()<=cap);}
 need(seen==e.values.size());s+=lengths;s+=values;need(s.size()<=cap);return s;
}
Kf8WrittenIndex writeLinkedIndex(const Kf8TagTable& t,const std::vector<Kf8DecodedEntry>& entries){
 need(entries.size()<=1000000);Kf8WrittenIndex out;out.header=header()+writeTagx(t);std::string r=header();std::vector<size_t> offsets;size_t total=0;
 auto flush=[&]{if(offsets.empty())return;put(r,20,uint32_t(r.size()));put(r,24,uint32_t(offsets.size()));r+="IDXT";for(auto p:offsets){r+=char(p>>8);r+=char(p&255);}need(r.size()<=limit-total);total+=r.size();out.records.push_back(std::move(r));r=header();offsets.clear();};
 for(auto& e:entries){auto s=writeIndexEntry(e,t);need(s.size()+192+6<=cap);if(r.size()+s.size()+4+2*(offsets.size()+1)>cap)flush();offsets.push_back(r.size());r+=s;}flush();put(out.header,24,uint32_t(out.records.size()));return out;
}
Kf8WrittenCncx writeCncx(const std::vector<std::string>& strings){
 need(strings.size()<=1000000);Kf8WrittenCncx out;size_t total=0;for(auto& s:strings){need(s.size()<=cap);auto n=writeVwi(uint32_t(s.size()));need(n.size()+s.size()<=cap&&n.size()+s.size()<=limit-total);total+=n.size()+s.size();if(out.records.empty()||out.records.back().size()+n.size()+s.size()>cap)out.records.emplace_back();need(out.records.size()<=65536);auto& r=out.records.back();out.offsets.push_back(uint32_t((out.records.size()-1)*65536+r.size()));r+=n;r+=s;}return out;
}
}
