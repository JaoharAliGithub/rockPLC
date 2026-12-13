#include <Evals.hpp>
#include <Memory.hpp>
#include <chrono>
#include <cstdint>
#include <execution/Linearize.hpp>
#include <string>
#include <unordered_map>
#include <vector>

struct Routine {
  std::string name;    // the name of this routine
  std::vector<Op> ops; // linearized instructions for this routine
};

class Program {
  std::string name;                     // the name of this program
  std::vector<Tag> tags;                // the tags for this program
  Routine main_routine;                 // the main routine for this program
  std::optional<Routine> fault_routine; // the fault routine for this program ,
                                        // upon failure, optional
  std::unordered_map<std::string, Routine>
      routine_map; // map of routine name to subroutine object, for quick lookup
};

struct Task {
  uint8_t priority; // 1 to 16 (16 is only for the cts task)
  int epoch; // how many times has this task been executed? (for periodic tasks)
  std::vector<Program> programs; // the programs for this task, upto 1000
  int curr_program; // the index of the current program being executed
  int index; // current index within the current programs current routine's
             // rungs: the current index in the ops list
};

struct PeriodicTask : public Task {
  uint32_t period_; // in milliseconds
};

struct ContinuousTask : public Task {
  uint32_t period_; // in milliseconds
  std::chrono::time_point<std::chrono::steady_clock> last_run_;
};

struct EventTask : public Task {
  std::string event_name; // the name of the event that triggers this task
};
