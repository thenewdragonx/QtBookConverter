#include "kf8writer.h"
#include "kf8prepare.h"
#include "palmdoc.h"
#include "kf8indexwriter.h"
#include <cstdint>
#include <stdexcept>
#include <algorithm>
namespace qbc { namespace {
constexpr size_t limit=64u*1024*1024;
void require(bool b){if(!b)throw std::runtime_error("KF8 writer: invalid input or size limit");}
void put(std::string& s,size_t p,uint32_t v,int n=4){while(n--){s.at(p+n)=char(v&255);v>>=8;}}
void append(std::string& s,uint32_t v){auto p=s.size();s.resize(p+4);put(s,p,v);}
void join(std::string& s,const std::string& v){require(s.size()<=limit&&v.size()<=limit-s.size());s+=v;}
}
std::string encodeKindleBase32(uint32_t v){std::string s;do{s.insert(s.begin(),"0123456789ABCDEFGHIJKLMNOPQRSTUV"[v%32]);v/=32;}while(v);return s;}
std::string writeKindlePosition(uint32_t fid,uint32_t offset){return "kindle:pos:fid:"+encodeKindleBase32(fid)+":off:"+encodeKindleBase32(offset);}
std::string writeKf8Container(const Kf8WriteInput& input){
 auto b=prepareKf8Input(input);
 require((b.xhtml.empty()!=b.chapters.empty())&&b.xhtml.size()<=limit&&b.chapters.size()<=100000&&b.css.size()<65535&&b.images.size()<65535&&b.cover>=-1&&(b.cover<0||size_t(b.cover)<b.images.size()));
 auto chapters=b.chapters;
 if(chapters.empty()) chapters.push_back(b.xhtml);
 std::string raw;std::vector<Kf8DecodedEntry> sk,fr;
 // Minimal layout: empty skeleton and one complete XHTML fragment per chapter.
 for(const auto& chapter:chapters){require(!chapter.empty());auto start=uint32_t(raw.size());auto i=uint32_t(sk.size());require(chapter.size()<=limit-raw.size());auto len=uint32_t(chapter.size());sk.push_back({std::to_string(i),{{1,{1}},{6,{start,0}}}});fr.push_back({std::to_string(start),{{3,{i}},{4,{0}},{6,{0,len}}}});join(raw,chapter);}
 std::string fdst="FDST";append(fdst,12);append(fdst,1+b.css.size());append(fdst,0);append(fdst,raw.size());
 for(const auto& css:b.css){append(fdst,raw.size());join(raw,css);append(fdst,raw.size());}
 std::vector<std::string> records(1);for(size_t p=0;p<raw.size();p+=4096)records.push_back(palmEncode(std::string_view(raw).substr(p,4096)));
 auto count=records.size()-1; auto fdstIndex=records.size();records.push_back(fdst);
 uint32_t frag=UINT32_MAX,skel=UINT32_MAX,ncx=UINT32_MAX;
 if(!sk.empty()){
 auto addIndex=[&](const Kf8TagTable& t,const std::vector<Kf8DecodedEntry>& e){auto idx=uint32_t(records.size());auto w=writeLinkedIndex(t,e);records.push_back(std::move(w.header));for(auto& r:w.records)records.push_back(std::move(r));return idx;};
 skel=addIndex({1,{{1,1,1,false},{6,2,2,false},{0,0,0,true}}},sk);
 frag=addIndex({1,{{3,1,1,false},{4,1,2,false},{6,2,4,false},{0,0,0,true}}},fr);
 }
 auto toc=b.toc;
 if(toc.empty()) for(uint32_t i=0;i<chapters.size();++i) toc.push_back({chapters.size()==1&&!b.title.empty()?b.title:"Chapter "+std::to_string(i+1),i,0,0});
 require(toc.size()<=100000);
 std::vector<std::string> names;std::vector<Kf8DecodedEntry> nav;
 for(size_t i=0;i<toc.size();++i){const auto& t=toc[i];require(!t.title.empty()&&t.chapter<chapters.size()&&t.offset<chapters[t.chapter].size()&&t.depth<=64&&(i?t.depth<=toc[i-1].depth+1:t.depth==0));require((static_cast<unsigned char>(chapters[t.chapter][t.offset])&0xc0)!=0x80);names.push_back(t.title);}
 auto strings=writeCncx(names);
 for(size_t i=0;i<toc.size();++i){const auto& t=toc[i];nav.push_back({std::to_string(i),{{3,{strings.offsets[i]}},{4,{t.depth}},{6,{t.chapter,t.offset}}}});}
 auto index=writeLinkedIndex({1,{{3,1,1,false},{4,1,2,false},{6,2,4,false},{0,0,0,true}}},nav);
 ncx=uint32_t(records.size());put(index.header,52,strings.records.size());records.push_back(std::move(index.header));for(auto& r:index.records)records.push_back(std::move(r));for(auto& r:strings.records)records.push_back(std::move(r));
 auto firstImage=b.images.empty()?UINT32_MAX:uint32_t(records.size());
 for(const auto& image:b.images){require(!image.empty()&&image.size()<=limit);records.push_back(image);}
 records.emplace_back("\xe9\x8e\x0d\x0a",4);require(records.size()<=65535);
 std::string h(16+264,0);put(h,0,2,2);put(h,4,raw.size());put(h,8,count,2);put(h,10,4096,2);h.replace(16,4,"MOBI");put(h,20,264);put(h,24,2);put(h,28,65001);put(h,32,123456);put(h,36,8);
 for(size_t p=40;p<=80;p+=4)put(h,p,UINT32_MAX);
 put(h,92,9);put(h,104,8);put(h,108,firstImage);put(h,128,64);put(h,168,UINT32_MAX);put(h,176,UINT32_MAX);put(h,184,UINT32_MAX);put(h,192,fdstIndex);put(h,196,1+b.css.size());put(h,244,ncx);put(h,248,frag);put(h,252,skel);put(h,256,UINT32_MAX);put(h,260,UINT32_MAX);
 std::string ex="EXTH";append(ex,0);append(ex,0);uint32_t n=0;
 auto add=[&](uint32_t type,const std::string& v){if(v.empty())return;require(v.size()<=limit-8);append(ex,type);append(ex,v.size()+8);join(ex,v);++n;};
 for(const auto& a:b.authors)add(100,a);
 add(101,b.publisher);add(103,b.description);add(503,b.title);add(104,b.isbn);add(106,b.date);add(109,b.rights);add(112,b.identifier);add(524,b.language);for(const auto& s:b.subjects)add(105,s);
 if(b.cover>=0){std::string v;append(v,b.cover);add(201,v);}
 while(ex.size()%4)ex+='\0';
 put(ex,4,ex.size());put(ex,8,n);join(h,ex);put(h,84,h.size());put(h,88,b.title.size());join(h,b.title);records[0]=std::move(h);
 std::string out(78+8*records.size()+2,0);out.replace(0,std::min<size_t>(31,b.title.size()),b.title.substr(0,31));out.replace(60,8,"BOOKMOBI");put(out,68,records.size()+1);put(out,76,records.size(),2);
 for(size_t i=0;i<records.size();++i){put(out,78+8*i,out.size());put(out,82+8*i,i+1);join(out,records[i]);}return out;
}
}
