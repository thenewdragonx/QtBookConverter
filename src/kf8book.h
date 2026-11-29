#pragma once
#include <string>
#include "kf8chapters.h"
#include "kf8toc.h"
#include <string_view>
#include <vector>
#include <cstdint>
namespace qbc {
struct Kf8Book { std::string title, publisher, description; std::vector<std::string> authors, chapters, flows, images; std::vector<Kf8FragmentLocation> locations; std::vector<Kf8TocEntry> toc; uint32_t cover=UINT32_MAX;
 std::string isbn, date, rights, identifier, language; std::vector<std::string> subjects; };
Kf8Book readKf8Book(std::string_view file);
}
