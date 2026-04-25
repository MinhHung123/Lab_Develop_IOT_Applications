#include "task_coreIOT.h"
#include "global.h"

const char* mqtt_server = "app.coreiot.io";
const int mqtt_port = 1883;
Adafruit_NeoPixel strip(1, 45, NEO_GRB + NEO_KHZ800);

WiFiClient espClient;
PubSubClient Client(espClient);

void reconnect(){
    while (!Client.connected()) {
        Serial.println("Attempting MQTT connection...");
        String clientId = "ESP32S3-HungMinh-" + String(random(0xffff), HEX);

        if(Client.connect(clientId.c_str(), CORE_IOT_TOKEN.c_str(), NULL)) {
            Serial.print("Connected to server");
            Client.subscribe("v1/devices/me/rpc/request/+");
        } else {
            Serial.print("failed, rc=" + String(Client.state()) + " try again in 5 seconds");
            delay(5000);
        }
    }
}

void publishSensor(float temp, float humid) {
    const char* topic = "v1/devices/me/telemetry";

    JsonDocument doc;
    doc["temperature"] = temp;
    doc["humidity"] = humid;

    char buffer[256];
    serializeJson(doc, buffer);
    if(Client.publish(topic, buffer)) {
        Serial.println("Data published: " + String(buffer));
    } else {
        Serial.println("Failed to publish data");
    }
}

void callback(char* topic, byte* payload, unsigned int length) {
    char message[length + 1];
    memcpy(message, payload, length);
    message[length] = '\0';

    Serial.println("Message arrived [" + String(topic) + "]: " + String(message));

    JsonDocument doc;
    deserializeJson(doc, message);

    String method = doc["method"] | "";

    if(method == "setFan"){
        int params = doc["params"];
        int fan_val = max(0, min(100, params));
        int led_brightness = map(fan_val, 0, 100, 0, 255);
        strip.setPixelColor(0, strip.Color(led_brightness, led_brightness, 0));
        strip.show();
    }

}

void TaskCoreIOT(void *pvParameters) {
    strip.begin();
    strip.clear();
    strip.show(); // Initialize all pixels to 'off'
    
    while(1){
        if(xSemaphoreTake(xBinarySemaphoreInternet, portMAX_DELAY) == pdTRUE) {
            break;
        }
    }

    Client.setServer(mqtt_server, mqtt_port);
    Client.setCallback(callback);

    while(1){
        if(!Client.connected()) {
            reconnect();
        }

        // Wait for fresh sensor data before each publish.
        while (xSemaphoreTake(xBinarySemaphoreDHT20, pdMS_TO_TICKS(100)) != pdTRUE){};

        Client.loop();
        publishSensor(glob_temperature, glob_humidity);
    }
}