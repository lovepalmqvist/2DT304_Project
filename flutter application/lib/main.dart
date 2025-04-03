import 'package:flutter/material.dart';
import 'data_getter.dart';
import 'line_chart.dart';
import 'bar_chart.dart';

void main() async {
  WidgetsFlutterBinding.ensureInitialized();
  final dbService = MongoDBService();
  await dbService.connect();
  runApp(MyApp(dbService));
}

// Has main thing as stateful for more flexibility
class MyApp extends StatefulWidget {
  final MongoDBService dbService;

  const MyApp(this.dbService, {super.key});

  @override
  MyAppState createState() => MyAppState();
}

// Base state
class MyAppState extends State<MyApp> {
  late Future<List<Map<String, dynamic>>> _dataFuture;
  StepChartViewMode _currentViewMode = StepChartViewMode.daily;

  @override
  void initState() {
    super.initState();
    _dataFuture = widget.dbService.getAllDocuments();
  }

  // Method to switch between different view modes
  void changeViewMode(StepChartViewMode mode) {
    setState(() {
      _currentViewMode = mode;
    });
  }

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      // Hide debug
      debugShowCheckedModeBanner: false,
      // main view
      home: Scaffold(
        appBar: AppBar(
          // bar
          title: Text("VitalBand", style: TextStyle(color: Colors.white)),
          backgroundColor: const Color(0xFF1A252B),
        ),
        backgroundColor: Color.fromARGB(255, 14, 29, 37),
        // Tried a bunch of solutions to try and make the load fix stuff
        body: FutureBuilder<List<Map<String, dynamic>>>(
          future: _dataFuture,
          // Depending on data loading, circular progress
          builder: (context, snapshot) {
            if (snapshot.connectionState == ConnectionState.waiting) {
              return Center(child: CircularProgressIndicator());
            } else if (snapshot.hasError) {
              return Center(child: Text('Error: ${snapshot.error}'));
            } else if (!snapshot.hasData || snapshot.data!.isEmpty) {
              return Center(child: Text('No data available'));
            } else {
              final data = snapshot.data!;
              // Makes the view scrollable
              return SingleChildScrollView(
                child: ConstrainedBox(
                  constraints: BoxConstraints(
                    minHeight: MediaQuery.of(context).size.height,
                  ),
                  // all of the relevant data
                  child: Column(
                    crossAxisAlignment: CrossAxisAlignment.stretch,
                    children: [
                      SizedBox(height: 10),
                      SizedBox(height: 300, child: CO2Chart(data: data)),
                      SizedBox(
                          height: 300,
                          child: StepChart(
                              data: data, viewMode: _currentViewMode)),
                      SizedBox(height: 300, child: PulseChart(data: data)),
                      SizedBox(height: 20),
                    ],
                  ),
                ),
              );
            }
          },
        ),
      ),
    );
  }
}
