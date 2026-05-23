#include <U8g2lib.h>
#include <WebServer.h>
#include "WiFiConfigManager.h"
#include "TextPrinter.h"
#include "ServoController.h"

// OLED
// OLED
U8G2_SSD1306_72X40_ER_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, 6, 5);
TextPrinter printer(u8g2);

// WiFi
WiFiConfigManager wifiManager("ESP32-Setup", "12345678");

// WebServer
WebServer server(80);

// Servo
ServoController servoCtrl;

// ==== Handlers for OLED ====
void handlePrint() {
  if (server.hasArg("msg")) {
    printer.printLine(server.arg("msg"));
    server.send(200, "text/plain", "Printed: " + server.arg("msg"));
  } else {
    server.send(400, "text/plain", "Missing ?msg=");
  }
}

void handleClear() {
  printer.clear();
  server.send(200, "text/plain", "Screen cleared");
}

void setup() {
  Serial.begin(115200);

  u8g2.begin();
  printer.clear();

  wifiManager.setPersistentPortal(false);
  wifiManager.begin();

  servoCtrl.begin(wifiManager.getPrefs());
  servoCtrl.attachServer(server);

  server.on("/print", handlePrint);
  server.on("/clear", handleClear);

  server.begin();
}

void loop() {
  wifiManager.loop();
  if (wifiManager.isConnected()) {
    server.handleClient();
  }
}
