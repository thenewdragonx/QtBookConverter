#include "kf8index.h"
#include <stdexcept>
#include <string>
void put(std::string& s,size_t p,unsigned v,int n=4){while(n--){s[p+n]=char(v);v>>=8;}}
int main(){std::string t(20,0);t.replace(0,4,"TAGX");put(t,4,20);put(t,8,1);t[12]=1;t[13]=1;t[14]=3;t[19]=1;auto tags=qbc::parseTagx(t);if(tags.tags.size()!=2)return 1;
std::string i(44,0);i.replace(0,4,"INDX");put(i,4,28);put(i,20,36);put(i,24,2);i.replace(28,8,"abcdEFGH");i.replace(36,4,"IDXT");put(i,40,28,2);put(i,42,32,2);auto entries=qbc::indexEntries(i);if(entries.size()!=2||entries[1]!="EFGH")return 2;
if(qbc::assembleSkeleton("<p></p>",{{3,"Hello"},{3,"!"}})!="<p>Hello!</p>")return 3;
try{qbc::assembleSkeleton("a",{{2,"b"}});return 4;}catch(const std::runtime_error&){}
try{qbc::parseTagx(t.substr(0,19));return 5;}catch(const std::runtime_error&){}
put(i,42,27,2);try{qbc::indexEntries(i);return 6;}catch(const std::runtime_error&){}return 0;}
