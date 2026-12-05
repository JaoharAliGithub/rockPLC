// Types.hpp
// Tag types as a tree.
//
// A TagType describes how the memory of every tag of that type is laid out.
// A structure stores only its DIRECT members, each with an offset relative to
// the start of the structure and a pointer to the member's own type. Nested
// types are referenced.
//
// Example:
//   Line_UDT
//    ├─ Stations : Station_UDT[4]   offset 0   -> array type -> Station_UDT
//    └─ Mode     : SINT             offset 96
//   Station_UDT
//    ├─ Clamp    : Clamp_UDT        offset 0   -> Clamp_UDT
//    └─ Count    : DINT             offset 16
//
// Resolving "Line1.Stations[2].Clamp.Closed" walks one segment per level,
// adding up offsets. This happens once, at load time.

#pragma once

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// ---------------------------------------------------------------------------
// Elementary types
//
// "alone" = stored as a standalone tag (not inside a UDT or array).
// Standalone tags always take at least 4 bytes, so smaller types are padded.
// Inside a UDT or array, types pack at their natural size instead,
// so this padding only applies to standalone tags.
// ---------------------------------------------------------------------------

enum class Elementary {
  // --- bit ---
  BOOL, // value: 1 bit.   alone: 4 bytes (1 bit used, 31 bits padding)

  // --- signed integers ---
  SINT, // value: 1 byte.  alone: 4 bytes (3 bytes padding)
  INT,  // value: 2 bytes. alone: 4 bytes (2 bytes padding)
  DINT, // value: 4 bytes. alone: 4 bytes (no padding)
  LINT, // value: 8 bytes. alone: 8 bytes (no padding)

  // --- unsigned integers (5380/5580 family and newer) ---
  USINT, // value: 1 byte.  alone: 4 bytes (3 bytes padding)
  UINT,  // value: 2 bytes. alone: 4 bytes (2 bytes padding)
  UDINT, // value: 4 bytes. alone: 4 bytes (no padding)
  ULINT, // value: 8 bytes. alone: 8 bytes (no padding)

  // --- floating point ---
  REAL,  // value: 4 bytes. alone: 4 bytes (no padding)
  LREAL, // value: 8 bytes. alone: 8 bytes (no padding)

  // --- time (5380/5580 family and newer) ---
  DT,     // value: 8 bytes, date+time in microseconds.  alone: 8 bytes
  LDT,    // value: 8 bytes, date+time in nanoseconds.   alone: 8 bytes
  TIME32, // value: 4 bytes, duration in microseconds.   alone: 4 bytes
  TIME,   // value: 8 bytes, duration in microseconds.   alone: 8 bytes
  LTIME   // value: 8 bytes, duration in nanoseconds.    alone: 8 bytes
};

enum class TypeClass { Bit, SignedInteger, UnsignedInteger, Float, Time };

inline TypeClass type_class(Elementary e) {
  switch (e) {
  case Elementary::BOOL:
    return TypeClass::Bit;
  case Elementary::SINT:
  case Elementary::INT:
  case Elementary::DINT:
  case Elementary::LINT:
    return TypeClass::SignedInteger;
  case Elementary::USINT:
  case Elementary::UINT:
  case Elementary::UDINT:
  case Elementary::ULINT:
    return TypeClass::UnsignedInteger;
  case Elementary::REAL:
  case Elementary::LREAL:
    return TypeClass::Float;
  case Elementary::DT:
  case Elementary::LDT:
  case Elementary::TIME32:
  case Elementary::TIME:
  case Elementary::LTIME:
    return TypeClass::Time;
  }
  return TypeClass::Bit; // unreachable; keeps compilers quiet
}

// Natural size of an elementary value, in bytes, inside a UDT or array.
// Used only to seed the basic TagTypes; the layout code asks types for size().
// BOOL returns 1, the host byte a BOOL member packs into; the structure
// layout packs runs of BOOLs itself and does not rely on this for BOOL.
inline int elementary_size(Elementary e) {
  switch (e) {
  case Elementary::BOOL:
    return 1;
  case Elementary::SINT:
    return 1;
  case Elementary::USINT:
    return 1;
  case Elementary::INT:
    return 2;
  case Elementary::UINT:
    return 2;
  case Elementary::DINT:
    return 4;
  case Elementary::UDINT:
    return 4;
  case Elementary::REAL:
    return 4;
  case Elementary::TIME32:
    return 4;
  case Elementary::LINT:
    return 8;
  case Elementary::ULINT:
    return 8;
  case Elementary::LREAL:
    return 8;
  case Elementary::DT:
    return 8;
  case Elementary::LDT:
    return 8;
  case Elementary::TIME:
    return 8;
  case Elementary::LTIME:
    return 8;
  }
  return 0; // unreachable; keeps compilers quiet
}

// Every elementary type aligns to its own size.
inline int elementary_align(Elementary e) {
  return elementary_size(e);
}

// ---------------------------------------------------------------------------
// TagType
// ---------------------------------------------------------------------------

enum class TypeKind {
  Basic,     // one elementary value
  Structure, // direct members: built-ins (TIMER, STRING...) and UDTs
  Array      // N elements of one type
};

class TagType;

