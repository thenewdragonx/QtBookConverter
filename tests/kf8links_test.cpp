#include "kf8links.h"
#include <cassert>
int main(){using namespace qbc;assert(kindleFlow("kindle:flow:000A?mime=text/css")==10);assert(kindleEmbed("kindle:embed:0010?mime=image/png")==32);assert(!kindleFlow("kindle:flow:"));assert(!kindleFlow("kindle:flow:W"));assert(!kindleEmbed("https://example.com"));assert(!kindleFlow("kindle:flow:VVVVVVVVVV"));}
