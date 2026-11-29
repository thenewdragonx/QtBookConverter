#pragma once
#include "kf8records.h"
#include "kf8links.h"
namespace qbc {
struct Kf8TocEntry { std::string title; unsigned depth; std::optional<Kf8Target> target; };
std::vector<Kf8TocEntry> decodeKf8Toc(const std::vector<Kf8DecodedEntry>& entries, const std::map<uint32_t,std::string>& strings, const std::vector<Kf8FragmentLocation>& locations);
}
