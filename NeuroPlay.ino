#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>
#include <LiquidCrystal_PCF8574.h>
#include <ESP8266WiFi.h>
#include <ThingSpeak.h>

// Wi-Fi and ThingSpeak
const char* ssid = "Your WiFi Name";
const char* password = "Your WiFi Password";
unsigned long myChannelNumber = 2951441;  // replace with your channel number
const char* myWriteAPIKey = "98NEFESWOOEQUGXK";

// Objects
Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);
LiquidCrystal_PCF8574 lcd(0x27);
WiFiClient client;

unsigned long lastUpload = 0;
String lastStatus = "";

void setup() {
  Serial.begin(115200);
  Wire.begin();

  // LCD init
  lcd.begin(16, 2);
  lcd.setBacklight(255);
  lcd.clear();
  lcd.print("Initializing...");

  // ADXL345 init
  if (!accel.begin()) {
    Serial.println("ADXL345 not detected!");
    lcd.clear();
    lcd.print("No ADXL345!");
    while (1);
  }
  accel.setRange(ADXL345_RANGE_16_G);

  // Connect to Wi-Fi
  lcd.clear();
  lcd.print("Connecting WiFi");
  WiFi.begin(ssid, password);

  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 20) {
    delay(500);
    lcd.print(".");
    retry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    lcd.clear();
    lcd.print("WiFi Connected");
    lcd.setCursor(0, 1);
    lcd.print(WiFi.localIP());
    delay(2000);
  } else {
    lcd.clear();
    lcd.print("WiFi Failed!");
    delay(2000);
  }

  // ThingSpeak init
  ThingSpeak.begin(client);

  pinMode(D5, INPUT); // Touch sensor pin
}

void loop() {
  // Read sensors
  sensors_event_t event;
  accel.getEvent(&event);
  int touch = digitalRead(D5);

  // Show sensor data on LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("X:"); lcd.print(event.acceleration.x, 0);
  lcd.print(" Y:"); lcd.print(event.acceleration.y, 0);
  lcd.setCursor(0, 1);
  lcd.print("Z:"); lcd.print(event.acceleration.z, 0);
  lcd.print(" Touch:"); lcd.print(touch);

  // Show network status if changed
  String currentStatus;
  if (WiFi.status() == WL_CONNECTED) {
    currentStatus = "WiFi OK";
  } else {
    currentStatus = "WiFi Lost";
  }

  if (currentStatus != lastStatus) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(currentStatus);
    if (WiFi.status() == WL_CONNECTED) {
      lcd.setCursor(0, 1);
      lcd.print(WiFi.localIP());
    }
    delay(2000);
    lastStatus = currentStatus;
  }

  // Upload to ThingSpeak every 20 seconds
  if (millis() - lastUpload > 20000 && WiFi.status() == WL_CONNECTED) {
    ThingSpeak.setField(1, event.acceleration.x);
    ThingSpeak.setField(2, event.acceleration.y);
    ThingSpeak.setField(3, event.acceleration.z);
    ThingSpeak.setField(4, touch);

    int x = ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);

    if (x == 200) {
      Serial.println("ThingSpeak update successful.");
    } else {
      Serial.println("Problem updating ThingSpeak. HTTP error code: " + String(x));
    }
    lastUpload = millis();
  }

  delay(1000);
}