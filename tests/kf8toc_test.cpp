#include "kf8toc.h"
#include <cassert>
#include <stdexcept>
int main(){using namespace qbc;std::vector<Kf8DecodedEntry> e={{"0",{{3,{0}},{4,{0}},{6,{0,2}}}},{"1",{{3,{5}},{4,{1}},{6,{1,1}}}}};std::map<uint32_t,std::string> s={{0,"Root"},{5,"Child"}};std::vector<Kf8FragmentLocation> l={{0,10,8},{1,20,8}};auto t=decodeKf8Toc(e,s,l);assert(t.size()==2&&t[1].depth==1&&t[1].title=="Child"&&t[1].target->chapter==1&&t[0].target->byteOffset==12);e[1].values[1].second={3};try{decodeKf8Toc(e,s,l);assert(false);}catch(const std::runtime_error&){} }
