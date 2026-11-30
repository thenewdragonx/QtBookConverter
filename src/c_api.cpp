#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QtBookConverter/BookConverter.h>
#include <cstdlib>
#include <cstring>
using namespace QtBookConverter;
static char *copy(const QByteArray &s){auto p=static_cast<char*>(std::malloc(s.size()+1));if(p)std::memcpy(p,s.constData(),s.size()+1);return p;}
qbc_result qbc_convert(const char *i,const char *o,qbc_format f,qbc_format t,int overwrite){try{if(!i||!o)return {0,copy("Null argument")};auto r=BookConverter::convert({QString::fromUtf8(i),QString::fromUtf8(o),static_cast<Format>(f),static_cast<Format>(t),overwrite!=0});return {r.success?1:0,r.success?nullptr:copy(r.error.toUtf8())};}catch(...){return {0,nullptr};}}
void qbc_free(qbc_result *r){if(r){std::free(r->error);*r={};}}
const char *qbc_version(){return "0.9.1";}
const char *BookConverter::version() noexcept { return qbc_version(); }
QList<Format> BookConverter::supportedFormats(){return {Format::Epub,Format::Fb2,Format::Mobi,Format::Azw,Format::Azw3};}
int qbc_supported(qbc_format f){return BookConverter::supported(static_cast<Format>(f))?1:0;}
qbc_format qbc_detect_format(const char *p){try{return p?static_cast<qbc_format>(BookConverter::detectFormat(QString::fromUtf8(p))):QBC_AUTO;}catch(...){return QBC_AUTO;}}
qbc_result qbc_convert_with_metadata(const char *i,const char *o,qbc_format f,qbc_format t,int overwrite,const char *json){
 try {
  if(!json)return qbc_convert(i,o,f,t,overwrite);
  if(!i||!o)return {0,copy("Null argument")};
  QJsonParseError err; auto doc=QJsonDocument::fromJson(QByteArray(json),&err);
  if(err.error!=QJsonParseError::NoError||!doc.isObject())return {0,copy("Invalid metadata JSON")};
  auto obj=doc.object(); BookInfo b;
  struct Field { const char *key; QString BookInfo::*member; };
  for(auto field: {Field{"title",&BookInfo::title},Field{"language",&BookInfo::language},Field{"identifier",&BookInfo::identifier},Field{"description",&BookInfo::description},Field{"publisher",&BookInfo::publisher},Field{"isbn",&BookInfo::isbn},Field{"date",&BookInfo::date},Field{"rights",&BookInfo::rights},Field{"series",&BookInfo::series},Field{"seriesIndex",&BookInfo::seriesIndex}}){
   auto v=obj.value(QString::fromLatin1(field.key)); if(!v.isUndefined()&&!v.isString())return {0,copy("Invalid metadata field type")}; b.*(field.member)=v.toString();
  }
  for(auto key:{"authors","subjects"}){auto v=obj.value(QString::fromLatin1(key));if(v.isUndefined())continue;if(!v.isArray())return {0,copy("Invalid metadata array")};auto &list=std::strcmp(key,"authors")==0?b.authors:b.subjects;for(auto item:v.toArray()){if(!item.isString())return {0,copy("Invalid metadata array item")};list.append(item.toString());}}
  auto r=BookConverter::convert({QString::fromUtf8(i),QString::fromUtf8(o),static_cast<Format>(f),static_cast<Format>(t),overwrite!=0,&b});return {r.success?1:0,r.success?nullptr:copy(r.error.toUtf8())};
 }catch(...){return {0,nullptr};}
}

qbc_result qbc_metadata_json(const char *input, char **json){
 if(!json)return {0,copy("Null output")};
 *json=nullptr;
 try {
  if(!input)return {0,copy("Null input")};
  BookInfo b;auto r=BookConverter::metadata(QString::fromUtf8(input),b);
  if(!r.success)return {0,copy(r.error.toUtf8())};
  QJsonObject o{{"title",b.title},{"language",b.language},{"identifier",b.identifier},{"authors",QJsonArray::fromStringList(b.authors)},{"description",b.description},{"publisher",b.publisher},{"isbn",b.isbn},{"date",b.date},{"rights",b.rights},{"series",b.series},{"seriesIndex",b.seriesIndex},{"subjects",QJsonArray::fromStringList(b.subjects)}};
  *json=copy(QJsonDocument(o).toJson(QJsonDocument::Compact));
  return {*json?1:0,nullptr};
 }catch(...){return {0,nullptr};}
}
void qbc_free_string(char *value){std::free(value);}

qbc_error_code qbc_convert_ex(const char *i,const char *o,qbc_format f,qbc_format t,int overwrite,qbc_progress_callback progress,void *user,qbc_result *result){
 if(!result)return QBC_INVALID_ARGUMENT;
 *result={};
 try {
  if(!i||!o){result->error=copy("Null argument");return QBC_INVALID_ARGUMENT;}
  Progress cb;if(progress)cb=[=](int n){return progress(n,user)!=0;};
  auto r=BookConverter::convertEx({QString::fromUtf8(i),QString::fromUtf8(o),static_cast<Format>(f),static_cast<Format>(t),overwrite!=0},cb);
  result->success=r.success()?1:0;
  if(!r.success())result->error=copy(r.error.toUtf8());
  return static_cast<qbc_error_code>(r.code);
 }catch(...){return QBC_INTERNAL_ERROR;}
}
