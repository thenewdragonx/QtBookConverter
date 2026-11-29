#include "imageformat.h"
#include "kf8book.h"
#include "kf8.h"
#include "kf8records.h"
#include "kf8chapters.h"
#include <stdexcept>
namespace qbc { namespace {
void check(bool b){if(!b)throw std::runtime_error("Invalid or unsupported KF8 book");}
uint32_t be(std::string_view s,size_t p){check(p<=s.size()&&s.size()-p>=4);uint32_t v=0;for(int i=0;i<4;++i)v=(v<<8)|static_cast<unsigned char>(s[p+i]);return v;}
}
Kf8Book readKf8Book(std::string_view f){
 auto layout=inspectKf8(f); Kf8Book b; b.flows=extractKf8Flows(f);
 unsigned n=(static_cast<unsigned char>(f[76])<<8)|static_cast<unsigned char>(f[77]);
 auto rec=[&](uint32_t i){check(i<n);size_t a=be(f,78+8*i),z=i+1<n?be(f,86+8*i):f.size();return f.substr(a,z-a);};
 auto base=kf8HeaderRecord(f);auto h=rec(base);check(be(h,28)==65001);auto len=be(h,20);auto p=be(h,84),l=be(h,88);check(p<=h.size()&&l<=h.size()-p);b.title=h.substr(p,l);
 if(be(h,128)&64){auto ex=h.substr(16+len);check(ex.substr(0,4)=="EXTH");auto sz=be(ex,4),cnt=be(ex,8);check(sz>=12&&sz<=ex.size()&&cnt<=(sz-12)/8);ex=ex.substr(0,sz);size_t pos=12;while(cnt--){auto t=be(ex,pos),s=be(ex,pos+4);check(s>=8&&s<=ex.size()-pos);auto v=ex.substr(pos+8,s-8);if(t==100)b.authors.emplace_back(v);if(t==101)b.publisher=v;if(t==103)b.description=v;if(t==104)b.isbn=v;if(t==106)b.date=v;if(t==109)b.rights=v;if(t==112)b.identifier=v;if(t==524)b.language=v;if(t==105)b.subjects.emplace_back(v);if(t==503)b.title=v;if(t==201&&v.size()==4)b.cover=be(v,0);pos+=s;}}
 auto first=be(h,108);uint32_t end=n; if(base){auto legacy=rec(0);first=be(legacy,108);end=base-1;} if(first!=UINT32_MAX){check(first<end&& (base||first>layout.textRecords));for(auto i=first;i<end;++i){auto r=rec(i);if(!imageMime(r).empty())b.images.emplace_back(r);else b.images.emplace_back();}}
 // KF8 fragment and skeleton index pointers, relative to record zero.
 check(len>=248);auto frag=be(h,248),skel=be(h,252);
 auto index=[&](uint32_t i){check(i>layout.textRecords&&i<n-base);auto r=rec(base+i);auto count=be(r,24);check(count<n-base-i);std::vector<std::string_view> records;for(uint32_t j=1;j<=count;++j)records.push_back(rec(base+i+j));return decodeLinkedIndex(r,records);};
 if(frag==UINT32_MAX&&skel==UINT32_MAX)b.chapters.push_back(b.flows.at(0));else{check(frag!=UINT32_MAX&&skel!=UINT32_MAX);b.chapters=decodeKf8Chapters(b.flows.at(0),index(skel),index(frag),&b.locations);}check(!b.chapters.empty());
 // Optional NCX index: malformed navigation must not prevent reading text.
 try {auto ncx=be(h,244);if(ncx!=UINT32_MAX&&ncx>layout.textRecords&&ncx<n-base){auto r=rec(base+ncx);auto count=be(r,24),cn=be(r,52);check(count<n-base-ncx&&cn<n-base-ncx-count);std::vector<std::string_view> strings;for(uint32_t j=0;j<cn;++j)strings.push_back(rec(base+ncx+count+1+j));b.toc=decodeKf8Toc(index(ncx),decodeCncx(strings),b.locations);}}catch(const std::runtime_error&){}
 return b;
}
}
