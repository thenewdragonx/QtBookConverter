#include "epubtoc.h"
#include <stdexcept>
#include <algorithm>
namespace qbc { namespace {
std::string escape(const std::string& s){std::string r;for(char c:s){switch(c){case '&':r+="&amp;";break;case '<':r+="&lt;";break;case '>':r+="&gt;";break;case '"':r+="&quot;";break;default:r+=c;}}return r;}
}
EpubNavigation epubNavigation(const std::vector<EpubTocItem>& items,const std::string& uid,const std::string& title){
 EpubNavigation out;size_t i=0;unsigned maxDepth=0;
 for(size_t j=0;j<items.size();++j){auto d=items[j].depth;if(d>64||(j==0?d!=0:d>items[j-1].depth+1)||items[j].href.empty())throw std::runtime_error("Invalid EPUB navigation");maxDepth=std::max(maxDepth,d+1);}
 std::string ncx;
 auto level=[&](auto&& self,unsigned depth)->void{out.list+="<ol>";while(i<items.size()&&items[i].depth==depth){auto& e=items[i];auto n=std::to_string(++i);auto label=escape(e.title),href=escape(e.href);out.list+="<li><a href=\""+href+"\">"+label+"</a>";ncx+="<navPoint id=\"nav-"+n+"\" playOrder=\""+n+"\"><navLabel><text>"+label+"</text></navLabel><content src=\""+href+"\"/>";if(i<items.size()&&items[i].depth>depth)self(self,depth+1);out.list+="</li>";ncx+="</navPoint>";}out.list+="</ol>";};
 level(level,0);out.ncx="<?xml version=\"1.0\" encoding=\"UTF-8\"?><ncx xmlns=\"http://www.daisy.org/z3986/2005/ncx/\" version=\"2005-1\"><head><meta name=\"dtb:uid\" content=\""+escape(uid)+"\"/><meta name=\"dtb:depth\" content=\""+std::to_string(maxDepth)+"\"/><meta name=\"dtb:totalPageCount\" content=\"0\"/><meta name=\"dtb:maxPageNumber\" content=\"0\"/></head><docTitle><text>"+escape(title)+"</text></docTitle><navMap>"+ncx+"</navMap></ncx>";return out;
}
}
