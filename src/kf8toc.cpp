#include "kf8toc.h"
#include <stdexcept>
namespace qbc {
std::vector<Kf8TocEntry> decodeKf8Toc(const std::vector<Kf8DecodedEntry>& entries,const std::map<uint32_t,std::string>& strings,const std::vector<Kf8FragmentLocation>& locations){
 std::vector<Kf8TocEntry> out;
 for(const auto& e:entries){
  auto tag=[&](unsigned id)->const std::vector<uint32_t>*{for(const auto& v:e.values)if(v.first==id)return &v.second;return nullptr;};
  auto name=tag(3),level=tag(4),pos=tag(6);
  if(!name||name->size()!=1||!strings.contains(name->front())||(level&&level->size()!=1)||(pos&&pos->size()!=2))throw std::runtime_error("Invalid NCX entry");
  unsigned depth=level?level->front():0;
  if(depth>64||(out.empty()?depth!=0:depth>out.back().depth+1))throw std::runtime_error("Invalid NCX hierarchy");
  std::optional<Kf8Target> target;if(pos)target=resolveKindlePosition({(*pos)[0],(*pos)[1]},locations);
  out.push_back({strings.at(name->front()),depth,target});
 }
 return out;
}
}
