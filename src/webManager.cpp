#include <WiFiS3.h>
#include <WebSocketsServer.h>
#include "webManager.hpp"
#include "index.hpp"
#include "settings.hpp"
#include <rideManager.hpp>
#include "testing.hpp"


void onWebSocketEvent(
    uint8_t clientNumber,
    WStype_t type,
    uint8_t* payload,
    size_t length
);

namespace WebServer {
char ssid[] = "Anteater Ride Engineering";
char pass[] = "c8z3sgus2tc";

IPAddress ip(192, 168, 4, 1);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

WiFiServer server(80);
WebSocketsServer webSocketServer(81);

bool sendWebSocketMessage(const char* message, uint8_t clientNumber) {
    if (clientNumber == BROADCAST_CLIENT) {
        return webSocketServer.broadcastTXT(message);
    }

    return webSocketServer.sendTXT(clientNumber, message);
}
}

void WebServer::setup(){
    // Configure access point IP
    WiFi.config(ip);

    // Start WiFi access point
    int status = WiFi.beginAP(ssid, pass);

    if (status != WL_AP_LISTENING) {
        Serial.println("AP startup failed!");
        while (true);
    }

    delay(2000);

    // Display network information
    Serial.println("Access Point Started!");

    Serial.print("Network: ");
    Serial.println(ssid);

    Serial.print("Password: ");
    Serial.println(pass);

    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    // Start the HTTP server for the dashboard and the WebSocket server for control.
    server.begin();
    webSocketServer.begin();
    webSocketServer.onEvent(onWebSocketEvent);
}


void sendResponse(
    WiFiClient& client,
    const char* contentType,
    const char* body,
    int statusCode = 200,
    const char* statusText = "OK"
) {
    size_t len = strlen(body);

    client.print("HTTP/1.1 ");
    client.print(statusCode);
    client.print(" ");
    client.println(statusText);

    client.print("Content-Type: ");
    client.println(contentType);

    client.print("Content-Length: ");
    client.println(len);

    client.println("Connection: close");
    client.println();

    client.write((const uint8_t*)body, len);
}

void WebServer::send_variable_state(const char* variable_name, const char* state, uint8_t clientNumber) {
    char json[128];
    snprintf_P(
        json,
        sizeof(json),
        PSTR("{\"type\":\"status\",\"variable\":\"%s\",\"state\":\"%s\"}"),
        variable_name,
        state
    );

    sendWebSocketMessage(json, clientNumber);
}

void WebServer::send_variable_state(const char* variable_name, bool state, uint8_t clientNumber) {
    char json[64];
    snprintf_P(
        json,
        sizeof(json),
        PSTR("{\"type\":\"status\",\"variable\":\"%s\",\"state\":%s}"),
        variable_name,
        state ? "true" : "false"
    );
    sendWebSocketMessage(json, clientNumber);
}

void WebServer::send_variable_state(const char* variable_name, int state, uint8_t clientNumber) {
    char json[64];
    snprintf_P(
        json,
        sizeof(json),
        PSTR("{\"type\":\"status\",\"variable\":\"%s\",\"state\":%d}"),
        variable_name,
        state
    );
    sendWebSocketMessage(json, clientNumber);
}

void WebServer::send_ride_mode(RideMode mode, uint8_t clientNumber) {
    char json[64];
    snprintf_P(
        json,
        sizeof(json),
        PSTR("{\"type\":\"ride_mode\",\"mode\":\"%s\"}"),
        toString(mode)
    );
    sendWebSocketMessage(json, clientNumber);
}

void WebServer::send_fault(const char* message, uint8_t clientNumber) {
    char json[128];
    snprintf_P(
        json,
        sizeof(json),
        PSTR("{\"type\":\"fault\",\"message\":\"%s\"}"),
        message
    );
    sendWebSocketMessage(json, clientNumber);
}

void WebServer::sendRideStates(uint8_t clientNumber) {
    send_ride_mode(RideManager::rideMode, clientNumber);
    send_variable_state(
        to_string(WebVariable::LIFT_STATE),
        toString(RideManager::liftState),
        clientNumber
    );
    send_variable_state(
        to_string(WebVariable::STATION_STATE),
        toString(RideManager::stationState),
        clientNumber
    );
    send_variable_state(
        to_string(WebVariable::TRACK_STATE),
        toString(RideManager::trackState),
        clientNumber
    );
}

