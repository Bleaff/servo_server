#include "WiFiConfigManager.h"

WiFiConfigManager::WiFiConfigManager(const char* apName, const char* apPass) 
  : apName(apName), apPass(apPass) {}

void WiFiConfigManager::begin() {
  prefs.begin("config", false);

  persistentPortal = prefs.getBool("persist", false);

  scanNetworksOnce();

  if (!connectSavedWiFi()) {
    startConfigPortal();
  } else {
    Serial.print("Connected to WiFi! IP: ");
    Serial.println(WiFi.localIP());
    if (!persistentPortal) {
      WiFi.softAPdisconnect(true);
    } else {
      startConfigPortal();
    }
  }
}

void WiFiConfigManager::loop() {
  if (inAPMode) server.handleClient();
}

Preferences& WiFiConfigManager::getPrefs() {
  return prefs;
}

void WiFiConfigManager::scanNetworksOnce() {
  Serial.println("Scanning WiFi networks...");
  int n = WiFi.scanNetworks();
  networks.clear();
  for (int i = 0; i < n; i++) {
    SSIDInfo info{WiFi.SSID(i), WiFi.RSSI(i)};
    networks.push_back(info);
  }
}

bool WiFiConfigManager::connectSavedWiFi() {
  String ssid = prefs.getString("ssid", "");
  String pass = prefs.getString("pass", "");

  if (ssid == "") return false;

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  return WiFi.status() == WL_CONNECTED;
}

void WiFiConfigManager::startConfigPortal() {
  Serial.println("Starting Config Portal...");
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apName.c_str(), apPass.c_str());
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());

  setupServerRoutes();
  server.begin();
  inAPMode = true;
}

void WiFiConfigManager::setupServerRoutes() {
  server.on("/", HTTP_GET, [this]() {
    String page = "<html><body><h2>ESP32 Setup</h2>";
    page += "<form action='/save' method='POST'>";

    page += "SSID: <select name='ssid'>";
    for (auto& net : networks) {
      page += "<option value='" + net.ssid + "'>" + net.ssid + " (" + String(net.rssi) + "dBm)</option>";
    }
    page += "</select><br>";

    page += "Password: <input name='pass' type='password'><br>";
    page += "Servo X Pin: <input name='servoX_pin' value='" + String(prefs.getInt("servoX_pin", 10)) + "'><br>";
    page += "Servo Y Pin: <input name='servoY_pin' value='" + String(prefs.getInt("servoY_pin", 9)) + "'><br>";


    
    page += "<label><input type='checkbox' name='persist' value='1'";
    if (persistentPortal) page += " checked";
    page += "> Keep portal alive</label><br>";

    page += "<input type='submit' value='Save'></form>";
    page += "</body></html>";




    server.send(200, "text/html", page);
  });

  server.on("/save", HTTP_POST, [this]() {
    prefs.putString("ssid", server.arg("ssid"));
    prefs.putString("pass", server.arg("pass"));
    prefs.putInt("servoX_pin", server.arg("servoX_pin").toInt());
    prefs.putInt("servoY_pin", server.arg("servoY_pin").toInt());

    persistentPortal = server.hasArg("persist");
    prefs.putBool("persist", persistentPortal);

    server.send(200, "text/plain", "Saved! Rebooting...");
    delay(1000);
    ESP.restart();
  });
}

void WiFiConfigManager::setPersistentPortal(bool enable) { persistentPortal = enable; }
bool WiFiConfigManager::isPersistentPortal() const { return persistentPortal; }

bool WiFiConfigManager::isConnected() const {
  return WiFi.status() == WL_CONNECTED;
}
