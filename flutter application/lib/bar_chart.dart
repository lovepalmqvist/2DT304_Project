import 'package:fl_chart/fl_chart.dart';
import 'package:flutter/material.dart';
import 'package:intl/intl.dart'; // Add this import
import 'main.dart';

// enum for if daily, weekly or monthly is the current display.
enum StepChartViewMode { daily, weekly, monthly }

// Class for bar charts
abstract class BarChartClass extends StatelessWidget {
  final List<Map<String, dynamic>> data;
  final String title;
  final String dataType;
  final StepChartViewMode timeMode;

  const BarChartClass(
      {super.key,
      required this.data,
      required this.title,
      required this.dataType,
      required this.timeMode});

  @override
  Widget build(BuildContext context) {
    // main scaffold
    return Scaffold(
      // app bar
      appBar: AppBar(
        title: Text("$title Chart", style: TextStyle(color: Colors.white)),
        backgroundColor: Color.fromARGB(255, 62, 91, 107),
      ),
      // Contains the graph
      body: Container(
        color: Color.fromARGB(255, 14, 29, 37),
        // displays it as a column
        child: Column(
          children: [
            // padding around
            Padding(
              padding: EdgeInsets.all(16.0),
              // Display the buttons beside eachother
              child: Row(
                mainAxisAlignment: MainAxisAlignment.spaceEvenly,
                children: [
                  ElevatedButton(
                    // On press, finds ancestor and changes viewmode
                    onPressed: () {
                      (context as Element)
                          .findAncestorStateOfType<MyAppState>()
                          ?.changeViewMode(StepChartViewMode.daily);
                    },
                    style: ElevatedButton.styleFrom(
                      backgroundColor: timeMode == StepChartViewMode.daily
                          ? Colors.blueAccent
                          : Colors.white,
                    ),
                    child: Text(
                      "Daily",
                      style: TextStyle(
                        color: timeMode == StepChartViewMode.daily
                            ? Colors.white
                            : Colors.black,
                      ),
                    ),
                  ),
                  ElevatedButton(
                    onPressed: () {
                      (context as Element)
                          .findAncestorStateOfType<MyAppState>()
                          ?.changeViewMode(StepChartViewMode.weekly);
                    },
                    style: ElevatedButton.styleFrom(
                      backgroundColor: timeMode == StepChartViewMode.weekly
                          ? Colors.blueAccent
                          : Colors.white,
                    ),
                    child: Text(
                      "Weekly",
                      style: TextStyle(
                        color: timeMode == StepChartViewMode.weekly
                            ? Colors.white
                            : Colors.black,
                      ),
                    ),
                  ),
                  ElevatedButton(
                    onPressed: () {
                      (context as Element)
                          .findAncestorStateOfType<MyAppState>()
                          ?.changeViewMode(StepChartViewMode.monthly);
                    },
                    style: ElevatedButton.styleFrom(
                      backgroundColor: timeMode == StepChartViewMode.monthly
                          ? Colors.blueAccent
                          : Colors.white,
                    ),
                    child: Text(
                      "Monthly",
                      style: TextStyle(
                        color: timeMode == StepChartViewMode.monthly
                            ? Colors.white
                            : Colors.black,
                      ),
                    ),
                  ),
                ],
              ),
            ),
            // Doesn't work without expanded
            Expanded(
              // Bar chart
              child: BarChart(
                BarChartData(
                  backgroundColor: Color.fromARGB(255, 14, 29, 37),
                  borderData: FlBorderData(
                    show: true,
                    border: Border.all(color: Colors.white, width: 1.5),
                  ),
                  // data for the iles
                  titlesData: FlTitlesData(
                    topTitles:
                        AxisTitles(sideTitles: SideTitles(showTitles: false)),
                    rightTitles:
                        AxisTitles(sideTitles: SideTitles(showTitles: false)),
                    leftTitles: AxisTitles(
                      sideTitles: SideTitles(
                        showTitles: true,
                        reservedSize: 40,
                        // gets the titles. I.e. min. max. middle
                        getTitlesWidget: (value, meta) {
                          if (value == meta.min ||
                              value == meta.max ||
                              value == (meta.min + meta.max) / 2) {
                            return Padding(
                              padding: const EdgeInsets.only(right: 8.0),
                              child: Text(
                                // averages
                                value.toStringAsFixed(0),
                                style: TextStyle(
                                    fontSize: 12,
                                    fontWeight: FontWeight.bold,
                                    color: Colors.white),
                              ),
                            );
                          }
                          return SizedBox();
                        },
                      ),
                    ),
                    bottomTitles: AxisTitles(
                      sideTitles: SideTitles(
                        showTitles: true,
                        reservedSize: 22,
                        getTitlesWidget: (value, meta) {
                          final index = value.toInt();
                          if (index % 2 == 0) {
                            return Padding(
                              padding: const EdgeInsets.only(top: 4.0),
                              child: Text(
                                index.toString(),
                                style: TextStyle(
                                    fontSize: 12,
                                    fontWeight: FontWeight.bold,
                                    color: Colors.white),
                              ),
                            );
                          }
                          return const SizedBox();
                        },
                      ),
                    ),
                  ),
                  // gets the bar groups from the data mapped
                  barGroups: data.asMap().entries.map((e) {
                    final dataValue = e.value[dataType];
                    return BarChartGroupData(
                      // makes the indexing begin at 1
                      x: e.key + 1,
                      barRods: [
                        // From datavalues to bar rods
                        BarChartRodData(
                          toY: dataValue != null ? dataValue.toDouble() : 0.0,
                          color: Colors.lightBlueAccent,
                          width: 15,
                        ),
                      ],
                    );
                  }).toList(),
                  // fixing tooltips and touch data for correct display
                  barTouchData: BarTouchData(
                    touchTooltipData: BarTouchTooltipData(
                      fitInsideHorizontally: true,
                      fitInsideVertically: true,
                      getTooltipItem: (group, groupIndex, rod, rodIndex) {
                        final dataValue = rod.toY;
                        return BarTooltipItem(
                          dataValue.toStringAsFixed(2),
                          TextStyle(
                              color: Colors.white, fontWeight: FontWeight.bold),
                        );
                      },
                    ),
                    handleBuiltInTouches: true,
                  ),
                ),
              ),
            )
          ],
        ),
      ),
    );
  }
}

