#include "textformat.h"
#include <cassert>
int main(){using namespace qbc;assert(heading("h1")&&heading("h6")&&!heading("h7"));assert(formatTag("ul",false)&&!formatTag("ul",true));assert(formatTag("table",true)&&formatTag("strong",true));assert(!formatTag("script",false));auto e=inlineEmphasis("font-weight: 700; font-style: italic; text-decoration: line-through");assert(e.bold&&e.italic&&e.strike);e=inlineEmphasis("font-weight:bold;font-weight:normal;invalid");assert(!e.bold&&!e.italic&&!e.strike);}
