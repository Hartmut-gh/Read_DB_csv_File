#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "categories.h"

#include <QMainWindow>

#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QSettings>

#include <QHBoxLayout>
#include <QStandardItemModel>
#include <QButtonGroup>

#include <QMessageBox>
#include <QStringList>

#include <QDebug>


extern QList<CategoryInfo> categories;


struct MonthEndBalance
{
    QDate  EndOfMonth;
    double balance;
};


QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_pB_openFile_clicked(bool checked);

    void on_pB_ready_clicked();

    void on_table_Data_clicked(const QModelIndex &index);

    void on_pB_Categories_clicked();

private:
    Ui::MainWindow *ui;

    int rowLastAmount  = 6 - 1;
    int rowTableHeader = 8 - 1;

    // Current csv structure in "German", the only supported language at the moment
    // 0           1         2                                      3                           4                  5                      6   7                              8               9            10              11       12                     13                  14                 15   16       17
    // Buchungstag;Wert      ;Umsatzart                            ;Begünstigter / Auftraggeber;Verwendungszweck  ;IBAN / Kontonummer    ;BIC;Kundenreferenz                ;Mandatsreferenz;Gläubiger ID;Fremde Gebühren;Betrag  ;Abweichender Empfänger;Anzahl der Aufträge;Anzahl der Schecks;Soll;Haben   ;Währung
    // 29.5.2026  ;29.5.2026;SEPA Überweisung (Lohn, Gehalt, Rente);Arbeitgeber xy             ;LOHN/GEHALT       ;DE89430238696737805963;   ;348968340697230ß764ß3023473488;                ;           ;               ;3.235,23;                      ;                   ;                  ;    ;3.235,23;EUR
    QString row_name_lastAmount = "Letzter Kontostand";
    QString row_name_amount     = "Kontostand";
    QString col_name_date       = "Buchungstag";
    QString col_name_type       = "Umsatzart";
    QString col_name_who        = "Begünstigter / Auftraggeber";
    QString col_name_purpose    = "Verwendungszweck";
    QString col_name_iban       = "IBAN";
    QString col_name_amount     = "Betrag";

    int col_date    =  0;
    int col_type    =  2;
    int col_who     =  3;
    int col_purpose =  4;
    int col_iban    =  5;
    int col_amount  = 11;

    QString period;

    QList<Booking>         allBookings;
    QList<MonthEndBalance> allMonthEndBalance;

    QString csvFileName;
    QDate   startDate;
    double  startBalance;
    double  endBalance;

    QButtonGroup        *monthGroup;
    QHBoxLayout         *buttonLayout;
    QStandardItemModel  *model;
    QDate               activeMonth = QDate(1970, 1, 1);
    QPushButton         *activeMonthButton = nullptr;

    void showMonth(const QDate &month);
    void openCSVFile(bool newFile);
    void putStringInTable(CategoryInfo &cat, QString text, int row, int column);
    void putStringInTable(CategoryInfo &cat, QString text, int row, int column, QString toolTip);

};
#endif // MAINWINDOW_H
