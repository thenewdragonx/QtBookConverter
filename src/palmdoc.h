#pragma once
#include <string>
#include <string_view>
namespace qbc { std::string palmDecode(std::string_view s, size_t limit); std::string palmEncode(std::string_view s); }
