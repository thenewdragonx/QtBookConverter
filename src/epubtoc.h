#pragma once
#include <string>
#include <vector>
namespace qbc {
struct EpubTocItem { std::string title, href; unsigned depth; };
struct EpubNavigation { std::string list, ncx; };
EpubNavigation epubNavigation(const std::vector<EpubTocItem>& items, const std::string& uid, const std::string& title);
}
