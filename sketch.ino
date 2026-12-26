#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_NeoPixel.h>

// proiect/lumina_ps1a: 0,255,0 pentru verde sau 255,0,0 pentru rosu.
// proiect/lumina_ps1a/intensity: 30 pentru intensitate de 30%.
// proiect/lumina_ps1a: OFF pentru stingere.

const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;

const char* colorTopic = "proiect/lumina_ps1a";
const char* intensityTopic = "proiect/lumina_ps1a/intensity";
const char* requestTopic = "proiect/lumina_ps1a/state/request";
const char* clientId = "esp32-wokwi-ps1a";

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

Adafruit_NeoPixel banda(5, 2, NEO_GRB + NEO_KHZ800);

int red = 0;
int green = 0;
int blue = 0;
int intensity = 100;

void actualizeazaBanda() {
  int r = red * intensity / 100;
  int g = green * intensity / 100;
  int b = blue * intensity / 100;

  banda.fill(banda.Color(r, g, b));
  banda.show();
}

void primesteMesaj(char* topicPrimit, byte* payload, unsigned int length) {
  String mesaj = "";
  for (unsigned int i = 0; i < length; i++) {
    mesaj += (char)payload[i];
  }
  mesaj.trim();

  String topicMesaj = String(topicPrimit);

  if (topicMesaj == colorTopic) {
    if (mesaj == "OFF") {
      red = 0;
      green = 0;
      blue = 0;
      actualizeazaBanda();
      Serial.println("Banda stinsa");
      return;
    }

    int r, g, b;
    if (sscanf(mesaj.c_str(), "%d,%d,%d", &r, &g, &b) == 3 &&
        r >= 0 && r <= 255 &&
        g >= 0 && g <= 255 &&
        b >= 0 && b <= 255) {
      red = r;
      green = g;
      blue = b;
      actualizeazaBanda();
      Serial.printf("RGB=%d,%d,%d; intensitate=%d%%\n",
                    red, green, blue, intensity);
    } else {
      Serial.println("Comanda de culoare invalida");
    }
  } else if (topicMesaj == intensityTopic) {
    char* final;
    long valoare = strtol(mesaj.c_str(), &final, 10);

    if (final != mesaj.c_str() && *final == '\0' &&
        valoare >= 0 && valoare <= 100) {
      intensity = valoare;
      actualizeazaBanda();
      Serial.printf("Intensitate=%d%%\n", intensity);
    } else {
      Serial.println("Intensitatea trebuie sa fie intre 0 si 100");
    }
  }
}

void conecteazaMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Conectare la MQTT...");

    if (mqtt.connect(clientId)) {
      Serial.println("conectat");

      mqtt.subscribe(colorTopic);
      mqtt.subscribe(intensityTopic);

      // Cere lui Node-RED ultima stare salvată în SQLite
      mqtt.publish(requestTopic, "LOAD");
    } else {
      Serial.print("esuat, cod: ");
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  banda.begin();
  banda.clear();
  banda.show();

  Serial.print("Conectare la Wi-Fi");
  WiFi.begin(ssid, password, 6);

  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi conectat");

  mqtt.setServer(mqttServer, mqttPort);
  mqtt.setCallback(primesteMesaj);
}

void loop() {
  if (!mqtt.connected()) {
    conecteazaMQTT();
  }
  mqtt.loop();
}
