#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "managecategories.h"
#include "detailsdialog.h"
#include "chartdialog.h"
#include "chartdialogqtgraphs.h"

#include <algorithm>
#include <QLocale>

#include <QMessageBox>
#include <QTextBrowser>
#include <QDialogButtonBox>

#include <QClipboard>

#include <QTimer>


// =============================================================================================================
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);


    QTimer::singleShot(0, this, [this]() {
        auto l = ui->centralwidget->layout();

        qInfo() << "central:"
                 << ui->centralwidget->geometry();

        qInfo() << "layout margins:"
                 << l->contentsMargins();

        qInfo() << "layout geometry:"
                 << l->geometry();

        qInfo() << "layout sizeHint:"
                 << l->sizeHint();

        qInfo() << "central sizeHint:"
                 << ui->centralwidget->sizeHint();

        qInfo() << centralWidget()->layout();
        qInfo() << centralWidget()->children();

        qInfo() << centralWidget()->layout()->count();

        for (int i = 0; i < centralWidget()->layout()->count(); ++i)
        {
            auto item = centralWidget()->layout()->itemAt(i);
            qInfo() << i
                     << "geometry:" << item->geometry()
                     << "sizeHint:" << item->sizeHint()
                     << "min:" << item->minimumSize();
        }
    });


    // Month Button Liste ein Layout hinzufügen
    buttonLayout = new QHBoxLayout(ui->widget_MonthButtons);
    ui->widget_MonthButtons->setStyleSheet("");
    monthGroup = new QButtonGroup(this);
    monthGroup->setExclusive(true);

    // Tabellen Header hinzufügen
    model = new QStandardItemModel(this);

    QStringList headers;
    headers << "Kategorie"
            << "Einzelwerte"
            << "Monat"
            << "Gesamt"
            << "Durchschnitt";

    ui->table_Data->resizeColumnsToContents();

    model->setHorizontalHeaderLabels(headers);
    ui->table_Data->setModel(model);

    ui->table_Data->horizontalHeader()->setStyleSheet(
        "QHeaderView::section {"
        "    background-color: #F0F0F0;"
        "    color: black;"
        "    padding: 2px 10px 2px 10px;"
        "}"
        );

    loadCategories();

    QSettings settings;
    if (settings.contains("MainWindow/geometry"))
        restoreGeometry(settings.value("MainWindow/geometry").toByteArray());


    QTimer::singleShot(0, this, [this]() {
        // Letzten Pfad aus settings lesen
        QSettings settings;
        QString startDir = settings.value(
                                       "LastDirectory",
                                       QDir::homePath()).toString();

        QDir dir(startDir);

        QStringList files = dir.entryList(
            QStringList() << "Kontoumsaetze_*.csv",
            QDir::Files,
            QDir::Name      // alphabetisch aufsteigend
            );

        if (!files.isEmpty()) {
            QString highestFile = dir.filePath(files.last());
            csvFileName = highestFile;
            qInfo() << "Gefunden:" << csvFileName;
        } else {
            csvFileName = "";
            qInfo() << "Keine passende Datei im letzten Ordner gefunden.";
        }

        openCSVFile(true);
    });


}

// =============================================================================================================
MainWindow::~MainWindow()
{
    QSettings settings;
    settings.beginGroup("MainWindow");
    settings.setValue("geometry", saveGeometry());
    settings.endGroup(); // MainWindow

    delete ui;
}


// =============================================================================================================
void MainWindow::on_pB_ready_clicked()
{
    close();
}

// =============================================================================================================
double StringToDouble(QString s)
{
    s.remove('.');
    s.replace(',', '.');

    double value = s.toDouble();
    return value;
}


