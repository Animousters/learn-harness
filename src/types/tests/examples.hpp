#pragma once

#include "types/attempt.hpp"
#include "types/helper_message.hpp"
#include "types/values.hpp"

// One good example of each record, for tests. Settings has its own defaults.
namespace types {

inline Attempt example_attempt() {
  return {.id = Id("attempt-1"),
          .problem_id = Id("problem-7"),
          .purpose = Purpose::practice,
          .submitted_at = 1'798'600'000,
          .seconds_spent = 312,
          .answers = {{.label = "x", .text = R"(\frac{1}{2})"}, {.label = "λ", .text = "\"3\"\n"}},
          .reasoning = "Row 2 minus 3 times row 1.",
          .hints = {{.shown_at = 1'798'599'900, .text = "Look at the pivot."}}};
}

inline Grade example_grade() {
  return {.id = Id("grade-1"),
          .attempt_id = Id("attempt-1"),
          .graded_at = 1'798'600'005,
          .checked_by = CheckedBy::code,
          .graders_agreeing = 1,
          .certainty = 100,
          .answers = {{.label = "x", .correct = true}, {.label = "λ", .correct = false}},
          .topics = {{.topic_id = Id("elimination"), .shown = true}}};
}

inline HelperRequest example_request() { return {.id = Id("request-1"), .task = HelperTask::ping}; }

inline HelperReply example_reply() {
  return {.request_id = Id("request-1"), .status = HelperStatus::refused, .message = "Unreadable"};
}

} // namespace types
