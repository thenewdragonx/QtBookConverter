#include "kf8book.h"
#include <stdexcept>
void put(std::string& s,size_t p,unsigned v,int n=4){while(n--){s[p+n]=char(v);v>>=8;}}
int main(){std::string f(102,0),h(264,0),text="<html><body>Test</body></html>",img="GIF89a";f.replace(60,8,"BOOKMOBI");put(f,76,3,2);put(f,78,102);put(f,86,366);put(f,94,366+text.size());h.replace(16,4,"MOBI");put(h,20,248);put(h,0,1,2);put(h,28,65001);put(h,36,8);put(h,4,text.size());put(h,8,1,2);put(h,108,2);put(h,192,0xffffffff);put(h,196,1);put(h,248,0xffffffff);put(h,252,0xffffffff);f+=h+text+img;auto b=qbc::readKf8Book(f);if(b.chapters.size()!=1||b.chapters[0]!=text||b.images.size()!=1||b.images[0]!=img)return 1;put(f,102+248,99);try{qbc::readKf8Book(f);return 2;}catch(const std::runtime_error&){}return 0;}
