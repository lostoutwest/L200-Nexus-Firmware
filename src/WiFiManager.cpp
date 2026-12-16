#include "../include/WiFiManager.h"
#include "../include/VehicleController.h"
#include "../include/VehicleState.h"
#include "../include/Logger.h"
#include "../include/Config.h"
#include <ArduinoJson.h>
#include <WebServer.h>
#include <WiFi.h>
#include "../include/SecurityManager.h"
#include "../include/CommandDispatcher.h"

WiFiManager WiFiInterface;

namespace {
const char* AP_SSID = WIFI_AP_NAME;

const IPAddress AP_IP(192, 168, 4, 1);
const IPAddress AP_GATEWAY(192, 168, 4, 1);
const IPAddress AP_SUBNET(255, 255, 255, 0);

WebServer server(80);

String statusJson() {
    return Vehicle.json();
}

void sendStatus() {
    server.send(200, "application/json", statusJson());
}

void sendHome() {
    String html = "<html><head><title>L200_Nexus_ACP</title></head><body>";
    html += "<h1>L200_Nexus_ACP</h1>";
    html += "<p>WiFi AP ready: " + String(AP_SSID) + "</p>";
    html += "<p>BLE Device: <strong>L200_Nexus_ACP</strong></p>";
    html += "<p>BLE Service: <strong>";
    html += SERVICE_UUID;
    html += "</strong></p>";
    html += "<p>API endpoints:</p>";
    html += "<ul>";
    html += "<li><code>GET /api/status</code></li>";
    html += "<li>POST /api/command requires a protocol v2 signed command envelope. See docs/SECURITY.md.</li>";
    html += "</ul>";
    html += "</body></html>";
    server.send(200, "text/html", html);
}

void handleApiCommand() {
    String command;
    if (!Security.verify(server.arg("plain"), command)) {
        server.send(401, "application/json", "{\"ok\":false,\"msg\":\"authentication failed\"}");
        return;
    }
    if (!dispatchCommand(command)) {
        server.send(409, "application/json", "{\"ok\":false,\"msg\":\"unsupported command or safety interlock\"}");
        return;
    }

    sendStatus();
}
}

void WiFiManager::begin() {
    if (!Security.ready()) return;
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);
    WiFi.softAP(
        WIFI_AP_NAME,
        Security.wifiPassword().c_str()
    );

    server.on("/", HTTP_GET, sendHome);
    server.on("/api/status", HTTP_GET, sendStatus);
    server.on("/api/command", HTTP_POST, handleApiCommand);
    server.onNotFound([]() {
        server.send(404, "text/plain", "Not found");
    });
    server.begin();

    Vehicle.state().wifiConnected = true;
    Log.info("WiFi AP ready: " + String(AP_SSID));
    Log.info("WiFi AP IP: " + WiFi.softAPIP().toString());
}

void WiFiManager::update() {
    server.handleClient();
}
