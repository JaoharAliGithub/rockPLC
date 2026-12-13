#include <thread>
#include "Task.hpp"
class ScannerRuntime {
public:
private:
  void loop_();          // the actual loop
  void preempt_(Task t); // preempts based on priority
  std::jthread thread_;
};

//  Assume we already have instructions loaded into program memory. Assume we're
//  given a list of pointers to the instructions.
