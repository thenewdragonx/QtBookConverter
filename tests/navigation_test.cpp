#include "navigation.h"
#include <cassert>
int main(){
 std::vector<qbc::EpubTocItem> t={{"Missing","text.xhtml#x",0},{"A","text.xhtml#a",1},{"B","text.xhtml#b",4},{"C","text.xhtml#c",0}};
 qbc::normalizeNavigation(t,{"a","b","c"});
 assert(t.size()==3 && t[0].depth==0 && t[1].depth==1 && t[2].depth==0);
 auto n=qbc::epubNavigation(t,"id","title");assert(n.list.find("#x")==std::string::npos);assert(n.ncx.find("#b")!=std::string::npos);
 qbc::normalizeNavigation(t,{});assert(t.empty());
}
