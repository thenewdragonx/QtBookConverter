#include "kf8.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
int main(int argc,char**argv){if(argc!=2)return 2;try{std::ifstream f(argv[1],std::ios::binary);if(!f)return 2;std::string s((std::istreambuf_iterator<char>(f)),{});auto k=qbc::inspectKf8(s);std::cout<<"Text bytes: "<<k.textSize<<"\n";for(auto r:k.flows)std::cout<<r.begin<<" "<<r.end<<"\n";return 0;}catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
