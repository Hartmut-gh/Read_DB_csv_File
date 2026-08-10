#include "mainwindow.h"

#include <QApplication>
#include <QStyle>
#include <QProxyStyle>

int tooltipDelay = 750;


// ----------------------------------------------------------------------------------------------------
class MyToolTipStyle : public QProxyStyle
{
public:
    int styleHint(StyleHint hint,
                  const QStyleOption *option = nullptr,
                  const QWidget *widget = nullptr,
                  QStyleHintReturn *returnData = nullptr) const override
    {
        QSettings settings;
        tooltipDelay = settings.value("ToolTipDelay", tooltipDelay).toInt();

        if (hint == QStyle::SH_ToolTip_WakeUpDelay)
        {   // qInfo() << "Current ToolTipDelay: " << tooltipDelay;
            return tooltipDelay; // Millisekunden
        }

        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }
};


// ----------------------------------------------------------------------------------------------------
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QCoreApplication::setApplicationName("Read_DB_csv_File");
    a.setWindowIcon(QIcon(":/resources/icons/Read_DB_csv_File.svg"));

    QCoreApplication::setOrganizationName("Read_DB_csv_File");
    QCoreApplication::setApplicationName("Read_DB_csv_File");

    // Tooltip - Start Delay Time ---------------------------------------------------------
    int systemTooltipDelay = QApplication::style()->styleHint(QStyle::SH_ToolTip_WakeUpDelay);
    qInfo() << "System Tooltip Delay: " << systemTooltipDelay;

    QApplication::setStyle(new MyToolTipStyle);


    // MainWindow öffnen -------------------------------------------------------------------
    MainWindow w;
    w.setWindowIcon(QIcon(":/resources/icons/256x256/Read_DB_csv_File.png"));
    w.show();
    return a.exec();
}
