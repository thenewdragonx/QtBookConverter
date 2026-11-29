#include "kf8.h"
#include <stdexcept>
namespace qbc { namespace {
void need(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
uint32_t be(std::string_view s,size_t p,size_t n=4){need(p<=s.size()&&n<=s.size()-p,"Truncated KF8 field");uint32_t v=0;while(n--)v=(v<<8)|static_cast<unsigned char>(s[p++]);return v;}
}
uint32_t kf8HeaderRecord(std::string_view f){
 need(f.size()>=78&&f.substr(60,8)=="BOOKMOBI","Not BOOKMOBI");
 auto n=be(f,76,2);need(n>=2&&78+8*n<=f.size(),"Invalid PDB directory");
 size_t prev=78+8*n;for(uint32_t i=0;i<n;++i){auto p=be(f,78+8*i);need(p>=prev&&p<=f.size(),"Invalid PDB offset");prev=p;}
 auto rec=[&](uint32_t i){need(i<n,"Invalid record index");size_t a=be(f,78+8*i),z=i+1<n?be(f,86+8*i):f.size();return f.substr(a,z-a);};
 auto h=rec(0);need(h.size()>=40&&h.substr(16,4)=="MOBI","Missing MOBI header");
 if(be(h,36)==8)return 0;
 auto len=be(h,20);need(len>=116&&len<=h.size()-16,"Invalid MOBI header length");
 if(!(be(h,128)&64))return UINT32_MAX;
 auto ex=h.substr(16+len);need(ex.size()>=12&&ex.substr(0,4)=="EXTH","Invalid EXTH");
 auto sz=be(ex,4),cnt=be(ex,8);need(sz>=12&&sz<=ex.size()&&cnt<=(sz-12)/8,"Invalid EXTH size");ex=ex.substr(0,sz);
 size_t p=12;uint32_t boundary=UINT32_MAX;
 while(cnt--){auto t=be(ex,p),l=be(ex,p+4);need(l>=8&&l<=ex.size()-p,"Invalid EXTH record");if(t==121){need(l==12,"Invalid EXTH 121");auto v=be(ex,p+8);need(boundary==UINT32_MAX||boundary==v,"Conflicting boundaries");boundary=v;}p+=l;}
 if(boundary==UINT32_MAX)return boundary;
 need(boundary>0&&boundary<n-1&&rec(boundary)=="BOUNDARY","Invalid KF8 boundary");
 auto k=rec(boundary+1);need(k.size()>=40&&k.substr(16,4)=="MOBI"&&be(k,36)==8,"Missing second KF8 header");return boundary+1;
}
Kf8Layout inspectKf8(std::string_view f){
 need(f.size()>=78&&f.substr(60,8)=="BOOKMOBI","Not BOOKMOBI");
 auto n=be(f,76,2);need(n>=2&&78+8*n<=f.size(),"Invalid PDB directory");
 std::vector<size_t> offsets;for(uint32_t i=0;i<n;++i){auto p=be(f,78+8*i);need(p>=78+8*n&&p<=f.size()&&(offsets.empty()||p>=offsets.back()),"Invalid PDB offset");offsets.push_back(p);}offsets.push_back(f.size());
 auto rec=[&](uint32_t i){need(i<n,"Invalid KF8 record index");return f.substr(offsets[i],offsets[i+1]-offsets[i]);};
 auto base=kf8HeaderRecord(f);need(base!=UINT32_MAX,"No KF8 header");auto h=rec(base);need(h.size()>=200&&h.substr(16,4)=="MOBI","Missing KF8 header");auto len=be(h,20);need(len>=184&&len<=h.size()-16,"Invalid KF8 header length");need(be(h,36)==8,"Expected MOBI 8");need(be(h,12,2)==0,"DRM unsupported");
 Kf8Layout k{be(h,4),be(h,8,2),be(h,192),be(h,196),{}};
 need(k.textRecords<n-base&&k.textSize<=64u*1024*1024,"Invalid KF8 text size");
 need(k.flowCount>0&&k.flowCount<=65535,"Invalid KF8 flow count");
 if(k.fdstRecord==0xffffffffu){need(k.flowCount==1,"Missing FDST");k.flows.push_back({0,k.textSize});return k;}
 need(k.fdstRecord>k.textRecords,"FDST overlaps text records");need(k.fdstRecord<n-base,"Invalid FDST index");auto d=rec(base+k.fdstRecord);need(d.size()>=12&&d.substr(0,4)=="FDST","Missing FDST signature");auto start=be(d,4),count=be(d,8);need(start>=12&&start<=d.size()&&count==k.flowCount&&count<=(d.size()-start)/8,"Invalid FDST table");uint32_t previous=0;for(uint32_t i=0;i<count;++i){auto a=be(d,start+8*i),b=be(d,start+8*i+4);need(a==previous&&a<=b&&b<=k.textSize,"Invalid FDST range");k.flows.push_back({a,b});previous=b;}need(previous==k.textSize,"Incomplete FDST coverage");return k;
}
}

#include "palmdoc.h"
#include "huffcdic.h"
#include <optional>
#include "kf8trailer.h"
namespace qbc {
std::vector<std::string> extractKf8Flows(std::string_view f){
 auto k=inspectKf8(f); auto n=be(f,76,2);
 auto rec=[&](uint32_t i){need(i<n,"Invalid record");auto a=be(f,78+8*i);size_t b=i+1<n?be(f,78+8*(i+1)):f.size();return f.substr(a,b-a);};
 auto base=kf8HeaderRecord(f);auto h=rec(base);auto compression=be(h,0,2);
 need(compression==1||compression==2||compression==17480,"Unsupported KF8 compression");
 std::optional<HuffCdic> decoder; if(compression==17480){auto first=be(h,112),count=be(h,116);need(first>k.textRecords&&first<n-base&&count<=n-base-first,"Invalid HUFF record range");std::vector<std::string_view> records;for(uint32_t i=0;i<count;++i)records.push_back(rec(base+first+i));decoder.emplace(records);}
 auto flags=be(h,20)>=228?be(h,242,2):0;
 std::string raw;raw.reserve(k.textSize);
 for(uint32_t i=1;i<=k.textRecords;++i){auto r=stripKf8Trailer(rec(base+i),static_cast<uint16_t>(flags));auto remaining=k.textSize-raw.size();if(compression==2)raw+=palmDecode(r,remaining);else if(decoder)raw+=decoder->decode(r,remaining);else{need(r.size()<=remaining,"KF8 text exceeds declared size");raw+=r;}}
 need(raw.size()==k.textSize,"KF8 text length mismatch");
 std::vector<std::string> result;for(auto flow:k.flows)result.push_back(raw.substr(flow.begin,flow.end-flow.begin));return result;
}
}
