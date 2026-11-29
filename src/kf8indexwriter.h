#pragma once
#include "kf8index.h"
namespace qbc {
std::string writeVwi(uint32_t value);
std::string writeTagx(const Kf8TagTable& table);
std::string writeIndexEntry(const Kf8DecodedEntry& entry,const Kf8TagTable& table);
struct Kf8WrittenIndex { std::string header; std::vector<std::string> records; };
Kf8WrittenIndex writeLinkedIndex(const Kf8TagTable&,const std::vector<Kf8DecodedEntry>&);
struct Kf8WrittenCncx { std::vector<std::string> records; std::vector<uint32_t> offsets; };
Kf8WrittenCncx writeCncx(const std::vector<std::string>& strings);
}
