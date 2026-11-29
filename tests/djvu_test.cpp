#include "djvu.h"
#include <cassert>
#include <stdexcept>
using namespace std::string_literals;
static std::string chunk(std::string id,std::string data){auto n=data.size();for(int i=3;i>=0;--i)id+=char(n>>(8*i));return id+data+(n%2?"\0"s:""s);}
static bool bad(std::string s){try{qbc::inspectDjvu(s);return false;}catch(const std::runtime_error&){return true;}}
int main(){auto info=chunk("INFO","\x02\x80\x01\xe0\x18\x00\x2c\x01\x16\x01"s);auto page=chunk("FORM","DJVU"+info+chunk("TXTa","abc"));auto d=qbc::inspectDjvu("AT&T"+page);assert(d.pages.size()==1);auto p=d.pages[0];assert(p.width==640&&p.height==480&&p.dpi==300&&p.chunks.size()==2);assert(("AT&T"+page).substr(p.chunks[1].offset,3)=="abc");auto multi=qbc::inspectDjvu("AT&T"+chunk("FORM","DJVM"+chunk("DIRM","\x81\x00\x02\x00\x00\x00\x20\x00\x00\x00\x40"s)+page+page));assert(multi.bundled&&multi.directoryEntries==2&&multi.pages.size()==2);assert(bad("AT&T"+page.substr(0,page.size()-1)));assert(bad("AT&T"+chunk("FORM","DJVU"+info+info)));assert(bad("AT&T"+chunk("FORM","DJVU")));assert(bad("bad"));}
