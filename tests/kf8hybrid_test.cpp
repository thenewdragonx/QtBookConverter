#include "kf8.h"
#include "kf8book.h"
#include <stdexcept>
#include <iostream>
void put(std::string& s,size_t p,unsigned v,int n=4){while(n--){s.at(p+n)=char(v);v>>=8;}}
std::string pdb(const std::vector<std::string>& r){std::string f(78+8*r.size(),0);f.replace(60,8,"BOOKMOBI");put(f,76,r.size(),2);for(size_t i=0;i<r.size();++i){put(f,78+8*i,f.size());f+=r[i];}return f;}
int main(){std::string old(272,0),h(264,0),text="<html><body>New</body></html>";old.replace(16,4,"MOBI");put(old,20,232);put(old,36,6);put(old,108,2);put(old,128,64);old.replace(248,4,"EXTH");put(old,252,24);put(old,256,1);put(old,260,121);put(old,264,12);put(old,268,3);h.replace(16,4,"MOBI");put(h,20,248);put(h,0,1,2);put(h,28,65001);put(h,36,8);put(h,4,text.size());put(h,8,1,2);put(h,108,UINT32_MAX);put(h,192,UINT32_MAX);put(h,196,1);put(h,248,UINT32_MAX);put(h,252,UINT32_MAX);auto f=pdb({old,"old","GIF89a","BOUNDARY",h,text});if(qbc::kf8HeaderRecord(f)!=4)return 1;auto b=qbc::readKf8Book(f);if(b.chapters.at(0)!=text||b.images.at(0)!="GIF89a")return 2;auto bad=pdb({old,"old","GIF89a","BROKEN!!",h,text});try{qbc::kf8HeaderRecord(bad);return 3;}catch(const std::runtime_error&){}put(old,268,UINT32_MAX);if(qbc::kf8HeaderRecord(pdb({old,"old"}))!=UINT32_MAX)return 4;std::cout<<"hybrid checks passed\n";}
