#include <Arduino.h>
#include "BluetoothA2DPSink.h"
#include "wm8978.h"
#include "soc/io_mux_reg.h"
#include "soc/soc.h"
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <math.h>
#include "web_ui.h"

// --- Pin Definitions ---
#define I2S_BCLK    33
#define I2S_LRCK    25
#define I2S_DOUT    26
#define I2S_DIN     27
#define I2C_SDA     19
#define I2C_SCL     18
#define PA_EN       5
#define LED_PIN     22
#define NUM_LEDS    60

// --- WiFi ---
#define WIFI_SSID   "BALL BALL 🌑"
#define WIFI_PASS   "11111111"
#define AP_SSID     "TTGO-Speaker"
#define AP_PASS     "12345678"

// --- Globals ---
WM8978 codec;
BluetoothA2DPSink a2dp_sink;
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
WebServer server(80);
WebSocketsServer webSocket(81);

volatile float audioLevel = 0;
volatile float peakLevel = 0;
volatile bool beatDetected = false;
volatile bool btConnected = false;
uint8_t currentVol = 63;
uint8_t ledBrightness = 80;
uint8_t ledMode = 0; // 0=rainbow, 1=classic, 2=beat, 3=off
bool isMuted = false;
String songTitle = "";

// --- Audio analysis ---
void audio_data_callback(const uint8_t *data, uint32_t len) {
    int16_t *samples = (int16_t *)data;
    int numSamples = len / 2;
    if (numSamples == 0) return;

    int64_t sum = 0;
    int16_t maxSample = 0;
    for (int i = 0; i < numSamples; i += 2) {
        int16_t s = abs(samples[i]);
        sum += (int64_t)s * s;
        if (s > maxSample) maxSample = s;
    }

    float rms = sqrtf((float)sum / (numSamples / 2));
    float level = rms / 32768.0f;
    audioLevel = audioLevel * 0.7f + level * 0.3f;

    if (level > peakLevel) {
        peakLevel = level;
        if (level > 0.15f) beatDetected = true;
    }
}

void avrc_metadata_callback(uint8_t id, const uint8_t *text) {
    Serial.printf("[BT] Metadata %d: %s\n", id, text);
    if (id == 0x01) {
        songTitle = String((const char *)text);
        String json = "{\"t\":\"meta\",\"title\":\"" + songTitle + "\"}";
        webSocket.broadcastTXT(json);
    }
}

void connection_state_changed(esp_a2d_connection_state_t state, void *ptr) {
    if (state == ESP_A2D_CONNECTION_STATE_CONNECTED) {
        btConnected = true;
        Serial.println("[BT] Connected!");
        webSocket.broadcastTXT("{\"t\":\"status\",\"bt\":true}");
    } else if (state == ESP_A2D_CONNECTION_STATE_DISCONNECTED) {
        btConnected = false;
        songTitle = "";
        Serial.println("[BT] Disconnected");
        webSocket.broadcastTXT("{\"t\":\"status\",\"bt\":false}");
    }
}

// --- WebSocket handler ---
void webSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
    if (type == WStype_TEXT && length > 0) {
        char cmd = (char)payload[0];
        int val = atoi((const char *)payload + 1);

        switch (cmd) {
            case 'V':
                currentVol = constrain(val, 0, 63);
                codec.setVolume(currentVol, currentVol);
                Serial.printf("[WEB] Vol: %d\n", currentVol);
                break;
            case 'B':
                ledBrightness = constrain(val, 0, 255);
                strip.setBrightness(ledBrightness);
                Serial.printf("[WEB] LED: %d\n", ledBrightness);
                break;
            case 'M':
                isMuted = (val == 1);
                codec.mute(isMuted);
                Serial.printf("[WEB] %s\n", isMuted ? "Muted" : "Unmuted");
                break;
            case 'L':
                ledMode = constrain(val, 0, 3);
                Serial.printf("[WEB] LED mode: %d\n", ledMode);
                break;
        }
    }
}

// --- LED Effects ---
void updateLEDs() {
    static uint16_t hueOffset = 0;
    float level = audioLevel;
    int lit = (int)(level * NUM_LEDS * 3.0f);
    if (lit > NUM_LEDS) lit = NUM_LEDS;

    if (ledMode == 3) {
        strip.clear();
        strip.show();
        return;
    }

    if (ledMode == 2) {
        // Beat pulse only
        if (beatDetected) {
            uint8_t b = (uint8_t)(peakLevel * 255);
            uint32_t c = strip.Color(b, b / 3, b);
            for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, c);
            beatDetected = false;
        } else {
            for (int i = 0; i < NUM_LEDS; i++) {
                uint32_t c = strip.getPixelColor(i);
                uint8_t r = ((c >> 16) & 0xFF) * 0.85f;
                uint8_t g = ((c >> 8) & 0xFF) * 0.85f;
                uint8_t b = (c & 0xFF) * 0.85f;
                strip.setPixelColor(i, strip.Color(r, g, b));
            }
        }
        strip.show();
        return;
    }

    if (beatDetected && ledMode == 0) {
        uint8_t bright = (uint8_t)(peakLevel * 255);
        for (int i = 0; i < NUM_LEDS; i++)
            strip.setPixelColor(i, strip.Color(bright, bright, bright));
        beatDetected = false;
    } else {
        for (int i = 0; i < NUM_LEDS; i++) {
            if (i < lit) {
                if (ledMode == 0) {
                    uint16_t hue = (hueOffset + (i * 65536 / NUM_LEDS)) & 0xFFFF;
                    uint8_t brightness = 80 + (uint8_t)(level * 175);
                    strip.setPixelColor(i, strip.ColorHSV(hue, 255, brightness));
                } else {
                    float ratio = (float)i / NUM_LEDS;
                    if (ratio < 0.6f) strip.setPixelColor(i, strip.Color(0, 255, 0));
                    else if (ratio < 0.8f) strip.setPixelColor(i, strip.Color(255, 165, 0));
                    else strip.setPixelColor(i, strip.Color(255, 0, 0));
                }
            } else {
                strip.setPixelColor(i, 0);
            }
        }
    }

    strip.show();
    hueOffset += 256;
}

