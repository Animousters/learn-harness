#pragma once

#include "types/values.hpp"

#include <vector>

namespace types {

// Every number behind "Learning rules" in docs/architecture.md. All are
// starting guesses.
struct Settings {
  AtLeastOne solves_to_learn = 2;
  AtLeastOne solves_to_master = 3; // more than solves_to_learn
  Count days_before_mastery = 7;
  std::vector<AtLeastOne> review_days = {2, 7, 21, 60}; // each later than the last
  Percent exam_pass = 80;
  AtLeastOne model_graders_agreeing = 2;
  AtLeastOne tokens_per_call = 15'000;
  Count problems_ready = 2; // prepare more when there are fewer

  friend bool operator==(const Settings&, const Settings&) = default;
};

} // namespace types