// =============================================================================================================
void MainWindow::openCSVFile(bool newFile)
{
    if (csvFileName == "")
    {
        ui->label_activeFile->setText("...");
        return;
    }

    // Dateinamen ins Label schreiben
    ui->label_activeFile->setText(csvFileName);

    QFile file(csvFileName);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QMessageBox::critical(this,
                              tr("Fehler"),
                              QString("Datei '%1' konnte nicht geöffnet werden.").arg(csvFileName));
        return;
    }

    // Datei einlesen
    QTextStream in(&file);
    QStringList lines;
    while (!in.atEnd())
    {
        lines << in.readLine();
    }
    // Datei schließen
    file.close();

    int cur_line = 0;
    period = "";
    // "Letzter Kontostand" finden
    for (; cur_line < lines.size(); ++cur_line)
    {
        QStringList cols = lines[cur_line].split(';');

        if (cols[0].trimmed() == row_name_lastAmount)
        {
            rowLastAmount = cur_line;
            startBalance = StringToDouble(cols[4].trimmed());
            period = (cur_line > 0)? lines[cur_line - 1] : "";
            break;
        }
    }

    // Tabellen-Header via "Buchungstag" finden
    bool done = false;
    for (++cur_line; cur_line < lines.size() && !done; ++cur_line)
    {
        QStringList cols = lines[cur_line].split(';');

        // "Buchungstag" (col_name_date) in der Zeile suchen
        for (int c = 0; c < cols.size() && !done; ++c)
        {
            if (cols[c].trimmed() == col_name_date)
            {   // gefunden
                rowTableHeader = cur_line;
                col_date = c;

                // jetzt alle anderen Spalten finden
                for (int c = 0; c < cols.size(); ++c)
                {
                    cols[c] = cols[c].trimmed();

                    if (cols[c] == col_name_type   ) col_type    = c;
                    if (cols[c] == col_name_who    ) col_who     = c;
                    if (cols[c] == col_name_purpose) col_purpose = c;
                    if (cols[c] == col_name_iban   ) col_iban    = c;
                    if (cols[c] == col_name_amount ) col_amount  = c;
                }
                done = true;
            }
        }
    }

    // Tabelle selbst einlesen
    allBookings.clear();
    allMonthEndBalance.clear();
    for (int i = rowTableHeader+1; i < lines.size(); ++i)
    {
        QStringList cols = lines[i].split(';');

        if (cols[0].trimmed() == "Kontostand")
            break;

        // Buchung verarbeiten
        Booking curBooking;
        curBooking.bookingDate = QDate::fromString(cols[col_date].trimmed(), "d.M.yyyy");
        curBooking.type        = cols[col_type].trimmed();
        curBooking.partner     = cols[col_who].trimmed();
        curBooking.purpose     = cols[col_purpose].trimmed();
        curBooking.IBAN        = cols[col_iban].trimmed();
        curBooking.amount      = StringToDouble(cols[col_amount].trimmed());

        curBooking.category = findCategory(curBooking.type, curBooking.partner, curBooking.purpose, curBooking.IBAN);

        allBookings.append(curBooking);
    }

    // Letzte Zeile:  Kontostand;31.5.2026;;;3.456,78;EUR
    QStringList cols = lines[lines.size()-1].split(';');
    endBalance = StringToDouble(cols[4].trimmed());

    std::sort(allBookings.begin(),
              allBookings.end(),
              [](const Booking &a, const Booking &b)
              {
                  return a.bookingDate < b.bookingDate;
              });


    // Monats-Enden Salden berechnen
    startDate  = (allBookings.size() > 0)? allBookings[0].bookingDate : QDate(1970, 1, 1);
    QDate startMonth = QDate(startDate.year(), startDate.month(), 1);
    QDate nextMonth  = startMonth.addMonths(1);

    double balance = startBalance;
    for (const Booking &booking : std::as_const(allBookings))
    {
        if (booking.bookingDate >= nextMonth)
        {
            MonthEndBalance curMonthEndBalance;
            curMonthEndBalance.EndOfMonth = nextMonth.addDays(-1);
            curMonthEndBalance.balance    = balance;
            allMonthEndBalance.append(curMonthEndBalance);

            nextMonth = nextMonth.addMonths(1);
        }
        balance += booking.amount;
    }
    if (allBookings.size() > 0)
    {
        MonthEndBalance curMonthEndBalance;
        curMonthEndBalance.EndOfMonth = nextMonth.addDays(-1);
        curMonthEndBalance.balance    = balance;
        allMonthEndBalance.append(curMonthEndBalance);
    }

    // Button Widget resetten
    for (QAbstractButton *button : monthGroup->buttons())
    {
        monthGroup->removeButton(button);
        button->deleteLater();
    }

    // Button Leiste Hintergrund
    if (allMonthEndBalance.size() > 0)
    {
        ui->widget_MonthButtons->setStyleSheet("background-color: #d4ebf2;");
    } else
    {
        ui->widget_MonthButtons->setStyleSheet("");
    }

    // Button Widget füllen
    QDate firstMonth = QDate(1970, 1 , 1);
    for (const MonthEndBalance &monthEndBalance : std::as_const(allMonthEndBalance))
    {
        QPushButton *button = new QPushButton(
            monthEndBalance.EndOfMonth.toString("MMM ''yy"),
            this);
        button->setCheckable(true);
        button->setStyleSheet(
            "QPushButton:checked {"
            "background-color: #ADD8E6;"
            "font-weight: bold;"
            "}"
            );

        buttonLayout->addWidget(button);
        monthGroup->addButton(button);
        QDate month = monthEndBalance.EndOfMonth;

        if (firstMonth == QDate(1970, 1 , 1))
            firstMonth = month;

        connect(button,
                &QPushButton::clicked,
                this,
                [this, month]()
                {   showMonth(month);
                });
    }

    // Zeitraum Label setzen
    ui->label_period->setText(QString("<i><b>Zeitraum:</b> %1</i>").arg(period));

    if (newFile)
    {
        if (auto buttons = monthGroup->buttons(); !buttons.isEmpty())
        {
            buttons.last()->click();
        }
        else
            activeMonth = QDate(1970, 1, 1);
    }
    else
    {
        if (activeMonth != QDate(1970, 1, 1))
        {
            QString activeMonthString = activeMonth.toString("MMM ''yy");

            for (QAbstractButton *button : monthGroup->buttons())
            {
                if (button->text() == activeMonthString)
                {
                    button->click();
                    break;
                }
            }
        }
    }
}
// =============================================================================================================
void MainWindow::on_pB_openFile_clicked(bool checked)
{

    // Letzten Pfad aus settings lesen
    QSettings settings;
    QString startDir = settings.value(
                                   "LastDirectory",
                                   QDir::homePath()).toString();

    // Auswahl Dialog öffnen
    QString fileName = QFileDialog::getOpenFileName(
        this,
        tr("CSV-Datei öffnen"),
        startDir,
        tr("CSV-Dateien (*.csv);;Alle Dateien (*.*)"));

    // Keine Auswahl -> Zurück
    if (fileName.isEmpty())
        return;

    // Verzeichnis für das nächste Mal merken
    QFileInfo fi(fileName);
    settings.setValue("LastDirectory", fi.absolutePath());

    // Datei öffnen
    csvFileName = fileName;
    openCSVFile(true);
}

