#pragma once

#include <WiFiS3.h>

namespace WebServer{
constexpr uint8_t broadcast_client = 0xFF;

// Access Point credentials
extern char ssid[];
extern char pass[];

// Arduino access point IP
extern IPAddress ip;
extern IPAddress gateway;
extern IPAddress subnet;

extern WiFiServer server;

void setup();
void loop();

// End of namespace
}
