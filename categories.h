#ifndef CATEGORIES_H
#define CATEGORIES_H


#include <QString>
#include <QStringList>
#include <QList>
#include <QDate>


enum class Category
{
    Unknown,
    Other
};


struct Booking
{
    QDate   bookingDate;
    QDate   valueDate;

    QString type;
    QString partner;
    QString purpose;
    QString IBAN;

    double  amount = 0.0;
    QString currency;

    int     category = 0;
};


struct CategoryInfo
{
    int             id;                  // internal Code
    QString         text;                // Name
    QStringList     keywords;            // Search terms
    QString         color = "#ffffff";   // row background color
    QList<QString>  singleList;
    QList<Booking*> bookingList;
    double          balance = 0.0;
    double          totBalance = 0.0;
    bool            totData = false;
    int             nbr1st = 0;
    int             nbr2nd = 0;
    int             nbr3rd = 0;
};

extern QList<CategoryInfo> categories;

extern int findCategory(QString type, QString partner, QString purpose, QString iban);

extern void saveCategories();
extern void loadCategories();


#endif // CATEGORIES_H