// --- Setup ---
void setup() {
    Serial.begin(115200);
    Serial.println("\n=== TTGO T-Audio Bluetooth Speaker ===");

    pinMode(PA_EN, OUTPUT);
    digitalWrite(PA_EN, LOW);

    PIN_FUNC_SELECT(PERIPHS_IO_MUX_GPIO0_U, FUNC_GPIO0_CLK_OUT1);
    REG_WRITE(PIN_CTRL, 0xFFFFFFF0);
    Serial.println("[OK] MCLK on GPIO0");

    if (!codec.begin(I2C_SDA, I2C_SCL)) {
        Serial.println("[ERROR] WM8978 init failed!");
        while (1) delay(1000);
    }
    codec.enableDAC(true);
    codec.setSpeakerVolume(63);
    codec.setHeadphoneVolume(63, 63);
    Serial.println("[OK] WM8978 codec ready");

    strip.begin();
    strip.setBrightness(ledBrightness);
    strip.show();
    Serial.println("[OK] NeoPixel ready");

    // WiFi scan
    WiFi.mode(WIFI_AP_STA);
    Serial.println("[..] Scanning WiFi...");
    int n = WiFi.scanNetworks();
    for (int i = 0; i < n; i++) {
        Serial.printf("  %d: '%s' (%ddBm) %s\n", i+1, WiFi.SSID(i).c_str(), WiFi.RSSI(i),
            WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "open" : "secured");
    }
    WiFi.scanDelete();
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.printf("[OK] WiFi AP: %s → http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
    Serial.printf("[..] Connecting to '%s'", WIFI_SSID);
    int tries = 0;
    while (WiFi.status() != WL_CONNECTED && tries < 20) {
        delay(500);
        Serial.print(".");
        tries++;
    }
    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("\n[OK] WiFi STA: %s → http://%s\n", WIFI_SSID, WiFi.localIP().toString().c_str());
    } else {
        Serial.println("\n[WARN] WiFi STA failed — use AP: http://192.168.4.1");
    }

    // Web server
    server.on("/", []() { server.send_P(200, "text/html", INDEX_HTML); });
    server.begin();

    // WebSocket
    webSocket.begin();
    webSocket.onEvent(webSocketEvent);
    Serial.println("[OK] Web UI ready");

    // I2S + BT
    i2s_pin_config_t pin_config = {
        .bck_io_num   = I2S_BCLK,
        .ws_io_num    = I2S_LRCK,
        .data_out_num = I2S_DOUT,
        .data_in_num  = I2S_DIN
    };

    a2dp_sink.set_pin_config(pin_config);
    a2dp_sink.set_stream_reader(audio_data_callback, true);
    a2dp_sink.set_avrc_metadata_callback(avrc_metadata_callback);
    a2dp_sink.set_on_connection_state_changed(connection_state_changed);
    a2dp_sink.start("TTGO-Speaker");

    Serial.println("[OK] Bluetooth A2DP started — pair with 'TTGO-Speaker'");
}

// --- Loop ---
void loop() {
    static unsigned long lastLED = 0;
    static unsigned long lastWS = 0;
    unsigned long now = millis();

    server.handleClient();
    webSocket.loop();

    // LED update ~50fps
    if (now - lastLED >= 20) {
        lastLED = now;
        updateLEDs();
        peakLevel *= 0.95f;
    }

    // WebSocket push ~20fps
    if (now - lastWS >= 50) {
        lastWS = now;
        char buf[64];
        snprintf(buf, sizeof(buf), "{\"t\":\"vu\",\"level\":%.3f,\"peak\":%.3f}", audioLevel, peakLevel);
        webSocket.broadcastTXT(buf);
    }

    // Serial control
    if (Serial.available()) {
        char c = Serial.read();
        if (c == '+' && currentVol < 63) { currentVol++; codec.setVolume(currentVol, currentVol); }
        else if (c == '-' && currentVol > 0) { currentVol--; codec.setVolume(currentVol, currentVol); }
        else if (c == 'm') { isMuted = !isMuted; codec.mute(isMuted); }
    }
}
