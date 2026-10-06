#include "chartdialogqtgraphs.h"

#include <QSettings>

#include <QPushButton>
#include <QVBoxLayout>

// #include <QMetaObject>
#include <QQuickItem>


double niceCeilx(double value, int *tickY, int *lvl);
void   minMaxForChartx(double *minValue, double *maxValue, int *tick);

// ===========================================================================================
ChartDialogQtGraphs::ChartDialogQtGraphs(const QList<DataValue> &data, QString catText, QWidget *parent)
    : QDialog(parent),
    m_data(data)
{
    QDate     baseDate(2025, 1, 1);
    QDateTime baseTime(baseDate, QTime(0, 0));

    int dataSize = m_data.size();
    if (dataSize == 0)
    {   qInfo() << "ChartDialog: data is empty";
        return;
    }

    setWindowTitle(QString("Kategorie: %1").arg(catText));

    QSettings settings;
    currentChartType = settings.value("Charts/Type", 1).toInt();


    minMonth = QDate(m_data[0].dataDate.year(), m_data[0].dataDate.month(), 1);
    maxMonth = QDate(m_data[dataSize-1].dataDate.year(),
                     m_data[dataSize-1].dataDate.month(),
                     m_data[dataSize-1].dataDate.daysInMonth());
    nbrMonths = maxMonth.month() - minMonth.month() + 1 +
                (maxMonth.year() - minMonth.year()) * 12;

    setMinimumSize(800, 500);
    resize(1000, 700);


    // QickWidget vorbereiten    - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    m_quickWidget = new QQuickWidget(this);
    m_quickWidget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_quickWidget->setSource(
        QUrl(QStringLiteral("qrc:/qt/qml/ChartsDialog/Chart.qml"))
//        QUrl(QStringLiteral("qrc:/qt/qml/ChartsDialog/main.qml"))
        );

    // Layout erzeugen
    auto *mainLayout   = new QVBoxLayout(this);
    auto *buttonLayout = new QHBoxLayout();

    m_singleButton = new QPushButton("Einzelwerte" , this);  m_singleButton->setCheckable(true);
    m_barButton    = new QPushButton("Monatssummen", this);  m_barButton->setCheckable(true);

    buttonLayout->addWidget(m_singleButton);
    buttonLayout->addWidget(m_barButton);
    buttonLayout->addStretch();

    mainLayout->addLayout(buttonLayout);
    mainLayout->addWidget(m_quickWidget);

    connect(m_singleButton, &QPushButton::clicked, this, [this]() { setChartType(1); });
    connect(m_barButton   , &QPushButton::clicked, this, [this]() { setChartType(0); });

    // Label for ToolTip   - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    m_tooltipLabel = new QLabel(m_quickWidget);
    m_tooltipLabel->setStyleSheet(
        "QLabel {"
        "background-color: #ffffdc;"
        "border: 1px solid gray;"
        "padding: 3px;"
        "}"
        );
    m_tooltipLabel->hide();


    // Monats-Einzelwerte LineSeries - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    QVector<DataValue> chartDataSinglePerMonth = aggregateData(1);
    QVariantList points;

    // Min und Max Value finden
    singleMinValue = std::numeric_limits<double>::max();
    singleMaxValue = std::numeric_limits<double>::lowest();

    for (const auto &item : std::as_const(chartDataSinglePerMonth))
    {
        QDateTime dt(item.dataDate, QTime(0, 0));

        QVariantMap point;
        point["x"] = std::round((dt.toMSecsSinceEpoch() - baseTime.toMSecsSinceEpoch()) / 86400000.0);
        point["y"] = item.value;

        points.append(point);

        singleMinValue = qMin(singleMinValue, item.value);
        singleMaxValue = qMax(singleMaxValue, item.value);
    }
    minMaxForChartx(&singleMinValue, &singleMaxValue, &singleTickY);


    // Monats-Summen BarSet  - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    QVector<DataValue> chartDataSumPerMonth = aggregateData(0);

    minDate   = QDate(2100, 12, 31);
    maxDate   = QDate(1970,  1,  1);
    for (const auto &item : std::as_const(chartDataSumPerMonth))
    {
        minDate = std::min(minDate, item.dataDate);
        maxDate = std::max(maxDate, item.dataDate);
    }
    minDate = QDate(minDate.year(), minDate.month(), 1);
    maxDate = QDate(maxDate.year(), maxDate.month(), maxDate.daysInMonth());

    // Bar Min und Max Value finden
    barMinValue = std::numeric_limits<double>::max();
    barMaxValue = std::numeric_limits<double>::lowest();

    QVariantList barPoints;
    for (const auto &item : std::as_const(chartDataSumPerMonth))
    {
        QDateTime dt(item.dataDate, QTime(0, 0));

        QVariantMap point;
        point["x"] = std::round((dt.toMSecsSinceEpoch() - baseTime.toMSecsSinceEpoch()) / 86400000.0);
        point["y"] = item.value;

        barPoints.append(point);

        barMinValue = qMin(barMinValue, item.value);
        barMaxValue = qMax(barMaxValue, item.value);
    }
    // Min-Max für Chart Werte bestimmen
    minMaxForChartx(&barMinValue, &barMaxValue, &barTickY);


    // Min Max an Chart übergeben - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    root = m_quickWidget->rootObject();
    if (root)
    {
        const QDateTime minDateTime(minDate, QTime(0, 0));
        const QDateTime maxDateTime(maxDate, QTime(23, 59, 59));

        root->setProperty("xMin", (minDateTime.toMSecsSinceEpoch() - baseTime.toMSecsSinceEpoch()) / 86400000);
        root->setProperty("xMax", (maxDateTime.toMSecsSinceEpoch() - baseTime.toMSecsSinceEpoch()) / 86400000);

        root->setProperty("yMin", singleMinValue);
        root->setProperty("yMax", singleMaxValue);
        yIntervalLine = (singleMaxValue - singleMinValue) / std::max(1, (singleTickY - 1));
        yIntervalBar  = (barMaxValue    - barMinValue   ) / std::max(1, (barTickY    - 1));

        root->setProperty("firstMonth", minMonth.toString("yyyy-MM-dd"));
        root->setProperty("monthCount", nbrMonths);

        root->setProperty("lineData", points);
        root->setProperty("barData" , barPoints);
    }

    // Chart anzeigen  - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    showChart();

}

