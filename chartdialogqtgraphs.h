#ifndef CHARTDIALOGQTGRAPHS_H
#define CHARTDIALOGQTGRAPHS_H

#include <QDialog>

#include <QQuickWidget>

#include <QLabel>
#include <QDate>

class ChartDialogQtGraphs : public QDialog
{
    Q_OBJECT

public:
    struct DataValue
    {
        QDate  dataDate;
        double value;
    };

    explicit ChartDialogQtGraphs(const QVector<DataValue> &data, QString catText, QWidget *parent = nullptr);
    ~ChartDialogQtGraphs();


private:
    QQuickWidget *m_quickWidget  = nullptr;
    QPushButton  *m_singleButton = nullptr;
    QPushButton  *m_barButton    = nullptr;

    QLabel      *m_tooltipLabel;

    QObject     *root;

    QStringList barCategories;

    double barMinValue;
    double barMaxValue;
    double singleMinValue;
    double singleMaxValue;

    QDate  minDate;
    QDate  maxDate;
    double minValue;
    double maxValue;

    QVector<DataValue> m_data;
    int                currentChartType = 0;
    QDate              minMonth;
    QDate              maxMonth;
    int                nbrMonths = 0;
    bool               ongoingTypeChange = false;
    int                barTickY;
    int                singleTickY;
    int                yIntervalLine;
    int                yIntervalBar ;

    QVector<DataValue> aggregateData(int type);
    QVector<DataValue> aggregateByMonth() const;

    void setChartType(int type);
    void showChart();

};

#endif // CHARTDIALOGQTGRAPHS_H
