// SyncLightESP32/8266 v0.2 — LED strip belakang TV mengikuti warna layar STB.
//
// Alur: APK SyncLight Box di Android Box menangkap layar, menyediakan
// server UDP (default port 4049). ESP32 ini punya SETTING alamat STB
// (IP:port) yang disimpan di NVS dan bisa diubah lewat halaman web
// http://<IP-ESP32>/ atau perintah serial. ESP32 mengirim
// "SYNCLIGHT_HELLO" ke IP:port STB tiap 2 detik; APK membalas dan
// mulai mengirim frame warna DDP ke ESP32 (UDP 4048).
//
// Setting pertama: bila WiFi belum tersimpan, ESP32 membuka AP
// "SyncLight-Setup" (password "synclight"), buka http://192.168.4.1/

#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266WebServer.h>
  #include <EEPROM.h>
  typedef ESP8266WebServer WebServerType;
  #define LED_PIN 14        // NodeMCU D5 (lewat 74AHCT125 + resistor 330 ohm)
#else
  #include <WiFi.h>
  #include <WebServer.h>
  #include <Preferences.h>
  typedef WebServer WebServerType;
  #define LED_PIN 13        // ESP32 GPIO13 (lewat 74AHCT125 + resistor 330 ohm)
#endif
#include <WiFiUdp.h>
#include <Adafruit_NeoPixel.h>
#define MAX_LEDS  300
#define DDP_PORT  4048
#define SMOOTHING 0.55f
#define TIMEOUT_MS 3000

