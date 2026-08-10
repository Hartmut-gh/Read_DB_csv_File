#include "chartdialog.h"

#include <QSettings>

#include <QPushButton>
#include <QVBoxLayout>
#include <QToolTip>

#include <QTimer>

#include <QMessageBox>

double niceCeil(double value, int *tickY, int *lvl);
void   minMaxForChart(double *minValue, double *maxValue, int *tick);

// ===========================================================================================
ChartDialog::ChartDialog(const QList<DataValue> &data, QString catText, QWidget *parent)
    : QDialog(parent),
    m_data(data)
{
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

    // Charts vorbereiten    - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    m_chart = new QChart();
    m_chart->legend()->setVisible(false);
    connect(m_chart, &QChart::plotAreaChanged, this, [this]() { updateMonthLabels(); });

    m_lineSeries   = new QLineSeries();
    m_barSeriesPos = new QBarSeries();
    m_barSeriesNeg = new QBarSeries();

    // Monats-Summen BarSet  - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    QVector<DataValue> chartDataSumPerMonth = aggregateData(0);
    m_barSetPos = new QBarSet("Summe");  m_barSetPos->setColor(QColor(100, 160, 210));  // blau   50, 120, 220  |  120, 170, 230  |  150, 190, 235  |  100, 160, 210
    m_barSetNeg = new QBarSet("Summe");  m_barSetNeg->setColor(QColor(210, 120, 120));  // rot   220,   60, 60  |  230, 130, 130  |  235, 160, 160  |  210, 120, 120
    minDate   = QDate(2100, 12, 31);
    maxDate   = QDate(1970,  1,  1);
    for (const auto &item : std::as_const(chartDataSumPerMonth))
    {
        if (item.value < 0)
        {
            m_barSetPos->append(0);
            m_barSetNeg->append(item.value);
        }
        else
        {
            m_barSetPos->append(item.value);
            m_barSetNeg->append(0);
        }
        barCategories << item.dataDate.toString("MMM yyyy");
        minDate = std::min(minDate, item.dataDate);
        maxDate = std::max(maxDate, item.dataDate);
    }
    minDate = QDate(minDate.year(), minDate.month(), 1);
    maxDate = QDate(maxDate.year(), maxDate.month(), maxDate.daysInMonth());
    m_barSeriesPos->append(m_barSetPos);
    m_barSeriesNeg->append(m_barSetNeg);
    m_barSeriesPos->setBarWidth(1.0);         m_barSeriesNeg->setBarWidth(1.0);
    m_barSeriesPos->setLabelsVisible(true);   m_barSeriesNeg->setLabelsVisible(true);
    m_barSeriesPos->setLabelsPosition(QAbstractBarSeries::LabelsCenter);  // other allowed values: LabelsCenter  LabelsInsideEnd   LabelsInsideBase   LabelsOutsideEnd
    m_barSeriesNeg->setLabelsPosition(QAbstractBarSeries::LabelsCenter);

    // Min und Max Value finden
    barMinValue = std::numeric_limits<double>::max();
    barMaxValue = std::numeric_limits<double>::lowest();

    for (const auto &item : std::as_const(chartDataSumPerMonth))
    {
        barMinValue = qMin(barMinValue, item.value);
        barMaxValue = qMax(barMaxValue, item.value);
    }

    // Min-Max für Chart Werte bestimmen
    minMaxForChart(&barMinValue, &barMaxValue, &barTickY);

    // Monats-Einzelwerte LineSeries - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    QVector<DataValue> chartDataSinglePerMonth = aggregateData(1);

    for (const auto &item : std::as_const(chartDataSinglePerMonth))
    {
         QDateTime dt(item.dataDate, QTime(0, 0));
         m_lineSeries->append(
             dt.toMSecsSinceEpoch(),
             item.value
             );
    }
    m_lineSeries->setPointsVisible(true);
    m_lineSeries->setMarkerSize(4);

    connect(m_lineSeries, &QLineSeries::hovered, this, &ChartDialog::onPointHovered);

    // Min und Max Value finden
    singleMinValue = std::numeric_limits<double>::max();
    singleMaxValue = std::numeric_limits<double>::lowest();

    for (const auto &item : std::as_const(chartDataSinglePerMonth))
    {
        singleMinValue = qMin(singleMinValue, item.value);
        singleMaxValue = qMax(singleMaxValue, item.value);
    }

    // Min-Max für Chart Werte bestimmen
    minMaxForChart(&singleMinValue, &singleMaxValue, &singleTickY);


    // Falls nur ein Punkt, Scatter vorbereiten
    m_scatterSeries = new QScatterSeries();
    m_scatterSeries->setMarkerSize(16);

    connect(m_scatterSeries, &QLineSeries::hovered, this, &ChartDialog::onPointHovered);


    QDateTime dt(chartDataSinglePerMonth[0].dataDate, QTime(0, 0));
    m_scatterSeries->append(
        dt.toMSecsSinceEpoch(),
        chartDataSinglePerMonth[0].value
        );


    // Series hinzufügen   - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    m_chart->addSeries(m_barSeriesPos);
    m_chart->addSeries(m_barSeriesNeg);
    m_chart->addSeries(m_lineSeries);       m_lineSeries->setColor(Qt::green);
    m_chart->addSeries(m_scatterSeries);    m_scatterSeries->setColor(Qt::blue);

    m_barSeriesPos->setVisible(false);
    m_barSeriesNeg->setVisible(false);
    m_lineSeries->setVisible(false);
    m_scatterSeries->setVisible(false);


    // allgemeine Y-Achse - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    axisY = new QValueAxis;
    axisY->setTitleText("Summe (€)");
    axisY->setLabelFormat("%.0f");
    m_chart->addAxis(axisY, Qt::AlignLeft);
    m_barSeriesPos->attachAxis(axisY);
    m_barSeriesNeg->attachAxis(axisY);
    m_lineSeries->attachAxis(axisY);
    m_scatterSeries->attachAxis(axisY);


    // ChartView erzeugen
    m_chartView = new QChartView(m_chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);


    // Layout erzeugen
    auto *mainLayout   = new QVBoxLayout(this);
    auto *buttonLayout = new QHBoxLayout();

    m_singleButton = new QPushButton("Einzelwerte" , this);  m_singleButton->setCheckable(true);
    m_barButton    = new QPushButton("Monatssummen", this);  m_barButton->setCheckable(true);

    buttonLayout->addWidget(m_singleButton);
    buttonLayout->addWidget(m_barButton);
    buttonLayout->addStretch();

    mainLayout->addLayout(buttonLayout);
    mainLayout->addWidget(m_chartView);

    connect(m_singleButton, &QPushButton::clicked, this, [this]() { setChartType(1); });
    connect(m_barButton   , &QPushButton::clicked, this, [this]() { setChartType(0); });

    // Label for ToolTip   - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    m_tooltipLabel = new QLabel(m_chartView);
    m_tooltipLabel->setStyleSheet(
        "QLabel {"
        "background-color: #ffffdc;"
        "border: 1px solid gray;"
        "padding: 3px;"
        "}"
        );
    m_tooltipLabel->hide();


    // Chart anzeigen  - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
    showChart();
}

