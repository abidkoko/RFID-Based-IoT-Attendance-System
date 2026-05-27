#include <LittleFS.h>
#include <Ticker.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFiManager.h>
#include <ArduinoJson.h>
#include "MFRC522.h"
#include <PubSubClient.h>
#include "config.h"

void setup() {
  pinMode(BUILTIN_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(LED1, OUTPUT);
  digitalWrite(BUZZER, LOW);
  Serial.begin(115200);
  Serial.println(F("Booting...."));
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
  delay(100);
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println(F("Ready!"));
  Serial.println(F("======================================================"));
  Serial.println(F("Scan for Card and print UID:"));
}

void setup_wifi() {
  WiFiManagerParameter custom_mqtt_server("server", "mqtt server", mqtt_server, 40);
  String(mqtt_port).toCharArray(smqtt_port, 5);
  WiFiManagerParameter custom_mqtt_port("port", "mqtt port", smqtt_port, 5);
  WiFiManagerParameter custom_mqtt_user("user", "mqtt user", mqtt_user, 40);
  WiFiManagerParameter custom_mqtt_password("password", "mqtt password", mqtt_password, 40);
  WiFiManagerParameter custom_mqtt_keywords1("keyword1", "mqtt keyword1", mqtt_keywords1, 40);
  WiFiManagerParameter custom_mqtt_keywords2("keyword2", "mqtt keyword2", mqtt_keywords2, 40);
  WiFiManager wifiManager;
  wifiManager.setSaveConfigCallback(saveConfigCallback);
  wifiManager.addParameter(&custom_mqtt_server);
  wifiManager.addParameter(&custom_mqtt_port);
  wifiManager.addParameter(&custom_mqtt_user);
  wifiManager.addParameter(&custom_mqtt_password);
  wifiManager.addParameter(&custom_mqtt_keywords1);
  wifiManager.addParameter(&custom_mqtt_keywords2);
  if (!wifiManager.autoConnect("PW : UCIHA ABID", "abiddanmiss")) {
    Serial.println("failed to connect and hit timeout");
    delay(3000);

    ESP.restart();
    delay(5000);
  }
  Serial.println("");
  Serial.print("WiFi connected To: ");
  Serial.println(WiFi.SSID());
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());

  WiFi.macAddress(MAC_array);
  for (int i = 0; i < sizeof(MAC_array) - 1; ++i) {
    sprintf(MAC_char, "%s%02x:", MAC_char, MAC_array[i]);
  }
  sprintf(MAC_char, "%s%02x", MAC_char, MAC_array[sizeof(MAC_array) - 1]);

  printMACAddress();
}

void printMACAddress() {
  Serial.println();
  Serial.print("MAC Address = ");
  Serial.println(WiFi.macAddress());
}

