#include "types/json.hpp"

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QString>
#include <QTest>
#include <QVariant>

namespace {

QJsonObject definitions() {
  const QByteArray schema = QByteArray::fromStdString(types::records_schema());
  return QJsonDocument::fromJson(schema)["$defs"].toObject();
}

// The value of one rule, such as "maximum", for a field of a record. Undefined
// when the schema doesn't have it.
QJsonValue rule(const QString& record, const QString& field, const QString& name) {
  const QJsonObject all = definitions();
  QJsonObject found = all["types__" + record].toObject()["properties"].toObject()[field].toObject();
  if (found.contains("$ref")) {
    found = all[found["$ref"].toString().section('/', -1)].toObject();
  }
  for (const auto part : found["allOf"].toArray()) {
    if (part.toObject().contains(name)) {
      return part[name];
    }
  }
  return found.value(name);
}

} // namespace

class SchemaTest : public QObject {
  Q_OBJECT

private slots:
  // The limits have to reach the schema, not only the C++ types.
  static void fields_carry_their_limits_data() {
    QTest::addColumn<QString>("record");
    QTest::addColumn<QString>("field");
    QTest::addColumn<QString>("name");
    QTest::addColumn<int>("limit");

    QTest::newRow("exam_pass from") << "Settings" << "exam_pass" << "minimum" << 0;
    QTest::newRow("exam_pass to") << "Settings" << "exam_pass" << "maximum" << 100;
    QTest::newRow("certainty to") << "Grade" << "certainty" << "maximum" << 100;
    QTest::newRow("graders from") << "Grade" << "graders_agreeing" << "minimum" << 1;
    QTest::newRow("seconds from") << "Attempt" << "seconds_spent" << "minimum" << 0;
    QTest::newRow("id length from") << "Attempt" << "id" << "minLength" << 1;
  }
  static void fields_carry_their_limits() {
    QFETCH(const QString, record);
    QFETCH(const QString, field);
    QFETCH(const QString, name);
    QFETCH(const int, limit);
    const QJsonValue found = rule(record, field, name);
    QVERIFY2(found.isDouble(), "the schema has no such limit");
    QCOMPARE(found.toInt(), limit);
  }

  static void unlimited_numbers_have_no_maximum() {
    QVERIFY(rule("Settings", "tokens_per_call", "maximum").isUndefined());
    QVERIFY(rule("Attempt", "submitted_at", "maximum").isUndefined());
  }
};

QTEST_GUILESS_MAIN(SchemaTest)
#include "schema_test.moc"
