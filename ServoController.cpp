#include "ServoController.h"

void ServoController::begin(Preferences& p) {
  prefs = &p;

  int pinX = prefs->getInt("servoX_pin", 10);
  int pinY = prefs->getInt("servoY_pin", 9);

  servoX.attach(pinX);
  servoY.attach(pinY);

  offsetX_us = prefs->getInt("offsetX_us", 1500);
  offsetY_us = prefs->getInt("offsetY_us", 1500);
  deltaX_us  = prefs->getInt("deltaX_us", 100);
  deltaY_us  = prefs->getInt("deltaY_us", 100);

  stopServos();
}

void ServoController::stopServos() {
  servoX.writeMicroseconds(offsetX_us);
  servoY.writeMicroseconds(offsetY_us);
}

void ServoController::attachServer(WebServer& server) {
  server.on("/move", [this,&server]() { handleMove(server); });
  server.on("/stop", [this,&server]() { handleStop(server); });
  server.on("/setOffset", [this,&server]() { handleSetOffset(server); });
  server.on("/setDelta", [this,&server]() { handleSetDelta(server); });
  server.on("/status", [this,&server]() { handleStatus(server); });
}

void ServoController::handleMove(WebServer& server) {
  int servoId = server.arg("servo").toInt();
  String dir = server.arg("dir");

  if (servoId == 1) {
    if (dir == "left")  servoX.writeMicroseconds(offsetX_us - deltaX_us); // вращение влево
    if (dir == "right") servoX.writeMicroseconds(offsetX_us + deltaX_us); // вращение вправо
  } else if (servoId == 2) {
    if (dir == "up")    servoY.writeMicroseconds(offsetY_us - deltaY_us); // вверх
    if (dir == "down")  servoY.writeMicroseconds(offsetY_us + deltaY_us); // вниз
  }

  server.send(200, "text/plain", "Moving servo");
}

void ServoController::handleStop(WebServer& server) {
  int servoId = server.arg("servo").toInt();
  if (servoId == 1) servoX.writeMicroseconds(offsetX_us); // стоп
  else servoY.writeMicroseconds(offsetY_us);              // стоп
  server.send(200, "text/plain", "Stopped");
}


void ServoController::handleSetOffset(WebServer& server) {
  int servoId = server.arg("servo").toInt();
  int val = server.arg("value").toInt();

  if (servoId == 1) { offsetX_us = val; prefs->putInt("offsetX_us", val); servoX.writeMicroseconds(val); }
  else { offsetY_us = val; prefs->putInt("offsetY_us", val); servoY.writeMicroseconds(val); }

  server.send(200, "text/plain", "Offset updated");
}

void ServoController::handleSetDelta(WebServer& server) {
  int servoId = server.arg("servo").toInt();
  int val = server.arg("value").toInt();

  if (servoId == 1) { deltaX_us = val; prefs->putInt("deltaX_us", val); }
  else { deltaY_us = val; prefs->putInt("deltaY_us", val); }

  server.send(200, "text/plain", "Delta updated");
}

void ServoController::handleStatus(WebServer& server) {
  char buf[128];
  snprintf(buf, sizeof(buf),
           "{\"offsetX\":%d,\"offsetY\":%d,\"deltaX\":%d,\"deltaY\":%d}",
           offsetX_us, offsetY_us, deltaX_us, deltaY_us);
  server.send(200, "application/json", buf);
}
