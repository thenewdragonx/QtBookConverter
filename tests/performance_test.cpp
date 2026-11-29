#include "palmdoc.h"
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>
int main(){std::mt19937 rng(42);for(int mode=0;mode<3;++mode){std::string s(1024*1024,'a');for(size_t i=0;i<s.size();++i){if(mode==1)s[i]=char(rng()&255);if(mode==2)s[i]="Chapter text and words. "[i%24];}auto start=std::chrono::steady_clock::now();auto encoded=qbc::palmEncode(s);auto elapsed=std::chrono::steady_clock::now()-start;if(qbc::palmDecode(encoded,s.size())!=s)throw std::runtime_error("Roundtrip failed");std::cout<<mode<<": "<<encoded.size()<<" bytes, "<<std::chrono::duration<double,std::milli>(elapsed).count()<<" ms\n";}}
