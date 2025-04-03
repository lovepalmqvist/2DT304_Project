import 'package:fl_chart/fl_chart.dart';
import 'package:flutter/material.dart';
import 'package:intl/intl.dart'; // Add this import

abstract class LineChartClass extends StatelessWidget {
  final List<Map<String, dynamic>> data;
  final String title;
  final String dataType;

  const LineChartClass(
      {super.key,
      required this.data,
      required this.title,
      required this.dataType});

  @override
  // makes a top part
  Widget build(BuildContext context) {
    if (data.isEmpty) {
      return Scaffold(
        appBar: AppBar(
          title: Text("$title Graph", style: TextStyle(color: Colors.white)),
          backgroundColor: Color.fromARGB(255, 43, 64, 75),
        ),
        body: Center(
            child: Text("No data available",
                style: TextStyle(color: Colors.white))),
      );
    }

    // base stuff
    List<FlSpot> spots = [];
    List<double> xValues = [];
    List<String> dateLabels = [];

    // for every entry in the dataset create a spot
    for (var entry in data) {
      if (entry.containsKey("date") && entry.containsKey(dataType)) {
        DateTime date;

        if (entry["date"] is String) {
          date = DateTime.parse(entry["date"]);
        } else if (entry["date"] is DateTime) {
          date = entry["date"];
        } else {
          continue;
        }

        double timestamp = date.millisecondsSinceEpoch.toDouble();
        xValues.add(timestamp);
        dateLabels.add(DateFormat('dd/MM').format(date));

        spots.add(FlSpot(timestamp, (entry[dataType] as num).toDouble()));
      }
    }

    return Scaffold(
      appBar: AppBar(
        title: Text("$title Graph", style: TextStyle(color: Colors.white)),
        backgroundColor: Color.fromARGB(255, 62, 91, 107),
      ),
      // main container
      body: Container(
        color: Color.fromARGB(255, 14, 29, 37),
        padding: EdgeInsets.all(16.0),
        child: LineChart(
          // linechart data
          LineChartData(
            minY: 0,
            backgroundColor: Color.fromARGB(255, 14, 29, 37),
            borderData: FlBorderData(
              show: true,
              border: Border.all(color: Colors.white, width: 1.5),
            ),
            gridData: FlGridData(show: false),
            // fixes titles
            titlesData: FlTitlesData(
              leftTitles: AxisTitles(
                sideTitles: SideTitles(
                  showTitles: true,
                  reservedSize: 40,
                  getTitlesWidget: (value, meta) {
                    if (value == meta.min ||
                        value == meta.max ||
                        value == (meta.min + meta.max) / 2) {
                      return Padding(
                        padding: const EdgeInsets.only(right: 8.0),
                        child: Text(
                          value.toStringAsFixed(0),
                          style: TextStyle(
                              fontSize: 12,
                              fontWeight: FontWeight.bold,
                              color: Colors.white),
                        ),
                      );
                    }
                    return SizedBox.shrink();
                  },
                ),
              ),
              bottomTitles: AxisTitles(
                sideTitles: SideTitles(
                  showTitles: true,
                  reservedSize: 22,
                  getTitlesWidget: (value, meta) {
                    int index = xValues.indexOf(value);
                    if (index != -1) {
                      return Padding(
                        padding: const EdgeInsets.only(top: 4.0),
                        child: Text(
                          dateLabels[index],
                          style: TextStyle(
                              fontSize: 12,
                              fontWeight: FontWeight.bold,
                              color: Colors.white),
                        ),
                      );
                    }
                    return SizedBox.shrink();
                  },
                ),
              ),
              topTitles: AxisTitles(sideTitles: SideTitles(showTitles: false)),
              rightTitles:
                  AxisTitles(sideTitles: SideTitles(showTitles: false)),
            ),
            // fixes the data
            lineBarsData: [
              LineChartBarData(
                spots: spots,
                isCurved: false,
                barWidth: 5,
                isStrokeCapRound: true,
                belowBarData: BarAreaData(
                  show: true,
                  gradient: LinearGradient(
                    colors: [
                      Colors.blueGrey,
                      Colors.lightBlueAccent,
                    ],
                    begin: Alignment.topCenter,
                    end: Alignment.bottomCenter,
                  ),
                ),
                color: Colors.white,
              ),
            ],
            lineTouchData: LineTouchData(
              touchTooltipData: LineTouchTooltipData(
                fitInsideHorizontally: true,
                fitInsideVertically: true,
                tooltipMargin: 10,
                getTooltipItems: (List<LineBarSpot> touchedSpots) {
                  return touchedSpots.map((spot) {
                    return LineTooltipItem(
                      spot.y.toStringAsFixed(2),
                      TextStyle(
                          color: Colors.white, fontWeight: FontWeight.bold),
                    );
                  }).toList();
                },
              ),
              handleBuiltInTouches: true,
            ),
          ),
        ),
      ),
    );
  }
}

// These classes modifies the data depending on type of data
class CO2Chart extends LineChartClass {
  CO2Chart({super.key, required List<Map<String, dynamic>> data})
      : super(
          data: data.map((entry) {
            return {'date': entry['date'], 'co2': entry['co2']};
          }).toList(),
          title: "CO2",
          dataType: "co2",
        );
}

class PulseChart extends LineChartClass {
  PulseChart({super.key, required List<Map<String, dynamic>> data})
      : super(
          data: data.map((entry) {
            return {'date': entry['date'], 'pulse': entry['pulse']};
          }).toList(),
          title: "Pulse",
          dataType: "pulse",
        );
}
