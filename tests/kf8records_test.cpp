#include "kf8records.h"
#include <stdexcept>
#include <iostream>
using namespace qbc;
void check(bool b){if(!b)throw std::runtime_error("test failed");}
template<class F> void rejects(F f){bool b=false;try{f();}catch(const std::runtime_error&){b=true;}check(b);}
void put(std::string& s,size_t p,unsigned v){for(int i=3;i>=0;--i){s[p+i]=char(v);v>>=8;}}
int main(){
 auto m=decodeCncx({std::string_view("\x83" "abc" "\x81" "x",6),std::string_view("\x81" "z",2)});check(m.at(0)=="abc"&&m.at(4)=="x"&&m.at(65536)=="z");
 rejects([]{decodeCncx({"\x85" "a"});});
 auto c=reconstructChapters("<p></p><b></b>",{{0,7,{{3,"hi"}}},{7,7,{{3,"bye"}}}});check(c[0]=="<p>hi</p>"&&c[1]=="<b>bye</b>");
 rejects([]{reconstructChapters("abc",{{2,2,{}}});});
 std::string h(28,'\0');h.replace(0,4,"INDX");put(h,4,28);put(h,24,1);std::string t(20,'\0');t.replace(0,4,"TAGX");put(t,4,20);put(t,8,1);t[12]=1;t[13]=1;t[14]=1;t[19]=1;h+=t;
 std::string r(28,'\0');r.replace(0,4,"INDX");put(r,4,28);put(r,20,32);put(r,24,1);r.append("\x01" "a" "\x01\x85",4);r.append("IDXT\0\x1c",6);auto e=decodeLinkedIndex(h,{r});check(e.size()==1&&e[0].label=="a"&&e[0].values[0].second[0]==5);rejects([&]{decodeLinkedIndex(h,{});});std::cout<<"6 checks passed\n";
}
