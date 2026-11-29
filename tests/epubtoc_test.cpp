#include "epubtoc.h"
#include <cassert>
#include <stdexcept>
int main(){auto n=qbc::epubNavigation({{"A & B","text.xhtml#a",0},{"Child","text.xhtml#b",1},{"Next","text.xhtml#c",0}},"uid","Title");assert(n.list=="<ol><li><a href=\"text.xhtml#a\">A &amp; B</a><ol><li><a href=\"text.xhtml#b\">Child</a></li></ol></li><li><a href=\"text.xhtml#c\">Next</a></li></ol>");assert(n.ncx.find("</navPoint></navPoint><navPoint")!=std::string::npos);try{qbc::epubNavigation({{"bad","x",2}},"u","t");return 1;}catch(const std::runtime_error&){} }
