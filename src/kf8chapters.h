#pragma once
#include "kf8index.h"
namespace qbc {
struct Kf8FragmentLocation { size_t chapter, start, length; };
// Strict subset: SKEL tags 1/6, FRAG tags 3/4/6, decimal insertion labels.
// Fragment offsets are relative to the end of their skeleton in flow zero.
std::vector<std::string> decodeKf8Chapters(std::string_view flow,
 const std::vector<Kf8DecodedEntry>& skeletons,
 const std::vector<Kf8DecodedEntry>& fragments,
 std::vector<Kf8FragmentLocation>* locations=nullptr);
uint32_t kindleBase32(std::string_view value);
}
