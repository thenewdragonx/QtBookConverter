#include "imageformat.h"
#include <cassert>
int main(){
 using qbc::imageMime;
 assert(imageMime("\xff\xd8\xff")=="image/jpeg");
 assert(imageMime("\x89PNG\r\n\x1a\n")=="image/png");
 assert(imageMime("GIF87a")=="image/gif");
 assert(imageMime("GIF89a")=="image/gif");
 assert(imageMime("GIF").empty());
 assert(imageMime("\xff\xd8").empty());
 assert(imageMime("<svg/>").empty());
 assert(imageMime("").empty());
}
