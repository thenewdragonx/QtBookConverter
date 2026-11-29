#pragma once
#include <string_view>
#include <string>
namespace qbc {
inline bool heading(std::string_view t){return t.size()==2&&t[0]=='h'&&t[1]>='1'&&t[1]<='6';}
inline bool formatTag(std::string_view t,bool fb){
 for(auto v:{"p","strong","sub","sup","code","table","tr","td","th"})if(t==v)return true;
 if(fb)return t=="emphasis"||t=="strikethrough"||t=="cite"||t=="subtitle";
 for(auto v:{"em","s","u","span","ul","ol","li","blockquote","thead","tbody","tfoot","pre"})if(t==v)return true;
 return false;
}
struct Emphasis {bool bold{},italic{},strike{};};
// Ограниченный разбор простых деклараций, не полноценный CSS cascade.
inline Emphasis inlineEmphasis(std::string_view css){
 Emphasis out; auto trim=[](std::string_view v){auto a=v.find_first_not_of(" \t\r\n");if(a==v.npos)return std::string_view{};return v.substr(a,v.find_last_not_of(" \t\r\n")-a+1);};
 while(!css.empty()){auto end=css.find(';');auto part=css.substr(0,end);auto colon=part.find(':');if(colon!=part.npos){auto key=trim(part.substr(0,colon)),v=trim(part.substr(colon+1));if(key=="font-weight")out.bold=v=="bold"||v=="700"||v=="800"||v=="900";if(key=="font-style")out.italic=v=="italic"||v=="oblique";if(key=="text-decoration")out.strike=v=="line-through";}if(end==css.npos)break;css.remove_prefix(end+1);}
 return out;
}
}
