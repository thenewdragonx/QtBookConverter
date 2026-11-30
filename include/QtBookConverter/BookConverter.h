#pragma once
#include "c_api.h"
#include <QString>
#include <functional>
#include <QStringList>
namespace QtBookConverter {
enum class Format { Auto, Epub, Fb2, Djvu, Mobi, Azw, Azw3 };
struct BookInfo { QString title, language, identifier; QStringList authors; QString description, publisher, isbn, date, rights, series, seriesIndex; QStringList subjects; };
struct Options { QString input, output; Format from=Format::Auto, to=Format::Auto; bool overwrite=false; const BookInfo *metadataOverride=nullptr; };
struct Result { bool success=false; QString error; };
enum class ErrorCode { Ok=0, InvalidArgument=1, Unsupported=2, InputError=3, OutputExists=4, DecodeError=5, EncodeError=6, OutputError=7, Cancelled=8, InternalError=9 };
struct ExtendedResult { ErrorCode code=ErrorCode::Ok; QString error; bool success() const noexcept { return code==ErrorCode::Ok; } };
using Progress = std::function<bool(int)>;
class QBC_API BookConverter {
public:
 static const char *version() noexcept;
 static QList<Format> supportedFormats();
 static Format detectFormat(const QString &path);
 static bool supported(Format format);
 static ExtendedResult convertEx(const Options &options, const Progress &progress = {});
 static Result convert(const Options &options);
 static Result metadata(const QString &path, BookInfo &info);
};
}
