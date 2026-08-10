#ifndef CHARTDIALOG_H
#define CHARTDIALOG_H

#include <QDialog>

#include <QChart>
#include <QtCharts/QCategoryAxis>
#include <QChartView>
#include <QLineSeries>
#include <QBarSeries>
#include <QScatterSeries>
#include <QBarCategoryAxis>
#include <QBarSet>
#include <QDateTimeAxis>
#include <QValueAxis>
#include <QLabel>

#include <QDate>

namespace Ui {
class ChartDialog;
}

class ChartDialog : public QDialog
{
    Q_OBJECT

public:
    struct DataValue
    {
        QDate  dataDate;
        double value;
    };

    explicit ChartDialog(const QVector<DataValue> &data, QString catText, QWidget *parent = nullptr);
    ~ChartDialog();


private slots:
    void barClicked(int index, QBarSet *barset);
    void onPointHovered(const QPointF &point, bool state);

private:
    QChart           *m_chart         = nullptr;
    QChartView       *m_chartView     = nullptr;
    QLineSeries      *m_lineSeries    = nullptr;
    QScatterSeries   *m_scatterSeries = nullptr;
    QBarSeries       *m_barSeriesPos  = nullptr;
    QBarSeries       *m_barSeriesNeg  = nullptr;
    QBarSet          *m_barSetPos;
    QBarSet          *m_barSetNeg;
    QCategoryAxis    *monthAxis;

    QPushButton *m_singleButton = nullptr;
    QPushButton *m_barButton    = nullptr;

    QLabel      *m_tooltipLabel;

    QValueAxis *axisX;
    QValueAxis *axisY;

    QStringList barCategories;

    double barMinValue;
    double barMaxValue;
    double singleMinValue;
    double singleMaxValue;

    QDate  minDate;
    QDate  maxDate;
    double minValue;
    double maxValue;

    QList<QGraphicsSimpleTextItem*> m_monthLabels;

    QList<DataValue> m_data;
    int              currentChartType = 0;
    QDate            minMonth;
    QDate            maxMonth;
    int              nbrMonths = 0;
    bool             ongoingTypeChange = false;
    int              barTickY;
    int              singleTickY;

    void createChartSumPerMonth();
    void createChartSinglePerMonth();
    QVector<DataValue> aggregateData(int type);
    QVector<DataValue> aggregateByMonth() const;

    void setChartType(int type);
    void showChart();

    void createMonthLabels();
    void updateMonthLabels();

};

#endif // CHARTDIALOG_H
