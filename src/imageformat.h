#pragma once
#include <string_view>
namespace qbc {
// Определение растрового формата по сигнатуре, без декодирования пикселей.
constexpr std::string_view imageMime(std::string_view s) noexcept {
 if(s.starts_with("\xff\xd8\xff")) return "image/jpeg";
 if(s.starts_with("\x89PNG\r\n\x1a\n")) return "image/png";
 if(s.starts_with("GIF87a") || s.starts_with("GIF89a")) return "image/gif";
 return {};
}
}
