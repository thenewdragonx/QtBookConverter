#include "kf8.h"
#include <string>
#include <stdexcept>
void put(std::string& s,size_t p,unsigned v,int n=4){while(n--){s[p+n]=char(v);v>>=8;}}
int main(){std::string f(102,0),h(248,0),d(28,0);f.replace(60,8,"BOOKMOBI");put(f,76,3,2);put(f,78,102);put(f,86,350);put(f,94,360);h.replace(16,4,"MOBI");put(h,20,232);put(h,0,1,2);put(h,36,8);put(h,4,10);put(h,8,1,2);put(h,192,2);put(h,196,2);d.replace(0,4,"FDST");put(d,4,12);put(d,8,2);put(d,16,6);put(d,20,6);put(d,24,10);f+=h+std::string(10,'a')+d;auto flows=qbc::extractKf8Flows(f);if(flows.size()!=2||flows[0]!="aaaaaa"||flows[1]!="aaaa")return 3;auto k=qbc::inspectKf8(f);if(k.flows.size()!=2||k.flows[1].begin!=6)return 1;for(size_t p:{size_t(360),size_t(384),size_t(114)}){auto bad=f;bad[p]=char(255);try{qbc::inspectKf8(bad);return 2;}catch(const std::runtime_error&){}}return 0;}
