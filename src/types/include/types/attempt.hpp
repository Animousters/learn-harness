#pragma once

#include "types/values.hpp"

#include <cstdint>
#include <string>
#include <vector>

// What the learner did, and how it was judged. These hold facts only. Whether
// something is learned is worked out from them by mastery, never stored here.
namespace types {

// Why the problem was given. In a partly worked one, some steps were shown.
enum class Purpose : std::uint8_t { probe, partly_worked, practice, review, exam };

// One labeled answer box.
struct Answer {
  std::string label;
  std::string text;

  friend bool operator==(const Answer&, const Answer&) = default;
};

struct Hint {
  UnixSeconds shown_at;
  std::string text;

  friend bool operator==(const Hint&, const Hint&) = default;
};

struct Attempt {
  Id id;
  Id problem_id;
  Purpose purpose;
  UnixSeconds submitted_at;
  Count seconds_spent;
  std::vector<Answer> answers; // at least one
  std::string reasoning;       // in the learner's own words, may be empty
  std::vector<Hint> hints;     // any hint makes the attempt assisted

  friend bool operator==(const Attempt&, const Attempt&) = default;
};

enum class CheckedBy : std::uint8_t { code, model };

struct AnswerGrade {
  std::string label;
  bool correct;

  friend bool operator==(const AnswerGrade&, const AnswerGrade&) = default;
};

struct TopicResult {
  Id topic_id;
  bool shown; // false means missed

  friend bool operator==(const TopicResult&, const TopicResult&) = default;
};

// Kept apart from the attempt, because an answer can wait for a grade, and a
// disputed grade is followed by a new one instead of being changed.
struct Grade {
  Id id;
  Id attempt_id;
  UnixSeconds graded_at;
  CheckedBy checked_by;
  AtLeastOne graders_agreeing;
  Percent certainty;
  std::vector<AnswerGrade> answers; // at least one
  std::vector<TopicResult> topics;

  friend bool operator==(const Grade&, const Grade&) = default;
};

} // namespace types
