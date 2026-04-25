#include "mainServer.h"

#include <Preferences.h>

namespace {
constexpr const char *kWiFiPrefsNamespace = "wifi_cfg";
constexpr const char *kWiFiPrefsSsidKey = "ssid";
constexpr const char *kWiFiPrefsPasswordKey = "password";
constexpr const char *kApSsid = "LAB_IOT_Config";

WebServer server(80);
Preferences wifiPrefs;
TaskHandle_t wifiPortalTaskHandle = nullptr;
bool wifiPortalRunning = false;

String buildPortalPage(const String &message) {
    String html = R"HTML(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>LAB IOT WiFi Config</title>
  <style>
    body { font-family: Arial, sans-serif; background: #f2f6ff; color: #102040; margin: 0; padding: 24px; }
    .card { max-width: 420px; margin: 40px auto; background: #fff; border-radius: 18px; padding: 24px; box-shadow: 0 18px 50px rgba(16,32,64,0.12); }
    h1 { margin: 0 0 8px; font-size: 24px; }
    p { line-height: 1.5; }
    label { display: block; margin: 14px 0 6px; font-weight: 700; }
    input { width: 100%; box-sizing: border-box; padding: 12px 14px; border: 1px solid #c7d2e8; border-radius: 12px; font-size: 16px; }
    button { width: 100%; margin-top: 18px; padding: 12px 16px; border: 0; border-radius: 12px; background: #1138a6; color: #fff; font-size: 16px; font-weight: 700; }
    .note { margin-top: 14px; font-size: 14px; color: #4c5a78; }
    .msg { padding: 12px 14px; border-radius: 12px; background: #eef4ff; margin: 14px 0; }
  </style>
</head>
<body>
  <div class="card">
    <h1>WiFi Configuration</h1>
    <p>Ket noi vao AP va nhap thong tin WiFi moi cho kit.</p>
)HTML";

    if (message.length() > 0) {
        html += "<div class=\"msg\">" + message + "</div>";
    }

    html += R"HTML(
    <form action="/save" method="post">
      <label for="ssid">WiFi SSID</label>
      <input id="ssid" name="ssid" type="text" required>
      <label for="password">WiFi Password</label>
      <input id="password" name="password" type="password" placeholder="De trong neu mang open">
      <button type="submit">Save and Connect</button>
    </form>
    <div class="note">AP IP mac dinh: 192.168.4.1</div>
  </div>
</body>
</html>
)HTML";

    return html;
}

bool connectToWiFiOnce(const String &ssid, const String &password, bool keepAccessPoint) {
    if (ssid.isEmpty()) {
        Serial.println("WiFi SSID is empty.");
        return false;
    }

    if (keepAccessPoint) {
        WiFi.mode(WIFI_AP_STA);
    } else {
        WiFi.mode(WIFI_STA);
    }

    WiFi.disconnect(false, false);
    delay(100);

    Serial.println("\n\nStarting WiFi connection...");
    Serial.print("Connecting to: ");
    Serial.println(ssid);

    if (password.length() == 0) {
        WiFi.begin(ssid.c_str());
    } else {
        WiFi.begin(ssid.c_str(), password.c_str());
    }

    const unsigned long timeoutMs = 10000;
    const unsigned long startTime = millis();

    while (WiFi.status() != WL_CONNECTED && (millis() - startTime) < timeoutMs) {
        delay(250);
        Serial.print(".");
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("WiFi connected successfully!");
        Serial.print("IP address: ");
        Serial.println(WiFi.localIP());
        Serial.print("Signal strength (RSSI): ");
        Serial.println(WiFi.RSSI());
        if (xBinarySemaphoreInternet != NULL) {
            xSemaphoreGive(xBinarySemaphoreInternet);
        }
        return true;
    }

    Serial.println("Failed to connect to WiFi!");
    Serial.print("WiFi Status: ");
    Serial.println(WiFi.status());
    return false;
}

void stopPortalMode() {
    wifiPortalRunning = false;
    server.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
}

void handlePortalRoot() {
    server.send(200, "text/html; charset=utf-8", buildPortalPage("Nhap SSID va password de kit thu ket noi mot lan."));
}

void handlePortalSave() {
    const String ssid = server.arg("ssid");
    const String password = server.arg("password");

    wifi_ssid = ssid;
    wifi_password = password;

    wifiPrefs.begin(kWiFiPrefsNamespace, false);
    wifiPrefs.putString(kWiFiPrefsSsidKey, ssid);
    wifiPrefs.putString(kWiFiPrefsPasswordKey, password);
    wifiPrefs.end();

    if (connectToWiFiOnce(ssid, password, true)) {
        server.send(200, "text/html; charset=utf-8", buildPortalPage("Ket noi thanh cong. Kit dang chuyen sang STAMode..."));
        delay(1200);
        stopPortalMode();
        return;
    }

    server.send(200, "text/html; charset=utf-8", buildPortalPage("Ket noi that bai. Vui long kiem tra lai SSID/password va thu lai."));
}

void portalTask(void *pvParameters) {
    while (wifiPortalRunning) {
        server.handleClient();
        vTaskDelay(pdMS_TO_TICKS(10));
    }

    wifiPortalTaskHandle = nullptr;
    vTaskDelete(nullptr);
}

void startAccessPointMode() {
    if (wifiPortalRunning) {
        return;
    }

    WiFi.mode(WIFI_AP);
    WiFi.disconnect(true, true);
    delay(100);

    if (!WiFi.softAP(kApSsid)) {
        Serial.println("Failed to start Access Point mode!");
        return;
    }

    Serial.println("\nAccess Point mode started.");
    Serial.print("AP SSID: ");
    Serial.println(kApSsid);
    Serial.print("AP IP address: ");
    Serial.println(WiFi.softAPIP());

    server.on("/", HTTP_GET, handlePortalRoot);
    server.on("/save", HTTP_POST, handlePortalSave);
    server.begin();

    wifiPortalRunning = true;
    xTaskCreate(portalTask, "WiFiPortal", 4096, nullptr, 1, &wifiPortalTaskHandle);
}
} // namespace

void setupSTAMode() {
    wifiPrefs.begin(kWiFiPrefsNamespace, true);
    const String storedSsid = wifiPrefs.getString(kWiFiPrefsSsidKey, wifi_ssid);
    const String storedPassword = wifiPrefs.getString(kWiFiPrefsPasswordKey, wifi_password);
    wifiPrefs.end();

    wifi_ssid = storedSsid;
    wifi_password = storedPassword;

    if (connectToWiFiOnce(storedSsid, storedPassword, false)) {
        return;
    }

    startAccessPointMode();
}