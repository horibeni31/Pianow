#include "src/practicestats.h"
#include <QDate>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <algorithm>

namespace {
const double RECENT = 0.3; // share of the latest answer in the averages
const double NEW_ITEM_WEIGHT = 2;
const qint64 MAX_MSECS = 15000; // longer than this is a break, not thinking
} // namespace

PracticeStats *PracticeStats::getInstance() {
  static PracticeStats instance(
      QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) +
      "/progress.json");
  return &instance;
}

PracticeStats::PracticeStats(const QString &path) : _path(path) { load(); }

void PracticeStats::record(const QString &id, bool missed, qint64 msecs) {
  msecs = std::min(msecs, MAX_MSECS);
  Item &item = _items[id];
  const double share = item.answers ? RECENT : 1;
  item.missRate += share * ((missed ? 1 : 0) - item.missRate);
  item.msecs += share * (msecs - item.msecs);
  item.answers++;

  Day &day = _days[QDate::currentDate().toString(Qt::ISODate)];
  day.answers++;
  if (missed)
    day.missed++;
  save();
}

std::vector<double>
PracticeStats::weights(const std::vector<QString> &ids) const {
  double total = 0;
  int known = 0;
  for (const QString &id : ids) {
    if (_items.contains(id)) {
      total += _items[id].msecs;
      known++;
    }
  }
  const double average = known ? std::max(1.0, total / known) : 1;

  std::vector<double> ret;
  for (const QString &id : ids) {
    if (!_items.contains(id)) {
      ret.push_back(NEW_ITEM_WEIGHT);
      continue;
    }
    const Item item = _items[id];
    const double slowness =
        std::max(0.0, std::min(2.0, item.msecs / average - 1));
    ret.push_back(1 + 4 * item.missRate + slowness);
  }
  return ret;
}

std::vector<QString> PracticeStats::weakest(size_t count) const {
  const QList<QString> keys = _items.keys();
  std::vector<QString> ids(keys.begin(), keys.end());
  const std::vector<double> weight = weights(ids);
  std::vector<size_t> order;
  for (size_t i = 0; i < ids.size(); i++) {
    if (weight[i] > 1.25) // the rest is going well
      order.push_back(i);
  }
  std::stable_sort(order.begin(), order.end(),
                   [&](size_t a, size_t b) { return weight[a] > weight[b]; });
  std::vector<QString> ret;
  for (size_t i = 0; i < std::min(count, order.size()); i++)
    ret.push_back(ids[order[i]]);
  return ret;
}

void PracticeStats::load() {
  QFile file(_path);
  if (!file.open(QFile::ReadOnly))
    return;
  const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
  const QJsonObject items = root["items"].toObject();
  for (const QString &id : items.keys()) {
    const QJsonObject json = items[id].toObject();
    Item item;
    item.answers = json["answers"].toInt();
    item.missRate = json["missRate"].toDouble();
    item.msecs = json["msecs"].toDouble();
    _items[id] = item;
  }
  const QJsonObject days = root["days"].toObject();
  for (const QString &date : days.keys()) {
    const QJsonObject json = days[date].toObject();
    Day day;
    day.answers = json["answers"].toInt();
    day.missed = json["missed"].toInt();
    _days[date] = day;
  }
}

void PracticeStats::save() const {
  QJsonObject items;
  for (auto it = _items.begin(); it != _items.end(); ++it)
    items[it.key()] = QJsonObject{{"answers", it->answers},
                                  {"missRate", it->missRate},
                                  {"msecs", it->msecs}};
  QJsonObject days;
  for (auto it = _days.begin(); it != _days.end(); ++it)
    days[it.key()] =
        QJsonObject{{"answers", it->answers}, {"missed", it->missed}};

  QDir().mkpath(QFileInfo(_path).path());
  QSaveFile file(_path);
  if (!file.open(QFile::WriteOnly) ||
      file.write(QJsonDocument(QJsonObject{{"items", items}, {"days", days}})
                     .toJson()) < 0 ||
      !file.commit())
    qWarning() << "Could not save progress:" << file.errorString();
}
