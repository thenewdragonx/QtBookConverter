#pragma once
#include "djvu.h"
namespace qbc {
enum class DjvuTextStatus { Missing, Plain, Compressed };
struct DjvuPageText { DjvuTextStatus status=DjvuTextStatus::Missing; std::string text; };
// TXTa: 24-bit big-endian text length, UTF-8 bytes, optional zone data.
std::string decodeDjvuText(std::string_view payload);
std::vector<DjvuPageText> extractDjvuText(std::string_view document);
}
