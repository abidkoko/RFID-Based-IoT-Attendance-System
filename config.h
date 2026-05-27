#ifndef __CONFIGFILE__
#define __CONFIGFILE__
//flag for saving data

#define BUILTIN_LED 2

bool shouldSaveConfig = true;
char wifi_ssid[34] = "LSKKHomeAuto";
char wifi_password[34] = "1234567890";
char mqtt_server[40] = "cloudabsensi.pptik.id";
int   mqtt_port = 1883;
char smqtt_port[5] = "1883";
char mqtt_user[40] = "/absensi:absensi";
char mqtt_password[40] = "PPTIK@|PASSWORD";
char mqtt_keywords1[40] = "absensi/service";
char mqtt_keywords2[40] = "absensi/control";
const long interval = 2000;
uint8_t MAC_array[6];
char MAC_char[18];  
WiFiClient espClient;
PubSubClient client(espClient);                   
#define RST_PIN  22  // Contoh: GPIO 22 untuk Reset
#define SS_PIN   5   // Contoh: GPIO 5 untuk SDA/SS (Default VSPI CS)
#define BUZZER   4   // Contoh: GPIO 4 untuk Buzzer
#define LED1     32  // Contoh: GPIO 15 untuk LED
MFRC522 mfrc522(SS_PIN, RST_PIN); // Create MFRC522 instance
void SaveConfigCallback ();
void ReadConfigFile();

#endif
