#include "kf8prepare.h"
#include "kf8css.h"
#include <map>
#include <stdexcept>
#include <algorithm>
namespace qbc { namespace {
struct Edit { size_t pos,len; std::string value; };
struct Attr { std::string name,value; size_t pos,tag; };
bool ws(char c){return c==' '||c=='\n'||c=='\r'||c=='\t';}
std::vector<Attr> scan(const std::string& s){
 std::vector<Attr> a; size_t p=0;
 while((p=s.find('<',p))!=s.npos){size_t start=p; std::string end;
 if(s.compare(p,4,"<!--")==0)end="-->";else if(s.compare(p,9,"<![CDATA[")==0)end="]]>";else if(s.compare(p,2,"<?")==0)end="?>";else if(s.compare(p,2,"</")==0)end=">";
 if(!end.empty()){auto z=s.find(end,p+2);if(z==s.npos)throw std::runtime_error("Invalid XHTML");p=z+end.size();continue;}
 if(s.compare(p,2,"<!")==0)throw std::runtime_error("Unsupported XHTML declaration");
 ++p;while(p<s.size()&&!ws(s[p])&&s[p]!='>'&&s[p]!='/')++p;
 while(p<s.size()){while(p<s.size()&&ws(s[p]))++p;if(p==s.size())break;if(s[p]=='/'||s[p]=='>'){if(s[p]=='/')++p;if(p==s.size()||s[p++]!='>')throw std::runtime_error("Invalid XHTML ending");break;}
 auto n=p;while(p<s.size()&&!ws(s[p])&&s[p]!='='&&s[p]!='>')++p;auto name=s.substr(n,p-n);while(p<s.size()&&ws(s[p]))++p;if(p==s.size()||s[p++]!='=')throw std::runtime_error("Invalid attribute");while(p<s.size()&&ws(s[p]))++p;if(p==s.size()||(s[p]!='\''&&s[p]!='"'))throw std::runtime_error("Invalid quote");char q=s[p++];auto z=s.find(q,p);if(z==s.npos)throw std::runtime_error("Invalid quote");a.push_back({name,s.substr(p,z-p),p,start});p=z+1;}
 }return a;
}
std::string fixed(uint32_t v){auto s=encodeKindleBase32(v);return std::string(7-s.size(),'0')+s;}
size_t shifted(size_t p,const std::vector<Edit>& edits){for(auto it=edits.rbegin();it!=edits.rend();++it){if(it->pos>=p)continue;if(p<it->pos+it->len)throw std::runtime_error("TOC inside rewritten attribute");}size_t r=p;for(auto& e:edits)if(e.pos<p)r=r-e.len+e.value.size();return r;}
}
Kf8WriteInput prepareKf8Input(const Kf8WriteInput& input){
 if(input.chapters.size()>100000||input.images.size()>=65535||input.css.size()>=65535)throw std::runtime_error("KF8 count limit");
 auto b=input;if(b.chapterPaths.empty()&&b.imagePaths.empty()&&b.cssPaths.empty())return b;
 if(!b.xhtml.empty()||b.chapters.empty()||b.chapterPaths.size()!=b.chapters.size()||b.imagePaths.size()!=b.images.size()||b.cssPaths.size()!=b.css.size())throw std::runtime_error("KF8 path count mismatch");
 std::map<std::string,size_t> paths;std::map<std::string,std::string> resources;
 for(size_t i=0;i<b.chapterPaths.size();++i)if(b.chapterPaths[i].empty()||!paths.emplace(b.chapterPaths[i],i).second)throw std::runtime_error("Duplicate chapter path");
 for(size_t i=0;i<b.imagePaths.size();++i)if(b.imagePaths[i].empty()||!resources.emplace(b.imagePaths[i],"kindle:embed:"+encodeKindleBase32(i+1)).second)throw std::runtime_error("Duplicate resource path");
 for(size_t i=0;i<b.cssPaths.size();++i)if(b.cssPaths[i].empty()||!resources.emplace(b.cssPaths[i],"kindle:flow:"+encodeKindleBase32(i+1)+"?mime=text/css").second)throw std::runtime_error("Duplicate resource path");
 auto resolve=[&](std::string_view v)->std::optional<std::string>{auto it=resources.find(std::string(v));if(it==resources.end())return {};return it->second;};
 std::vector<std::vector<Attr>> attrs;std::vector<std::map<std::string,size_t>> ids(b.chapters.size());std::vector<std::vector<Edit>> edits(b.chapters.size());
 for(size_t i=0;i<b.chapters.size();++i){attrs.push_back(scan(b.chapters[i]));for(auto& a:attrs.back())if(a.name=="id"&&!ids[i].emplace(a.value,a.tag).second)throw std::runtime_error("Duplicate XHTML id");}
 struct Link{size_t chapter,edit,target,offset;};std::vector<Link> links;
 for(size_t i=0;i<attrs.size();++i)for(auto& a:attrs[i]){
 if(a.name=="style"){auto v=rewriteKf8Css(a.value,resolve,false);if(v!=a.value)edits[i].push_back({a.pos,a.value.size(),v});continue;}
 if(a.name!="href"&&a.name!="src")continue;
 if(auto v=resolve(a.value)){edits[i].push_back({a.pos,a.value.size(),*v});continue;}
 if(a.name!="href")continue;
 auto hash=a.value.find('#');auto path=a.value.substr(0,hash);size_t c=i;if(!path.empty()){auto it=paths.find(path);if(it==paths.end())continue;c=it->second;}else if(hash==std::string::npos)continue;
 size_t off=0;if(hash!=std::string::npos&&hash+1<a.value.size()){auto it=ids[c].find(a.value.substr(hash+1));if(it==ids[c].end())continue;off=it->second;}
 links.push_back({i,edits[i].size(),c,off});edits[i].push_back({a.pos,a.value.size(),"kindle:pos:fid:"+fixed(c)+":off:"+fixed(0)});
 }
 for(auto& l:links){auto off=shifted(l.offset,edits[l.target]);if(off>UINT32_MAX)throw std::runtime_error("KF8 offset overflow");edits[l.chapter][l.edit].value="kindle:pos:fid:"+fixed(l.target)+":off:"+fixed(off);}
 for(auto& t:b.toc){if(t.chapter>=edits.size()||t.offset>=b.chapters[t.chapter].size())throw std::runtime_error("Invalid TOC position");auto off=shifted(t.offset,edits[t.chapter]);if(off>UINT32_MAX)throw std::runtime_error("KF8 offset overflow");t.offset=off;}
 for(size_t i=0;i<edits.size();++i){auto& e=edits[i];std::sort(e.begin(),e.end(),[](auto& x,auto& y){return x.pos>y.pos;});for(auto& x:e)b.chapters[i].replace(x.pos,x.len,x.value);}
 for(auto& css:b.css)css=rewriteKf8Css(css,resolve,false);
 b.chapterPaths.clear();b.imagePaths.clear();b.cssPaths.clear();return b;
}
}