// =============================================================================================================
CategoryInfo* findCategoryByID(int id)
{
    for (CategoryInfo &cat : categories)
    {
        if (cat.id == id)
            return &cat;
    }

    return nullptr;
}

// =============================================================================================================
void MainWindow::showMonth(const QDate &month)
{
    QLocale locale(QLocale::German);

    QFont boldFont;
    boldFont.setBold(true);

    activeMonth = month;

    int daysOfMonth = month.daysInMonth();
    int startMonth = 13;
    int monthCount = 0;

    // Tabelle leeren
    if (model->rowCount() > 0)
    {
        model->removeRows(0, model->rowCount());
    }

    // Balance am Anfang des Monats finden
    double balance = startBalance;
    for (const MonthEndBalance &monthEndBalance : std::as_const(allMonthEndBalance))
    {
        if (monthEndBalance.EndOfMonth == month)
            break;
        balance = monthEndBalance.balance;
    }

    QString textM = locale.toCurrencyString(balance, "€");
    QString textG = locale.toCurrencyString(startBalance, "€");

    QStandardItem *item1 = new QStandardItem("Start");
    QStandardItem *item2 = new QStandardItem("");
    QStandardItem *item3 = new QStandardItem(textM);
    QStandardItem *item4 = new QStandardItem(textG);

    item1->setFont(boldFont);
    item3->setFont(boldFont);  item3->setTextAlignment(Qt::AlignCenter);
    item4->setFont(boldFont);  item4->setTextAlignment(Qt::AlignCenter);

    QList<QStandardItem *> row1;
    row1 << item1 << item2 << item3 << item4;
    model->appendRow(row1);

    // Tabellen Zeilen erzeugen
    for (CategoryInfo &cat : categories)
    {
        QStandardItem *ctext = new QStandardItem(cat.text);

        ctext->setBackground(QBrush(QColor(cat.color)));
        ctext->setForeground(QColor(cat.color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
        ctext->setFlags(ctext->flags() & ~Qt::ItemIsEditable);

        QList<QStandardItem *> row;
        row << ctext << new QStandardItem("") << new QStandardItem("");
        model->appendRow(row);
        cat.singleList.clear();
        cat.balance    = 0.0;
        cat.totBalance = 0.0;
        cat.totData    = false;
        cat.nbr1st     = 0;
        cat.nbr2nd     = 0;
        cat.nbr3rd     = 0;
    }

    // Endbetrag zeigen
    for (const MonthEndBalance &monthEndBalance : std::as_const(allMonthEndBalance))
    {
        if (monthEndBalance.EndOfMonth == month)
        {
            textM = locale.toCurrencyString(monthEndBalance.balance, "€");
            break;
        }
    }
    item1 = new QStandardItem("End-Total");
    item2 = new QStandardItem("");
    item3 = new QStandardItem(textM);

    item1->setFont(boldFont);
    item3->setFont(boldFont);
    item3->setTextAlignment(Qt::AlignCenter);

    QList<QStandardItem *> row2;
    row2 << item1 << item2 << item3;
    model->appendRow(row2);
    // Zellen mergen
    int lastRow = model->rowCount() - 1;
    ui->table_Data->setSpan(lastRow, 2, 1, 2);

    // BookingLists clearen
    for (CategoryInfo &cat : categories)
        cat.bookingList.clear();

    // Tabelle filtern
    QDate prevMonth = QDate(month.year(), month.month(), 1).addDays(-1);
    double nonCatAmount = 0.0;
    for (Booking &booking : allBookings)
    {
        if (booking.bookingDate <= month)
        {
            startMonth = std::min(startMonth, booking.bookingDate.month());
            monthCount = booking.bookingDate.month() - startMonth + 1;

            CategoryInfo *cat = findCategoryByID(booking.category);
            if (cat)
            {
                cat->totBalance += booking.amount;
                cat->totData = true;

                if (booking.bookingDate.day() < daysOfMonth / 3)
                    cat->nbr1st++;
                else if (booking.bookingDate.day() < daysOfMonth / 3 * 2)
                    cat->nbr2nd++;
                else
                    cat->nbr3rd++;;

                if (booking.bookingDate > prevMonth && booking.bookingDate <= month)
                {
                    cat->balance += booking.amount;
                    textM = locale.toCurrencyString(booking.amount, "€");
                    cat->singleList.append(textM);
                    cat->bookingList.append(&booking);
                }
            }
            else
            {
                nonCatAmount += booking.amount;
            }
        }
    }

    // Werte anzeigen
    for (int c=0; c < categories.size();  ++c)
    {
        CategoryInfo cat = categories[c];

        // Einzelwerte:
        textM.clear();
        for (const QString &single : std::as_const(cat.singleList))
        {
            if (textM != "") textM += " | ";
            textM += single;
        }
        putStringInTable(cat, textM, c+1, 1, "Drauf klicken für Details und Zwischenablage-Kopie");

        // Amount:
        textM = (cat.singleList.size() == 0)? "" : locale.toCurrencyString(cat.balance, "€");
        putStringInTable(cat, textM, c+1, 2);

        // TotalAmount:
        textM = (cat.totData)? locale.toCurrencyString(cat.totBalance, "€") : "";
        putStringInTable(cat, textM, c+1, 3);

        // Average:
        double avg = 0.0;
             if (month.day() == daysOfMonth)        avg = cat.totBalance /  monthCount;
        else if ((cat.nbr3rd + 1)/ monthCount  > 0) avg = cat.totBalance / (monthCount - 1/3);
        else                                        avg = cat.totBalance / (monthCount - 2/3);

        textM = (cat.totData)? locale.toCurrencyString(avg, "€") : "";
        putStringInTable(cat, textM, c+1, 4);
    }

    if (nonCatAmount > 0.0)
    {
        textM = locale.toCurrencyString(nonCatAmount, "€");
        QMessageBox::information(this, "Nicht kategorisierte Summe", textM);
    }


    // Spaltenbreiten automatisch anpassen
    ui->table_Data->resizeColumnsToContents();

    // Spalte 1 maximal 1000 Pixel
    ui->table_Data->setColumnWidth(1, std::min(ui->table_Data->columnWidth(1), 1000));

    int tableWidth = ui->table_Data->verticalHeader()->width();

    for (int i = 0; i < ui->table_Data->model()->columnCount(); ++i)
    {
        tableWidth += ui->table_Data->columnWidth(i);
    }

    // Rahmen/Scrollbars etwas berücksichtigen
    tableWidth += ui->table_Data->frameWidth() * 2 + 20 + 20;  // extra 20 wegen BoldFont im Header

    // Fenster verbreitern, falls nötig
    resize(std::max(1000, tableWidth), height());
}


// =============================================================================================================
void MainWindow::putStringInTable(CategoryInfo &cat, QString text, int row, int column)
{
    QStandardItem *stext = new QStandardItem(text);
    stext->setBackground(QBrush(QColor(cat.color)));
    stext->setForeground(QColor(cat.color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
    stext->setFlags(stext->flags() & ~Qt::ItemIsEditable);
    model->setItem(row, column, stext);
    QStandardItem *item = model->item(row, column);
    if (item)
        item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
}

// =============================================================================================================
void MainWindow::putStringInTable(CategoryInfo &cat, QString text, int row, int column, QString toolTip)
{
    QStandardItem *stext = new QStandardItem(text);
    stext->setBackground(QBrush(QColor(cat.color)));
    stext->setForeground(QColor(cat.color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
    stext->setFlags(stext->flags() & ~Qt::ItemIsEditable);
    stext->setToolTip(toolTip);
    model->setItem(row, column, stext);
}

// =============================================================================================================
QString findKeywordsInString(QStringList keywords, QString &text)
{
    QString textEscaped = text.toHtmlEscaped();

    // Sortieren, damit nicht u.U. das erste Ersetzen den zweiten Treffer zerstört
    std::sort(keywords.begin(), keywords.end(),
              [](const QString &a, const QString &b)
              {
                  return a.length() > b.length();
              });

    for (const QString &keyword : keywords)
    {
        QString escapedKeyword = keyword.toHtmlEscaped();

        textEscaped.replace(
            escapedKeyword,
            "<b>" + escapedKeyword + "</b>",
            Qt::CaseInsensitive
            );
    }
    return textEscaped;
}

// =============================================================================================================
void MainWindow::on_table_Data_clicked(const QModelIndex &index)
{
    if (!index.isValid()) return;

    int row = index.row();
    int col = index.column();

    if ((col != 1 && col != 2 && col != 3) || row <= 0) return;

    switch (col)
    {case 1:  // "Einzelwerte"
    {
        QList<Booking*>bList =categories[row-1].bookingList;

        if (row >= 1 && row <= categories.size() && categories[row-1].bookingList.size() > 0 )
        {
            QString html;
            QString equation = "=";

            html += "<table border='1' cellspacing='0' cellpadding='2'>";
            html += "<tr><th>Datum</th><th>Partner</th><th>Typ</th><th>Zweck</th><th>IBAN</th><th>Betrag</th></tr>";

            for (Booking *booking : std::as_const(categories[row-1].bookingList))
            {
                html += "<tr>";
                html += "<td>" + booking->bookingDate.toString("dd.MM.yyyy") + "</td>";

                QString partner = findKeywordsInString(categories[row-1].keywords, booking->partner);
                html += "<td>" + partner + "</td>";

                QString type = findKeywordsInString(categories[row-1].keywords, booking->type);
                html += "<td>" + type + "</td>";

                QString purpose = findKeywordsInString(categories[row-1].keywords, booking->purpose);
                html += "<td>" + purpose + "</td>";

                QString IBAN = findKeywordsInString(categories[row-1].keywords, booking->IBAN);
                html += "<td>" + IBAN + "</td>";

                html += "<td align='right'>" +
                        QLocale(QLocale::German).toCurrencyString(booking->amount, "€") +
                        "</td>";
                html += "</tr>";

                equation += (booking->amount < 0)
                                ? QString(" - ") + QString::number(-booking->amount, 'f', 2).replace('.', ',')
                                : QString(" + ") + QString::number( booking->amount, 'f', 2).replace('.', ',');


            }
            html += "</table>";
            html += "<br><center><i><font color=blue><u>Hinweis:</u> Formel ist jetzt in der Zwischenablage.</font></i></center>";


            QApplication::clipboard()->setText(equation);

            DetailsDialog dlg(html, this);
            dlg.exec();
        }
        break;
    }

    case 2:  // "Monatssumme"
    {
        QVector<ChartDialogQtGraphs::DataValue> data;
        int checkRow = (row == categories.size())? 0 : row;
        QDate monthBegin(activeMonth.year(), activeMonth.month(), 1);

        for (Booking &booking : allBookings)
        {
            if (booking.bookingDate >= monthBegin && booking.bookingDate <= activeMonth)
            {
                if (booking.category == checkRow)
                {
                    ChartDialogQtGraphs::DataValue singleData;
                    singleData.dataDate = booking.bookingDate;
                    singleData.value    = booking.amount;
                    data.append(singleData);
                }
            }
        }

        if (data.size() > 0)
        {
            ChartDialogQtGraphs dlg(data, categories[row-1].text,this);
            dlg.exec();
        }
        break;
    }

    case 3:  // "Gesamtsumme"
    {
        QVector<ChartDialogQtGraphs::DataValue> data;
        int checkRow = (row == categories.size())? 0 : row;

        for (Booking &booking : allBookings)
        {
            if (booking.bookingDate <= activeMonth)
            {
                if (booking.category == checkRow)
                {
                    ChartDialogQtGraphs::DataValue singleData;
                    singleData.dataDate = booking.bookingDate;
                    singleData.value    = booking.amount;
                    data.append(singleData);
                }
            }
        }

        if (data.size() > 0)
        {
            ChartDialogQtGraphs dlg(data, categories[row-1].text,this);
            dlg.exec();
        }
        break;
    }
    }
}

// =============================================================================================================
void MainWindow::on_pB_Categories_clicked()
{
    ManageCategories dlg(this);
    if (dlg.exec() == QDialog::Accepted)
    {
        saveCategories();

        openCSVFile(false);
    }
}

// =============================================================================================================
