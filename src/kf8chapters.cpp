#include "kf8chapters.h"
#include <charconv>
#include <algorithm>
#include <stdexcept>
namespace qbc { namespace {
void need(bool ok){if(!ok)throw std::runtime_error("Invalid or unsupported KF8 chapter layout");}
const std::vector<uint32_t>& tag(const Kf8DecodedEntry& e,unsigned id,size_t n){const std::vector<uint32_t>* found=nullptr;for(auto& [k,v]:e.values)if(k==id){need(!found&&v.size()==n);found=&v;}need(found!=nullptr);return *found;}
constexpr size_t limit=64u*1024*1024;
}
uint32_t kindleBase32(std::string_view s){need(!s.empty());uint32_t v=0;for(char c:s){unsigned d=c>='0'&&c<='9'?c-'0':c>='A'&&c<='V'?c-'A'+10:32;need(d<32&&v<=(UINT32_MAX-d)/32);v=v*32+d;}return v;}
std::vector<std::string> decodeKf8Chapters(std::string_view flow,const std::vector<Kf8DecodedEntry>& sk,const std::vector<Kf8DecodedEntry>& fr,std::vector<Kf8FragmentLocation>* locations){
 need(flow.size()<=limit&&sk.size()<=100000&&fr.size()<=1000000);std::vector<std::string> out;std::vector<Kf8FragmentLocation> mapping(fr.size());size_t cursor=0,total=0,previousEnd=0;
 for(size_t i=0;i<sk.size();++i){auto& s=sk[i];auto count=tag(s,1,1)[0];auto& range=tag(s,6,2);size_t start=range[0],len=range[1];need(start>=previousEnd&&start<=flow.size()&&len<=flow.size()-start&&count<=fr.size()-cursor);size_t end=start+len,used=0;std::vector<Kf8Fragment> parts;std::vector<std::pair<size_t,size_t>> order;
 for(size_t j=0;j<count;++j){auto& f=fr[cursor++];need(tag(f,3,1)[0]==i&&tag(f,4,1)[0]==j);auto& r=tag(f,6,2);need(r[0]==used&&r[1]<=flow.size()-end-used);size_t pos=0;auto result=std::from_chars(f.label.data(),f.label.data()+f.label.size(),pos);need(result.ec==std::errc{}&&result.ptr==f.label.data()+f.label.size()&&pos>=start&&pos-start<=len);order.emplace_back(pos-start,cursor-1);parts.push_back({pos-start,flow.substr(end+used,r[1])});used+=r[1];}
 std::stable_sort(order.begin(),order.end(),[](auto a,auto b){return a.first<b.first;});size_t inserted=0;for(auto [pos,id]:order){auto length=tag(fr[id],6,2)[1];mapping[id]={i,pos+inserted,length};inserted+=length;}
 std::stable_sort(parts.begin(),parts.end(),[](auto a,auto b){return a.offset<b.offset;});need(len+used<=limit-total);out.push_back(assembleSkeleton(flow.substr(start,len),parts));total+=len+used;previousEnd=end+used;
 }need(cursor==fr.size());if(locations)*locations=std::move(mapping);return out;
}
}
