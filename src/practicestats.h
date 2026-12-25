#ifndef PRACTICE_STATS_H
#define PRACTICE_STATS_H
#include <QMap>
#include <QString>
#include <vector>

// Remembers how well each note and chord goes, kept between runs.
class PracticeStats {
public:
  struct Item {
    int answers = 0;
    // Both are averages that favor recent answers.
    double missRate = 0;
    double msecs = 0;
  };
  struct Day {
    int answers = 0;
    int missed = 0;
  };

  static PracticeStats *getInstance();
  explicit PracticeStats(const QString &path);

  // Call once per answer. Missed means it wasn't right the first time.
  void record(const QString &id, bool missed, qint64 msecs);

  // How often to ask each of the given items, relative to each other. Missed,
  // slow and new ones have a higher weight.
  std::vector<double> weights(const std::vector<QString> &ids) const;
  // The items that need practice, worst first.
  std::vector<QString> weakest(size_t count) const;

  const QMap<QString, Item> &items() const { return _items; }
  // By ISO date.
  const QMap<QString, Day> &days() const { return _days; }

private:
  void load();
  void save() const;

  QString _path;
  QMap<QString, Item> _items;
  QMap<QString, Day> _days;
};

#endif
