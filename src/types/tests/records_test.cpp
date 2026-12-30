#include "types/attempt.hpp"
#include "types/helper_message.hpp"
#include "types/json.hpp"
#include "types/settings.hpp"
#include "types/values.hpp"

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QTest>

#include <stdexcept>
#include <string>

using namespace types;

namespace {

Attempt example_attempt() {
  return {.id = Id("attempt-1"),
          .problem_id = Id("problem-7"),
          .purpose = Purpose::practice,
          .submitted_at = 1'798'600'000,
          .seconds_spent = 312,
          .answers = {{.label = "x", .text = R"(\frac{1}{2})"}, {.label = "λ", .text = "\"3\"\n"}},
          .reasoning = "Row 2 minus 3 times row 1.",
          .hints = {{.shown_at = 1'798'599'900, .text = "Look at the pivot."}}};
}

Grade example_grade() {
  return {.id = Id("grade-1"),
          .attempt_id = Id("attempt-1"),
          .graded_at = 1'798'600'005,
          .checked_by = CheckedBy::code,
          .graders_agreeing = 1,
          .certainty = 100,
          .answers = {{.label = "x", .correct = true}, {.label = "λ", .correct = false}},
          .topics = {{.topic_id = Id("elimination"), .shown = true}}};
}

HelperRequest example_request() { return {.id = Id("request-1"), .task = HelperTask::ping}; }

HelperReply example_reply() {
  return {.request_id = Id("request-1"), .status = HelperStatus::refused, .message = "Unreadable"};
}

template <typename Record> void survives_round_trip(const Record& record) {
  const std::string json = to_json(record);
  QVERIFY2(json.find('\n') == std::string::npos, "must stay on one line");
  const Parsed<Record> parsed = from_json<Record>(json);
  QVERIFY2(parsed.record == record, parsed.error.c_str());
}

// Changes one piece of a good record's JSON, and expects a refusal that names
// the cause.
template <typename Record> void refuses_change(const Record& good) {
  QFETCH(const QString, from);
  QFETCH(const QString, to);
  QFETCH(const QString, error);

  QString json = QString::fromStdString(to_json(good));
  QCOMPARE(json.count(from), 1);
  json.replace(from, to);

  const Parsed<Record> parsed = from_json<Record>(json.toStdString());
  QVERIFY2(!parsed.record.has_value(), "a bad record was accepted");
  QVERIFY2(QString::fromStdString(parsed.error).contains(error), parsed.error.c_str());
}

void change_columns() {
  QTest::addColumn<QString>("from");
  QTest::addColumn<QString>("to");
  QTest::addColumn<QString>("error");
}

} // namespace

class RecordsTest : public QObject {
  Q_OBJECT

private slots:
  static void records_survive_a_round_trip() {
    survives_round_trip(example_attempt());
    survives_round_trip(example_grade());
    survives_round_trip(Settings{});
    survives_round_trip(example_request());
    survives_round_trip(example_reply());
  }

  // Guards against changing a rule by accident. docs/architecture.md lists them.
  static void settings_start_at_the_agreed_values() {
    QCOMPARE(to_json(Settings{}),
             std::string(R"({"solves_to_learn":2,"solves_to_master":3,"days_before_mastery":7,)"
                         R"("review_days":[2,7,21,60],"exam_pass":80,"model_graders_agreeing":2,)"
                         R"("tokens_per_call":15000,"problems_ready":2})"));
  }

  static void bad_attempts_are_refused_data() {
    change_columns();
    QTest::newRow("empty id") << R"("attempt-1")" << R"("")" << "'id'";
    QTest::newRow("missing id") << R"("id":"attempt-1",)" << "" << "'id' not found";
    QTest::newRow("null id") << R"("attempt-1")" << "null" << "'id'";
    QTest::newRow("unknown field") << R"("id":"attempt-1")" << R"("id":"attempt-1","mastered":true)"
                                   << "'mastered' not used";
    QTest::newRow("unknown purpose") << R"("practice")" << R"("homework")" << "'purpose'";
    QTest::newRow("negative time") << "312" << "-1" << "'seconds_spent'";
    QTest::newRow("time as text") << "312" << R"("312")" << "'seconds_spent'";
    QTest::newRow("fractional time") << "312" << "312.5" << "'seconds_spent'";
    QTest::newRow("time too big for 64 bits")
        << "312" << "99999999999999999999" << "'seconds_spent'";
    QTest::newRow("bad hint") << "1798599900" << "-5" << "'shown_at'";
    QTest::newRow("cut off") << "}]}" << "}]" << "parse document";
  }
  static void bad_attempts_are_refused() { refuses_change(example_attempt()); }

  static void bad_grades_are_refused_data() {
    change_columns();
    QTest::newRow("certainty over 100") << R"("certainty":100)" << R"("certainty":101)"
                                        << "'certainty'";
    QTest::newRow("certainty under 0") << R"("certainty":100)" << R"("certainty":-1)"
                                       << "'certainty'";
    QTest::newRow("no graders") << R"("graders_agreeing":1)" << R"("graders_agreeing":0)"
                                << "'graders_agreeing'";
    QTest::newRow("correct as a number") << R"("correct":true)" << R"("correct":1)" << "'correct'";
    QTest::newRow("empty topic") << R"("elimination")" << R"("")" << "'topic_id'";
  }
  static void bad_grades_are_refused() { refuses_change(example_grade()); }

  static void bad_settings_are_refused_data() {
    change_columns();
    QTest::newRow("no token limit") << "15000" << "0" << "'tokens_per_call'";
    QTest::newRow("pass mark over 100") << "80" << "101" << "'exam_pass'";
    QTest::newRow("no reviews") << "[2,7,21,60]" << "[]" << "review_days needs a day";
    QTest::newRow("reviews out of order") << "[2,7,21,60]" << "[2,21,7]" << "later than the last";
    QTest::newRow("repeated review day") << "[2,7,21,60]" << "[2,2,7]" << "later than the last";
    QTest::newRow("review after 0 days") << "[2,7,21,60]" << "[0,7]" << "'review_days'";
    QTest::newRow("mastered as easily as learned")
        << R"("solves_to_master":3)" << R"("solves_to_master":2)" << "solves_to_master";
  }
  static void bad_settings_are_refused() { refuses_change(Settings{}); }

  static void bad_helper_messages_are_refused() {
    QVERIFY(!from_json<HelperRequest>(R"({"id":"r","task":"delete"})").record.has_value());
    QVERIFY(!from_json<HelperRequest>(R"({"id":"","task":"ping"})").record.has_value());
    QVERIFY(!from_json<HelperReply>(R"({"request_id":"r","status":"ok","message":""})")
                 .record.has_value());
    QVERIFY(!from_json<HelperReply>("Traceback (most recent call last):").record.has_value());
    QVERIFY(!from_json<HelperReply>("").record.has_value());
  }

  static void bad_values_cannot_be_made() {
    QVERIFY_THROWS_EXCEPTION(std::out_of_range, static_cast<void>(Percent(101)));
    QVERIFY_THROWS_EXCEPTION(std::out_of_range, static_cast<void>(Count(-1)));
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, static_cast<void>(Id("")));
    QCOMPARE(Percent(0).value(), 0);
    QCOMPARE(Percent(100).value(), 100);
  }

  static void bad_records_cannot_be_written() {
    Attempt attempt = example_attempt();
    attempt.answers.clear();
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, static_cast<void>(to_json(attempt)));

    Grade grade = example_grade();
    grade.answers.clear();
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, static_cast<void>(to_json(grade)));

    Settings settings;
    settings.review_days = {7, 2};
    QVERIFY_THROWS_EXCEPTION(std::invalid_argument, static_cast<void>(to_json(settings)));

    attempt = example_attempt();
    attempt.reasoning = "\xff"; // not UTF-8
    QVERIFY_THROWS_EXCEPTION(std::runtime_error, static_cast<void>(to_json(attempt)));
  }
};

QTEST_GUILESS_MAIN(RecordsTest)
#include "records_test.moc"
