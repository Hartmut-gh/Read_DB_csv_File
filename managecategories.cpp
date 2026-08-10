#include "managecategories.h"
#include "ui_managecategories.h"

#include <QSettings>
#include <QMessageBox>
#include <QFileDialog>
#include <QXmlStreamWriter>
#include <QInputDialog>
#include <QTextEdit>
#include <QColorDialog>

#include <QClipboard>

#include <QDebug>


ManageCategories::ManageCategories(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ManageCategories)
{
    ui->setupUi(this);

    // Lege Kopie con categories an
    localCategories = categories;
    localCategories.removeLast();

    // Tabellen Header hinzufügen -------------------------------------------------------------------------------
    model = new QStandardItemModel(this);

    QStringList headers;
    headers << "Kategorie"
            << "Schlüsselworte"
            << "HG-Farbe";

    ui->table_categories->resizeColumnsToContents();

    model->setHorizontalHeaderLabels(headers);
    ui->table_categories->setModel(model);

    ui->table_categories->verticalHeader()->setDefaultAlignment(Qt::AlignRight | Qt::AlignVCenter);


    showCategoriesInTable();

    // Weitere Buttons hinzufügen ----------------------------------------------------------------------------------
    QPushButton *buttonImport = new QPushButton("Import Konfiguration");
    ui->buttonBox->addButton(buttonImport, QDialogButtonBox::ActionRole);
    connect(buttonImport, &QPushButton::clicked, this, &ManageCategories::onImportClicked);

    QPushButton *buttonExport = new QPushButton("Export Konfiguration");
    ui->buttonBox->addButton(buttonExport, QDialogButtonBox::ActionRole);
    connect(buttonExport, &QPushButton::clicked, this, &ManageCategories::onExportClicked);
}

// =============================================================================================================
ManageCategories::~ManageCategories()
{
    delete ui;
}

