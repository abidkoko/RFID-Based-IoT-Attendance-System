#include "config.h"

void saveConfigCallback() {
  Serial.println("Should save config");
  shouldSaveConfig = true;
}

void ReadConfigFile() {
  Serial.println("mounting FS...");

  // LittleFS
  if (LittleFS.begin()) { 
    Serial.println("mounted file system");
    if (LittleFS.exists("/config.json")) {
      Serial.println("reading config file");
      File configFile = LittleFS.open("/config.json", "r");
      if (configFile) {
        Serial.println("opened config file");
        size_t size = configFile.size();
        std::unique_ptr<char[]> buf(new char[size]);
        configFile.readBytes(buf.get(), size);
        
        // --- ArduinoJson v6+) ---
        DynamicJsonDocument doc(1024);
        DeserializationError error = deserializeJson(doc, buf.get());

        if (error) {
          Serial.print(F("deserializeJson() failed: "));
          Serial.println(error.c_str());
          Serial.println("failed to load json config");
          return;
        }
        
        Serial.println("\nparsed json");
        JsonObject json = doc.as<JsonObject>();


        strcpy(mqtt_server, json["mqtt_server"]);
        String port = json["mqtt_port"];
        mqtt_port = port.toInt();
        strcpy(mqtt_user, json["mqtt_user"]);
        strcpy(mqtt_password, json["mqtt_password"]);
        strcpy(mqtt_keywords1, json["mqtt_keywords1"]);
        strcpy(mqtt_keywords2, json["mqtt_keywords2"]);
      }
    }
  } else {
    Serial.println("failed to mount FS");
  }
}

String IpAddress2String(const IPAddress& ipAddress) {
  return String(ipAddress[0]) + String(".") + String(ipAddress[1]) + String(".") + String(ipAddress[2]) + String(".") + String(ipAddress[3]);
}

void SaveConfigFile() {

  if (shouldSaveConfig) {
    Serial.println("saving config");
    
    // --- (ArduinoJson v6+) ---
    DynamicJsonDocument doc(1024);
    JsonObject json = doc.to<JsonObject>();

    json["mqtt_server"] = mqtt_server;
    json["mqtt_port"] = String(mqtt_port);
    json["mqtt_user"] = mqtt_user;
    json["mqtt_password"] = mqtt_password;
    json["mqtt_keywords1"] = mqtt_keywords1;
    json["mqtt_keywords2"] = mqtt_keywords2;
    
    File configFile = LittleFS.open("/config.json", "w");
    if (!configFile) {
      Serial.println("failed to open config file for writing");
    }

    serializeJson(doc, Serial); // Ganti dari json.printTo
    serializeJson(doc, configFile); // Ganti dari json.printTo
    
    configFile.close();
  }
}

void ResetSettings() {
  WiFiManager wifiManager;
  wifiManager.resetSettings();
  delay(2000);
  ESP.restart();
}