void WebServer::sendTestEvents(uint8_t clientNumber) {
    String json;
    json.reserve(1024);
    json = F("{\"type\":\"test_events\",\"events\":[");

    char label[48];
    char prompt[96];

    for (size_t i = 0; i < TestHandler::getEventCount(); ++i) {
        const TestEvent& event = TestHandler::getEvent(i);
        strncpy_P(label, event.label, sizeof(label) - 1);
        label[sizeof(label) - 1] = '\0';
        strncpy_P(prompt, event.user_prompt, sizeof(prompt) - 1);
        prompt[sizeof(prompt) - 1] = '\0';

        if (i > 0) {
            json += ',';
        }

        json += F("{\"index\":");
        json += i;
        json += F(",\"label\":\"");
        json += label;
        json += F("\",\"prompt\":\"");
        json += prompt;
        json += F("\",\"hasStarted\":");
        json += event.has_started ? F("true") : F("false");
        json += F(",\"hasCompleted\":");
        json += event.has_completed ? F("true") : F("false");
        json += F(",\"isConfirmed\":");
        json += event.is_confirmed ? F("true") : F("false");
        json += F(",\"didFail\":");
        json += event.did_fail ? F("true") : F("false");
        json += '}';
    }

    json += F("]}");
    sendWebSocketMessage(json.c_str(), clientNumber);
}

void WebServer::sendTestConfirmation(const char* prompt, uint8_t clientNumber) {
    const auto temp = PSTR("{\"type\":\"test_confirmation\",\"prompt\":\"%s\"}");
    char json[sizeof(prompt) + sizeof(temp)];
    snprintf_P(
        json,
        sizeof(json),
        temp,
        prompt
    );
    sendWebSocketMessage(json, clientNumber);
}

void onWebSocketEvent(
    uint8_t clientNumber,
    WStype_t type,
    uint8_t* payload,
    size_t length
) {
    if (type == WStype_CONNECTED) {
        WebServer::sendRideStates(clientNumber);
        WebServer::sendTestEvents(clientNumber);
        return;
    }

    if (type != WStype_TEXT) {
        return;
    }

    String message;
    message.reserve(length);
    for (size_t i = 0; i < length; ++i) {
        message += static_cast<char>(payload[i]);
    }

    if (message.indexOf("\"action\":\"request_start\"") >= 0) {
        RideManager::requestStart();
        return;
    }

    if (message.indexOf("\"action\":\"start_test_event\"") >= 0) {
        int indexPosition = message.indexOf("\"index\":");
        if (indexPosition >= 0) {
            String indexText = message.substring(indexPosition + 8);
            size_t index = static_cast<size_t>(indexText.toInt());
            if (TestHandler::startEvent(index)) {
                WebServer::sendTestEvents();
                return;
            }
        }
    }

    if (message.indexOf("\"action\":\"confirm_test_event\"") >= 0) {
        if (TestHandler::confirmCurrentEvent(message.indexOf("\"confirmed\":true") >= 0)) {
            WebServer::sendTestEvents();
            return;
        }
    }

    WebServer::sendWebSocketMessage(
        "{\"type\":\"error\",\"message\":\"Invalid command\"}",
        clientNumber
    );
}

bool handle_http_request(WiFiClient client, String& method, String& path){
    if (path == "/" && method == "GET") {
        // send the webpage
        client.println(F("HTTP/1.1 200 OK"));
        client.println(F("Content-Type: text/html; charset=UTF-8"));
        client.println(F("Connection: close"));
        client.println();

        client.write((const uint8_t*)DASHBOARD_HTML, strlen(DASHBOARD_HTML));

        return true;
    }
    
    return false;
}

void WebServer::loop(){
    // websockets handles messages through callbacks. It only needs to loop
    webSocketServer.loop();

    char prompt[255];
    if (TestHandler::takeCompletionPrompt(prompt, sizeof(prompt))) {
        sendTestConfirmation(prompt);
    }

    // Handle regular HTTP requests
    WiFiClient client = server.available();

    if(!client){
        return;
    }

    String method = "";
    String path = "";

    // Read request line
    String requestLine = client.readStringUntil('\n');
    requestLine.trim();

    Serial.print("Request: ");
    Serial.println(requestLine);

    // Parse method and path
    int firstSpace = requestLine.indexOf(' ');
    int secondSpace = requestLine.indexOf(' ', firstSpace + 1);

    if (firstSpace > 0 && secondSpace > firstSpace) {
        method = requestLine.substring(0, firstSpace);
        path = requestLine.substring(firstSpace + 1, secondSpace);
    }

    Serial.print("Method: ");
    Serial.println(method);

    Serial.print("Path: ");
    Serial.println(path);

    // Read and discard remaining HTTP headers
    while (client.connected()) {
        String header = client.readStringUntil('\n');

        if (header == "\r" || header.length() == 0) {
            break;
        }
    }

    // ======================================
    // Route handling
    // ======================================

    if(!handle_http_request(client, method, path)){

        client.println("HTTP/1.1 404 Not Found");
        client.println("Content-Type: text/plain");
        client.println("Connection: close");
        client.println();

        client.println("Request received, but not implemented.");
    }

    client.flush();
    client.stop();
}
