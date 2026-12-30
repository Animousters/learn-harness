#pragma once

#include "types/values.hpp"

#include <cstdint>
#include <string>

// One line each way between the app and the Python helper.
namespace types {

// Each kind of work is added with the helper code that does it.
enum class HelperTask : std::uint8_t { ping };

struct HelperRequest {
  Id id;
  HelperTask task;

  friend bool operator==(const HelperRequest&, const HelperRequest&) = default;
};

// refused: the helper understood, but can't work with what it was given, such
// as unreadable LaTeX. failed: something broke in the helper.
enum class HelperStatus : std::uint8_t { done, refused, failed };

struct HelperReply {
  Id request_id;
  HelperStatus status;
  std::string message; // why, unless done

  friend bool operator==(const HelperReply&, const HelperReply&) = default;
};

} // namespace types
