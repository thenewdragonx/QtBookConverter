#pragma once
#include <string>
#include <string_view>
#include <vector>
#include <cstdint>
namespace qbc {
class HuffCdic {
 struct Phrase { std::string_view bytes; bool literal; };
 std::vector<Phrase> phrases;
 uint32_t fast[256]{}, minCode[33]{}, maxCode[33]{};
 void expand(std::string_view, std::string&, size_t, std::vector<bool>&, unsigned, size_t&) const;
public:
 // Input records must remain alive throughout the decoder lifetime.
 explicit HuffCdic(const std::vector<std::string_view>& records);
 std::string decode(std::string_view data, size_t limit) const;
};
}
