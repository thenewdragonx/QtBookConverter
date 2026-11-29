#include "djvu.h"
#include <stdexcept>
namespace qbc {
namespace {
unsigned byte(std::string_view s,size_t p){return static_cast<unsigned char>(s[p]);}
uint32_t be(std::string_view s,size_t p,unsigned n){uint32_t v=0;while(n--)v=(v<<8)|byte(s,p++);return v;}
void require(bool ok){if(!ok)throw std::runtime_error("Invalid or unsupported DjVu structure");}
struct Parser {
 std::string_view s; DjvuDocument doc; size_t count=0;
 void form(size_t p,size_t end,unsigned depth){
  require(depth<=16 && end-p>=4); auto type=s.substr(p,4); p+=4;
  bool page=type=="DJVU"; DjvuPage pg; bool info=false;
  while(p<end){
   require(end-p>=8 && ++count<=1000000); auto id=s.substr(p,4); size_t n=be(s,p+4,4), start=p+8;
   require(n<=end-start); size_t next=start+n;
   if(page){
    pg.chunks.push_back({std::string(id),start,n});
    if(id=="INFO"){
     require(!info && n>=10); info=true;
     pg.width=be(s,start,2); pg.height=be(s,start+2,2); pg.version=byte(s,start+4);
     pg.dpi=byte(s,start+6)|(byte(s,start+7)<<8); pg.flags=byte(s,start+9);
     require(pg.width && pg.height);
    }
   }
   if(type=="DJVM" && id=="DIRM"){
    require(!doc.hasDirectory && n>=3); doc.hasDirectory=true; doc.bundled=(byte(s,start)&128)!=0;
    doc.directoryEntries=be(s,start+1,2);
    if(doc.bundled)require(size_t(doc.directoryEntries)*4<=n-3);
   }
   if(id=="FORM") {require(!page); form(start,next,depth+1);}
   // IFF padding belongs to the containing FORM, not the payload.
   if(n&1){require(next<end);++next;} p=next;
  }
  if(page){require(info);doc.pages.push_back(std::move(pg));}
 }
};
}
DjvuDocument inspectDjvu(std::string_view s){
 require(s.size()>=16 && s.substr(0,8)=="AT&TFORM"); size_t n=be(s,8,4);
 require(n>=4 && n<=s.size()-12 && s.size()-12-n<=(n&1));
 auto type=s.substr(12,4); require(type=="DJVU" || type=="DJVM");
 Parser p{s,{},0}; p.form(12,12+n,0); return std::move(p.doc);
}
}
