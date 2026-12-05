// check.hpp
// Minimal assertion helper for the test executables. No framework needed.

#pragma once

#include <cstdlib>
#include <print>
#include <source_location>
#include <string_view>

inline int g_failures = 0;

inline void check(bool ok, std::string_view expr,
                  std::source_location loc = std::source_location::current()) {
  if (ok)
    return;
  g_failures++;
  std::println(stderr, "{}:{}: CHECK failed: {}", loc.file_name(), loc.line(),
               expr);
}

#define CHECK(expr) check((expr), #expr)

inline int test_result() {
  if (g_failures == 0) {
    std::println("all checks passed");
    return EXIT_SUCCESS;
  }
  std::println(stderr, "{} check(s) failed", g_failures);
  return EXIT_FAILURE;
}
