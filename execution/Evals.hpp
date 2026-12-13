#pragma once

#include <string>
#include <vector>

struct Operand {
  std::string text; // raw text, e.g. "Delay", "Parts[Idx].Count", "2000"
};

struct Instruction {
  std::string mnemonic;     // e.g. "XIC"
  std::vector<Operand> ops; // e.g. ["Start"]
};

struct Sequence;

struct Branch {
  std::vector<Sequence> paths;
};

enum ElementKind { ELEMENT_INSTRUCTION, ELEMENT_BRANCH };

struct Element {
  ElementKind kind;
  Instruction instruction; // used when kind == ELEMENT_INSTRUCTION
  Branch branch;           // used when kind == ELEMENT_BRANCH
};

struct Sequence {
  std::vector<Element> items;
};

struct Rung {
  Sequence body;
};
