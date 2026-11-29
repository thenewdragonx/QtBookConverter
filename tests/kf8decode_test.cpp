#include "kf8index.h"
#include <stdexcept>
#include <iostream>
using namespace qbc;
void check(bool b){if(!b)throw std::runtime_error("test failed");}
int main(){size_t p=0;check(readVwi(std::string_view("\x01\x80",2),p)==128&&p==2);
 Kf8TagTable t{1,{{1,1,3,false},{2,2,4,false},{0,0,0,true}}};
 auto e=decodeIndexEntry(std::string("\x01" "A" "\x05\x87\x88\x89",6),t);check(e.label=="A"&&e.values.size()==2&&e.values[1].second[1]==9);
 auto b=decodeIndexEntry(std::string("\x00\x03\x82\x81\x82",5),t);check(b.values[0].second.size()==2);
 bool failed=false;try{p=0;readVwi("\x01",p);}catch(...){failed=true;}check(failed);
 failed=false;try{decodeIndexEntry(std::string("\x00\x03\x82\x81",4),t);}catch(...){failed=true;}check(failed);
 std::cout<<"5 checks passed\n";}
