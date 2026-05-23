#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <vector>

struct SSIDInfo {
  String ssid;
  int rssi;
};

class WiFiConfigManager {
public:
  WiFiConfigManager(const char* apName = "ESP32-Setup", const char* apPass = "12345678");

  void begin();
  void loop();

  bool isConnected() const;
  Preferences& getPrefs();

  void setPersistentPortal(bool enable);
  bool isPersistentPortal() const;

private:
  void startConfigPortal();
  bool connectSavedWiFi();
  void setupServerRoutes();
  void scanNetworksOnce();

  String apName;
  String apPass;

  Preferences prefs;
  WebServer server{80};
  bool inAPMode = false;
  bool persistentPortal = false;

  std::vector<SSIDInfo> networks;
};
