#include "../build_profile.h"
#if defined(AGRIDRY_FULL_FEATURES) && AGRIDRY_FULL_FEATURES
#include <Arduino.h>
#include "config.h"
#include "device.h"
#include "hardware.h"
#include "dashboard.h"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#if AGRIDRY_FULL_NETWORK
#if defined(ARDUINO_ARCH_ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
extern "C" {
#include <user_interface.h>
}
#else
#include <WiFi.h>
#include <WebServer.h>
#include <esp_system.h>
#endif
#endif

namespace agridry {
namespace full {
namespace {
#if AGRIDRY_FULL_NETWORK
#if defined(ARDUINO_ARCH_ESP8266)
ESP8266WebServer server(80);
std::uint32_t randomWord() {
    return os_random();
}
#else
WebServer server(80);
std::uint32_t randomWord() {
    return esp_random();
}
#endif
char token[33] = {}, apPassword[17] = {}, apName[24] = {};
bool accessPoint = false, stationRequested = false, ntpStarted = false;
std::uint32_t networkStarted = 0, lastRetry = 0;

void commonHeaders() {
    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader("X-Content-Type-Options", "nosniff");
    server.sendHeader("Referrer-Policy", "no-referrer");
}
void error(int code, const char *message) {
    commonHeaders();
    String body = F("{\"accepted\":false,\"message\":\"");
    body += message;
    body += "\"}";
    server.send(code, "application/json", body);
}
bool authorised() {
    if (server.method() != HTTP_POST) {
        server.sendHeader("Allow", "POST");
        error(405, "Use POST for control actions.");
        return false;
    }
    const String supplied = server.header("X-AgriDry-Token");
    unsigned difference = supplied.length() ^ 32U;
    for (unsigned i = 0; i < 32; ++i)
        difference |= static_cast<unsigned char>(token[i]) ^
                      static_cast<unsigned char>(i < supplied.length() ? supplied[i] : 0);
    if (difference) {
        error(403,
              "A valid boot-session control token is required. Read the local serial console.");
        return false;
    }
    const String origin = server.header("Origin");
    if (origin.length() && origin != String("http://") + server.header("Host")) {
        error(403, "Cross-origin control is not allowed.");
        return false;
    }
    if (!server.header("Content-Type").startsWith("application/x-www-form-urlencoded")) {
        error(415, "Use form-encoded control parameters.");
        return false;
    }
    if (server.args() > 4) {
        error(413, "Too many parameters.");
        return false;
    }
    for (unsigned i = 0; i < server.args(); ++i)
        if (server.arg(i).length() > 48 || server.argName(i).length() > 16) {
            error(413, "Parameter too long.");
            return false;
        }
    return true;
}
void startAccessPoint() {
    if (accessPoint)
        return;
    WiFi.mode(WIFI_AP_STA);
    if (!WiFi.softAP(apName, apPassword)) {
        Serial.println(F("AgriDry: access point start failed."));
        return;
    }
    accessPoint = true;
    Serial.print(F("PRIVATE AP: "));
    Serial.println(apName);
    Serial.print(F("PRIVATE AP PASSWORD (local console only): "));
    Serial.println(apPassword);
    Serial.print(F("Dashboard: http://"));
    Serial.println(WiFi.softAPIP());
}
void statusRoute() {
    application.serviceSafety();
    static char json[2400];
    commonHeaders();
    if (!formatStatus(json, sizeof(json), application.session, application.context())) {
        error(500, "Status buffer exhausted.");
        return;
    }
    server.send(200, "application/json", json);
}
void historyRoute() {
    commonHeaders();
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "application/json", "");
    server.sendContent("{\"records\":[");
    bool first = true;
    const auto count = application.journal.count();
    for (unsigned i = 0; i < count; ++i) {
        LogRecord r;
        char row[240];
        if (application.journal.get(i, r) && formatLogJson(row, sizeof(row), r)) {
            if (!first)
                server.sendContent(",");
            server.sendContent(row);
            first = false;
        }
        if (i % 8 == 0) {
            application.serviceSafety();
            yield();
        }
    }
    server.sendContent(application.journal.damagedRecords() ? "],\"damaged_records\":true}"
                                                            : "],\"damaged_records\":false}");
    server.sendContent("");
}
void csvRoute() {
    commonHeaders();
    server.sendHeader("Content-Disposition", "attachment; filename=agridry-session.csv");
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/csv", "");
    server.sendContent(csvHeader());
    const auto count = application.journal.count();
    for (unsigned i = 0; i < count; ++i) {
        LogRecord r;
        char row[280];
        if (application.journal.get(i, r) && formatLogCsv(row, sizeof(row), r, application.session))
            server.sendContent(row);
        if (i % 8 == 0) {
            application.serviceSafety();
            yield();
        }
    }
    server.sendContent("");
}
void actionRoute() {
    if (!authorised())
        return;
    Command command;
    if (!server.hasArg("action") || !actionFromName(server.arg("action").c_str(), command.action)) {
        error(400, "Unknown action.");
        return;
    }
    const unsigned required =
        command.action == Action::Configure
            ? 3
            : (command.action == Action::Continue || command.action == Action::Temperature ||
                       command.action == Action::Calibrate
                   ? 1
                   : 0);
    const char *names[] = {"a", "b", "c"};
    float *arguments[] = {&command.first, &command.second, &command.third};
    if (server.args() != required + 1) {
        error(400, "Unexpected or missing parameters.");
        return;
    }
    for (unsigned i = 0; i < required; ++i)
        if (!server.hasArg(names[i]) ||
            !parseFiniteNumber(server.arg(names[i]).c_str(), *arguments[i])) {
            error(400, "A finite numeric parameter is required.");
            return;
        }
    const CommandResult result = application.dispatch(command);
    commonHeaders();
    String body = result.accepted ? F("{\"accepted\":true,\"message\":\"")
                                  : F("{\"accepted\":false,\"message\":\"");
    body += result.message;
    body += "\"}";
    server.send(result.accepted ? 200 : 409, "application/json", body);
}
void clockRoute() {
    if (!authorised())
        return;
    if (server.args() != 1 || !server.hasArg("utc")) {
        error(400, "One UTC epoch parameter is required.");
        return;
    }
    const String value = server.arg("utc");
    char *end = nullptr;
    errno = 0;
    const auto timestamp = std::strtoul(value.c_str(), &end, 10);
    if (!value.length() || *end || errno || value[0] == '-' || timestamp > 0xffffffffUL ||
        !setClockUtc(static_cast<std::uint32_t>(timestamp))) {
        error(400, "UTC epoch must be between 2024 and 2099.");
        return;
    }
    commonHeaders();
    server.send(200, "application/json", "{\"accepted\":true,\"message\":\"UTC clock updated.\"}");
}
#endif
} // namespace

void networkBegin() {
#if AGRIDRY_FULL_NETWORK
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    // Enable radio entropy before generating fresh credentials.
    for (unsigned i = 0; i < 4; ++i)
        std::snprintf(token + i * 8, 9, "%08lx", static_cast<unsigned long>(randomWord()));
    for (unsigned i = 0; i < 2; ++i)
        std::snprintf(apPassword + i * 8, 9, "%08lx", static_cast<unsigned long>(randomWord()));
    std::snprintf(apName, sizeof(apName), "AgriDry-%06lx",
                  static_cast<unsigned long>(randomWord() & 0xffffff));
    Serial.print(F("CONTROL TOKEN (local console only, changes each boot): "));
    Serial.println(token);
    stationRequested = std::strlen(AGRIDRY_WIFI_SSID) > 0;
    if (stationRequested)
        WiFi.begin(AGRIDRY_WIFI_SSID, AGRIDRY_WIFI_PASSWORD);
    else
        startAccessPoint();
    networkStarted = millis();
#if defined(ARDUINO_ARCH_ESP8266)
    // ESP8266 also has a variadic overload: array + int selects the wrong one.
    server.collectHeaders("X-AgriDry-Token", "Origin", "Host", "Content-Type");
#else
    const char *headers[] = {"X-AgriDry-Token", "Origin", "Host", "Content-Type"};
    server.collectHeaders(headers, static_cast<std::size_t>(4));
#endif
    server.on("/", HTTP_GET, []() {
        commonHeaders();
        server.send_P(200, "text/html", dashboardHtml);
    });
    server.on("/api/status", HTTP_GET, statusRoute);
    server.on("/api/history", HTTP_GET, historyRoute);
    server.on("/api/log.csv", HTTP_GET, csvRoute);
    server.on("/api/action", HTTP_ANY, actionRoute);
    server.on("/api/time", HTTP_ANY, clockRoute);
    server.onNotFound([]() { error(404, "Route not found."); });
    server.begin();
#endif
}
void networkPoll() {
#if AGRIDRY_FULL_NETWORK
    const auto now = millis();
    if (stationRequested && WiFi.status() != WL_CONNECTED) {
        if (static_cast<std::uint32_t>(now - lastRetry) >= 30000) {
            lastRetry = now;
            WiFi.reconnect();
        }
        if (static_cast<std::uint32_t>(now - networkStarted) >= 30000)
            startAccessPoint();
    }
    if (WiFi.status() == WL_CONNECTED && !ntpStarted) {
        configTime(0, 0, "pool.ntp.org", "time.google.com");
        ntpStarted = true;
        Serial.print(F("Station dashboard: http://"));
        Serial.println(WiFi.localIP());
    }
    server.handleClient();
#endif
}
bool networkConnected() {
#if AGRIDRY_FULL_NETWORK
    return WiFi.status() == WL_CONNECTED;
#else
    return false;
#endif
}
void networkContext(StatusContext &c) {
#if AGRIDRY_FULL_NETWORK
    c.network = accessPoint ? StatusContext::Network::AccessPoint : StatusContext::Network::Station;
#else
    c.network = StatusContext::Network::Disabled;
#endif
}
void networkAddress(char *out, std::size_t size) {
#if AGRIDRY_FULL_NETWORK
    const String ip = accessPoint ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    std::snprintf(out, size, "%s", ip.c_str());
#else
    std::snprintf(out, size, "network off");
#endif
}
} // namespace full
} // namespace agridry
#endif
