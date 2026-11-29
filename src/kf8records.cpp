#include "kf8records.h"
#include <stdexcept>
namespace qbc { namespace {
void check(bool b){if(!b)throw std::runtime_error("Invalid KF8 linked record");}
uint32_t be32(std::string_view s,size_t p){check(p<=s.size()&&s.size()-p>=4);uint32_t v=0;for(int i=0;i<4;++i)v=(v<<8)|static_cast<unsigned char>(s[p+i]);return v;}
constexpr size_t limit=64u*1024*1024;
}
std::vector<Kf8DecodedEntry> decodeLinkedIndex(std::string_view h,const std::vector<std::string_view>& records){
 check(h.substr(0,4)=="INDX");auto len=be32(h,4);check(len>=28&&len<=h.size());check(be32(h,24)==records.size());auto tags=parseTagx(h.substr(len));std::vector<Kf8DecodedEntry> out;size_t total=0;
 for(auto r:records){check(r.size()<=limit-total);total+=r.size();for(auto e:indexEntries(r)){check(out.size()<1000000);out.push_back(decodeIndexEntry(e,tags));}}return out;
}
std::map<uint32_t,std::string> decodeCncx(const std::vector<std::string_view>& records){
 check(records.size()<=65536);std::map<uint32_t,std::string> out;size_t total=0;
 for(size_t i=0;i<records.size();++i){auto r=records[i];check(r.size()<=65536&&r.size()<=limit-total);total+=r.size();size_t p=0;while(p<r.size()){if(r[p]==0){check(r.find_first_not_of('\0',p)==std::string_view::npos);break;}auto start=p;auto n=readVwi(r,p);check(n<=r.size()-p&&out.size()<1000000);out.emplace(uint32_t(i*65536+start),std::string(r.substr(p,n)));p+=n;}}return out;
}
std::vector<std::string> reconstructChapters(std::string_view flow,const std::vector<Kf8ChapterRange>& ranges){
 check(flow.size()<=limit);size_t total=0,prev=0;std::vector<std::string> out;for(const auto& r:ranges){check(r.start>=prev&&r.start<=flow.size()&&r.length<=flow.size()-r.start);size_t n=r.length;check(n<=limit-total);for(auto f:r.fragments){check(f.bytes.size()<=limit-total-n);n+=f.bytes.size();}out.push_back(assembleSkeleton(flow.substr(r.start,r.length),r.fragments));total+=n;prev=r.start+r.length;}return out;
}
}
