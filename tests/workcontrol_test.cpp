#include "workcontrol.h"
#include "palmdoc.h"
#include <cassert>
#include <future>
#include <vector>
#include <string>
int main(){std::vector<std::future<void>> jobs;for(int i=0;i<16;++i)jobs.push_back(std::async(std::launch::async,[i]{std::string data(200000,'a');int calls=0;std::function<bool(int)> cb=[&](int n){assert(n==10);++calls;return i%2==0;};{qbc::WorkControl scope(cb);try{auto encoded=qbc::palmEncode(data);assert(i%2==0);assert(qbc::palmDecode(encoded,data.size())==data);}catch(const qbc::Cancelled&){assert(i%2==1);}assert(calls>0);}assert(qbc::currentWork==nullptr);}));for(auto& j:jobs)j.get();}
