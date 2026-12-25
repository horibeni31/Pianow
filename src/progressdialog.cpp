#include "src/progressdialog.h"
#include "src/practicestats.h"
#include "ui_progressdialog.h"
#include <QDate>
#include <QHeaderView>
#include <QLocale>

namespace {
const int MAX_DAYS = 14;
const int MAX_ITEMS = 10;

void addRow(QTableWidget *table, const QStringList &cells) {
  const int row = table->rowCount();
  table->insertRow(row);
  for (int column = 0; column < cells.size(); column++) {
    QTableWidgetItem *item = new QTableWidgetItem(cells[column]);
    if (column > 0)
      item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    table->setItem(row, column, item);
  }
}

void setUpTable(QTableWidget *table) {
  QHeaderView *header = table->horizontalHeader();
  header->setSectionResizeMode(QHeaderView::ResizeToContents);
  header->setSectionResizeMode(0, QHeaderView::Stretch);
  header->setHighlightSections(false);
  header->setMinimumSectionSize(110);
  for (int column = 0; column < table->columnCount(); column++)
    table->horizontalHeaderItem(column)->setTextAlignment(
        (column ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
}

QString percent(double share) {
  return QString("%1%").arg(qRound(share * 100));
}
} // namespace

ProgressDialog::ProgressDialog(const PracticeStats &stats, QWidget *parent)
    : QDialog(parent), _ui(new Ui::ProgressDialog()) {
  _ui->setupUi(this);
  setUpTable(_ui->tblDays);
  setUpTable(_ui->tblWeakest);

  const QList<QString> dates = stats.days().keys();
  for (int i = dates.size() - 1; i >= qMax(0, dates.size() - MAX_DAYS); i--) {
    const PracticeStats::Day day = stats.days()[dates[i]];
    if (day.answers == 0)
      continue;
    addRow(_ui->tblDays,
           {QLocale().toString(QDate::fromString(dates[i], Qt::ISODate),
                               QLocale::ShortFormat),
            QString::number(day.answers),
            percent(1 - double(day.missed) / day.answers)});
  }
  for (const QString &id : stats.weakest(MAX_ITEMS)) {
    const PracticeStats::Item item = stats.items()[id];
    addRow(_ui->tblWeakest,
           {id, percent(item.missRate),
            tr("%1 s").arg(QLocale().toString(item.msecs / 1000, 'f', 1))});
  }

  const bool hasDays = _ui->tblDays->rowCount() > 0;
  _ui->lblDays->setText(hasDays ? tr("Recent days")
                                : tr("Nothing yet. Your results appear here "
                                     "after you practice."));
  _ui->tblDays->setVisible(hasDays);
  const bool hasWeakest = _ui->tblWeakest->rowCount() > 0;
  _ui->lblWeakest->setVisible(hasWeakest);
  _ui->tblWeakest->setVisible(hasWeakest);
}

ProgressDialog::~ProgressDialog() { delete _ui; }
