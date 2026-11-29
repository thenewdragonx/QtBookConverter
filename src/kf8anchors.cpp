#include "kf8anchors.h"
#include "kf8links.h"
#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
namespace qbc { namespace {
struct Attr { std::string_view name, value; size_t pos; };
struct Tag { size_t start, insert; std::string_view name; std::vector<Attr> attrs; };
struct Edit { size_t pos, len; std::string text; };
bool ws(char c){return c==' '||c=='\t'||c=='\r'||c=='\n';}
std::vector<Tag> scan(std::string_view s){
 std::vector<Tag> tags; size_t p=0;
 while((p=s.find('<',p))!=s.npos){
  auto skip=[&](std::string_view end,size_t from){auto z=s.find(end,from);if(z==s.npos)throw std::runtime_error("Unterminated XHTML markup");p=z+end.size();};
  if(s.substr(p).starts_with("<!--")){skip("-->",p+4);continue;}
  if(s.substr(p).starts_with("<![CDATA[")){skip("]]>",p+9);continue;}
  if(s.substr(p).starts_with("<?")){skip("?>",p+2);continue;}
  if(s.substr(p).starts_with("<!")){throw std::runtime_error("Unsupported XHTML declaration");}
  if(s.substr(p).starts_with("</")){skip(">",p+2);continue;}
  size_t a=p++, n=p;while(p<s.size()&&!ws(s[p])&&s[p]!='/'&&s[p]!='>')++p;
  if(p==n)throw std::runtime_error("Invalid XHTML tag");
  Tag t{a,p,s.substr(n,p-n),{}};
  while(p<s.size()){
   while(p<s.size()&&ws(s[p]))++p;
   if(p==s.size())break;
   if(s[p]=='>'||s[p]=='/'){if(s[p]=='/')++p;if(p==s.size()||s[p]!='>')throw std::runtime_error("Invalid XHTML tag ending");++p;tags.push_back(std::move(t));break;}
   n=p;while(p<s.size()&&!ws(s[p])&&s[p]!='='&&s[p]!='>')++p;auto name=s.substr(n,p-n);
   while(p<s.size()&&ws(s[p]))++p;if(p==s.size()||s[p++]!='=')throw std::runtime_error("Invalid XHTML attribute");
   while(p<s.size()&&ws(s[p]))++p;if(p==s.size()||(s[p]!='\''&&s[p]!='"'))throw std::runtime_error("Unquoted XHTML attribute");
   char q=s[p++];n=p;auto z=s.find(q,p);if(z==s.npos)throw std::runtime_error("Unterminated XHTML attribute");t.attrs.push_back({name,s.substr(n,z-n),n});p=z+1;
  }
 }
 return tags;
}
bool supported(std::string_view n){return n=="p"||n=="div"||n=="section"||n=="article"||n=="body"||n=="a"||n=="h1"||n=="h2"||n=="h3"||n=="h4"||n=="h5"||n=="h6"||n=="strong"||n=="em"||n=="li"||n=="blockquote";}
bool safeId(std::string_view s){return !s.empty()&&std::all_of(s.begin(),s.end(),[](char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.';});}
}
size_t restoreKf8Anchors(std::vector<std::string>& chapters,const std::vector<Kf8FragmentLocation>& locations,const std::vector<Kf8TocEntry>& toc,std::vector<std::string>* tocIds){
 std::vector<std::vector<Tag>> tags;std::vector<std::vector<Edit>> edits(chapters.size());std::vector<std::set<std::string>> ids(chapters.size());
 for(size_t i=0;i<chapters.size();++i){tags.push_back(scan(chapters[i]));for(auto& t:tags.back())for(auto& a:t.attrs)if(a.name=="id")ids[i].emplace(a.value);}
 std::map<std::pair<size_t,size_t>,std::string> anchors;size_t count=0,serial=0;
 auto ensure=[&](Kf8Target target)->std::string{
  if(target.chapter>=tags.size())return {};
  auto c=target.chapter;if(target.byteOffset>=chapters[c].size())return {};auto& ts=tags[c];auto it=std::upper_bound(ts.begin(),ts.end(),target.byteOffset,[](size_t p,const Tag& x){return p<x.start;});
  const Tag* dest=nullptr;while(it!=ts.begin()){--it;if(supported(it->name)){dest=&*it;break;}}if(!dest)return {};
  auto key=std::pair{c,dest->start};auto found=anchors.find(key);if(found==anchors.end()){
   std::string id;bool existing=false;for(auto& x:dest->attrs)if(x.name=="id"){existing=true;if(safeId(x.value))id=x.value;}
   if(existing&&id.empty())return {};
   if(!existing){do{id="qbc-kf8-"+std::to_string(++serial);}while(ids[c].contains(id));ids[c].insert(id);edits[c].push_back({dest->insert,0," id=\""+id+"\""});}
   found=anchors.emplace(key,std::move(id)).first;
  }
  return found->second;
 };
 for(size_t i=0;i<tags.size();++i)for(auto& t:tags[i])for(auto& a:t.attrs){
  if(t.name!="a"||a.name!="href")continue;auto pos=kindlePosition(a.value);if(!pos)continue;auto target=resolveKindlePosition(*pos,locations);if(!target)continue;auto id=ensure(*target);if(id.empty())continue;
  edits[i].push_back({a.pos,a.value.size(),"kf8-"+std::to_string(target->chapter+1)+".xhtml#"+id});++count;
 }
 std::vector<std::string> resolved;for(auto& entry:toc)resolved.push_back(entry.target?ensure(*entry.target):std::string{});

 auto result=chapters;for(size_t i=0;i<edits.size();++i){auto& e=edits[i];std::sort(e.begin(),e.end(),[](auto& a,auto& b){return a.pos>b.pos;});for(auto& x:e)result[i].replace(x.pos,x.len,x.text);}chapters.swap(result);if(tocIds)*tocIds=std::move(resolved);return count;
}
}
