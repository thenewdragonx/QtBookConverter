#pragma once
#include <string_view>
#include <string>
#include <vector>
#include <cstdint>
#include <utility>
namespace qbc {
struct Kf8Tag { unsigned id, values, mask; bool end; };
struct Kf8TagTable { unsigned controls; std::vector<Kf8Tag> tags; };
Kf8TagTable parseTagx(std::string_view bytes);
std::vector<std::string_view> indexEntries(std::string_view record);
struct Kf8Fragment { size_t offset; std::string_view bytes; };
// Offsets are relative to the original skeleton, not the growing result.
std::string assembleSkeleton(std::string_view skeleton, const std::vector<Kf8Fragment>& fragments);
}
namespace qbc {
struct Kf8DecodedEntry { std::string label; std::vector<std::pair<unsigned,std::vector<uint32_t>>> values; };
uint32_t readVwi(std::string_view bytes, size_t& pos);
Kf8DecodedEntry decodeIndexEntry(std::string_view bytes, const Kf8TagTable& table);
}
