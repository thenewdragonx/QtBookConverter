#include "kf8indexwriter.h"
#include "kf8records.h"
#include <stdexcept>
#include <iostream>
using namespace qbc;
void check(bool b){if(!b)throw std::runtime_error("test failed");}
int main(){for(uint32_t v:{0u,127u,128u,16383u,16384u,UINT32_MAX}){auto s=writeVwi(v);size_t p=0;check(readVwi(s,p)==v&&p==s.size());}
 Kf8TagTable t{2,{{1,1,3,false},{6,2,4,false},{0,0,0,true},{3,1,1,false},{0,0,0,true}}};
 Kf8DecodedEntry e{"chapter",{{1,{1,128,UINT32_MAX}},{6,{0,123}},{3,{2}}}};auto d=decodeIndexEntry(writeIndexEntry(e,t),parseTagx(writeTagx(t)));check(d.label==e.label&&d.values==e.values);
 std::vector<Kf8DecodedEntry> entries(10000,e);auto w=writeLinkedIndex(t,entries);std::vector<std::string_view> views;for(auto& r:w.records)views.push_back(r);auto all=decodeLinkedIndex(w.header,views);check(views.size()>1&&all.size()==entries.size());for(auto& x:all)check(x.label==e.label&&x.values==e.values);
 auto c=writeCncx({"",std::string(40000,'x'),std::string(40000,'y'),"Глава"});views.clear();for(auto& r:c.records)views.push_back(r);auto m=decodeCncx(views);check(views.size()==2&&m.at(c.offsets[0]).empty()&&m.at(c.offsets[3])=="Глава");
 bool rejected=false;try{writeIndexEntry({"x",{{99,{1}}}},t);}catch(const std::runtime_error&){rejected=true;}check(rejected);std::cout<<"VWI, TAGX, INDX, IDXT, CNCX round trips passed\n";}
