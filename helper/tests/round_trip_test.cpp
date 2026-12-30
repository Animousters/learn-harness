#include "examples.hpp"
#include "types/attempt.hpp"
#include "types/json.hpp"
#include "types/settings.hpp"
#include "types/values.hpp"

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QString>
#include <QTest>

#include <cstdint>
#include <limits>
#include <string>

using namespace types;

// Sends records from this program to a running Python one (echo.py) and back.
class RoundTripTest : public QObject {
  Q_OBJECT

  QProcess python_;

  // Python reads the JSON into a record, applies the change, and answers with
  // either "json" or "refused".
  QJsonObject ask_python(const QString& record, const std::string& json,
                         const QJsonObject& change = {}) {
    const QJsonObject request = {
        {"record", record}, {"json", QString::fromStdString(json)}, {"change", change}};
    python_.write(QJsonDocument(request).toJson(QJsonDocument::Compact) + '\n');
    while (!python_.canReadLine()) {
      if (!python_.waitForReadyRead(10'000)) {
        qWarning("no answer from Python: %s", python_.readAllStandardError().constData());
        return {};
      }
    }
    return QJsonDocument::fromJson(python_.readLine()).object();
  }

  template <typename Record> void comes_back_unchanged(const QString& name, const Record& sent) {
    const QJsonObject answer = ask_python(name, to_json(sent));
    QVERIFY2(answer.contains("json"), qPrintable(answer["refused"].toString()));
    const Parsed<Record> back = from_json<Record>(answer["json"].toString().toStdString());
    QVERIFY2(back.record == sent, back.error.c_str());
  }

  // Python accepts the change, because it doesn't know the limits. C++ must not.
  template <typename Record>
  void refused_on_return(const QString& name, const Record& sent, const QJsonObject& change,
                         const QString& field) {
    const QJsonObject answer = ask_python(name, to_json(sent), change);
    QVERIFY2(answer.contains("json"), qPrintable(answer["refused"].toString()));
    const Parsed<Record> back = from_json<Record>(answer["json"].toString().toStdString());
    QVERIFY2(!back.record.has_value(), "C++ accepted a bad record from Python");
    QVERIFY2(QString::fromStdString(back.error).contains(field), back.error.c_str());
  }

private slots:
  void initTestCase() {
    python_.setWorkingDirectory(REPOSITORY);
    python_.start(UV,
                  {"run", "--locked", "--project", "helper", "python", "-m", "helper.tests.echo"});
    QVERIFY(python_.waitForStarted());
  }

  void cleanupTestCase() {
    python_.closeWriteChannel();
    QVERIFY(python_.waitForFinished());
    QCOMPARE(python_.exitCode(), 0);
  }

  void good_records_come_back_unchanged() {
    comes_back_unchanged("Attempt", example_attempt());
    comes_back_unchanged("Grade", example_grade());
    comes_back_unchanged("Settings", Settings{});
    comes_back_unchanged("HelperRequest", example_request());
    comes_back_unchanged("HelperReply", example_reply());
  }

  void unusual_values_come_back_unchanged() {
    Attempt attempt = example_attempt();
    attempt.seconds_spent = std::numeric_limits<std::int64_t>::max();
    attempt.answers = {{.label = "", .text = ""},
                       {.label = "😀 é e\u0301", .text = "\t\r\n\\\"/\x01\x7f\u2028"}};
    attempt.reasoning = std::string("a\0b", 3) + std::string(100'000, 'x');
    attempt.hints = {};
    comes_back_unchanged("Attempt", attempt);
  }

  void python_refuses_bad_json_data() {
    QTest::addColumn<QString>("from");
    QTest::addColumn<QString>("to");
    QTest::addColumn<QString>("error");
    QTest::newRow("missing field") << R"("id":"attempt-1",)" << "" << "missing id";
    QTest::newRow("unknown field") << R"("id":)" << R"("mastered":true,"id":)"
                                   << "unknown mastered";
    QTest::newRow("wrong type") << "312" << R"("312")" << "Attempt.seconds_spent";
    QTest::newRow("unknown choice") << "practice" << "homework" << "Attempt.purpose";
    QTest::newRow("wrong type in a list") << "1798599900" << "null" << "Attempt.hints[0].shown_at";
    QTest::newRow("cut off") << "}]}" << "}]" << "not JSON";
  }
  void python_refuses_bad_json() {
    QFETCH(const QString, from);
    QFETCH(const QString, to);
    QFETCH(const QString, error);
    QString json = QString::fromStdString(to_json(example_attempt()));
    QCOMPARE(json.count(from), 1);
    json.replace(from, to);

    const QString refused = ask_python("Attempt", json.toStdString())["refused"].toString();
    QVERIFY2(refused.contains(error), qPrintable(refused));
  }

  void cpp_refuses_values_out_of_range() {
    refused_on_return("Grade", example_grade(), {{"certainty", 140}}, "'certainty'");
    refused_on_return("Grade", example_grade(), {{"graders_agreeing", 0}}, "'graders_agreeing'");
    refused_on_return("Attempt", example_attempt(), {{"id", ""}}, "'id'");
    refused_on_return("Attempt", example_attempt(), {{"seconds_spent", -1}}, "'seconds_spent'");
    refused_on_return("Attempt", example_attempt(), {{"answers", QJsonArray()}}, "needs an answer");
    refused_on_return("Settings", Settings{}, {{"solves_to_master", 1}}, "solves_to_master");
    refused_on_return("HelperReply", example_reply(), {{"request_id", ""}}, "'request_id'");
  }

  void python_does_not_send_a_wrong_type() {
    const QJsonObject answer =
        ask_python("Grade", to_json(example_grade()), {{"certainty", "high"}});
    QCOMPARE(answer["refused"].toString(), "Grade.certainty: expected a whole number");
  }
};

QTEST_GUILESS_MAIN(RoundTripTest)
#include "round_trip_test.moc"
