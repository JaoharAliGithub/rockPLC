// Linearize.hpp
// Turns a parsed Rung (tree) into a flat list of operations that the
// runtime can step through one at a time, and pause/resume at any index.
//
// Order: depth-first, left to right.
//   instruction       -> one OP_INSTRUCTION
//   entering a branch -> OP_BRANCH_START
//   between its paths -> OP_NEXT_PATH
//   leaving a branch  -> OP_BRANCH_END
//   end of each rung  -> OP_RUNG_END

#pragma once

#include <vector>

#include "Evals.hpp" // Operand, Instruction, Branch, Element, Sequence, Rung

enum OpKind {
  OP_INSTRUCTION,  // run instruction: power = instruction(power)
  OP_BRANCH_START, // push {input = power, result = false}
  OP_NEXT_PATH,    // top.result |= power; power = top.input
  OP_BRANCH_END,   // power = top.result | power; pop
  OP_RUNG_END      // end of rung; power = true for the next one
};

struct Op {
  OpKind kind;
  Instruction instruction; // only used when kind == OP_INSTRUCTION
};

void linearize_sequence(const Sequence &seq, std::vector<Op> &out);

inline void emit(OpKind kind, std::vector<Op> &out) {
  Op op;
  op.kind = kind;
  out.push_back(op);
}

inline void linearize_branch(const Branch &b, std::vector<Op> &out) {
  emit(OP_BRANCH_START, out); // entering the branch
  for (size_t i = 0; i < b.paths.size(); i++) {
    if (i > 0)
      emit(OP_NEXT_PATH, out); // between paths
    linearize_sequence(b.paths[i], out);
  }
  emit(OP_BRANCH_END, out); // leaving the branch
}

inline void linearize_sequence(const Sequence &seq, std::vector<Op> &out) {
  for (size_t i = 0; i < seq.items.size(); i++) {
    const Element &e = seq.items[i];
    if (e.kind == ELEMENT_INSTRUCTION) {
      Op op;
      op.kind = OP_INSTRUCTION;
      op.instruction = e.instruction;
      out.push_back(op);
    } else {
      linearize_branch(e.branch, out);
    }
  }
}

// Appends one rung's operations to `out`.
inline void linearize_rung(const Rung &rung, std::vector<Op> &out) {
  linearize_sequence(rung.body, out);
  emit(OP_RUNG_END, out);
}

// One flat array for a whole routine: every rung, in order.
inline std::vector<Op> linearize_routine(const std::vector<Rung> &rungs) {
  std::vector<Op> out;
  for (size_t i = 0; i < rungs.size(); i++)
    linearize_rung(rungs[i], out);
  return out;
}
