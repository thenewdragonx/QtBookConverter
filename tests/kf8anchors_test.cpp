#include "kf8anchors.h"
#include <cassert>
int main(){
 std::vector<std::string> c={"<html><body><a href='kindle:pos:fid:0:off:0'>go</a><a href='kindle:pos:fid:9:off:0'>bad</a></body></html>","<html><body><!-- <p>fake</p> --><p title='a>b'>Привет</p></body></html>"};
 auto p=c[1].find("Привет")+1;assert(qbc::restoreKf8Anchors(c,{{1,p,2}})==1);assert(c[0].find("kf8-2.xhtml#qbc-kf8-1")!=std::string::npos);assert(c[1].find("<p id=\"qbc-kf8-1\" title='a>b'>Привет")!=std::string::npos);assert(c[0].find("fid:9")!=std::string::npos);
 std::vector<std::string> d={"<body><a href='kindle:pos:fid:0:off:0'>go</a><p id='old'>text</p></body>"};p=d[0].find("text");assert(qbc::restoreKf8Anchors(d,{{0,p,4}})==1);assert(d[0].find("kf8-1.xhtml#old")!=std::string::npos);
 std::vector<std::string> e={"<body><p>chapter</p></body>"};std::vector<std::string> ids;auto off=e[0].find("chapter");qbc::restoreKf8Anchors(e,{},{{"Title",0,qbc::Kf8Target{0,off}}},&ids);assert(ids.size()==1&&!ids[0].empty());assert(e[0].find(ids[0])!=std::string::npos);
}
