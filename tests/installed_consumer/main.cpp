#include <QtBookConverter/BookConverter.h>
#include <cstring>
int main() {
 using namespace QtBookConverter;
 if (std::strcmp(qbc_version(), "0.8.8.1")) return 1;
 if (!BookConverter::supported(Format::Epub)) return 2;
 auto r = qbc_convert(nullptr, nullptr, QBC_AUTO, QBC_AUTO, 0);
 bool failed = !r.success;
 qbc_free(&r);
 return failed && !r.error ? 0 : 3;
}
