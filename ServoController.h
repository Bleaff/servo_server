#pragma once
#include <ESP32Servo.h>
#include <Preferences.h>
#include <WebServer.h>

class ServoController {
public:
  ServoController() {}
  void begin(Preferences& prefs);
  void attachServer(WebServer& server);

private:
  Servo servoX, servoY;
  Preferences* prefs;

  int offsetX_us;
  int offsetY_us;
  int deltaX_us;
  int deltaY_us;

  void stopServos();

  void handleMove(WebServer& server);
  void handleStop(WebServer& server);
  void handleSetOffset(WebServer& server);
  void handleSetDelta(WebServer& server);
  void handleStatus(WebServer& server);
};
