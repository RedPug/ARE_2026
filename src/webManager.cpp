#include <WiFiS3.h>
#include <WebSocketsServer.h>
#include "webManager.hpp"
#include "index.hpp"
#include "settings.hpp"
#include <rideManager.hpp>
#include "faultManager.hpp"
#include "testing.hpp"


void onWebSocketEvent(
    uint8_t client_number,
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
WebSocketsServer web_socket_server(81);

bool sendWebSocketMessage(const char* message, uint8_t client_number) {
    if (client_number == broadcast_client) {
        return web_socket_server.broadcastTXT(message);
    }

    return web_socket_server.sendTXT(client_number, message);
}

struct RideStateSnapshot {
    RideMode ride_mode;
    LiftState lift_state;
    StationState station_state;
    TrackState track_state;
    bool auto_cycling;
    FaultReason fault_reason;
};

RideStateSnapshot last_broadcast_ride_state{};
bool has_broadcast_ride_state = false;
uint32_t last_broadcast_test_event_version = 0;
bool has_broadcast_test_event_state = false;

RideStateSnapshot getRideStateSnapshot() {
    return {
        RideManager::getRideMode(),
        RideManager::getLiftState(),
        RideManager::getStationState(),
        RideManager::getTrackState(),
        RideManager::getAutoCycling(),
        FaultManager::getCurrentFault().getReason()
    };
}

bool rideStateChanged(const RideStateSnapshot& current) {
    return !has_broadcast_ride_state ||
        current.ride_mode != last_broadcast_ride_state.ride_mode ||
        current.lift_state != last_broadcast_ride_state.lift_state ||
        current.station_state != last_broadcast_ride_state.station_state ||
        current.track_state != last_broadcast_ride_state.track_state ||
        current.auto_cycling != last_broadcast_ride_state.auto_cycling ||
        current.fault_reason != last_broadcast_ride_state.fault_reason;
}

void sendRideStateSnapshot(uint8_t client_number);
void sendTestEvents(uint8_t client_number = broadcast_client);
void sendTestConfirmation(const char* prompt, uint8_t client_number = broadcast_client);

void broadcastTestEventChanges() {
    const uint32_t current_version = TestHandler::getEventStateVersion();
    if (has_broadcast_test_event_state &&
        current_version == last_broadcast_test_event_version) {
        return;
    }

    sendTestEvents(broadcast_client);
}

void broadcastRideStateChanges() {
    const RideStateSnapshot current = getRideStateSnapshot();
    if (!rideStateChanged(current)) {
        return;
    }

    sendRideStateSnapshot(broadcast_client);
    last_broadcast_ride_state = current;
    has_broadcast_ride_state = true;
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
    web_socket_server.begin();
    web_socket_server.onEvent(onWebSocketEvent);
}


void sendResponse(
    WiFiClient& client,
    const char* content_type,
    const char* body,
    int status_code = 200,
    const char* status_text = "OK"
) {
    size_t len = strlen(body);

    client.print("HTTP/1.1 ");
    client.print(status_code);
    client.print(" ");
    client.println(status_text);

    client.print("Content-Type: ");
    client.println(content_type);

    client.print("Content-Length: ");
    client.println(len);

    client.println("Connection: close");
    client.println();

    client.write((const uint8_t*)body, len);
}

void WebServer::sendRideStateSnapshot(uint8_t client_number) {
    const RideStateSnapshot state = getRideStateSnapshot();
    char json[192];
    snprintf_P(
        json,
        sizeof(json),
        PSTR("{\"type\":\"state_update\",\"ride_mode\":\"%s\",\"auto_cycling\":%s,\"lift_state\":\"%s\",\"station_state\":\"%s\",\"track_state\":\"%s\",\"fault\":\"%s\"}"),
        toString(state.ride_mode),
        state.auto_cycling ? "true" : "false",
        toString(state.lift_state),
        toString(state.station_state),
        toString(state.track_state),
        toString(state.fault_reason)
    );
    sendWebSocketMessage(json, client_number);
}

void WebServer::sendTestEvents(uint8_t client_number) {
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
    sendWebSocketMessage(json.c_str(), client_number);
    if (client_number == broadcast_client) {
        last_broadcast_test_event_version = TestHandler::getEventStateVersion();
        has_broadcast_test_event_state = true;
    }
}

void WebServer::sendTestConfirmation(const char* prompt, uint8_t client_number) {
    const auto temp = PSTR("{\"type\":\"test_confirmation\",\"prompt\":\"%s\"}");
    char json[sizeof(prompt) + sizeof(temp)];
    snprintf_P(
        json,
        sizeof(json),
        temp,
        prompt
    );
    sendWebSocketMessage(json, client_number);
}

void onWebSocketEvent(
    uint8_t client_number,
    WStype_t type,
    uint8_t* payload,
    size_t length
) {
    if (type == WStype_CONNECTED) {
        WebServer::sendRideStateSnapshot(client_number);
        WebServer::sendTestEvents(client_number);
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

    if (message.indexOf("\"action\":\"toggle_auto\"") >= 0) {
        if (RideManager::toggleAutoCycling()) {
            return;
        }
    }

    if (message.indexOf("\"action\":\"start_test_event\"") >= 0) {
        int index_position = message.indexOf("\"index\":");
        if (index_position >= 0) {
            String index_text = message.substring(index_position + 8);
            size_t index = static_cast<size_t>(index_text.toInt());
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
        client_number
    );
}

bool handleHttpRequest(WiFiClient client, String& method, String& path){
    if (path == "/" && method == "GET") {
        // send the webpage
        client.println(F("HTTP/1.1 200 OK"));
        client.println(F("Content-Type: text/html; charset=UTF-8"));
        client.println(F("Connection: close"));
        client.println();

        client.write((const uint8_t*)dashboard_html, strlen(dashboard_html));

        return true;
    }
    
    return false;
}

void WebServer::loop(){
    // websockets handles messages through callbacks. It only needs to loop
    web_socket_server.loop();
    broadcastRideStateChanges();
    broadcastTestEventChanges();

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
    String request_line = client.readStringUntil('\n');
    request_line.trim();

    Serial.print("Request: ");
    Serial.println(request_line);

    // Parse method and path
    int first_space = request_line.indexOf(' ');
    int second_space = request_line.indexOf(' ', first_space + 1);

    if (first_space > 0 && second_space > first_space) {
        method = request_line.substring(0, first_space);
        path = request_line.substring(first_space + 1, second_space);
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

    if(!handleHttpRequest(client, method, path)){

        client.println("HTTP/1.1 404 Not Found");
        client.println("Content-Type: text/plain");
        client.println("Connection: close");
        client.println();

        client.println("Request received, but not implemented.");
    }

    client.flush();
    client.stop();
}
