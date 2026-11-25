// Parser.hpp
// Reads an L5X file and turns every ladder rung into a Rung object.
//
// Needs pugixml (https://github.com/zeux/pugixml): add pugixml.hpp,
// pugiconfig.hpp and pugixml.cpp to your project and compile pugixml.cpp.
//
// Usage:
//   std::vector<ParsedRoutine> routines = load_l5x("project.L5X");

#pragma once

#include <cctype>
#include <stdexcept>
#include <string>
#include <vector>

#include "Evals.hpp" // Operand, Instruction, Branch, Element, Sequence, Rung
#include "pugixml.hpp"

// ---------------------------------------------------------------------------
// Rung text parser
//
// Grammar:
//   rung        = sequence ";"
//   sequence    = { element }
//   element     = instruction | branch
//   branch      = "[" sequence { "," sequence } "]"
//   instruction = NAME "(" [ operand { "," operand } ] ")"
// ---------------------------------------------------------------------------

class RungParser {
public:
  explicit RungParser(const std::string &text) : s_(text), pos_(0) {}

  Rung parse() {
    Rung rung;
    rung.body = parse_sequence();
    expect(';');
    skip_space();
    if (pos_ != s_.size())
      fail("unexpected text after ';'");
    return rung;
  }

private:
  std::string s_; // the rung text
  size_t pos_;    // current position in s_

  void skip_space() {
    while (pos_ < s_.size() && std::isspace((unsigned char)s_[pos_]))
      pos_++;
  }

  // Next non-space character without consuming it ('\0' at end).
  char peek() {
    skip_space();
    if (pos_ < s_.size())
      return s_[pos_];
    return '\0';
  }

  // Consume c if it is next. Returns whether it did.
  bool accept(char c) {
    if (peek() == c) {
      pos_++;
      return true;
    }
    return false;
  }

  // Consume c, or report an error.
  void expect(char c) {
    if (!accept(c))
      fail(std::string("expected '") + c + "'");
  }

  void fail(const std::string &msg) {
    throw std::runtime_error(msg + " at position " + std::to_string(pos_) +
                             " in: " + s_);
  }

  static std::string trim(const std::string &t) {
    size_t a = 0;
    size_t b = t.size();
    while (a < b && std::isspace((unsigned char)t[a]))
      a++;
    while (b > a && std::isspace((unsigned char)t[b - 1]))
      b--;
    return t.substr(a, b - a);
  }

  // sequence = { element }
  // Stops at the characters that end a sequence: ';'  ','  ']'  or end of text.
  Sequence parse_sequence() {
    Sequence seq;
    for (;;) {
      char c = peek();
      if (c == ';' || c == ',' || c == ']' || c == '\0')
        break;

      Element e;
      if (c == '[') {
        e.kind = ELEMENT_BRANCH;
        e.branch = parse_branch();
      } else {
        e.kind = ELEMENT_INSTRUCTION;
        e.instruction = parse_instruction();
      }
      seq.items.push_back(e);
    }
    return seq;
  }

  // branch = "[" sequence { "," sequence } "]"
  Branch parse_branch() {
    expect('[');
    Branch b;
    b.paths.push_back(parse_sequence());
    while (accept(','))
      b.paths.push_back(parse_sequence());
    expect(']');
    return b;
  }

  // instruction = NAME "(" [ operand { "," operand } ] ")"
  Instruction parse_instruction() {
    Instruction ins;

    skip_space();
    size_t start = pos_;
    while (pos_ < s_.size() &&
           (std::isalnum((unsigned char)s_[pos_]) || s_[pos_] == '_'))
      pos_++;
    if (pos_ == start)
      fail("expected an instruction name");
    ins.mnemonic = s_.substr(start, pos_ - start);

    expect('(');
    if (accept(')'))
      return ins; // no operands, e.g. AFI()

    for (;;) {
      ins.ops.push_back(parse_operand());
      if (accept(')'))
        break;
      expect(',');
    }
    return ins;
  }

  // An operand runs until a ',' or ')' that is not nested inside
  // ( ) or [ ]. Nesting happens in array indexes like Parts[Idx]
  // and in expressions like CPT(Result, (A+B)*2).
  Operand parse_operand() {
    skip_space();
    size_t start = pos_;
    int depth = 0;

    while (pos_ < s_.size()) {
      char c = s_[pos_];

      // skip quoted strings so commas inside them don't split operands
      if (c == '\'' || c == '"') {
        char quote = c;
        pos_++;
        while (pos_ < s_.size() && s_[pos_] != quote)
          pos_++;
        if (pos_ >= s_.size())
          fail("unterminated string");
        pos_++;
        continue;
      }

      if (c == '(' || c == '[') {
        depth++;
      } else if (c == ')' || c == ']') {
        if (depth == 0)
          break; // end of this operand (and of the operand list)
        depth--;
      } else if (c == ',' && depth == 0) {
        break; // end of this operand
      }
      pos_++;
    }

    if (pos_ >= s_.size())
      fail("missing ')' at end of operands");

    Operand op;
    op.text = trim(s_.substr(start, pos_ - start));
    if (op.text.empty())
      fail("empty operand");
    return op;
  }
};

// ---------------------------------------------------------------------------
// L5X reader
//
// Walks  RSLogix5000Content > Controller > Programs > Program > Routines >
// Routine and parses the <Text> of every <Rung> in each ladder (Type="RLL")
// routine. Routines in other languages (ST, FBD, SFC) are skipped.
// ---------------------------------------------------------------------------

struct ParsedRung {
  int number; // the Rung's Number attribute
  Rung rung;
};

struct ParsedRoutine {
  std::string program; // Program Name
  std::string routine; // Routine Name
  std::vector<ParsedRung> rungs;
};

inline std::vector<ParsedRoutine> load_l5x(const std::string &path) {
  pugi::xml_document doc;
  pugi::xml_parse_result result = doc.load_file(path.c_str());
  if (!result)
    throw std::runtime_error("cannot read " + path + ": " +
                             result.description());

  pugi::xml_node controller =
      doc.child("RSLogix5000Content").child("Controller");
  if (!controller)
    throw std::runtime_error(path +
                             ": no RSLogix5000Content/Controller element");

  std::vector<ParsedRoutine> out;

  pugi::xml_node programs = controller.child("Programs");
  for (pugi::xml_node prog = programs.child("Program"); prog;
       prog = prog.next_sibling("Program")) {

    pugi::xml_node routines = prog.child("Routines");
    for (pugi::xml_node rout = routines.child("Routine"); rout;
         rout = rout.next_sibling("Routine")) {

      if (std::string(rout.attribute("Type").value()) != "RLL")
        continue; // not ladder

      ParsedRoutine pr;
      pr.program = prog.attribute("Name").value();
      pr.routine = rout.attribute("Name").value();

      pugi::xml_node content = rout.child("RLLContent");
      for (pugi::xml_node rung = content.child("Rung"); rung;
           rung = rung.next_sibling("Rung")) {

        ParsedRung parsed;
        parsed.number = rung.attribute("Number").as_int();

        // child_value() returns the text, whether plain or inside CDATA
        std::string text = rung.child("Text").child_value();
        try {
          RungParser parser(text);
          parsed.rung = parser.parse();
        } catch (const std::exception &ex) {
          throw std::runtime_error(pr.program + "/" + pr.routine + " rung " +
                                   std::to_string(parsed.number) + ": " +
                                   ex.what());
        }
        pr.rungs.push_back(parsed);
      }
      out.push_back(pr);
    }
  }
  return out;
}