/*
  HLK-LD2410 Program for ESP8266 (NodeMCU / Wemos D1 Mini)
  
  Refactored to use SoftwareSerial because ESP8266 lacks a 
  second full Hardware UART.

  CONNECTION DIAGRAM (ESP8266 -> LD2410):
  D2 (GPIO 4)  -- TX (Sensor sends data here)
  D1 (GPIO 5)  -- RX (Sensor receives commands from here)
  GND          -- GND
  5V / VCC     -- VCC (Ensure power is stable, sensor needs ~200mA)
*/

#include <Arduino.h>
#include <SoftwareSerial.h>
#include "MyLD2410.h"

// --- User Configuration ---

// Enables the enhanced (engineering) mode of the sensor.
// Comment out to switch to basic mode.
#define ENHANCED_MODE

// Enables the printing of debug information (all received frames).
// Comment out to disable debugging.
// #define DEBUG_MODE

// Serial Monitor Speed (Communication between ESP8266 and PC)
#define SERIAL_BAUD_RATE 115200

// LD2410 Sensor Speed
// WARNING: Factory default is 256000. 
// SoftwareSerial on ESP8266 is UNSTABLE at 256000.
// Ideally, configure the sensor to 115200 or lower using the HLK tool first.
#define LD2410_BAUD_RATE 38400

// --- Pin Definitions for ESP8266 ---
// We use SoftwareSerial. 
// RX_PIN receives data FROM the sensor (Connect to Sensor TX)
// TX_PIN sends data TO the sensor (Connect to Sensor RX)
#if defined(ESP8266)
  #define RX_PIN 4 // GPIO 4
  #define TX_PIN 5 // GPIO 5
#else
  #error "This code is refactored specifically for ESP8266."
#endif

// Initialize SoftwareSerial
SoftwareSerial sensorSerial(RX_PIN, TX_PIN);

// Initialize Library
#ifdef DEBUG_MODE
  MyLD2410 sensor(sensorSerial, true);
#else
  MyLD2410 sensor(sensorSerial);
#endif

unsigned long nextPrint = 0;
const unsigned long printEvery = 1000; // print every second

// Helper to print raw values
void printValue(const byte &val) {
  Serial.print(' ');
  Serial.print(val);
}

// Main function to format and print sensor data
void printData() {
  Serial.print(sensor.statusString());

  if (sensor.presenceDetected()) {
    Serial.print(", distance: ");
    Serial.print(sensor.detectedDistance());
    Serial.print("cm");
  }
  Serial.println();

  if (sensor.movingTargetDetected()) {
    Serial.print(" MOVING    = ");
    Serial.print(sensor.movingTargetSignal());
    Serial.print("@");
    Serial.print(sensor.movingTargetDistance());
    Serial.print("cm ");
    
    if (sensor.inEnhancedMode()) {
      Serial.print("\n signals->[");
      sensor.getMovingSignals().forEach(printValue);
      Serial.print(" ] thresholds:[");
      sensor.getMovingThresholds().forEach(printValue);
      Serial.print(" ]");
    }
    Serial.println();
  }

  if (sensor.stationaryTargetDetected()) {
    Serial.print(" STATIONARY= ");
    Serial.print(sensor.stationaryTargetSignal());
    Serial.print("@");
    Serial.print(sensor.stationaryTargetDistance());
    Serial.print("cm ");
    
    if (sensor.inEnhancedMode()) {
      Serial.print("\n signals->[");
      sensor.getStationarySignals().forEach(printValue);
      Serial.print(" ] thresholds:[");
      sensor.getStationaryThresholds().forEach(printValue);
      Serial.print(" ]");
    }
    Serial.println();
  }

  if (sensor.inEnhancedMode() && (sensor.getFirmwareMajor() > 1)) { 
    Serial.print("Light level: ");
    Serial.println(sensor.getLightLevel());
    Serial.print("Output level: ");
    Serial.println((sensor.getOutLevel()) ? "HIGH" : "LOW");
  }
 
  Serial.println();
}

void setup() {
  // Start Serial Monitor
  Serial.begin(SERIAL_BAUD_RATE);
  delay(1000); // Give monitor time to open
  
  Serial.println();
  Serial.println(F("HLK-LD2410 ESP8266 Start..."));
  Serial.print(F("Sensor Pins: RX=")); Serial.print(RX_PIN);
  Serial.print(F(", TX=")); Serial.println(TX_PIN);

  // Start Sensor Serial
  sensorSerial.begin(LD2410_BAUD_RATE);
  delay(2000); // Allow sensor to stabilize

  if (!sensor.begin()) {
    Serial.println(F("Failed to communicate with the sensor."));
    Serial.println(F("Check wiring or BAUD RATE settings."));
    // Don't halt loop on ESP8266 w/ watchdog; just retry or loop
    while (true) {
        delay(100); 
        yield(); // Prevent Watchdog Trigger
    }
  }
  
  Serial.println(F("Sensor connected!"));

  // Configure Mode
  #ifdef ENHANCED_MODE
    sensor.enhancedMode();
  #else
    sensor.enhancedMode(false);
  #endif

  delay(nextPrint);
}

void loop() {
  // Important: sensor.check() must be called frequently to read the serial buffer
  if (sensor.check() == MyLD2410::Response::DATA) {
    if (millis() > nextPrint) {
      printData();
      nextPrint = millis() + printEvery;
    }
  }
  
  // yield() is automatically called at the end of loop() in ESP8266,
  // but calling it if you have heavy processing is good practice.
}