void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  for (int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();

  String sTopic = topic;

  if (sTopic == mqtt_keywords2) {
    Serial.println("Sense Control Command");
    if ((char)payload[1] == '1') {
      ResetSettings();
    }

    if ((char)payload[0] == '1') {
      delay(2000);
      ESP.restart();
      delay(5000);
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    digitalWrite(LED1, LOW);
    digitalWrite(BUZZER, HIGH);
    delay(500);
    digitalWrite(BUZZER, LOW);
    delay(1500);
    Serial.println(mqtt_server);
    if (client.connect(MAC_char, mqtt_user, mqtt_password)) {
      Serial.println("connected");
      digitalWrite(LED1, HIGH);
      client.subscribe(mqtt_keywords2);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      if (client.state() == 4) ESP.restart();
      else {
        Serial.println(" try again in 5 seconds");
        delay(5000);
      }
    }
  }
}

unsigned long previousMillis = 0;
bool delayMeas = false;

void loop() {
  digitalWrite(BUZZER, LOW);
  unsigned long currentMillis = millis();
  if (!client.connected()) {
    digitalWrite(BUZZER, LOW);
    reconnect();
  }
  client.loop();
  if (delayMeas) {
    if ((currentMillis - previousMillis) >= interval) {
      previousMillis = currentMillis;
      delayMeas = false;
      delay(1800);
    }
  } else {
    if (!mfrc522.PICC_IsNewCardPresent()) {
      digitalWrite(BUZZER, LOW);
      delay(550);
      return;
    }

    if (!mfrc522.PICC_ReadCardSerial()) {
      digitalWrite(BUZZER, LOW);
      delay(900);
      return;
    }
    char msg[150];
    char msg1[150];
    // Show some details of the PICC (that is: the tag/card)
    Serial.print(F("Card UID:"));
    msg[0] = char(0);
    msg1[0] = char(0);
    for (byte i = 0; i < mfrc522.uid.size; i++) {
      Serial.print(mfrc522.uid.uidByte[i], HEX);
      sprintf(msg, "%s0x%02x ", msg, mfrc522.uid.uidByte[i]);
    }

    String uidS = String(msg);
    String nama = "";
    if (uidS == "0x0e 0xd3 0x28 0x03 ") {
      nama = "M Abid";
    } else {
      nama = "Tidak dikenal";
    }

    sprintf(msg1, "{ \mac\: \%s\, \ rfid\:\%s\, \ nama\: \%s\ }", MAC_char, msg, nama.c_str());
    Serial.println();
    Serial.print("Publish message: ");
    Serial.println(msg1);
    if ((client.publish(mqtt_keywords1, msg1) == true)) {
      ////digitalWrite(BUZZER, HIGH);
      tone(BUZZER, 2100, 300);
      delay(1000);
    }
    msg[0] = char(0);
    delayMeas = true;
    digitalWrite(BUZZER, LOW);
    digitalWrite(LED1, HIGH);
    delay(220);
    digitalWrite(LED1, LOW);
    delay(100);
    digitalWrite(LED1, HIGH);
    delay(200);
    digitalWrite(LED1, LOW);
    delay(100);
    digitalWrite(LED1, HIGH);
    delay(100);
    digitalWrite(LED1, LOW);
    delay(100);
    digitalWrite(LED1, HIGH);

    // if (uidS == "0x0e 0xd3 0x28 0x03 ") {
    //   tone(BUZZER, 3000, 500);
    //   digitalWrite(LED1, LOW);
    //   delay(500);
    //   digitalWrite(LED1, HIGH);
    //   client.publish(mqtt_keywords1, "ABID");
    // } else {
    //   client.publish(mqtt_keywords1, "Tidak dikenal");
    //   unsigned long mulai = millis();
    //   unsigned long mulaibuzzer = 0;
    //   unsigned long mulailed = 0;
    //   while (millis() - mulai < 5000) {  // 5 detik
    //     if (millis() - mulaibuzzer >= 1000) {
    //       mulaibuzzer = millis();
    //       tone(BUZZER, 3000, 200);
    //     }
    //     if (millis() - mulailed >= 100) {
    //       mulailed = millis();
    //       digitalWrite(LED1, !digitalRead(LED1));
    //     }
    //   }
    //   noTone(BUZZER);
    //   digitalWrite(LED1, HIGH);
    // }

    // if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    //   String uid = "";
    //   for (byte i = 0; i < mfrc522.uid.size; i++) {
    //     uid += String(mfrc522.uid.uidByte[i]);
    //   }
    //   Serial.println("KARTU UID : " + uid);
    //   if (uid == "14211403") {
    //     tone(BUZZER, 3000, 500);
    //     delay(500);
    //     nyalaterus = false;
    //   }
    //   if (uid == "243257741") {
    //     nyalaterus = true;
    //   }
    // }
    // if (nyalaterus) {
    //   tone(BUZZER, 3000, 1000);
    //   // digitalWrite(LED1, 1);
    //   // delay(200);
    //   // digitalWrite(LED1,0);
    // } else {
    //   noTone(BUZZER);
    // }
    // Serial.println(nyalaterus);
  }
}