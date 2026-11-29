#include "kf8trailer.h"
#include <stdexcept>
#include <string>
int main(){using qbc::stripKf8Trailer;
 if(stripKf8Trailer("abc",0)!="abc")return 1;
 if(stripKf8Trailer("abc\x82\x82",2)!="abc")return 2;
 if(stripKf8Trailer(std::string_view("abc\x00",4),1)!="abc")return 3;
 if(stripKf8Trailer(std::string_view("abc\x00\x81\x81",6),7)!="abc")return 4;
 for(auto s:{"abc\x87","abc","abc\x80"}){try{stripKf8Trailer(s,2);return 5;}catch(const std::runtime_error&){}}
 return 0;
}
