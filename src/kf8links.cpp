#include "kf8links.h"
#include "kf8chapters.h"
#include <stdexcept>
namespace qbc { namespace {
std::optional<uint32_t> parse(std::string_view s,std::string_view prefix){
 if(!s.starts_with(prefix))return {};
 s.remove_prefix(prefix.size());
 s=s.substr(0,s.find('?')); if(s.empty())return {};
 try{return kindleBase32(s);}catch(const std::runtime_error&){return {};}
}
}
std::optional<uint32_t> kindleFlow(std::string_view s){return parse(s,"kindle:flow:");}
std::optional<uint32_t> kindleEmbed(std::string_view s){return parse(s,"kindle:embed:");}
}
namespace qbc {
std::optional<KindlePosition> kindlePosition(std::string_view uri){
 constexpr std::string_view prefix="kindle:pos:fid:", sep=":off:";
 if(!uri.starts_with(prefix))return {};
 uri.remove_prefix(prefix.size()); auto p=uri.find(sep);
 if(p==std::string_view::npos)return {};
 try{return KindlePosition{kindleBase32(uri.substr(0,p)),kindleBase32(uri.substr(p+sep.size()))};}
 catch(const std::runtime_error&){return {};}
}
}

namespace qbc {
std::optional<Kf8Target> resolveKindlePosition(KindlePosition pos,const std::vector<Kf8FragmentLocation>& locations){
 if(pos.fid>=locations.size())return {};
 const auto& loc=locations[pos.fid];
 if(pos.offset>=loc.length || pos.offset>SIZE_MAX-loc.start)return {};
 return Kf8Target{loc.chapter,loc.start+pos.offset};
}
}
