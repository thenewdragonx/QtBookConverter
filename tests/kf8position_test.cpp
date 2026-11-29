#include "kf8links.h"
#include <cassert>
int main(){using qbc::kindlePosition;auto p=kindlePosition("kindle:pos:fid:000A:off:0010");assert(p&&p->fid==10&&p->offset==32);p=kindlePosition("kindle:pos:fid:0:off:0");assert(p&&p->fid==0&&p->offset==0);for(auto s:{"kindle:pos:fid::off:1","kindle:pos:fid:1:off:","kindle:pos:fid:W:off:1","kindle:pos:fid:1:off:VVVVVVVV","kindle:pos:fid:1:off:1?x","kindle:pos:fid:1","https://example.com"})assert(!kindlePosition(s));}
