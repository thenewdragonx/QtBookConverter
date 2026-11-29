#pragma once
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QList>
namespace qbc { struct Mobi {QString title; QStringList authors; QString description,publisher; QByteArray html; QList<QByteArray> images; int cover=-1; QString asin;
 QString isbn, date, rights, language, identifier; QStringList subjects;}; Mobi readMobi(const QByteArray&); QByteArray writeMobi(const Mobi&); }