// =============================================================================================================
void ManageCategories::on_pB_Up_clicked()
{
    QModelIndex index = ui->table_categories->currentIndex();

    if (index.isValid())
    {
        int row    = index.row();

        if (row > 0)
        {
            std::swap(localCategories[row-1], localCategories[row]);
            localCategories[row-1].id = row;
            localCategories[row  ].id = row+1;

            QStandardItem *n1 = new QStandardItem(localCategories[row-1].text);
            QStandardItem *k1 = new QStandardItem(localCategories[row-1].keywords.join("\n"));
            QStandardItem *c1 = new QStandardItem(localCategories[row-1].color);

            model->setItem(row-1, 0, n1);
            model->setItem(row-1, 1, k1);
            model->setItem(row-1, 2, c1);

            QStandardItem *n2 = new QStandardItem(localCategories[row  ].text);
            QStandardItem *k2 = new QStandardItem(localCategories[row  ].keywords.join("\n"));
            QStandardItem *c2 = new QStandardItem(localCategories[row  ].color);

            model->setItem(row  , 0, n2);
            model->setItem(row  , 1, k2);
            model->setItem(row  , 2, c2);

            ui->table_categories->resizeRowsToContents();

            n1->setBackground(QBrush(QColor(localCategories[row-1].color)));
            n1->setForeground(QColor(localCategories[row-1].color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
            k1->setBackground(QBrush(QColor(localCategories[row-1].color)));
            k1->setForeground(QColor(localCategories[row-1].color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
            c1->setBackground(QBrush(QColor(localCategories[row-1].color)));
            c1->setForeground(QColor(localCategories[row-1].color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen

            n2->setBackground(QBrush(QColor(localCategories[row  ].color)));
            n2->setForeground(QColor(localCategories[row  ].color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
            k2->setBackground(QBrush(QColor(localCategories[row  ].color)));
            k2->setForeground(QColor(localCategories[row  ].color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
            c2->setBackground(QBrush(QColor(localCategories[row  ].color)));
            c2->setForeground(QColor(localCategories[row  ].color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen

            ui->table_categories->selectRow(row-1);
        }
    }
}

// =============================================================================================================
void ManageCategories::on_pB_Down_clicked()
{
    QModelIndex index = ui->table_categories->currentIndex();

    if (index.isValid())
    {
        int row    = index.row();

        if (row < (localCategories.size() - 1))
        {
            std::swap(localCategories[row+1], localCategories[row]);
            localCategories[row  ].id = row+1;
            localCategories[row+1].id = row+2;

            QStandardItem *n1 = new QStandardItem(localCategories[row  ].text);
            QStandardItem *k1 = new QStandardItem(localCategories[row  ].keywords.join("\n"));
            QStandardItem *c1 = new QStandardItem(localCategories[row  ].color);

            model->setItem(row  , 0, n1);
            model->setItem(row  , 1, k1);
            model->setItem(row  , 2, c1);

            QStandardItem *n2 = new QStandardItem(localCategories[row+1].text);
            QStandardItem *k2 = new QStandardItem(localCategories[row+1].keywords.join("\n"));
            QStandardItem *c2 = new QStandardItem(localCategories[row+1].color);

            model->setItem(row+1, 0, n2);
            model->setItem(row+1, 1, k2);
            model->setItem(row+1, 2, c2);

            ui->table_categories->resizeRowsToContents();

            n1->setBackground(QBrush(QColor(localCategories[row  ].color)));
            n1->setForeground(QColor(localCategories[row  ].color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
            k1->setBackground(QBrush(QColor(localCategories[row  ].color)));
            k1->setForeground(QColor(localCategories[row  ].color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
            c1->setBackground(QBrush(QColor(localCategories[row  ].color)));
            c1->setForeground(QColor(localCategories[row  ].color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen

            n2->setBackground(QBrush(QColor(localCategories[row+1].color)));
            n2->setForeground(QColor(localCategories[row+1].color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
            k2->setBackground(QBrush(QColor(localCategories[row+1].color)));
            k2->setForeground(QColor(localCategories[row+1].color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
            c2->setBackground(QBrush(QColor(localCategories[row+1].color)));
            c2->setForeground(QColor(localCategories[row+1].color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen

            ui->table_categories->selectRow(row+1);
        }
    }
}

// =============================================================================================================
void ManageCategories::on_pB_Remove_clicked()
{
    QModelIndex index = ui->table_categories->currentIndex();

    if (index.isValid())
    {
        int row    = index.row();

        if (QMessageBox::question(this,
                             "Kategorie löschen?",
                             QString("Willst du wirklich die Kategorie\n'%1'\nlöschen?").arg(localCategories[row  ].text))
            == QMessageBox::Yes)
        {
            localCategories.removeAt(row);
            model->removeRow(row);

            for (int c=row; c < localCategories.size(); ++c)
                localCategories[c].id = c+1;
        }
    }
}

// =============================================================================================================
void ManageCategories::on_pB_Add_clicked()
{
    QModelIndex index = ui->table_categories->currentIndex();

    int row=0;

    if (index.isValid())
        row = index.row() + 1;

    CategoryInfo newCat;
    newCat.text  = "";
    newCat.color = "#FFFFFF";
    localCategories.insert(row, newCat);
    for (int c=row; c < localCategories.size(); ++c)
        localCategories[c].id = c+1;

    model->insertRow(row);
    model->setItem(row, 0, new QStandardItem(newCat.text));
    model->setItem(row, 1, new QStandardItem(""));
    QStandardItem *c = new QStandardItem(newCat.color);
    model->setItem(row, 2, c);

    ui->table_categories->selectRow(row);
}


// =============================================================================================================
void ManageCategories::on_table_categories_doubleClicked(const QModelIndex &index)
{
    int row = index.row();
    int col = index.column();

    QStandardItem *item = model->item(row, 0);
    QFont fontNormal = item->font(); fontNormal.setBold(false);
    QFont fontBold   = item->font(); fontBold.setBold(true);

    switch (col)
    {case 0:
    {
        QString newText = QInputDialog::getText(
            this,
            "Kategorie ändern",
            "Kategorie:",
            QLineEdit::Normal,
            localCategories[row].text
            );

        if (!newText.isEmpty())
        {
            localCategories[row].text = newText;
            QStandardItem *n = new QStandardItem(newText);
            model->setItem(row, 0, n);
            ui->table_categories->resizeRowsToContents();
        }
        break;
    }

    case 1:
    {
        QDialog dialog(this);
        dialog.setWindowTitle("Keywords ändern");

        QVBoxLayout layout(&dialog);

        QTextEdit edit;
        edit.setPlainText(localCategories[row].keywords.join("\n"));

        layout.addWidget(&edit);

        QDialogButtonBox buttons(
            QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

        layout.addWidget(&buttons);

        connect(&buttons, &QDialogButtonBox::accepted,
                &dialog, &QDialog::accept);

        connect(&buttons, &QDialogButtonBox::rejected,
                &dialog, &QDialog::reject);

        if (dialog.exec() == QDialog::Accepted)
        {
            localCategories[row].keywords =
                edit.toPlainText().split("\n", Qt::SkipEmptyParts);

            QStandardItem *k = new QStandardItem(localCategories[row].keywords.join("\n"));
            model->setItem(row, 1, k);

            ui->table_categories->resizeRowsToContents();
            ui->table_categories->resizeColumnsToContents();
        }
        break;
    }

    case 2:
    {
        QApplication::clipboard()->setText(localCategories[row].color);
        QColor color = QColorDialog::getColor(
            QColor(localCategories[row].color),
            this,
            "Farbe auswählen"
            );

        if (color.isValid())
        {
            localCategories[row].color = color.name();

            QStandardItem *item2= new QStandardItem(color.name());

            item2->setBackground(color);
            item2->setForeground(color.lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen

            model->setItem(row, 2, item2);

            QStandardItem *item0 = model->item(row, 0);
            QStandardItem *item1 = model->item(row, 1);
            item0->setBackground(QBrush(color));
            item0->setForeground(color.lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
            item1->setBackground(QBrush(color));
            item1->setForeground(color.lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen

            ui->table_categories->resizeColumnsToContents();
        }
        break;
    }

    default:
        break;
    }

    // Fenstergröße anpassen
    int tableWidth  = neededWidth();
    int tableHeight = neededHeight();
    resize(tableWidth, tableHeight);

    maxWindowWidth  = tableWidth;
    maxWindowHeight = tableHeight;
    qInfo() << "Size:" << tableWidth << "x" << tableHeight;
}

// =============================================================================================================
void ManageCategories::on_buttonBox_accepted()
{

    categories = localCategories;

    CategoryInfo cat;

    cat.id       = 0;
    cat.text     = "Sonstige Ausgaben";
    cat.color    = "#FFFFFF";

    categories.append(cat);

    QDialog::accept();
}


// =============================================================================================================
void ManageCategories::onExportClicked()
{
    // Letzten Config-Pfad aus settings lesen
    QSettings settings;
    QString startDir = settings.value(
                                   "ConfigDirectory",
                                   QDir::homePath()).toString();

    // Auswahl Dialog öffnen
    QString fileName = QFileDialog::getSaveFileName(
        this,
        tr("Konfigurationsdatei öffnen"),
        startDir,
        tr("Konfigurationsdateien (*.rdbc)"));

    // Keine Auswahl -> Zurück
    if (fileName.isEmpty())
        return;

    // Extension hinzufügen, wenn sie fehlt
    if (!fileName.isEmpty() && !fileName.endsWith(".rdbc", Qt::CaseSensitive)) {
        fileName += ".rdbc";
    }

    // Verzeichnis für das nächste Mal merken
    QFileInfo fi(fileName);
    settings.setValue("ConfigDirectory", fi.absolutePath());

    // Datei öffnen
    QFile file(fileName);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::critical(this,
                              tr("Fehler"),
                              QString("Datei '%1' konnte nicht zum Schreiben geöffnet werden.\n%2")
                                  .arg(fileName, file.errorString()));
        return;
    }

    // Datei schreiben
    QXmlStreamWriter xml(&file);

    xml.setAutoFormatting(true);

    xml.writeStartElement("categories");
    for (const CategoryInfo &cat : std::as_const(localCategories))
    {
        xml.writeStartElement("category");
        xml.writeTextElement("id", QString::number(cat.id));
        xml.writeTextElement("name", cat.text);
        xml.writeTextElement("color", cat.color);

        xml.writeStartElement("keywords");
        for (const QString &keyw : std::as_const(cat.keywords))
            xml.writeTextElement("text", keyw);
        xml.writeEndElement();
        xml.writeEndElement();
    }
    xml.writeEndElement();

    file.close();
}


// =============================================================================================================
void ManageCategories::onImportClicked()
{

    // Letzten Config-Pfad aus settings lesen
    QSettings settings;
    QString startDir = settings.value(
                                   "ConfigDirectory",
                                   QDir::homePath()).toString();

    // Auswahl Dialog öffnen
    QString fileName = QFileDialog::getOpenFileName(
        this,
        tr("Konfigurationsdatei öffnen"),
        startDir,
        tr("Konfigurationsdateien (*.rdbc)"));

    // Keine Auswahl -> Zurück
    if (fileName.isEmpty())
        return;

    // Verzeichnis für das nächste Mal merken
    QFileInfo fi(fileName);
    settings.setValue("ConfigDirectory", fi.absolutePath());

    // Datei öffnen
    QFile file(fileName);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QMessageBox::critical(this,
                              tr("Fehler"),
                              QString("Datei '%1' konnte nicht geöffnet werden.\n%2")
                                  .arg(fileName, file.errorString()));
        return;
    }

    // Datei lesen
    QXmlStreamReader xml(&file);
    localCategories.clear();

    while (!xml.atEnd() && !xml.hasError()) {
        xml.readNext();
        qInfo() << "TOP xml.name:" << xml.name() << xml.isStartElement();

        if (xml.isStartElement()) {
            if (xml.name() == "category") {
                CategoryInfo cat;

                 while (!(xml.isEndElement() && xml.name() == "category")) {
                     xml.readNext();
                     qInfo() << "CAT xml.name:" << xml.name() << xml.isStartElement();

                     if (xml.isStartElement()) {
                         if (xml.name() == "id") {
                             cat.id = xml.readElementText().toInt();
                         }
                         else if (xml.name() == "name") {
                             cat.text = xml.readElementText();
                         }
                         else if (xml.name() == "color") {
                             cat.color = xml.readElementText();
                         }
                         else if (xml.name() == "keywords") {
                             while (!(xml.isEndElement() && xml.name() == "keywords")) {
                                 xml.readNext();
                                 qInfo() << "KEY xml.name:" << xml.name() << xml.isStartElement();

                                 if (xml.isStartElement() && xml.name() == "text") {
                                     cat.keywords.append(xml.readElementText());
                                 }
                             } // keywords-Ende erreicht
                         } // keywords
                     } // Start von Sub-Werten
                 } // category-Gruppe
                 localCategories.append(cat);
            } // category
        } // Start von categories
    } // XML Start

    file.close();

    showCategoriesInTable();
}

// =============================================================================================================
void ManageCategories::showCategoriesInTable()
{
    model->removeRows(0, model->rowCount());

    // Zeige Inhalt in Tabelle an
    for (CategoryInfo &cat : localCategories)
    {
        if (cat.id != 0)
        {
            QStandardItem *item1 = new QStandardItem(cat.text);
            QStandardItem *item2 = new QStandardItem(cat.keywords.join("\n"));
            QStandardItem *item3 = new QStandardItem(cat.color);

            item1->setBackground(QBrush(QColor(cat.color)));
            item1->setForeground(QColor(cat.color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
            item2->setBackground(QBrush(QColor(cat.color)));
            item2->setForeground(QColor(cat.color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen
            item3->setBackground(QBrush(QColor(cat.color)));
            item3->setForeground(QColor(cat.color).lightness() > 128 ? Qt::black : Qt::white);  // Textfarbe in Kontrast dazu setzen

            QList<QStandardItem *> row;
            row << item1 << item2 << item3;
            model->appendRow(row);
        }
    }

    // Vergrößere Fenster, wenn nötig -----------------------------------------------------------------------------
    ui->table_categories->resizeColumnsToContents();
    ui->table_categories->resizeRowsToContents();

    // Spalte 1 maximal 1000 Pixel
    ui->table_categories->setColumnWidth(1, std::min(ui->table_categories->columnWidth(1), 1000));

    int tableWidth  = neededWidth();
    int tableHeight = neededHeight();

    // Fenster verbreitern, falls nötig
    resize(tableWidth, tableHeight);

    maxWindowWidth  = tableWidth;
    maxWindowHeight = tableHeight;
    qInfo() << "Size:" << tableWidth << "x" << tableHeight;
}

// =============================================================================================================
int ManageCategories::neededWidth()
{
    int tableWidth  = 0;

    for (int i = 0; i < ui->table_categories->model()->columnCount(); ++i)
    {
        tableWidth += ui->table_categories->columnWidth(i);
    }

    tableWidth  += ui->table_categories->frameWidth()  * 2 + 20 + 30;  // 30 wegen Space neben den Buttons rechts
    int buttonWidth = std::max(ui->pB_Up->width(), ui->pB_Down->width());
    tableWidth += buttonWidth;

    return std::max(maxWindowWidth, std::max(500, tableWidth));
}

// =============================================================================================================
int ManageCategories::neededHeight()
{
    int tableHeight = 9;

    for (int i = 0; i < ui->table_categories->model()->rowCount(); ++i)
    {
        tableHeight += ui->table_categories->rowHeight(i);
    }
    tableHeight += 90;

    return std::max(maxWindowHeight, std::max(600, tableHeight));
}

// =============================================================================================================
