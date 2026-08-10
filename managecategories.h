#ifndef MANAGECATEGORIES_H
#define MANAGECATEGORIES_H

#include "categories.h"

#include <QDialog>
#include <QStandardItemModel>
#include <QStandardItem>

namespace Ui {
class ManageCategories;
}

class ManageCategories : public QDialog
{
    Q_OBJECT

public:
    explicit ManageCategories(QWidget *parent = nullptr);
    ~ManageCategories();

private slots:
    void on_pB_Up_clicked();
    void on_pB_Down_clicked();

    void on_pB_Remove_clicked();
    void on_pB_Add_clicked();

    void on_table_categories_doubleClicked(const QModelIndex &index);

    void on_buttonBox_accepted();
    void onImportClicked();
    void onExportClicked();

private:
    Ui::ManageCategories *ui;

    QStandardItemModel  *model;

    QList<CategoryInfo> localCategories;
    int maxWindowWidth  = 0;
    int maxWindowHeight = 0;

    void showCategoriesInTable();
    int  neededWidth();
    int  neededHeight();

};

#endif // MANAGECATEGORIES_H
