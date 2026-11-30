#pragma once
#include <functional>
#include <cstddef>
namespace qbc {
// Отдельный контекст на поток; вложенный вызов восстанавливает внешний.
struct Cancelled {};
struct WorkControl;
inline thread_local WorkControl* currentWork=nullptr;
struct WorkControl {
 const std::function<bool(int)>& callback;
 WorkControl* previous=currentWork;
 int phase=10;
 std::size_t count=0;
 explicit WorkControl(const std::function<bool(int)>& cb):callback(cb){currentWork=this;}
 ~WorkControl(){currentWork=previous;}
 WorkControl(const WorkControl&)=delete;
};
inline void checkpoint(){auto* w=currentWork;if(w && w->callback && (++w->count%4096==0) && !w->callback(w->phase))throw Cancelled{};}
}
