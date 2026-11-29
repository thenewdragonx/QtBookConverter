#pragma once
#include "epubtoc.h"
#include <unordered_set>
#include <algorithm>
namespace qbc {
// Удаляем недоступные цели и нормализуем уровни после фильтрации.
inline void normalizeNavigation(std::vector<EpubTocItem>& items,const std::unordered_set<std::string>& ids){
 std::vector<EpubTocItem> result;
 for(auto item:items){
  auto p=item.href.find('#');
  if(p==std::string::npos||!ids.contains(item.href.substr(p+1)))continue;
  item.depth=result.empty()?0:std::min({item.depth,result.back().depth+1,64u});
  result.push_back(std::move(item));
 }
 items=std::move(result);
}
}
