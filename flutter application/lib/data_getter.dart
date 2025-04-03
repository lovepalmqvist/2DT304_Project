import 'package:mongo_dart/mongo_dart.dart';

// main class for mongodb connection
class MongoDBService {
  // All of the variables, including the a bit insecure api key
  static const String mongoUrl =
      "mongodb+srv://grenocraft:6dettJNn2v7CiUFc@embeded.eh2iy.mongodb.net/?retryWrites=true&w=majority&appName=Embeded";
  static const String collectionName = "datapoints";
  late Db db;
  late DbCollection collection;

  // Connects to the database, gets the collection
  Future<void> connect() async {
    db = await Db.create(mongoUrl);
    await db.open();
    collection = db.collection(collectionName);
  }

  // Gets all data, returns it as a list.
  Future<List<Map<String, dynamic>>> getAllDocuments() async {
    final cursor = collection.find();
    final data = await cursor.toList();
    return data;
  }
}
