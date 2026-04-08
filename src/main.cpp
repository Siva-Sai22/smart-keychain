#include <Arduino.h>
#include <HTTPClient.h>
#include <MPU6050.h>
#include <WiFi.h>
#include <Wire.h>

#define BUZZER 13
#define SOS_BUTTON 12

MPU6050 mpu;

// ===== WiFi =====
const char *ssid = "Wokwi-GUEST";
const char *password = "";

// IMPORTANT: for Wokwi → local backend
String serverUrl = "http://172.22.14.180:3000/data";

// ===== VARIABLES =====
float prevLat = 17.3850;
float prevLon = 78.4867;
float prevSpeed = 0;

struct RoutePoint {
    float lat;
    float lon;
    float speed;
    float accel;
};

// Predefined route: normal driving blocks with incident blocks in between.
RoutePoint route[] = {
    // Normal segment
    {17.3850, 78.4867, 36.0, 1.1},
    {17.3852, 78.4869, 40.0, 1.2},
    {17.3854, 78.4871, 44.0, 1.1},
    {17.3856, 78.4873, 48.0, 1.2},

    // Overspeed segment (ramped to avoid sudden_change)
    {17.3858, 78.4875, 60.0, 1.3},
    {17.3860, 78.4877, 72.0, 1.4},
    {17.3862, 78.4879, 84.0, 1.4},  // overspeed

    // Gap after overspeed
    {17.3864, 78.4881, 72.0, 1.3},
    {17.3866, 78.4883, 62.0, 1.2},
    {17.3868, 78.4885, 52.0, 1.2},

    // Sudden speed change only
    {17.3870, 78.4887, 46.0, 1.1},
    {17.3872, 78.4889, 79.0, 1.2},  // sudden_change

    // Gap after sudden_change
    {17.3874, 78.4891, 68.0, 1.3},
    {17.3876, 78.4893, 58.0, 1.2},
    {17.3878, 78.4895, 50.0, 1.1},

    // High acceleration only
    {17.3880, 78.4897, 52.0, 2.9},  // high_accel

    // Gap after high_accel
    {17.3882, 78.4899, 49.0, 1.2},
    {17.3884, 78.4901, 45.0, 1.1}
};

const int ROUTE_SIZE = sizeof(route) / sizeof(route[0]);
int routeIndex = 0;

// ===== SEND DATA =====
void sendData(float lat, float lon, float speed, float accel, String event) {
    if (WiFi.status() == WL_CONNECTED) {
        HTTPClient http;
        WiFiClient client;

        http.begin(client, serverUrl);
        http.addHeader("Content-Type", "application/json");

        String json = "{";
        json += "\"lat\":" + String(lat, 6) + ",";
        json += "\"lon\":" + String(lon, 6) + ",";
        json += "\"speed\":" + String(speed) + ",";
        json += "\"accel\":" + String(accel) + ",";
        json += "\"event\":\"" + event + "\"";
        json += "}";

        Serial.println("📤 Sending JSON:");
        Serial.println(json);

        int code = http.POST(json);

        Serial.print("HTTP Response Code: ");
        Serial.println(code);

        if (code > 0) {
            String payload = http.getString();
            Serial.println("Response: " + payload);
        } else {
            Serial.print("Error: ");
            Serial.println(http.errorToString(code));
        }

        http.end();
    } else {
        Serial.println("❌ WiFi not connected");
    }
}

// ===== ALERT =====
void alert(String msg) {
    Serial.println("🚨 ALERT: " + msg);
    digitalWrite(BUZZER, HIGH);
    delay(200);
    digitalWrite(BUZZER, LOW);
}

// ===== SETUP =====
void setup() {
    Serial.begin(115200);

    pinMode(BUZZER, OUTPUT);
    pinMode(SOS_BUTTON, INPUT_PULLUP);

    // I2C for MPU6050
    Wire.begin(21, 22);
    mpu.initialize();

    Serial.println("Smart Keychain Simulation Started");

    // ===== CONNECT WIFI =====
    WiFi.begin(ssid, password);

    Serial.print("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println("\n✅ WiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
}

// ===== LOOP =====
void loop() {
    // ===== AUTH SIMULATION =====
    bool authenticated = true;
    if (!authenticated)
        return;

    RoutePoint point = route[routeIndex];
    float lat = point.lat;
    float lon = point.lon;
    float speed = point.speed;
    float accel = point.accel;

    prevLat = lat;
    prevLon = lon;

    // ===== LOG =====
    Serial.println("\n------ DATA ------");
    Serial.print("Lat: ");
    Serial.println(lat, 6);
    Serial.print("Lon: ");
    Serial.println(lon, 6);
    Serial.print("Speed: ");
    Serial.println(speed);
    Serial.print("Accel: ");
    Serial.println(accel);
    Serial.println("------------------");

    // ===== ALERTS + API =====
    bool eventTriggered = false;

    if (speed > 80) {
        alert("Overspeed");
        sendData(lat, lon, speed, accel, "overspeed");
        eventTriggered = true;
    }

    if (abs(speed - prevSpeed) > 30) {
        alert("Sudden Speed Change");
        sendData(lat, lon, speed, accel, "sudden_change");
        eventTriggered = true;
    }

    if (accel > 2.5) {
        alert("High Acceleration");
        sendData(lat, lon, speed, accel, "high_accel");
        eventTriggered = true;
    }

    // ===== SOS =====
    if (digitalRead(SOS_BUTTON) == LOW) {
        alert("SOS Pressed");
        sendData(lat, lon, speed, accel, "sos");
        eventTriggered = true;
    }

    if (!eventTriggered) {
        sendData(lat, lon, speed, accel, "normal");
    }

    prevSpeed = speed;
    routeIndex = (routeIndex + 1) % ROUTE_SIZE;

    delay(5000);
}