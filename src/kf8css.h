#pragma once
#include <string>
#include <string_view>
#include <functional>
#include <optional>
namespace qbc {
using CssResolver=std::function<std::optional<std::string>(std::string_view)>;
std::string rewriteKf8Css(std::string_view css,const CssResolver& resolve, bool kindleOnly=true);
}
