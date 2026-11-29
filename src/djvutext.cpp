#include "djvutext.h"
#include <stdexcept>
namespace qbc {
namespace {
unsigned byte(char c){return static_cast<unsigned char>(c);}
void require(bool ok){if(!ok)throw std::runtime_error("Invalid DjVu TXTa payload");}
void validateUtf8(std::string_view s){
 for(size_t i=0;i<s.size();){
  unsigned c=byte(s[i++]); if(c<128)continue;
  unsigned n=0, value=0, minimum=0;
  if(c>=0xc2&&c<=0xdf){n=1;value=c&31;minimum=0x80;}
  else if(c>=0xe0&&c<=0xef){n=2;value=c&15;minimum=0x800;}
  else if(c>=0xf0&&c<=0xf4){n=3;value=c&7;minimum=0x10000;}
  else require(false);
  require(n<=s.size()-i);
  while(n--){unsigned b=byte(s[i++]);require((b&0xc0)==0x80);value=(value<<6)|(b&63);}
  require(value>=minimum&&value<=0x10ffff&&!(value>=0xd800&&value<=0xdfff));
 }
}
}
std::string decodeDjvuText(std::string_view payload){
 require(payload.size()>=3);
 size_t n=(byte(payload[0])<<16)|(byte(payload[1])<<8)|byte(payload[2]);
 require(n<=payload.size()-3);
 auto text=payload.substr(3,n);validateUtf8(text);return std::string(text);
}
std::vector<DjvuPageText> extractDjvuText(std::string_view document){
 auto d=inspectDjvu(document);std::vector<DjvuPageText> result;result.reserve(d.pages.size());
 for(const auto& page:d.pages){
  DjvuPageText t;
  for(const auto& c:page.chunks){
   if(c.id!="TXTa"&&c.id!="TXTz")continue;
   require(t.status==DjvuTextStatus::Missing);
   if(c.id=="TXTz")t.status=DjvuTextStatus::Compressed;
   else {t.status=DjvuTextStatus::Plain;t.text=decodeDjvuText(document.substr(c.offset,c.length));}
  }
  result.push_back(std::move(t));
 }
 return result;
}
}
