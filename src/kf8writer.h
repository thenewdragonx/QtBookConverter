#pragma once
#include <string>
#include <cstdint>
#include <vector>
namespace qbc {
// Experimental single- or multi-document KF8 container; resource URIs may be prepared using optional path vectors.
struct Kf8WriteTocItem {
 std::string title;
 uint32_t chapter=0, offset=0, depth=0;
};
struct Kf8WriteInput {
 std::string title, xhtml, publisher, description;
 std::vector<std::string> authors, css, images;
 int cover=-1;
 std::vector<std::string> chapters; // mutually exclusive with xhtml
 std::vector<std::string> chapterPaths, imagePaths, cssPaths; // optional exact URI names
 std::vector<Kf8WriteTocItem> toc;
 std::string isbn, date, rights, identifier, language; std::vector<std::string> subjects; // byte offsets in original chapters

};
std::string encodeKindleBase32(uint32_t value);
std::string writeKindlePosition(uint32_t fid, uint32_t offset);
std::string writeKf8Container(const Kf8WriteInput& book);
}
