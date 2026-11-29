#include "palmdoc.h"
#include <random>
#include <iostream>
int main(){std::mt19937 rng(123);for(int n=0;n<100;++n){std::string s;for(int i=0;i<n*41;++i)s+=char(rng()%256);auto c=qbc::palmEncode(s);if(qbc::palmDecode(c,s.size())!=s)return 1;}std::string s(4096,'a');auto c=qbc::palmEncode(s);if(c.size()>=s.size()/2||qbc::palmDecode(c,s.size())!=s)return 2;try{qbc::palmDecode("\x80\x00",10);return 3;}catch(...){}std::cout<<"PalmDOC: 100 random round trips, repetitive data, invalid distance passed\n";}
