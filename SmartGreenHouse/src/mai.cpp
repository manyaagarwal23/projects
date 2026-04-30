#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// OLED libraries
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED config
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// WiFi
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASS ""

// Sensors
#define SOIL_PIN 34
#define LDR_PIN 35

// Actuators
#define PUMP 18
#define FAN 19
#define LIGHT 23

// Buzzer
#define BUZZER 25

// RGB LED
#define RED 26
#define GREEN 27
#define BLUE 14

// ThingSpeak API Key
String apiKey = "DXMBDAYO42AIC840";

// Telegram Config
String BOT_TOKEN = "8009456715:AAEFA_wDT1C01d3mLfoS_4Fr-316oLV9YJc";
String CHAT_ID = "8072507197";

WiFiClientSecure client;
bool alertSent = false;

// Telegram Function
void sendTelegram(String message) {
  HTTPClient https;

  message.replace(" ", "%20");

  String url = "https://api.telegram.org/bot" + BOT_TOKEN +
               "/sendMessage?chat_id=" + CHAT_ID +
               "&text=" + message;

  client.setInsecure();

  https.begin(client, url);
  int httpCode = https.GET();

  Serial.print("Telegram Response: ");
  Serial.println(httpCode);

  https.end();
}

void setup() {
  Serial.begin(115200);

  // OLED init
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED failed");
    for (;;);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);

  pinMode(PUMP, OUTPUT);
  pinMode(FAN, OUTPUT);
  pinMode(LIGHT, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  pinMode(RED, OUTPUT);
  pinMode(GREEN, OUTPUT);
  pinMode(BLUE, OUTPUT);

  // WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Connecting...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected!");
}

void loop() {

  float temp = random(20, 60);
  float hum = random(40, 80);

  int soil = analogRead(SOIL_PIN);
  int light = analogRead(LDR_PIN);

  // Automation
  digitalWrite(PUMP, soil < 2000 ? HIGH : LOW);
  digitalWrite(FAN, temp > 30 ? HIGH : LOW);
  digitalWrite(LIGHT, light < 2000 ? HIGH : LOW);

  // RGB
  digitalWrite(RED, temp > 35 ? HIGH : LOW);
  digitalWrite(GREEN, soil > 2000 ? HIGH : LOW);
  digitalWrite(BLUE, light < 2000 ? HIGH : LOW);

  // 🔔 Buzzer (warning level)
  if (temp > 35) {
    tone(BUZZER, 1000);
  } else {
    noTone(BUZZER);
  }

  // Telegram Alert (critical level ONLY > 40)
  if (temp > 40 && !alertSent) {
    sendTelegram("ALERT_Temp_" + String(temp) + "C");
    alertSent = true;
  }

  // Reset alert when temperature drops below threshold
  if (temp <= 40) {
    alertSent = false;
  }

  // OLED DISPLAY
  display.clearDisplay();

  display.setCursor(0, 0);
  display.println("SMART GREENHOUSE");

  display.setCursor(0, 12);
  display.print("Temp: ");
  display.print(temp);
  display.println(" C");

  display.setCursor(0, 22);
  display.print("Hum: ");
  display.print(hum);
  display.println(" %");

  display.setCursor(0, 32);
  display.print("Soil: ");
  display.println(soil);

  display.setCursor(0, 42);
  display.print("Light: ");
  display.println(light);

  display.display();

  // ThingSpeak
  if (WiFi.status() == WL_CONNECTED) {

    HTTPClient http;

    String url = "http://api.thingspeak.com/update?api_key=" + apiKey +
                 "&field1=" + String(temp) +
                 "&field2=" + String(hum) +
                 "&field3=" + String(soil) +
                 "&field4=" + String(light);

    Serial.println("Sending Data...");
    Serial.println(url);

    http.begin(url);
    int response = http.GET();

    Serial.print("Response: ");
    Serial.println(response);

    http.end();
  }

  delay(15000);
}