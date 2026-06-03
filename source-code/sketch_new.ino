#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP8266WiFi.h>
#include <FirebaseESP8266.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <TimeLib.h>

// WiFi Configuration
const char* ssid = "Reno 8 pro";
const char* password = "12345tok";

// Firebase Configuration
#define FIREBASE_HOST "gas-emisi-project-default-rtdb.firebaseio.com" 
#define FIREBASE_AUTH "r9P02NIsYGt2szrekkmfjyDrYAf8ARcYB7Kx0NXV" 

// Gas Sensor Configuration
#define pinSensor A0
long RL = 1000; // Sensor resistance in clean air (ohms)
long Ro = 4000; // Sensor resistance in target gas (ohms)

// LCD Configuration
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Firebase Data object
FirebaseData firebaseData;

FirebaseAuth auth;

// NTP Configuration
const char* ntpServer = "id.pool.ntp.org";
const long gmtOffset_sec = 25200;
const int daylightOffset_sec = 0;

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, ntpServer, gmtOffset_sec, daylightOffset_sec);

/* Define the FirebaseConfig data for config data */
FirebaseConfig config;

void setup() {
  Serial.begin(115200);

  // LCD Initialization
  lcd.begin();
  lcd.setCursor(0, 0);
  lcd.print("Deteksi Gas CO");
  lcd.setCursor(0, 1);
  lcd.print("MQ-7");
  delay(3000);
  lcd.clear();

  // WiFi Connection
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }

  // NTP Initialization
  timeClient.begin();
  timeClient.update();

  // Firebase Connection
  config.database_url = FIREBASE_HOST;
  config.signer.tokens.legacy_token = FIREBASE_AUTH;
  Firebase.begin(&config, &auth);

  Firebase.reconnectWiFi(true);
  delay(1000);
}

void loop() {
  // Read sensor value
  int sensorValue = analogRead(pinSensor);

  // Calculate sensor voltage
  float VRL = sensorValue * 5.0 / 1023.0;
  Serial.print("VRL : ");
  Serial.print(VRL);
  Serial.println(" volt");

  // Calculate sensor resistance
  float hambatansensor = (5.0 * RL) / VRL - RL;
  Serial.print("Rs : ");
  Serial.print(hambatansensor);
  Serial.println(" Ohm");

  // Calculate gas concentration (PPM)
  float ppm = 100 * pow(hambatansensor / Ro, -1.53);
  Serial.print("CO : ");
  Serial.print(ppm);
  Serial.println(" ppm");

  // Display on LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("CO (ppm):");
  lcd.setCursor(0, 1);
  lcd.print(ppm);

  // Get current time and date from NTP
  timeClient.update();
  String currentTime = timeClient.getFormattedTime();

  // Get current date
  //String currentDate = String(day()) + "/" + month() + "/" + year();
  String currentDate = String(day()) + "/" + month() + "/" + year();

  Serial.println("Gas CO (ppm): " + String(ppm));
  Serial.println("Date: " + currentDate);
  Serial.println("Time: " + currentTime);

   // Upload data to Firebase
  if (Firebase.setFloat(firebaseData, "/data/gasCO", ppm)) {
    Serial.println("GasCO Data uploaded successfully");
  } else {
    Serial.println("Failed to upload gasCO data: " + firebaseData.errorReason());
  }

  if (Firebase.setString(firebaseData, "/data/currentTime", currentTime)) {
    Serial.println("CurrentTime Data uploaded successfully");
  } else {
    Serial.println("Failed to upload currentTime data: " + firebaseData.errorReason());
  }

  if (Firebase.setString(firebaseData, "/data/currentDate", currentDate)) {
    Serial.println("CurrentDate Data uploaded successfully");
  } else {
    Serial.println("Failed to upload currentDate data: " + firebaseData.errorReason());
  }

  Serial.println();

  delay(1000); // Delay for 2 seconds before the next reading
}
