#include "kf8css.h"
#include <cctype>
namespace qbc {
namespace {
bool space(char c){return c==' '||c=='\t'||c=='\r'||c=='\n'||c=='\f';}
bool ident(char c){return std::isalnum(static_cast<unsigned char>(c))||c=='_'||c=='-'||static_cast<unsigned char>(c)>=128||c=='\\';}
bool match(std::string_view s,size_t i,std::string_view word){if(i>s.size()||word.size()>s.size()-i)return false;for(char c:word)if(std::tolower(static_cast<unsigned char>(s[i++]))!=c)return false;return true;}
size_t quoted(std::string_view s,size_t i){char q=s[i++];while(i<s.size()){if(s[i]=='\\'){if(++i<s.size())++i;}else if(s[i++]==q)return i;}return s.size();}
}
std::string rewriteKf8Css(std::string_view s,const CssResolver& resolve, bool kindleOnly){
 std::string out; size_t i=0;
 while(i<s.size()){
  if(s.substr(i,2)=="/*"){auto e=s.find("*/",i+2);e=e==s.npos?s.size():e+2;out+=s.substr(i,e-i);i=e;continue;}
  if(s[i]=='\''||s[i]=='"'){auto e=quoted(s,i);out+=s.substr(i,e-i);i=e;continue;}
  bool url=match(s,i,"url(")&&(i==0||!ident(s[i-1]));
  bool imp=match(s,i,"@import")&&(i+7==s.size()||!ident(s[i+7]));
  if(url||imp){size_t a=i+(url?4:7);while(a<s.size()&&space(s[a]))++a;size_t b=a,e=a;bool valid=false;
   if(a<s.size()&&(s[a]=='\''||s[a]=='"')){e=quoted(s,a);valid=e>a+1&&s[e-1]==s[a];b=e-1;++a;}
   else if(url){e=s.find(')',a);if(e!=s.npos){b=e;while(b>a&&space(s[b-1]))--b;valid=true;}}
   if(valid&&url){while(e<s.size()&&space(s[e]))++e;valid=e<s.size()&&s[e]==')';if(valid)++e;}
   if(valid&&b>=a){auto v=s.substr(a,b-a);if((!kindleOnly||v.starts_with("kindle:"))&&v.find_first_of("\\\"'() \t\r\n\f")==v.npos){if(auto r=resolve(v)){out+=s.substr(i,a-i);out+=*r;out+=s.substr(b,e-b);i=e;continue;}}}
  }
  out+=s[i++];
 }
 return out;
}
}