// ===========================================================================================
ChartDialog::~ChartDialog()
{

}

// ===========================================================================================
void ChartDialog::createChartSumPerMonth()
{
    m_chart->setTitle("Monatliche Summen");

    // Series anzeigen
    m_barSeriesPos->setVisible(true);
    m_barSeriesNeg->setVisible(true);
    m_lineSeries->setVisible(false);
    m_scatterSeries->setVisible(false);

    // vorhandene X-Achse löschen
    const auto xAxes = m_chart->axes(Qt::Horizontal);
    for (QAbstractAxis *axis : xAxes)
    {
        m_chart->removeAxis(axis);
        delete axis;
    }
    qDeleteAll(m_monthLabels); m_monthLabels.clear();

    // X-Achse
    auto *axisX = new QBarCategoryAxis();
    axisX->setTitleText("Monat");
    axisX->append(barCategories);

    m_chart->addAxis(axisX, Qt::AlignBottom);
    m_barSeriesPos->attachAxis(axisX);
    m_barSeriesNeg->attachAxis(axisX);

    // Y-Achse
    minValue = barMinValue;
    maxValue = barMaxValue;
    axisY->setRange(barMinValue, barMaxValue);
    axisY->setTickCount(barTickY);
//    m_barSeries->attachAxis(axisY);
}

