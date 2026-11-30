#include <QtBookConverter/BookConverter.h>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDebug>
#include <QXmlStreamReader>
#include <QSet>
using namespace QtBookConverter;
int main(int argc,char** argv){
 QCoreApplication app(argc,argv); QTemporaryDir dir;
 if(!dir.isValid())return 1;
 const QStringList extensions={"epub","fb2","mobi","azw","azw3"};
 int failed=0;
 for(int fixtureIndex=0;fixtureIndex<2;++fixtureIndex){
 const auto seed=dir.filePath(QString::number(fixtureIndex)+"-seed.fb2");
 QFile f(seed); if(!f.open(QIODevice::WriteOnly))return 2;
 QByteArray fixture="<FictionBook xmlns:l=\"http://www.w3.org/1999/xlink\"><description><title-info><book-title>Matrix</book-title><author><nickname>Author</nickname></author><coverpage><image l:href=\"#pic\"/></coverpage><lang>ru</lang></title-info></description><body><section><p>MatrixMarker</p><image l:href=\"#pic\"/></section></body><binary id=\"pic\" content-type=\"image/gif\">R0lGODlhAQABAIAAAAAAAP///yH5BAEAAAAALAAAAAABAAEAAAIBRAA7</binary></FictionBook>";
 if(fixtureIndex==1){fixture.replace("<p>MatrixMarker</p>","<title><p>Chapter &amp; Notes</p></title><p>MatrixMarker <strong>BoldMarker</strong> <emphasis>ItalicMarker</emphasis> <a l:href=\"#note1\" type=\"note\">NoteLink</a></p><p id=\"note1\">NoteBody <a l:href=\"https://example.org/\">ExternalLink</a></p>");}
 if(f.write(fixture)!=fixture.size())return 2; f.close();
 for(const auto& ext:extensions){
  auto source=dir.filePath(QString::number(fixtureIndex)+"-source."+ext);
  auto init=BookConverter::convert({seed,source});
  if(!init.success){qWarning()<<"Fixture"<<ext<<init.error; ++failed;continue;}
  for(const auto& target:extensions){
   if(ext==target)continue;
   auto dest=dir.filePath(QString::number(fixtureIndex)+ext+"-to."+target);
   auto cancelled=BookConverter::convertEx({source,dest},[](int n){return n<50;});
   if(cancelled.code!=ErrorCode::Cancelled||QFile::exists(dest))++failed;
   auto r=BookConverter::convert({source,dest});
   BookInfo info;
   bool ok=r.success && BookConverter::metadata(dest,info).success && info.title=="Matrix";
   if(ok){auto back=dir.filePath(QString::number(fixtureIndex)+ext+"-"+target+"-check.fb2");
    ok=BookConverter::convert({dest,back}).success;
    QFile check(back);ok=ok&&check.open(QIODevice::ReadOnly);if(ok){auto bytes=check.readAll();QXmlStreamReader reader(bytes);QSet<QString> ids;QStringList targets;while(!reader.atEnd()){reader.readNext();if(reader.isStartElement()){auto attrs=reader.attributes();auto id=attrs.value("id").toString();if(!id.isEmpty()){if(ids.contains(id))ok=false;ids.insert(id);}if(reader.name()==QStringLiteral("a")||reader.name()==QStringLiteral("image")){auto href=attrs.value("http://www.w3.org/1999/xlink","href").toString();if(href.startsWith('#'))targets.append(href.mid(1));}}}for(const auto& targetId:targets)if(!ids.contains(targetId))ok=false;ok=ok&&!reader.hasError()&&bytes.contains("MatrixMarker")&&bytes.contains("R0lGODlhAQABAIAAAAAAAP///yH5BAEAAAAALAAAAAABAAEAAAIBRAA7")&&bytes.contains("<coverpage><image")&&bytes.count("<image ")>=2;if(fixtureIndex==1)ok=ok&&bytes.contains("<strong>BoldMarker</strong>")&&bytes.contains("<emphasis>ItalicMarker</emphasis>")&&bytes.contains("NoteBody")&&bytes.contains("https://example.org/");}}
   qInfo()<<ext<<"->"<<target<<ok<<r.error; if(!ok)++failed;
  }
 }
 if(fixtureIndex==0){
 auto renamed=dir.filePath("renamed.bin");
 if(!QFile::copy(seed,renamed)||BookConverter::detectFormat(renamed)!=Format::Fb2)++failed;
 if(BookConverter::convert({seed,seed,Format::Auto,Format::Auto,true}).success)++failed;
 if(BookConverter::convert({seed,dir.filePath("out.djvu")}).success)++failed;
 if(BookConverter::supported(Format::Djvu))++failed;
 }
 }
 return failed?1:0;
}
