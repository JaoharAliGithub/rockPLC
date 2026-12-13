// main.cpp
// Loads an L5X project, parses every ladder routine and prints the
// linearized operation list so the pipeline can be inspected end to end.

#include <cstdlib>
#include <exception>
#include <print>
#include <string>
#include <string_view>
#include <vector>

#include "execution/Linearize.hpp"
#include "execution/Parser.hpp"

namespace {

constexpr std::string_view op_name(OpKind kind) {
  switch (kind) {
  case OP_INSTRUCTION:
    return "INSTRUCTION";
  case OP_BRANCH_START:
    return "BRANCH_START";
  case OP_NEXT_PATH:
    return "NEXT_PATH";
  case OP_BRANCH_END:
    return "BRANCH_END";
  case OP_RUNG_END:
    return "RUNG_END";
  }
  return "?";
}

void print_ops(const std::vector<Op> &ops) {
  for (const Op &op : ops) {
    if (op.kind != OP_INSTRUCTION) {
      std::println("    {}", op_name(op.kind));
      continue;
    }
    std::string operands;
    for (const Operand &o : op.instruction.ops) {
      if (!operands.empty())
        operands += ", ";
      operands += o.text;
    }
    std::println("    {:<12} {}({})", op_name(op.kind), op.instruction.mnemonic,
                 operands);
  }
}

} // namespace

int main(int argc, char **argv) {
  if (argc != 2) {
    std::println(stderr, "usage: {} <project.L5X>", argv[0]);
    return EXIT_FAILURE;
  }

  try {
    const std::vector<ParsedRoutine> routines = load_l5x(argv[1]);
    for (const ParsedRoutine &routine : routines) {
      std::println("{}/{} ({} rungs)", routine.program, routine.routine,
                   routine.rungs.size());
      std::vector<Rung> rungs;
      rungs.reserve(routine.rungs.size());
      for (const ParsedRung &pr : routine.rungs)
        rungs.push_back(pr.rung);
      print_ops(linearize_routine(rungs));
    }
  } catch (const std::exception &ex) {
    std::println(stderr, "error: {}", ex.what());
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
