#pragma once
#include "c_api.h"
#include <QString>
#include <QStringList>
namespace QtBookConverter {
enum class Format { Auto, Epub, Fb2, Djvu, Mobi, Azw, Azw3 };
struct BookInfo { QString title, language, identifier; QStringList authors; QString description, publisher, isbn, date, rights, series, seriesIndex; QStringList subjects; };
struct Options { QString input, output; Format from=Format::Auto, to=Format::Auto; bool overwrite=false; const BookInfo *metadataOverride=nullptr; };
struct Result { bool success=false; QString error; };
class QBC_API BookConverter {
public:
 static const char *version() noexcept;
 static QList<Format> supportedFormats();
 static Format detectFormat(const QString &path);
 static bool supported(Format format);
 static Result convert(const Options &options);
 static Result metadata(const QString &path, BookInfo &info);
};
}
