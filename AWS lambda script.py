from pymongo import MongoClient
import requests
import json
from datetime import datetime

# static things
MONGODB_URI = 'mongodb+srv://grenocraft:6dettJNn2v7CiUFc@embeded.eh2iy.mongodb.net/?retryWrites=true&w=majority&appName=Embeded'
DB_NAME = 'test'
COLLECTION_NAME = 'datapoints'
USER_API_KEY = 'MH3VCALCTB2SDENP'


def lambda_handler(event, context):
    print("Fetching data from ThingSpeak...")
    # Fetch data from ThingSpeak
    response = requests.get('https://api.thingspeak.com/channels/2848566/feeds.json?api_key=5C4S4TU9TH9O7LR8')
    data = response.json()
    print("Data fetch completed.")

    # Connect to MongoDB
    client = MongoClient(MONGODB_URI)
    db = client[DB_NAME]
    collection = db[COLLECTION_NAME]

    # Loop through each feed and prepare data to be inserted
    try:
        for entry in data['feeds']:
            if  entry.get('field4') is not None:
                thingSpeakData = {
                    # Convert to int, default to 0 if None
                    "pulse": int(entry.get('field1') or 0),
                    "co2": int(entry.get('field2') or 0),    
                    "steps": int(entry.get('field3') or 0),
                    "date": datetime.strptime(entry.get('field4'), "%Y-%m-%d_%H:%M:%S")
                    }
                print("with field 4: " + json.dumps(thingSpeakData, default=str))
            else:
                # Convert to int, default to 0 if None
                thingSpeakData = {
                    "pulse": int(entry.get('field1') or 0),  
                    "co2": int(entry.get('field2') or 0),
                    "steps": int(entry.get('field3') or 0),
                    # Convert to datetime
                    "date": datetime.strptime(entry['created_at'], "%Y-%m-%dT%H:%M:%SZ")  
                    }
                print("Regular: " + json.dumps(thingSpeakData, default=str))
            # insert one datapoint
            collection.insert_one(thingSpeakData)

        print("Data insertion completed successfully.")
        # clear data from database
        deleteResponse = requests.delete(f'https://api.thingspeak.com/channels/2848566/feeds.json?api_key=MH3VCALCTB2SDENP')
    except Exception as e:
        print(f"Data insertion failed: {e}")