// ===========================================================================================
void ChartDialog::createChartSinglePerMonth()
{
    m_chart->setTitle("Einzelwerte");

    // Series anzeigen
    m_barSeriesPos->setVisible(false);
    m_barSeriesNeg->setVisible(false);
    if (m_data.size() > 1)
    {
        m_lineSeries->setVisible(true);
        m_scatterSeries->setVisible(false);
    }
    else
    {
        m_lineSeries->setVisible(false);
        m_scatterSeries->setVisible(true);
    }

    // vorhandene X-Achse löschen
    const auto xAxes = m_chart->axes(Qt::Horizontal);
    for (QAbstractAxis *axis : xAxes)
    {
        m_chart->removeAxis(axis);
        delete axis;
    }

    // Category X-Achse erzeugen
    monthAxis = new QCategoryAxis();
    monthAxis->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
    monthAxis->setTitleText("Monat");

    QDate month    = QDate(minMonth.year(), minMonth.month(), 1);
    QDate endMonth = QDate(maxMonth.year(), maxMonth.month(), 1);

    monthAxis->setRange(
        QDateTime(minMonth, QTime(0,0)).toMSecsSinceEpoch(),
        QDateTime(maxMonth, QTime(23,59,59,999)).toMSecsSinceEpoch()
        );

    monthAxis->setGridLineVisible(true);
    monthAxis->setLabelsVisible(false);

    QTimer::singleShot(50, this, [this]()
    {
        createMonthLabels();
    });

    // X-Achse hinzufügen
    m_chart->addAxis(monthAxis, Qt::AlignBottom);

    if (m_data.size() > 1)
        m_lineSeries->attachAxis(monthAxis);
    else
        m_scatterSeries->attachAxis(monthAxis);


    // Y-Achse bearbeiten
    minValue = singleMinValue;
    maxValue = singleMaxValue;
    axisY->setRange(singleMinValue, singleMaxValue);
    axisY->setTickCount(singleTickY);
}
// ===========================================================================================
QVector<ChartDialog::DataValue> ChartDialog::aggregateData(int type)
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
QVector<ChartDialog::DataValue> ChartDialog::aggregateByMonth() const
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
void ChartDialog::barClicked(int index, QBarSet *barset)
{
    if (!barset)
        return;

    double value = (*barset)[index];

    QLocale locale(QLocale::German, QLocale::Germany);
    QString text = locale.toCurrencyString(value, "€");

    QMessageBox::information(this,
                             "Summe",
                             text);
}

// ===========================================================================================
void ChartDialog::setChartType(int type)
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
void ChartDialog::showChart()
{
    switch (currentChartType)
    {case 0:
        createChartSumPerMonth();
        m_barButton->setChecked(true);
        m_singleButton->setChecked(false);
        break;
    case 1:
        createChartSinglePerMonth();
        m_barButton->setChecked(false);
        m_singleButton->setChecked(true);
        break;
    }
}


