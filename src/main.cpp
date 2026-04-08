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
String serverUrl = "http://10.186.178.94:3000/data";

// ===== VARIABLES =====
float prevLat = 17.3850;
float prevLon = 78.4867;
float prevSpeed = 0;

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

// ===== GPS SIMULATION =====
void simulateGPS(float &lat, float &lon) {
    lat += random(-5, 6) * 0.0001;
    lon += random(-5, 6) * 0.0001;
}

// ===== SPEED CALC =====
float calculateSpeed(float lat1, float lon1, float lat2, float lon2) {
    float dlat = radians(lat2 - lat1);
    float dlon = radians(lon2 - lon1);

    float a = sin(dlat / 2) * sin(dlat / 2) +
              cos(radians(lat1)) * cos(radians(lat2)) *
                  sin(dlon / 2) * sin(dlon / 2);

    float c = 2 * atan2(sqrt(a), sqrt(1 - a));
    float d = 6371 * c;

    return d * 3600; // km/h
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

    float lat = prevLat;
    float lon = prevLon;

    simulateGPS(lat, lon);

    // ===== MPU6050 =====
    int16_t ax, ay, az;
    mpu.getAcceleration(&ax, &ay, &az);

    float accel = sqrt(ax * ax + ay * ay + az * az) / 16384.0;

    // ===== SPEED =====
    float speed = calculateSpeed(prevLat, prevLon, lat, lon);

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
    if (speed > 80) {
        alert("Overspeed");
        sendData(lat, lon, speed, accel, "overspeed");
    }

    if (abs(speed - prevSpeed) > 30) {
        alert("Sudden Speed Change");
        sendData(lat, lon, speed, accel, "sudden_change");
    }

    if (accel > 2.5) {
        alert("High Acceleration");
        sendData(lat, lon, speed, accel, "high_accel");
    }

    // ===== SOS =====
    if (digitalRead(SOS_BUTTON) == LOW) {
        alert("SOS Pressed");
        sendData(lat, lon, speed, accel, "sos");
    }

    prevSpeed = speed;

    delay(5000);
}