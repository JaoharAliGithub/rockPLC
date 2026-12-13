#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "Types.hpp"

struct Tag {
  std::string name;
  TagType type;
  uint32_t address;

  Tag(std::string &name, TagType type, uint32_t address)
      : name(name), type(std::move(type)), address(address) {}
};

struct TagTable {
  std::vector<Tag> tags;
};

struct TagMemory {
  alignas(64) static uint8_t tag_mem[1 << 20]; // 1 MB of tag memory.
  //  64 bit aligned for performance.
};

struct ProgramMemory {
  alignas(64) static uint8_t program_mem[1 << 20]; // 1 MB of program memory.
  //  64 bit aligned for performance.
};
