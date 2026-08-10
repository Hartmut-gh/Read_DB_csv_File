#include "categories.h"

#include <QSettings>


QList<CategoryInfo> categories =
{
    { 0, "Sonstige Ausgaben", { }}
};


// =============================================================================================================
QString categoryText(int c)
{
    for (const auto &cat : std::as_const(categories))
    {
        if (cat.id == c)
            return cat.text;
    }

    return "???";
}

// =============================================================================================================
int findCategory(QString type, QString partner, QString purpose, QString iban)
{
    for (const CategoryInfo &cat : std::as_const(categories))
    {
        for (const QString &keyword : cat.keywords)
        {
            if (type.contains(keyword   , Qt::CaseInsensitive) ||
                partner.contains(keyword, Qt::CaseInsensitive) ||
                purpose.contains(keyword, Qt::CaseInsensitive) ||
                iban.contains(keyword   , Qt::CaseInsensitive)   )
                return cat.id;
        }
    }
    return 0;
}

// =============================================================================================================


void saveCategories()
{
    QSettings settings;

    settings.remove("Categories");     // remove old

    settings.beginGroup("Categories");

    for (const auto& c : std::as_const(categories))
    {
        if (c.id != 0)
        {
            settings.beginGroup(QString::number(c.id));

            settings.setValue("id", c.id);
            settings.setValue("name", c.text);
            settings.setValue("color", c.color);
            settings.setValue("keywords", c.keywords);

            settings.endGroup();
        }
    }

    settings.endGroup();
}


// =============================================================================================================
void loadCategories()
{
    QSettings settings;

    QList<CategoryInfo> list;

    settings.beginGroup("Categories");

    // int id = 1;
    for (const QString& group : settings.childGroups())
    {
        settings.beginGroup(group);

        CategoryInfo cat;

        cat.id       = settings.value("id").toInt();   // id++;  //
        cat.text     = settings.value("name").toString();
        cat.color    = settings.value("color", "#FFFFFF").toString();
        cat.keywords = settings.value("keywords").toStringList();

        list.append(cat);

        settings.endGroup();
    }

    settings.endGroup();

    if (!list.isEmpty())
    {
        std::sort(list.begin(),
                  list.end(),
                  [](const CategoryInfo &a, const CategoryInfo &b)
                  {
                      return a.id < b.id;
                  });

        categories = list;

        CategoryInfo cat;

        cat.id       = 0;
        cat.text     = "Sonstige Ausgaben";  // Category name of entries, which are not covered - only "German" is supported at the moment
        cat.color    = "#FFFFFF";

        categories.append(cat);
    }
}
