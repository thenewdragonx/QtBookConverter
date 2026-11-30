#include "workcontrol.h"
#include "palmdoc.h"
#include <stdexcept>
#include <array>
#include <algorithm>
#include <limits>
namespace qbc {
std::string palmDecode(std::string_view s,size_t limit){std::string o; o.reserve(std::min(s.size(),limit)); size_t i=0; auto get=[&](){if(i==s.size())throw std::runtime_error("Truncated PalmDOC");return (unsigned char)s[i++];};auto put=[&](char c){if(o.size()>=limit)throw std::runtime_error("PalmDOC output limit");o+=c;};while(i<s.size()){checkpoint();unsigned c=get();if(c>=1&&c<=8){while(c--)put(get());}else if(c<128)put(c);else if(c>=192){put(' ');put(c^128);}else{unsigned v=(c<<8)|get(),d=(v>>3)&2047,n=(v&7)+3;if(!d||d>o.size())throw std::runtime_error("Invalid PalmDOC distance");while(n--)put(o[o.size()-d]);}}return o;}
std::string palmEncode(std::string_view s){std::string o; o.reserve(s.size());
// Цепочки хешей трёх байтов; кольцо ограничивает память независимо от входа.
constexpr size_t none=std::numeric_limits<size_t>::max();
std::array<size_t,4096> heads; heads.fill(none);
std::array<size_t,2048> prev; prev.fill(none);
auto hash=[&](size_t p){return ((unsigned(static_cast<unsigned char>(s[p]))*251u+static_cast<unsigned char>(s[p+1]))*251u+static_cast<unsigned char>(s[p+2]))&4095u;};
size_t indexed=0;
for(size_t i=0;i<s.size();){checkpoint();
 while(indexed<i){if(s.size()-indexed>=3){auto h=hash(indexed);prev[indexed%2048]=heads[h];heads[h]=indexed;}++indexed;}
 size_t best=0,dist=0;
 for(size_t p=s.size()-i>=3?heads[hash(i)]:none;p!=none&&p<i&&i-p<=2047;p=prev[p%2048]){size_t d=i-p;size_t n=0;while(n<10&&i+n<s.size()&&s[i+n]==s[i+n-d])++n;if(n>best){best=n;dist=d;if(n==10)break;}}if(best>=3){unsigned v=0x8000|(unsigned(dist)<<3)|unsigned(best-3);o+=char(v>>8);o+=char(v);i+=best;continue;}unsigned c=(unsigned char)s[i];if(c==' '&&i+1<s.size()&&(unsigned char)s[i+1]>=64&&(unsigned char)s[i+1]<=127){o+=char((unsigned char)s[i+1]^128);i+=2;}else if(c==0||(c>=9&&c<=127)){o+=s[i++];}else{size_t n=1;while(n<8&&i+n<s.size()){unsigned b=(unsigned char)s[i+n];if(b==0||(b>=9&&b<=127))break;++n;}o+=char(n);o.append(s.substr(i,n));i+=n;}}return o;}
}