// ===========================================================================================
ChartDialogQtGraphs::~ChartDialogQtGraphs()
{

}

// ===========================================================================================
QVector<ChartDialogQtGraphs::DataValue> ChartDialogQtGraphs::aggregateData(int type)
{
    switch(type)
    {
    case 0:
        return aggregateByMonth();

    default:
        return m_data;
    }
}

// ===========================================================================================
QVector<ChartDialogQtGraphs::DataValue> ChartDialogQtGraphs::aggregateByMonth() const
{
    QMap<QDate, double> monthlyValues;

    for (const auto &item : m_data)
    {
        QDate month(item.dataDate.year(),
                    item.dataDate.month(),
                    1);

        monthlyValues[month] += item.value;
    }

    QVector<DataValue> result;

    for (auto it = monthlyValues.constBegin();
         it != monthlyValues.constEnd();
         ++it)
    {
        DataValue v;
        v.dataDate = it.key();
        v.value = it.value();

        result.append(v);
    }

    return result;
}

// ===========================================================================================
void ChartDialogQtGraphs::setChartType(int type)
{
    if (ongoingTypeChange) return;
    ongoingTypeChange = true;

    currentChartType = type;

    QSettings settings;
    settings.setValue("Charts/Type", type);

    showChart();

    ongoingTypeChange = false;
}

// ===========================================================================================
void ChartDialogQtGraphs::showChart()
{
    switch (currentChartType)
    {case 0:
        m_barButton->setChecked(true);
        m_singleButton->setChecked(false);
        break;
    case 1:
        m_barButton->setChecked(false);
        m_singleButton->setChecked(true);
        break;
    }

    root->setProperty("chartType", currentChartType);
    root->setProperty("yMin"     , currentChartType == 0 ? barMinValue  : singleMinValue);
    root->setProperty("yMax"     , currentChartType == 0 ? barMaxValue  : singleMaxValue);
    root->setProperty("yInterval", currentChartType == 0 ? yIntervalBar : yIntervalLine );
}

// ===========================================================================================
double niceCeilx(double value, int *tickY, int *lvl)
{
    *tickY = 0;  *lvl = 0;

    if (value == 0)
        return 0;

    double sign = value < 0 ? -1.0 : 1.0;
    double absValue = std::abs(value);

    double exponent = std::floor(std::log10(absValue));     *lvl = exponent;
    double fraction = absValue / std::pow(10.0, exponent);

    double niceFraction;

    if (fraction <= 1.0) { niceFraction =  1.0; *tickY = 4; }
    else if (fraction <= 1.5) { niceFraction =  1.5; *tickY = 3; }
    else if (fraction <= 2.0) { niceFraction =  2.0; *tickY = 4; }
    else if (fraction <= 2.5) { niceFraction =  2.5; *tickY = 5; }
    else if (fraction <= 4.0) { niceFraction =  4.0; *tickY = 4; }
    else if (fraction <= 5.0) { niceFraction =  5.0; *tickY = 5; }
    else if (fraction <= 7.5) { niceFraction =  7.5; *tickY = 3; }
    else                      { niceFraction = 10.0; *tickY = 5; }

    return sign * niceFraction * std::pow(10.0, exponent);
}

// ===========================================================================================
void minMaxForChartx(double *minValue, double *maxValue, int *tick)
{
    int tY1;  int tY2;  int lvl1;  int lvl2;

    *minValue = qMin(*minValue, 0.0);
    *minValue = niceCeilx(*minValue, &tY1, &lvl1);
    *maxValue = qMax(*maxValue, 0.0);
    *maxValue = niceCeilx(*maxValue, &tY2, &lvl2);
    *tick     = (lvl1 == lvl2)? (tY1 + tY2 + 1) :
                (lvl1 < lvl2)? (tY2+1 + (*minValue < 0? 1:0)) : (tY1+1 + (*maxValue > 0? 1:0));
    if (std::abs(*minValue) < std::abs(*maxValue) && (lvl1 < lvl2) && (*minValue != 0.0))
        *minValue = -*maxValue / tY2;
    else if (std::abs(*minValue) > std::abs(*maxValue) && (lvl1 > lvl2) && (*maxValue != 0.0))
        *maxValue = - *minValue / tY1;
}

// ===========================================================================================
