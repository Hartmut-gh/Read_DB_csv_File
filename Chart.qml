import QtQuick
import QtGraphs

Item {
    id: root

    anchors.fill: parent

    property var lineData: []
    property var barData: []

    property int chartType: 1    // 0 = Balken,  1 = Einzelwerte

    property real xMin: 365
    property real xMax: 730
    property real yMin: -80
    property real yMax: 0
    property real yInterval: 20

    property string firstMonth: "2026-01-01"
    property int monthCount: 0

    GraphsView {
        id: graph

        anchors.fill: parent

        width: 800
        height: 500

        theme: GraphsTheme {
            theme: GraphsTheme.Theme.UserDefined

            backgroundColor: "white"
            backgroundVisible: true

            plotAreaBackgroundColor: "white"
            plotAreaBackgroundVisible: true

            // Gitterlinien
            gridVisible: true

            grid.mainColor: "#d8d8d8"
            grid.mainWidth: 1.0

            grid.subColor: "#eeeeee"
            grid.subWidth: 0.5


            // Dezente Achsen
            axisX.mainColor: "#808080"
            axisX.mainWidth: 1
            axisY.mainColor: "#808080"
            axisY.mainWidth: 1

            // Schwarze Achsenbeschriftungen
            axisX.labelTextColor: "black"
            axisY.labelTextColor: "black"
        }


        axisX: ValueAxis {
            id: axisX
            min: root.xMin
            max: root.xMax

            titleText: "Monat"

            labelsVisible: false
            tickInterval: 5000
            gridVisible: false
        }

        axisY: ValueAxis {
            id: axisY
            min: root.yMin
            max: root.yMax
            tickInterval: root.yInterval

            titleText: "Summe (€)"

            gridVisible: true
        }

        LineSeries {
            id: lineSeries
            visible: root.chartType === 1

            color: "green"
            width: 2

            pointDelegate: Rectangle {
                width: 8
                height: 8
                radius: width / 2
                color: "green"
                border.color: "darkgreen"
                border.width: 1
            }
        }
    }

    Item {
        id: barLayer

        anchors.fill: parent
        visible: root.chartType === 0

        Repeater {
            model: root.barData.length

            Rectangle {
                required property int index

                property real barX: root.barData[index].x
                property real barValue: root.barData[index].y

                property real zeroY:
                    graph.plotArea.y
                    + graph.plotArea.height
                    - (0 - root.yMin)
                      * graph.plotArea.height
                      / (root.yMax - root.yMin)

                property real valueY:
                    graph.plotArea.y
                    + graph.plotArea.height
                    - (barValue - root.yMin)
                      * graph.plotArea.height
                      / (root.yMax - root.yMin)

                property real monthWidth: root.monthCount > 0 ? graph.plotArea.width / root.monthCount : 0

                x: graph.plotArea.x
                   + (barX - root.xMin)
                     * graph.plotArea.width
                     / (root.xMax - root.xMin)
                   + monthWidth / 2
                   - width / 2

                y: Math.min(zeroY, valueY)

                width: monthWidth * 0.7
                height: Math.abs(valueY - zeroY)

                color: barValue >= 0 ? "#2878c8" : "#d83b3b"

                Text
                {
                        anchors.centerIn: parent

                        text: Number(barValue).toLocaleString(Qt.locale("de_DE"), "f", 2)

                        color: "white"
                        font.pixelSize: 11
                        font.bold: true

                        visible: parent.height > 18
                }
            }
        }
    }


    Item {
        id: monthLabels
        anchors.fill: parent

        Repeater {
            model: root.monthCount

            Text {
                required property int index

                property date monthDate: {
                    var d = new Date(Date.parse(root.firstMonth + "T00:00:00"))
                    d.setMonth(d.getMonth() + index)
                    return d
                }

                property real monthDay: {
                    var first = new Date(Date.parse(root.firstMonth + "T00:00:00"))
                    return Math.round(
                        (monthDate.getTime() - first.getTime()) / 86400000
                    ) + root.xMin
                }

                text: monthDate.toLocaleDateString(Qt.locale("de_DE"), "MMM yyyy")

                color: "black"
                font.pixelSize: 11

                property real monthWidth : root.monthCount > 0 ? graph.plotArea.width / root.monthCount : graph.plotArea.width

                x: graph.plotArea.x + (monthDay - root.xMin) * graph.plotArea.width / (root.xMax - root.xMin) + (monthWidth - width) / 2

                y: graph.plotArea.y + graph.plotArea.height + 5

                horizontalAlignment: Text.AlignHCenter

/*
                Component.onCompleted: {
                    console.log(
                        "month", index,
                        "day"  , monthDay,
                        "plotX", graph.plotArea.x,
                        "plotWidth", graph.plotArea.width,
                        "xMin" , root.xMin,
                        "xMax" , root.xMax,
                        "xi"   , monthWidth,
                        "x"    , x,
                        "y"    , y
                    )
                }
*/
            }
        }
    }

    Item {
        id: monthGridLines
        anchors.fill: parent

        Repeater {
            model: root.monthCount

            Rectangle {
                required property int index

                property date monthDate: {
                    var d = new Date(Date.parse(root.firstMonth + "T00:00:00"))
                    d.setMonth(d.getMonth() + index + 1)
                    return d
                }

                property real monthDay: {
                    var first = new Date(Date.parse(root.firstMonth + "T00:00:00"))
                    return Math.round((monthDate.getTime() - first.getTime()) / 86400000) + root.xMin
                }

                x: graph.plotArea.x + (monthDay - root.xMin) * graph.plotArea.width / (root.xMax - root.xMin)

                y: graph.plotArea.y - 10
                width: 1
                height: graph.plotArea.height + 10

                color: "#d0d0d0"
            }
        }
    }

    Rectangle {
        id: tooltip

        visible: false
        color: "#ffffdc"
        border.color: "gray"
        radius: 2

        width: tooltipText.implicitWidth + 10
        height: tooltipText.implicitHeight + 6

        Text {
            id: tooltipText
            anchors.centerIn: parent
            color: "black"
        }
    }


    MouseArea {
        anchors.fill: parent
        hoverEnabled: true

        onPositionChanged: function(mouse)
        {
            if (mouse.x < graph.plotArea.x ||
                mouse.x > graph.plotArea.x + graph.plotArea.width ||
                mouse.y < graph.plotArea.y ||
                mouse.y > graph.plotArea.y + graph.plotArea.height)
            {
                tooltip.visible = false
                return
            }

            var point = lineSeries.dataPointCoordinatesAt(
                mouse.x - graph.plotArea.x,
                mouse.y - graph.plotArea.y
            )

            var rangeDays   = root.xMax - root.xMin
            var rangeValues = Math.max( Math.max(0.0, root.yMax) - Math.min(0.0, root.yMin),
                                        Math.abs(point.y)
                                      )

            var closestIndex = -1
            var closestDistance = Number.MAX_VALUE

            var datalength = (root.chartType === 0) ? root.barData.length : root.lineData.length

            for (var i = 0; i < datalength; ++i) {

                var d = (root.chartType === 0) ? root.barData[i] : root.lineData[i]

                var relativeDayDiff   = (point.x - d.x) * 1.0 / rangeDays
                var relativeValueDiff = (point.y - d.y) * 1.0 / rangeValues

                var compareResult = (root.chartType === 0) ?
                            (relativeDayDiff >= (0.15 / root.monthCount)                 &&
                             relativeDayDiff <= (0.85 / root.monthCount)                 &&
                             (d.y > 0 ? point.y >= 0   : point.y <= 0  )                 &&
                             (d.y > 0 ? point.y <= (d.y + 0.015 * rangeValues) :
                                        point.y >= (d.y - 0.015 * rangeValues)  )           ) :
                            (Math.abs(relativeDayDiff) <= 0.01 && Math.abs(relativeValueDiff) <= 0.03)

                if (compareResult)
                {
                    var distance = relativeDayDiff + relativeValueDiff

                    if (distance < closestDistance) {
                        closestDistance = distance
                        closestIndex = i
                    }
                }
            }

            if (closestIndex < 0)
            {
                tooltip.visible = false
                return
            }

            var dataPoint =  (root.chartType === 0) ? root.barData[closestIndex] : root.lineData[closestIndex]

            // Datum aus der Tagesnummer erzeugen
            var baseDate = new Date(Date.parse(root.firstMonth + "T00:00:00"))
            var date = new Date(baseDate)
            date.setDate(date.getDate() + (dataPoint.x - root.xMin))

            var dateText = date.toLocaleDateString(Qt.locale("de_DE"), (root.chartType === 0) ? "MMM yyyy" : "dd.MM.yyyy")

            var valueText = Number(dataPoint.y).toLocaleString(Qt.locale("de_DE"), "f", 2) + " €"

            tooltipText.text =
                ((root.chartType === 0) ? "Monat: " : "Tag: ") + dateText +
                "\nWert: " + valueText

            var tooltipX = mouse.x + 15
            if (tooltipX + tooltip.width > root.width)
                tooltipX = mouse.x - tooltip.width - 15
            tooltip.x = tooltipX

            tooltip.y = mouse.y + 15

            tooltip.visible = true
        }

        onExited: {
            tooltip.visible = false
        }
    }


    onLineDataChanged: {
        lineSeries.clear();

        for (var i = 0; i < lineData.length; ++i) {
            lineSeries.append(lineData[i].x, lineData[i].y);
        }
    }
}
