#include <QtBookConverter/BookConverter.h>
#include <QCoreApplication>
#include <QDebug>
int main(int argc,char **argv){QCoreApplication app(argc,argv);auto a=app.arguments();if(a.size()!=3)return 2;auto r=QtBookConverter::BookConverter::convert({a[1],a[2]});if(!r.success)qCritical()<<r.error;return r.success?0:1;}