// Class for stepchart
class StepChart extends BarChartClass {
  // stores viewmode
  final StepChartViewMode viewMode;
  // constructor
  StepChart(
      {super.key,
      required List<Map<String, dynamic>> data,
      required this.viewMode})
      : super(
            data: processStepData(data, viewMode),
            title: "Step Count",
            dataType: "steps",
            timeMode: viewMode);

  // Function for processing data
  static List<Map<String, dynamic>> processStepData(
      List<Map<String, dynamic>> data, StepChartViewMode mode) {
    DateTime latestDate = data
        // gets all data, reduces it to the latest date only
        .map((entry) => entry['date'] is DateTime
            ? entry['date']
            : DateTime.parse(entry['date']))
        .reduce((a, b) => a.isAfter(b) ? a : b);

    // Deoending on mode, process date differently
    switch (mode) {
      case StepChartViewMode.daily:
        return _processDailyData(data, latestDate);
      case StepChartViewMode.weekly:
        return _processWeeklyData(data, latestDate);
      case StepChartViewMode.monthly:
        return _processMonthlyData(data, latestDate);
    }
  }

  static List<Map<String, dynamic>> _processDailyData(
      List<Map<String, dynamic>> data, DateTime latestDate) {
    List<Map<String, dynamic>> hourlySteps = List.generate(24, (hour) {
      // Filter the data for the specific hour of the latestDate
      final hourData = data.where((entry) {
        DateTime entryDate = entry['date'] is DateTime
            ? entry['date']
            : DateTime.parse(entry['date']);
        return entryDate.year == latestDate.year &&
            entryDate.month == latestDate.month &&
            entryDate.day == latestDate.day &&
            entryDate.hour == hour;
      }).toList();

      if (hourData.isEmpty) {
        return {'date': '$hour:00', 'steps': 0};
      }

      // Get the first and last step values for the current hour
      int firstSteps = hourData.first['steps'] ?? 0;
      int lastSteps = hourData.last['steps'] ?? 0;

      // Calculate the delta between the first and last step counts for the current hour
      int deltaSteps = lastSteps - firstSteps;

      return {'date': '$hour:00', 'steps': deltaSteps};
    });

    return hourlySteps;
  }

  static List<Map<String, dynamic>> _processWeeklyData(
      List<Map<String, dynamic>> data, DateTime latestDate) {
    // Find the most recent Monday
    DateTime monday =
        latestDate.subtract(Duration(days: (latestDate.weekday - 1) % 7));

    // generate the days
    return List.generate(7, (dayIndex) {
      DateTime day = monday.add(Duration(days: dayIndex));
      final dayData = data.where((entry) {
        DateTime entryDate = entry['date'] is DateTime
            ? entry['date']
            : DateTime.parse(entry['date']);
        return entryDate.year == day.year &&
            entryDate.month == day.month &&
            entryDate.day == day.day;
      }).toList();
      // create bars with steps with the delta steps
      int totalSteps =
          dayData.isEmpty ? 0 : dayData.last['steps'] - dayData.first['steps'];
      return {
        'date': DateFormat('EEE').format(day),
        'steps': totalSteps,
        'index': dayIndex + 1
      };
    }).toList();
  }

  static List<Map<String, dynamic>> _processMonthlyData(
      List<Map<String, dynamic>> data, DateTime latestDate) {
    // Get the first day of the latest month
    DateTime firstDayOfMonth = DateTime(latestDate.year, latestDate.month, 1);
    DateTime lastDayOfMonth =
        DateTime(latestDate.year, latestDate.month + 1, 0);

    // same logic as other generates, but instead for month
    return List.generate(lastDayOfMonth.day, (dayIndex) {
      DateTime day = firstDayOfMonth.add(Duration(days: dayIndex));
      final dayData = data.where((entry) {
        DateTime entryDate = entry['date'] is DateTime
            ? entry['date']
            : DateTime.parse(entry['date']);
        return entryDate.year == day.year &&
            entryDate.month == day.month &&
            entryDate.day == day.day;
      }).toList();

      int totalSteps =
          dayData.isEmpty ? 0 : dayData.last['steps'] - dayData.first['steps'];
      return {'date': DateFormat('d MMM').format(day), 'steps': totalSteps};
    }).toList();
  }
}
