#ifndef PROGRESS_DIALOG_H
#define PROGRESS_DIALOG_H
#include <QDialog>

class PracticeStats;
namespace Ui {
class ProgressDialog;
}

// Shows recent results and what needs more practice.
class ProgressDialog : public QDialog {
  Q_OBJECT
public:
  ProgressDialog(const PracticeStats &stats, QWidget *parent = nullptr);
  ~ProgressDialog();

private:
  Ui::ProgressDialog *_ui;
};

#endif
