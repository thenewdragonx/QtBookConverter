#pragma once
#include "kf8index.h"
#include <map>
namespace qbc {
// Record views must remain valid for the duration of the call.
std::vector<Kf8DecodedEntry> decodeLinkedIndex(std::string_view header, const std::vector<std::string_view>& records);
std::map<uint32_t,std::string> decodeCncx(const std::vector<std::string_view>& records);
struct Kf8ChapterRange { size_t start, length; std::vector<Kf8Fragment> fragments; };
// Normalized ranges, not raw SKEL/FRAG index tags.
std::vector<std::string> reconstructChapters(std::string_view flow, const std::vector<Kf8ChapterRange>& ranges);
}