// What the caller passes in to describe one member of a new structure.
struct MemberDecl {
  std::string name;
  const TagType *type;
};

// A direct member after layout.
struct Member {
  std::string name;
  const TagType *type; // the member's own type (shared, never copied)
  int offset;          // byte offset from the start of THIS structure
  int bit; // bit inside the host byte for packed BOOLs, -1 otherwise
};

class TagType {
public:
  // A basic type: one elementary value.
  TagType(const std::string &name, Elementary e)
      : kind_(TypeKind::Basic), name_(name), size_(elementary_size(e)),
        align_(elementary_align(e)), elementary_(e), element_(nullptr),
        count_(0), stride_(0) {}

  // A structure (UDT or built-in like TIMER) from existing types.
  TagType(const std::string &name, const std::vector<MemberDecl> &members)
      : kind_(TypeKind::Structure), name_(name), size_(0), align_(1),
        elementary_(Elementary::DINT), element_(nullptr), count_(0),
        stride_(0) {
    int current_offset = 0;
    int max_align = 1;

    for (size_t i = 0; i < members.size(); i++) {
      const MemberDecl &member_decl = members[i];
      const TagType *member_type = member_decl.type;

      if (is_bool(member_type)) {
        // Length of the run of consecutive BOOLs starting at i
        size_t run = 1;
        while (i + run < members.size() && is_bool(members[i + run].type))
          run++;

        // Pack the run: 8 per host byte, bits 0..7 in declaration order
        for (size_t k = 0; k < run; k++) {
          members_.push_back({members[i + k].name, members[i + k].type,
                              current_offset + (int)(k / 8), (int)(k % 8)});
        }
        current_offset += (int)((run + 7) / 8); // host bytes used
        i += run - 1; // the loop's i++ then moves past the run
      } else {
        // Align the offset to the member's alignment
        int align = member_type->align();
        max_align = std::max(align, max_align);
        current_offset = (current_offset + align - 1) / align * align;
        members_.push_back({member_decl.name, member_type, current_offset, -1});
        current_offset += member_type->size();
      }
    }

    // Structures align to their largest member, and to at least 4
    align_ = max_align < 4 ? 4 : max_align;
    size_ = (current_offset + align_ - 1) / align_ * align_;
  }
  // An array: N elements of one type, back to back.
  // An array: N elements of one type, back to back.
  TagType(const std::string &name, const TagType *element, int count)
      : kind_(TypeKind::Array), name_(name), size_(0), align_(1),
        elementary_(Elementary::DINT), element_(element), count_(count),
        stride_(0) {
    if (element == nullptr)
      throw std::invalid_argument("array " + name + ": no element type");
    if (count <= 0)
      throw std::invalid_argument("array " + name +
                                  ": count must be at least 1");

    // Arrays align to their element, but at least 4
    int align = element->align();
    align_ = align < 4 ? 4 : align;

    if (is_bool(element)) {
      // Elements are bits: element i is byte i / 8, bit i % 8.
      // There is no byte distance between elements, so no stride.
      stride_ = 0;
      size_ = ((count + 31) / 32) * 4; // 32 BOOLs per 4-byte word
    } else {
      stride_ = element->size();
      size_ = stride_ * count;
    }
  }
  TypeKind kind() const { return kind_; }
  const std::string &name() const { return name_; }
  int size() const { return size_; }   // bytes, including padding
  int align() const { return align_; } // 1, 2, 4 or 8

  bool is_basic() const { return kind_ == TypeKind::Basic; }

  // Basic only
  Elementary elementary() const { return elementary_; }

  // Structure only: the direct members, and lookup of one by name.
  const std::vector<Member> &members() const { return members_; }
  const Member *find_member(const std::string &member_name) const {
    for (size_t i = 0; i < members_.size(); i++)
      if (members_[i].name == member_name)
        return &members_[i];
    return nullptr;
  }

  // Array only
  const TagType *element() const { return element_; }
  int count() const { return count_; }
  int stride() const { return stride_; } // bytes from one element to the next

private:
  TypeKind kind_;
  std::string name_;
  int size_;
  int align_;

  Elementary elementary_;       // Basic
  std::vector<Member> members_; // Structure
  const TagType *element_;      // Array
  int count_;                   // Array
  int stride_;                  // Array
};

// ---------------------------------------------------------------------------
// Type table: owns every TagType. Types never move once added, so the
// const TagType* pointers held by members, arrays and tags stay valid.
// ---------------------------------------------------------------------------

class TypeTable {
public:
  const TagType *add(std::unique_ptr<TagType> type) {
    const TagType *raw = type.get();
    by_name_[raw->name()] = types_.size(); // index, not a pointer
    types_.push_back(std::move(type));
    return raw;
  }

  // The type with this name, or nullptr.
  const TagType *find(const std::string &name) const {
    std::unordered_map<std::string, size_t>::const_iterator it =
        by_name_.find(name);
    if (it == by_name_.end())
      return nullptr;
    return types_[it->second].get();
  }

  // TODO: Adds BOOL, SINT, ..., LTIME as basic types,
  // then the built-in structures (TIMER, COUNTER, CONTROL, STRING).
  void add_builtins();

private:
  std::vector<std::unique_ptr<TagType>> types_;
  std::unordered_map<std::string, size_t> by_name_;
};
