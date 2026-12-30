#pragma once

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

// Values that can't hold something out of range. Making a bad one throws, so
// code that receives one never has to check it again.
namespace types {

inline constexpr std::int64_t no_limit = std::numeric_limits<std::int64_t>::max();

// A whole number from Min to Max, both included.
template <std::int64_t Min, std::int64_t Max = no_limit> class Bounded {
  // reflect-cpp cuts limits to 32 bits in the JSON schema, which would hand
  // Python a wrong limit.
  static_assert(Min >= std::numeric_limits<std::int32_t>::min());
  static_assert(Max == no_limit || Max <= std::numeric_limits<std::int32_t>::max());

public:
  constexpr Bounded(std::int64_t value) : value_(value) {
    if (value < Min || value > Max) {
      throw std::out_of_range(std::to_string(value) + " is out of range");
    }
  }

  [[nodiscard]] constexpr std::int64_t value() const { return value_; }

  friend constexpr bool operator==(const Bounded&, const Bounded&) = default;

private:
  std::int64_t value_;
};

using Count = Bounded<0>;
using AtLeastOne = Bounded<1>;
using Percent = Bounded<0, 100>;
using UnixSeconds = Bounded<0>; // since 1970, UTC

// Names a record, such as an attempt or a topic. Never empty.
class Id {
public:
  explicit Id(std::string text) : text_(std::move(text)) {
    if (text_.empty()) {
      throw std::invalid_argument("an id can't be empty");
    }
  }

  [[nodiscard]] const std::string& text() const { return text_; }

  friend bool operator==(const Id&, const Id&) = default;

private:
  std::string text_;
};

} // namespace types
