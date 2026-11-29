#pragma once
#include "kf8chapters.h"
#include "kf8toc.h"
#include <string>
namespace qbc {
// Rewrite supported href attributes; unresolved references remain unchanged.
size_t restoreKf8Anchors(std::vector<std::string>& chapters,
                         const std::vector<Kf8FragmentLocation>& locations,
                         const std::vector<Kf8TocEntry>& toc = {},
                         std::vector<std::string>* tocIds = nullptr);
}
