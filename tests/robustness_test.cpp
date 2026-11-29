#include "palmdoc.h"
#include "inflate.h"
#include <random>
#include <stdexcept>
#include <iostream>
using namespace qbc;
// Проверки не отключаются в Release.
void check(bool ok){if(!ok) throw std::runtime_error("Regression failure");}
template<class F> void rejects(F f){bool rejected=false;try{f();}catch(const std::runtime_error&){rejected=true;}check(rejected);}
int main(){
 std::mt19937 rng(88);
 for(unsigned i=0;i<1000;++i){std::string s(i%257,'\0');for(auto& c:s)c=char(rng()&255);auto packed=palmEncode(s);check(palmDecode(packed,s.size())==s);if(!s.empty())rejects([&]{palmDecode(packed,s.size()-1);});}
 rejects([]{palmDecode("\x80",100);}); rejects([]{palmDecode("\x80\x08",100);}); rejects([]{palmDecode("\x03" "a",100);});
 const std::string stored("\x01\x03\x00\xfc\xff" "abc",8);
 check(inflateRaw(stored,3)=="abc");
 for(size_t n=0;n<stored.size();++n)rejects([&]{inflateRaw(std::string_view(stored).substr(0,n),3);});
 rejects([&]{inflateRaw(stored,2);}); rejects([&]{inflateRaw(stored,4);}); rejects([&]{inflateRaw(stored+"x",3);});
 for(unsigned i=0;i<2000;++i){std::string s(i%64,'\0');for(auto& c:s)c=char(rng()&255);size_t size=0;try{size=inflateRaw(s,i%128).size();}catch(const std::runtime_error&){continue;}check(size==i%128); }
 std::cout<<"1000 PalmDOC roundtrips; 2000 malformed/random DEFLATE inputs\n";
}
