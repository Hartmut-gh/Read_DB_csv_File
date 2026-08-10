#ifndef DETAILSDIALOG_H
#define DETAILSDIALOG_H

#include <QDialog>

class QLabel;

class DetailsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DetailsDialog(const QString &html,
                           QWidget *parent = nullptr);

private:
    QLabel *m_label;
};

#endif // DETAILSDIALOG_H
