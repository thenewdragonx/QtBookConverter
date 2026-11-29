#include "kf8chapters.h"
#include <stdexcept>
int main(){using namespace qbc;std::vector<Kf8DecodedEntry> s={{"s",{{1,{1}},{6,{0,7}}}},{"s2",{{1,{0}},{6,{8,7}}}}};std::vector<Kf8DecodedEntry> f={{"3",{{3,{0}},{4,{0}},{6,{0,1}}}}};auto r=decodeKf8Chapters("<p></p>X<b></b>",s,f);if(r.size()!=2||r[0]!="<p>X</p>"||r[1]!="<b></b>")return 1;if(kindleBase32("001V")!=63)return 2;for(auto label:{"999","-1","3x"}){f[0].label=label;try{decodeKf8Chapters("<p></p>X<b></b>",s,f);return 3;}catch(const std::runtime_error&){}}try{kindleBase32("ZZ");return 4;}catch(const std::runtime_error&){}return 0;}
