#include "kf8links.h"
int main(){using namespace qbc;
 std::vector<Kf8DecodedEntry> s={{"s",{{1,{2}},{6,{0,7}}}},{"s2",{{1,{1}},{6,{10,7}}}}};
 std::vector<Kf8DecodedEntry> f={{"3",{{3,{0}},{4,{0}},{6,{0,1}}}},{"3",{{3,{0}},{4,{1}},{6,{1,2}}}},{"13",{{3,{1}},{4,{0}},{6,{0,1}}}}};
 std::vector<Kf8FragmentLocation> m;auto r=decodeKf8Chapters("<p></p>XYZ<b></b>Q",s,f,&m);
 if(r.size()!=2||r[0]!="<p>XYZ</p>"||r[1]!="<b>Q</b>"||m.size()!=3)return 1;
 auto a=resolveKindlePosition({1,1},m);if(!a||a->chapter!=0||a->byteOffset!=5)return 2;
 auto b=resolveKindlePosition({2,0},m);if(!b||b->chapter!=1||b->byteOffset!=3)return 3;
 if(resolveKindlePosition({1,2},m)||resolveKindlePosition({3,0},m))return 4;
 return 0;
}
