#pragma once
#include <string_view>
#include <cstdint>
namespace qbc {
// Remove MOBI trailing entries and overlapping UTF-8 bytes before decompression.
std::string_view stripKf8Trailer(std::string_view record, uint16_t flags);
}
