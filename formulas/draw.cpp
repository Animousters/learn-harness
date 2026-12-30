#include <QtWidgets>
#include "latex.h"
#include "platform/qt/graphic_qt.h"
#include <memory>
int main(int c, char** v) {
  QApplication a(c, v); if (QString(v[3]) == "bundled") tex::LaTeX::initBundled(); else tex::LaTeX::init(v[3]);
  QFile f(v[1]); if (!f.open(QIODevice::ReadOnly)) return 2;
  const QStringList L = QString::fromUtf8(f.readAll()).split('\n', Qt::SkipEmptyParts);
  bool dark = c > 4 && QString(v[4]) == "dark"; double dpr = c > 5 ? atof(v[5]) : 2; float px = 20;
  QImage im(QSize(820, 2600) * dpr, QImage::Format_RGB32); im.setDevicePixelRatio(dpr); im.fill(dark ? QColor("#222") : QColor("white"));
  QPainter p(&im); p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
  double y = 6; int n = 0, bad = 0; qint64 us = 0; QElapsedTimer t;
  for (auto& s : L) {
    if (s.startsWith('#')) continue; ++n; QString err; std::unique_ptr<tex::TeXRender> r; t.start();
    try { r.reset(tex::LaTeX::parse((s).toStdWString(), 780, px, px / 3.f, dark ? 0xffdddddd : 0xff000000)); if (!r) err = "null result"; }
    catch (const std::exception& e) { err = e.what(); }
    p.setFont(QFont("monospace", 6)); p.setPen(err.isEmpty() ? Qt::gray : Qt::red); p.drawText(QPointF(6, y + 8), QString::number(n) + (err.isEmpty() ? "" : "  !! " + err));
    if (r) { p.save(); tex::Graphics2D_qt g(&p); r->draw(g, 30, int(y + 12)); p.restore(); y += r->getHeight(); }
    us += t.nsecsElapsed() / 1000; y += 24; if (!err.isEmpty()) { ++bad; printf("%d %s\n", n, qPrintable(err)); }
  }
  p.end(); im.copy(0, 0, int(820 * dpr), int(y * dpr)).save(v[2]);
  printf("%s: %d formulas, %d with errors, %lld us each\n", v[2], n, bad, (long long)(us / n));
}
