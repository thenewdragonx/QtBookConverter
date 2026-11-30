#include <QtBookConverter/BookConverter.h>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDebug>
using namespace QtBookConverter;
int main(int argc,char** argv){
 QCoreApplication app(argc,argv); QTemporaryDir dir;
 if(!dir.isValid())return 1;
 const QStringList extensions={"epub","fb2","mobi","azw","azw3"};
 const auto seed=dir.filePath("seed.fb2");
 QFile f(seed); if(!f.open(QIODevice::WriteOnly))return 2;
 const QByteArray fixture="<FictionBook xmlns:l=\"http://www.w3.org/1999/xlink\"><description><title-info><book-title>Matrix</book-title><author><nickname>Author</nickname></author><coverpage><image l:href=\"#pic\"/></coverpage><lang>ru</lang></title-info></description><body><section><p>MatrixMarker</p><image l:href=\"#pic\"/></section></body><binary id=\"pic\" content-type=\"image/gif\">R0lGODlhAQABAIAAAAAAAP///yH5BAEAAAAALAAAAAABAAEAAAIBRAA7</binary></FictionBook>";
 if(f.write(fixture)!=fixture.size())return 2; f.close();
 int failed=0;
 for(const auto& ext:extensions){
  auto source=dir.filePath("source."+ext);
  auto init=BookConverter::convert({seed,source});
  if(!init.success){qWarning()<<"Fixture"<<ext<<init.error; ++failed;continue;}
  for(const auto& target:extensions){
   if(ext==target)continue;
   auto dest=dir.filePath(ext+"-to."+target);
   auto cancelled=BookConverter::convertEx({source,dest},[](int n){return n<50;});
   if(cancelled.code!=ErrorCode::Cancelled||QFile::exists(dest))++failed;
   auto r=BookConverter::convert({source,dest});
   BookInfo info;
   bool ok=r.success && BookConverter::metadata(dest,info).success && info.title=="Matrix";
   if(ok){auto back=dir.filePath(ext+"-"+target+"-check.fb2");
    ok=BookConverter::convert({dest,back}).success;
    QFile check(back);ok=ok&&check.open(QIODevice::ReadOnly);if(ok){auto bytes=check.readAll();ok=bytes.contains("MatrixMarker")&&bytes.contains("R0lGODlhAQABAIAAAAAAAP///yH5BAEAAAAALAAAAAABAAEAAAIBRAA7")&&bytes.contains("<coverpage><image")&&bytes.count("<image ")>=2;}}
   qInfo()<<ext<<"->"<<target<<ok<<r.error; if(!ok)++failed;
  }
 }
 auto renamed=dir.filePath("renamed.bin");
 if(!QFile::copy(seed,renamed)||BookConverter::detectFormat(renamed)!=Format::Fb2)++failed;
 if(BookConverter::convert({seed,seed,Format::Auto,Format::Auto,true}).success)++failed;
 if(BookConverter::convert({seed,dir.filePath("out.djvu")}).success)++failed;
 if(BookConverter::supported(Format::Djvu))++failed;
 return failed?1:0;
}
