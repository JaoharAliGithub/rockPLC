#include <stdexcept>
#include <string>

#include "Parser.hpp"
#include "check.hpp"

namespace {

void parses_plain_sequence() {
  Rung r = RungParser("XIC(Start)XIO(Stop)OTE(Motor);").parse();
  CHECK(r.body.items.size() == 3);
  CHECK(r.body.items[0].kind == ELEMENT_INSTRUCTION);
  CHECK(r.body.items[0].instruction.mnemonic == "XIC");
  CHECK(r.body.items[0].instruction.ops.size() == 1);
  CHECK(r.body.items[0].instruction.ops[0].text == "Start");
  CHECK(r.body.items[2].instruction.mnemonic == "OTE");
}

void parses_branch_with_two_paths() {
  Rung r = RungParser("[XIC(A) ,XIC(B)]OTE(Out);").parse();
  CHECK(r.body.items.size() == 2);
  CHECK(r.body.items[0].kind == ELEMENT_BRANCH);
  const Branch &b = r.body.items[0].branch;
  CHECK(b.paths.size() == 2);
  CHECK(b.paths[0].items.size() == 1);
  CHECK(b.paths[0].items[0].instruction.ops[0].text == "A");
  CHECK(b.paths[1].items[0].instruction.ops[0].text == "B");
}

void parses_nested_branch() {
  Rung r = RungParser("[XIC(A)[XIC(B),XIC(C)],XIC(D)]OTE(Out);").parse();
  const Branch &outer = r.body.items[0].branch;
  CHECK(outer.paths.size() == 2);
  CHECK(outer.paths[0].items.size() == 2);
  CHECK(outer.paths[0].items[1].kind == ELEMENT_BRANCH);
  CHECK(outer.paths[0].items[1].branch.paths.size() == 2);
}

void parses_operands_with_nesting_and_strings() {
  Rung r =
      RungParser("TON(Timer,?,?)CPT(Result,(A+B)*2)MOV(Parts[Idx].Count,Dest)"
                 "EQU(Msg,'a,b');")
          .parse();
  CHECK(r.body.items.size() == 4);
  CHECK(r.body.items[0].instruction.ops.size() == 3);
  CHECK(r.body.items[1].instruction.ops.size() == 2);
  CHECK(r.body.items[1].instruction.ops[1].text == "(A+B)*2");
  CHECK(r.body.items[2].instruction.ops[0].text == "Parts[Idx].Count");
  CHECK(r.body.items[3].instruction.ops[1].text == "'a,b'");
}

void parses_instruction_without_operands() {
  Rung r = RungParser("AFI()OTE(Out);").parse();
  CHECK(r.body.items.size() == 2);
  CHECK(r.body.items[0].instruction.mnemonic == "AFI");
  CHECK(r.body.items[0].instruction.ops.empty());
}

void rejects_malformed_text() {
  bool threw = false;
  try {
    RungParser("XIC(Start").parse();
  } catch (const std::runtime_error &) {
    threw = true;
  }
  CHECK(threw);

  threw = false;
  try {
    RungParser("XIC(Start);garbage").parse();
  } catch (const std::runtime_error &) {
    threw = true;
  }
  CHECK(threw);
}

} // namespace

int main() {
  parses_plain_sequence();
  parses_branch_with_two_paths();
  parses_nested_branch();
  parses_operands_with_nesting_and_strings();
  parses_instruction_without_operands();
  rejects_malformed_text();
  return test_result();
}