WebServerType web(80);
WiFiUDP udp;
Adafruit_NeoPixel strip(MAX_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Setting (NVS)
String cfgSsid, cfgPass, cfgStbIp;
int cfgStbPort = 4049;
int cfgLeds = 144;
int cfgBrightness = 160;

static uint8_t target[MAX_LEDS * 3];
static float current[MAX_LEDS * 3];
static uint32_t lastPacketMs = 0;
static uint32_t lastHelloMs = 0;
static bool haveFrame = false;
static bool stbReplied = false;

#if defined(ESP8266)
struct StoredCfg {
  uint32_t magic;
  char ssid[33];
  char pass[65];
  char stbIp[40];
  int32_t stbPort, leds, bright;
};
static const uint32_t CFG_MAGIC = 0x534C4731; // "SLG1"
#endif

void loadSettings() {
#if defined(ESP8266)
  EEPROM.begin(512);
  StoredCfg c;
  EEPROM.get(0, c);
  if (c.magic == CFG_MAGIC) {
    cfgSsid = c.ssid; cfgPass = c.pass; cfgStbIp = c.stbIp;
    cfgStbPort = c.stbPort; cfgLeds = c.leds; cfgBrightness = c.bright;
  }
#else
  Preferences prefs;
  prefs.begin("synclight", true);
  cfgSsid = prefs.getString("ssid", "");
  cfgPass = prefs.getString("pass", "");
  cfgStbIp = prefs.getString("stb_ip", "");
  cfgStbPort = prefs.getInt("stb_port", 4049);
  cfgLeds = prefs.getInt("leds", 144);
  cfgBrightness = prefs.getInt("bright", 160);
  prefs.end();
#endif
  cfgStbPort = constrain(cfgStbPort, 1, 65535);
  cfgLeds = constrain(cfgLeds, 1, MAX_LEDS);
  cfgBrightness = constrain(cfgBrightness, 1, 255);
}

void saveSettings() {
#if defined(ESP8266)
  StoredCfg c;
  memset(&c, 0, sizeof(c));
  c.magic = CFG_MAGIC;
  cfgSsid.toCharArray(c.ssid, sizeof(c.ssid));
  cfgPass.toCharArray(c.pass, sizeof(c.pass));
  cfgStbIp.toCharArray(c.stbIp, sizeof(c.stbIp));
  c.stbPort = cfgStbPort; c.leds = cfgLeds; c.bright = cfgBrightness;
  EEPROM.put(0, c);
  EEPROM.commit();
#else
  Preferences prefs;
  prefs.begin("synclight", false);
  prefs.putString("ssid", cfgSsid);
  prefs.putString("pass", cfgPass);
  prefs.putString("stb_ip", cfgStbIp);
  prefs.putInt("stb_port", cfgStbPort);
  prefs.putInt("leds", cfgLeds);
  prefs.putInt("bright", cfgBrightness);
  prefs.end();
#endif
}

void showSmoothed() {
  for (int i = 0; i < cfgLeds; i++) {
    for (int c = 0; c < 3; c++) {
      float t = target[i * 3 + c];
      current[i * 3 + c] += (t - current[i * 3 + c]) * SMOOTHING;
    }
    strip.setPixelColor(i, (uint8_t)current[i * 3], (uint8_t)current[i * 3 + 1],
                        (uint8_t)current[i * 3 + 2]);
  }
  strip.show();
}

void testPattern() {
  const uint8_t cols[3][3] = {{255,0,0},{0,255,0},{0,0,255}};
  for (int k = 0; k < 3; k++) {
    for (int i = 0; i < cfgLeds; i++)
      strip.setPixelColor(i, cols[k][0], cols[k][1], cols[k][2]);
    strip.show();
    delay(350);
  }
  strip.clear();
  strip.show();
}

// ---- Halaman setting ----
String esc(const String& s) {
  String o = s;
  o.replace("&", "&amp;"); o.replace("\"", "&quot;"); o.replace("<", "&lt;");
  return o;
}

void handleRoot() {
  String h = "<!doctype html><meta name=viewport content='width=device-width,initial-scale=1'>";
  h += "<title>SyncLight ESP32 v0.2</title><body style='font-family:sans-serif;max-width:480px;margin:24px auto;padding:0 16px'>";
  h += "<h2>SyncLight ESP32 v0.2</h2>";
  h += "<p>IP ESP32: <b>" + WiFi.localIP().toString() + "</b> &middot; STB: <b>" +
       (cfgStbIp.length() ? cfgStbIp + ":" + String(cfgStbPort) : String("(belum diset)")) +
       "</b> &middot; status STB: <b>" + (stbReplied ? "terhubung" : "menunggu") + "</b></p>";
  h += "<form method=POST action=/save>";
  h += "WiFi SSID<br><input name=ssid value=\"" + esc(cfgSsid) + "\" style='width:100%'><br><br>";
  h += "WiFi password<br><input name=pass type=password value=\"" + esc(cfgPass) + "\" style='width:100%'><br><br>";
  h += "IP STB (Android Box)<br><input name=stb_ip placeholder='192.168.1.10' value=\"" + esc(cfgStbIp) + "\" style='width:100%'><br><br>";
  h += "Port STB<br><input name=stb_port type=number value=\"" + String(cfgStbPort) + "\" style='width:100%'><br><br>";
  h += "Jumlah LED<br><input name=leds type=number value=\"" + String(cfgLeds) + "\" style='width:100%'><br><br>";
  h += "Brightness (1-255)<br><input name=bright type=number value=\"" + String(cfgBrightness) + "\" style='width:100%'><br><br>";
  h += "<button style='padding:12px 24px;font-size:16px'>Simpan &amp; Restart</button></form>";
  h += "<p>IP STB tampil di aplikasi SyncLight Box di TV. Port bawaan APK: 4049.</p></body>";
  web.send(200, "text/html; charset=utf-8", h);
}

void handleSave() {
  cfgSsid = web.arg("ssid");
  cfgPass = web.arg("pass");
  cfgStbIp = web.arg("stb_ip");
  cfgStbIp.trim();
  cfgStbPort = constrain(web.arg("stb_port").toInt(), 1, 65535);
  cfgLeds = constrain(web.arg("leds").toInt(), 1, MAX_LEDS);
  cfgBrightness = constrain(web.arg("bright").toInt(), 1, 255);
  saveSettings();
  web.send(200, "text/html; charset=utf-8",
           "<meta name=viewport content='width=device-width,initial-scale=1'>"
           "<body style='font-family:sans-serif'><h3>Tersimpan. ESP32 restart...</h3>"
           "<p>Setelah menyala, ESP32 menghubungi STB " + esc(cfgStbIp) + ":" +
           String(cfgStbPort) + ".</p></body>");
  delay(800);
  ESP.restart();
}

void startWeb() {
  web.on("/", handleRoot);
  web.on("/save", HTTP_POST, handleSave);
  web.begin();
}

// ---- Jaringan ----
void connectWifi() {
  if (cfgSsid.length() == 0) {
    WiFi.mode(WIFI_AP);
    WiFi.softAP("SyncLight-Setup", "synclight");
    Serial.println("AP SyncLight-Setup aktif, setting di http://192.168.4.1/");
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(cfgSsid.c_str(), cfgPass.c_str());
  Serial.print("WiFi " + cfgSsid);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("IP ESP32: ");
    Serial.println(WiFi.localIP());
    Serial.printf("Setting di http://%s/  STB tujuan: %s:%d\n",
                  WiFi.localIP().toString().c_str(),
                  cfgStbIp.length() ? cfgStbIp.c_str() : "(belum diset)", cfgStbPort);
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP("SyncLight-Setup", "synclight");
    Serial.println("WiFi gagal, AP SyncLight-Setup aktif: http://192.168.4.1/");
  }
}

void sendHello() {
  const char* msg = "SYNCLIGHT_HELLO";
  if (cfgStbIp.length() > 0) {
    udp.beginPacket(cfgStbIp.c_str(), cfgStbPort);
    udp.write((const uint8_t*)msg, strlen(msg));
    udp.endPacket();
  } else {
    // Belum diset: broadcast supaya APK tetap bisa menemukan ESP32.
    udp.beginPacket(IPAddress(255, 255, 255, 255), cfgStbPort);
    udp.write((const uint8_t*)msg, strlen(msg));
    udp.endPacket();
  }
}

void handleUdp() {
  int packetSize = udp.parsePacket();
  if (packetSize <= 0) return;
  static uint8_t buf[10 + MAX_LEDS * 3];
  int len = udp.read(buf, sizeof(buf));
  if (len <= 0) return;

  if (len >= 12 && memcmp(buf, "SYNCLIGHT_OK", 12) == 0) {
    if (!stbReplied) Serial.println("STB membalas, terhubung.");
    stbReplied = true;
    return;
  }
  if (len < 10) return;
  uint32_t offset = ((uint32_t)buf[4] << 24) | ((uint32_t)buf[5] << 16) |
                    ((uint32_t)buf[6] << 8) | (uint32_t)buf[7];
  uint16_t dataLen = ((uint16_t)buf[8] << 8) | buf[9];
  uint32_t maxBytes = (uint32_t)cfgLeds * 3;
  if (offset >= maxBytes) return;
  if (offset + dataLen > maxBytes) dataLen = maxBytes - offset;
  if (10 + dataLen > len) dataLen = len - 10;
  memcpy(target + offset, buf + 10, dataLen);
  lastPacketMs = millis();
  haveFrame = true;
  if (buf[0] & 0x01) showSmoothed();
}

// ---- Perintah serial: show | set stb 192.168.1.10:4049 | set wifi SSID PASS | reboot ----
void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line == "show") {
    Serial.printf("ssid=%s stb=%s:%d leds=%d bright=%d ip=%s\n", cfgSsid.c_str(),
                  cfgStbIp.c_str(), cfgStbPort, cfgLeds, cfgBrightness,
                  WiFi.localIP().toString().c_str());
  } else if (line.startsWith("set stb ")) {
    String v = line.substring(8);
    int colon = v.lastIndexOf(':');
    if (colon > 0) {
      cfgStbIp = v.substring(0, colon);
      cfgStbPort = constrain(v.substring(colon + 1).toInt(), 1, 65535);
    } else {
      cfgStbIp = v;
    }
    saveSettings();
    stbReplied = false;
    Serial.printf("STB diset ke %s:%d\n", cfgStbIp.c_str(), cfgStbPort);
    sendHello();
  } else if (line.startsWith("set wifi ")) {
    String v = line.substring(9);
    int sp = v.indexOf(' ');
    cfgSsid = sp > 0 ? v.substring(0, sp) : v;
    cfgPass = sp > 0 ? v.substring(sp + 1) : "";
    saveSettings();
    Serial.println("WiFi disimpan, restart...");
    delay(300);
    ESP.restart();
  } else if (line == "reboot") {
    ESP.restart();
  } else if (line.length()) {
    Serial.println("Perintah: show | set stb <ip>:<port> | set wifi <ssid> <pass> | reboot");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("SyncLightESP32/8266 v0.2");
  loadSettings();
  strip.updateLength(cfgLeds);
  strip.begin();
  strip.setBrightness(cfgBrightness);
  testPattern();
  connectWifi();
  udp.begin(DDP_PORT);
  startWeb();
  sendHello();
}

void loop() {
  web.handleClient();
  handleUdp();
  handleSerial();
  if (millis() - lastHelloMs > 2000) {
    lastHelloMs = millis();
    if (WiFi.status() == WL_CONNECTED) sendHello();
  }
  if (haveFrame && millis() - lastPacketMs > TIMEOUT_MS) {
    memset(target, 0, sizeof(target));
    showSmoothed();
    if (current[0] < 1 && current[1] < 1 && current[2] < 1) haveFrame = false;
  }
  delay(1);
}
