#pragma once

#include <optional>
#include <string>
#include <string_view>

// JSON for the records: Attempt, Grade, Settings, HelperRequest, HelperReply.
// Any other type fails to link.
namespace types {

template <typename Record> struct Parsed {
  std::optional<Record> record;
  std::string error; // what was wrong, when there is no record
};

// Refuses missing fields, unknown fields, wrong types and values out of range.
template <typename Record> [[nodiscard]] Parsed<Record> from_json(std::string_view json);

// One line. Throws if the record breaks a rule from_json would refuse, so a bad
// record is never saved or sent.
template <typename Record> [[nodiscard]] std::string to_json(const Record& record);

// JSON schema of every record, as one document. The Python records are
// generated from it.
[[nodiscard]] std::string records_schema();

} // namespace types
