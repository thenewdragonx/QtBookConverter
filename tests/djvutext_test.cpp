#include "djvutext.h"
#include <cassert>
#include <stdexcept>
using namespace std::string_literals;
using namespace qbc;
static std::string chunk(std::string id,std::string data){auto n=data.size();for(int i=3;i>=0;--i)id+=char(n>>(8*i));return id+data+(n%2?"\0"s:""s);}
static std::string text(std::string s){auto n=s.size();return std::string{char(n>>16),char(n>>8),char(n)}+s;}
static std::string page(std::string chunks){return chunk("FORM","DJVU"+chunk("INFO","\x02\x80\x01\xe0\x18\x00\x2c\x01\x16\x01"s)+chunks);}
template<class F> static void bad(F f){bool rejected=false;try{f();}catch(const std::runtime_error&){rejected=true;}assert(rejected);}
int main(){
 auto s="Привет\n世界 🌍"s;
 assert(decodeDjvuText(text(s)+"zone")==s);
 assert(decodeDjvuText(text("")).empty());
 auto doc="AT&T"+chunk("FORM","DJVM"+page(chunk("TXTa",text(s)))+page("")+page(chunk("TXTz","abc"))+page(chunk("TXTa",text(""))));
 auto p=extractDjvuText(doc);assert(p.size()==4);assert(p[0].status==DjvuTextStatus::Plain&&p[0].text==s);assert(p[1].status==DjvuTextStatus::Missing);assert(p[2].status==DjvuTextStatus::Compressed);assert(p[3].status==DjvuTextStatus::Plain&&p[3].text.empty());
 bad([]{decodeDjvuText("ab");});bad([]{decodeDjvuText("\0\0\x05"s+"a");});
 for(auto invalid:{"\xc0\x80"s,"\xed\xa0\x80"s,"\xf4\x90\x80\x80"s,"\xe2\x82"s,"\x80"s})bad([&]{decodeDjvuText(text(invalid));});
 bad([]{extractDjvuText("AT&T"+page(chunk("TXTa",text("a"))+chunk("TXTz","b")));});
 bad([&]{extractDjvuText(doc.substr(0,doc.size()-1));});
}
