#include <algorithm>
#include <QtBookConverter/BookConverter.h>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QFileInfo>
#include <future>
#include <vector>
#include <cassert>
using namespace QtBookConverter;
int main(int argc,char **argv){
 QCoreApplication app(argc,argv); QTemporaryDir dir; assert(dir.isValid());
 auto in=dir.filePath("input.fb2"),out=dir.filePath("output.epub");
 QFile f(in);assert(f.open(QIODevice::WriteOnly));assert(f.write("<FictionBook><description><title-info><book-title>Test</book-title></title-info></description><body><section><p>Text</p></section></body></FictionBook>")>0);f.close();
 assert(BookConverter::convertEx({{},out}).code==ErrorCode::InvalidArgument);
 assert(BookConverter::convertEx({dir.filePath("missing.fb2"),out}).code==ErrorCode::InputError);
 assert(BookConverter::convertEx({in,out,Format::Fb2,Format::Djvu}).code==ErrorCode::Unsupported);
 for(int stop:{0,10,50,85,95}){auto r=BookConverter::convertEx({in,out},[=](int n){return n!=stop;});assert(r.code==ErrorCode::Cancelled);assert(!QFileInfo::exists(out));}
 std::vector<int> steps;assert(BookConverter::convertEx({in,out},[&](int n){steps.push_back(n);return n!=100;}).success());steps.erase(std::unique(steps.begin(),steps.end()),steps.end());assert((steps==std::vector<int>{0,10,50,85,95,100}));
 assert(BookConverter::convertEx({in,out}).code==ErrorCode::OutputExists);
 QFile old(out);assert(old.open(QIODevice::ReadOnly));auto bytes=old.readAll();old.close();
 assert(BookConverter::convertEx({in,out,Format::Auto,Format::Auto,true},[](int n){return n!=95;}).code==ErrorCode::Cancelled);
 assert(old.open(QIODevice::ReadOnly));assert(old.readAll()==bytes);old.close();
 std::vector<std::future<bool>> jobs;
 for(int j=0;j<32;++j){auto path=dir.filePath(QString("parallel-%1.epub").arg(j));jobs.push_back(std::async(std::launch::async,[in,path]{auto a=in.toUtf8(),b=path.toUtf8();qbc_result r{};auto code=qbc_convert_ex(a.constData(),b.constData(),QBC_FB2,QBC_EPUB,0,nullptr,nullptr,&r);bool ok=code==QBC_OK&&r.success;qbc_free(&r);BookInfo info;return ok&&BookConverter::metadata(path,info).success&&info.title=="Test";}));}
 for(auto &job:jobs)assert(job.get());
 qbc_result r{};auto a=in.toUtf8(),b=dir.filePath("cancel.epub").toUtf8();int count=0;
 assert(qbc_convert_ex(a.constData(),b.constData(),QBC_FB2,QBC_EPUB,0,[](int n,void *u)->int{++*static_cast<int*>(u);return n<50;},&count,&r)==QBC_CANCELLED);assert(count>=3&&!r.success);qbc_free(&r);
}
