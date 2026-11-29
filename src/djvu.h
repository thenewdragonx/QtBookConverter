#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace qbc {
struct DjvuChunk { std::string id; size_t offset, length; };
struct DjvuPage { uint16_t width=0,height=0,dpi=0; uint8_t version=0,flags=0; std::vector<DjvuChunk> chunks; };
struct DjvuDocument { bool bundled=false; bool hasDirectory=false; uint16_t directoryEntries=0; std::vector<DjvuPage> pages; };
// Offsets refer to the original input; no compressed payload is decoded.
DjvuDocument inspectDjvu(std::string_view bytes);
}