// ===========================================================================================
void ChartDialog::onPointHovered(const QPointF &point, bool state)
{
    if (state)
    {
        QLocale locale(QLocale::German, QLocale::Germany);
        QDateTime dt    = QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(point.x()));
        QDate     dateV = dt.date();
        double    value = point.y();

        QVector<double> dayValues;
        QVector<QDate>  dateValues;

        int    rangeDays   = minDate.daysTo(maxDate);
        double rangeValues = std::max(std::max(0.0, maxValue) - std::min(0.0, minValue), std::abs(value));

        // Find closest Days/Values within a certain neighbourhood
        QDate  closestDay   = QDate(1970, 1, 1);
        double closestValue = std::numeric_limits<double>::max();
        double relativeClosestDayDiff   = std::abs(dateV.daysTo(closestDay)) * 1.0 / rangeDays;
        double relativeClosestValueDiff = std::abs(value - closestValue)     * 1.0 / rangeValues;
        for (auto d: std::as_const(m_data))
        {
            double relativeDayDiff   = std::abs(dateV.daysTo(d.dataDate)) * 1.0 / rangeDays;
            double relativeValueDiff = std::abs(value - d.value)          * 1.0 / rangeValues;

            if (relativeDayDiff <= 0.01 && relativeValueDiff <= 0.03                                     )
            {
                if ((relativeClosestDayDiff + relativeClosestValueDiff) > (relativeDayDiff + relativeValueDiff))
                    {
                        closestDay   = d.dataDate;
                        closestValue = d.value;
                        relativeClosestDayDiff   = std::abs(dateV.daysTo(closestDay)) * 1.0 / rangeDays;
                        relativeClosestValueDiff = std::abs(value - closestValue)     * 1.0 / rangeValues;
                    }
            }
        }

        if (closestDay == QDate(1970, 1, 1)) return;

        QString text = QString("Tag: %1\nWert: %2")
                           .arg(closestDay.toString("dd.MM.yyyy"),
                                locale.toCurrencyString(closestValue, "€"));

        m_tooltipLabel->setText(text);
        m_tooltipLabel->adjustSize();

        QPoint p = m_chartView->mapFromGlobal(QCursor::pos()) + QPoint(15, 15);

        QSize labelSize = m_tooltipLabel->size();  QSize viewSize = m_chartView->size();
        if (p.x() + labelSize.width()  > viewSize.width() ) p.setX(viewSize.width()  - labelSize.width()  - 5);   // rechts begrenzen
        if (p.y() + labelSize.height() > viewSize.height()) p.setY(viewSize.height() - labelSize.height() - 5);   // unten begrenzen
        p.setX(qMax(p.x(), 5));   p.setY(qMax(p.y(), 5));                                                         // links/oben absichern

        m_tooltipLabel->move(p);
        m_tooltipLabel->show();

        QTimer::singleShot(5000, m_tooltipLabel, [this]() { m_tooltipLabel->hide(); });

    }
    else
    {
        m_tooltipLabel->hide();
    }
}

// ===========================================================================================
double niceCeil(double value, int *tickY, int *lvl)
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
void minMaxForChart(double *minValue, double *maxValue, int *tick)
{
    int tY1;  int tY2;  int lvl1;  int lvl2;

    *minValue = qMin(*minValue, 0.0);
    *minValue = niceCeil(*minValue, &tY1, &lvl1);
    *maxValue = qMax(*maxValue, 0.0);
    *maxValue = niceCeil(*maxValue, &tY2, &lvl2);
    *tick     = (lvl1 == lvl2)? (tY1 + tY2 + 1) :
                (lvl1 < lvl2)? (tY2+1 + (*minValue < 0? 1:0)) : (tY1+1 + (*maxValue > 0? 1:0));
    if (std::abs(*minValue) < std::abs(*maxValue) && (lvl1 < lvl2) && (*minValue != 0.0))
        *minValue = -*maxValue / tY2;
    else if (std::abs(*minValue) > std::abs(*maxValue) && (lvl1 > lvl2) && (*maxValue != 0.0))
        *maxValue = - *minValue / tY1;
}

// ===========================================================================================
void ChartDialog::createMonthLabels()
{
    // alte Labels entfernen
    qDeleteAll(m_monthLabels); m_monthLabels.clear();

    QDate month = minMonth;
    while (month <= maxMonth)
    {
        auto *label = new QGraphicsSimpleTextItem(month.toString("MMM yyyy"), m_chart);
        m_monthLabels.append(label);
        qint64 x = QDateTime(month, QTime(0,0)).toMSecsSinceEpoch();
        monthAxis->append(month.toString("MMM yyyy"), x);
        month = month.addMonths(1);
    }

    updateMonthLabels();
}

// ===========================================================================================
void ChartDialog::updateMonthLabels()
{
    if (m_chart->plotArea().width() <= 0 || currentChartType != 1) return;

    QDate month = minMonth;

    for (auto *label : std::as_const(m_monthLabels))
    {
        QDate midMonth = month.addDays(month.daysInMonth() / 2);

        qint64 timestamp = QDateTime(midMonth, QTime(12,0)).toMSecsSinceEpoch();
        QPointF pos = m_chart->mapToPosition(QPointF(timestamp, axisY->min()), m_lineSeries);

        label->setPos(pos.x() - label->boundingRect().width() / 2, m_chart->plotArea().bottom() + 5);

        month = month.addMonths(1);
    }
}

// ===========================================================================================
