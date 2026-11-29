#pragma once
#include <string_view>
#include <optional>
#include <cstdint>
namespace qbc {
// Resolve only explicitly supported Kindle URI forms; invalid input is rejected.
std::optional<uint32_t> kindleFlow(std::string_view uri);
std::optional<uint32_t> kindleEmbed(std::string_view uri);
}
namespace qbc {
struct KindlePosition { uint32_t fid, offset; };
std::optional<KindlePosition> kindlePosition(std::string_view uri);
}

#include "kf8chapters.h"
namespace qbc {
struct Kf8Target { size_t chapter, byteOffset; };
std::optional<Kf8Target> resolveKindlePosition(KindlePosition pos, const std::vector<Kf8FragmentLocation>& locations);
}
