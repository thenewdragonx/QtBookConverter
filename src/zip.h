#pragma once
#include <QByteArray>
#include <QMap>
#include <QString>
namespace qbc {
using Entries=QMap<QString,QByteArray>;
QByteArray zip(const Entries &entries);
Entries unzip(const QByteArray &bytes);
}
