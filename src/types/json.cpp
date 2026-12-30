#include "types/json.hpp"

#include "types/attempt.hpp"
#include "types/helper_message.hpp"
#include "types/settings.hpp"
#include "types/values.hpp"

#include <rfl.hpp>
#include <rfl/json.hpp>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

// How reflect-cpp reads and writes our own value types.
namespace rfl {

template <std::int64_t Min, std::int64_t Max> struct Reflector<types::Bounded<Min, Max>> {
  using ReflType = std::conditional_t<Max == types::no_limit, Validator<std::int64_t, Minimum<Min>>,
                                      Validator<std::int64_t, Minimum<Min>, Maximum<Max>>>;
  static types::Bounded<Min, Max> to(const ReflType& number) { return {number.value()}; }
  static ReflType from(const types::Bounded<Min, Max>& number) { return ReflType(number.value()); }
};

template <> struct Reflector<types::Id> {
  using ReflType = Validator<std::string, Size<Minimum<1>>>;
  static types::Id to(const ReflType& text) { return types::Id(text.value()); }
  static ReflType from(const types::Id& id) { return ReflType(id.text()); }
};

} // namespace rfl

namespace types {
namespace {

// Rules that no single field can show. Each returns what is wrong, if anything.
using Problem = std::optional<std::string>;

template <typename Record> Problem broken_rule(const Record& /*unused*/) { return {}; }

template <> Problem broken_rule(const Attempt& attempt) {
  return attempt.answers.empty() ? Problem("an attempt needs an answer") : Problem();
}

template <> Problem broken_rule(const Grade& grade) {
  return grade.answers.empty() ? Problem("a grade needs an answer") : Problem();
}

template <> Problem broken_rule(const Settings& settings) {
  if (settings.solves_to_master.value() <= settings.solves_to_learn.value()) {
    return "solves_to_master must be more than solves_to_learn";
  }
  if (settings.review_days.empty()) {
    return "review_days needs a day";
  }
  const auto not_later = std::ranges::adjacent_find(
      settings.review_days, std::ranges::greater_equal{}, &AtLeastOne::value);
  if (not_later != settings.review_days.end()) {
    return "each of review_days must be later than the last";
  }
  return {};
}

// Only here so that one schema covers every record.
struct Records {
  Attempt attempt;
  Grade grade;
  Settings settings;
  HelperRequest helper_request;
  HelperReply helper_reply;
};

} // namespace

template <typename Record> Parsed<Record> from_json(std::string_view json) {
  const auto read = rfl::json::read<Record, rfl::NoExtraFields>(json);
  if (!read) {
    return {.record = {}, .error = read.error().what()};
  }
  if (const Problem problem = broken_rule(*read)) {
    return {.record = {}, .error = *problem};
  }
  return {.record = *read, .error = {}};
}

template <typename Record> std::string to_json(const Record& record) {
  if (const Problem problem = broken_rule(record)) {
    throw std::invalid_argument(*problem);
  }
  return rfl::json::write(record);
}

std::string records_schema() { return rfl::json::to_schema<Records>(rfl::json::pretty); }

template Parsed<Attempt> from_json(std::string_view);
template Parsed<Grade> from_json(std::string_view);
template Parsed<Settings> from_json(std::string_view);
template Parsed<HelperRequest> from_json(std::string_view);
template Parsed<HelperReply> from_json(std::string_view);

template std::string to_json(const Attempt&);
template std::string to_json(const Grade&);
template std::string to_json(const Settings&);
template std::string to_json(const HelperRequest&);
template std::string to_json(const HelperReply&);

} // namespace types
