#include <vector>

#include "Linearize.hpp"
#include "Parser.hpp"
#include "check.hpp"

namespace {

std::vector<OpKind> kinds_of(const std::vector<Op> &ops) {
  std::vector<OpKind> out;
  for (const Op &op : ops)
    out.push_back(op.kind);
  return out;
}

void flat_rung() {
  Rung r = RungParser("XIC(A)OTE(B);").parse();
  std::vector<Op> ops;
  linearize_rung(r, ops);
  const std::vector<OpKind> expected = {OP_INSTRUCTION, OP_INSTRUCTION,
                                        OP_RUNG_END};
  CHECK(kinds_of(ops) == expected);
  CHECK(ops[0].instruction.mnemonic == "XIC");
  CHECK(ops[1].instruction.mnemonic == "OTE");
}

void branch_rung() {
  Rung r = RungParser("[XIC(A),XIC(B)]OTE(C);").parse();
  std::vector<Op> ops;
  linearize_rung(r, ops);
  const std::vector<OpKind> expected = {
      OP_BRANCH_START, OP_INSTRUCTION, OP_NEXT_PATH, OP_INSTRUCTION,
      OP_BRANCH_END,   OP_INSTRUCTION, OP_RUNG_END};
  CHECK(kinds_of(ops) == expected);
}

void routine_appends_each_rung() {
  std::vector<Rung> rungs = {RungParser("XIC(A)OTE(B);").parse(),
                             RungParser("OTE(C);").parse()};
  std::vector<Op> ops = linearize_routine(rungs);
  CHECK(ops.size() == 5);
  CHECK(ops[2].kind == OP_RUNG_END);
  CHECK(ops[4].kind == OP_RUNG_END);
}

} // namespace

int main() {
  flat_rung();
  branch_rung();
  routine_appends_each_rung();
  return test_result();
}
