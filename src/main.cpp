#include <Arduino.h>
#include <Mcp4725.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>

#include "config.h"
#include "web_page.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Thieu include/secrets.h: hay sao chep tu include/secrets.example.h"
#endif

static Mcp4725 dac(Wire);
static WebServer server(80);

static bool dacOk = false;
static float setpointVolts = 0;
static uint16_t dacCode = 0;
static float adcVolts = 0;       // tại chân GPIO34
static float feedbackVolts = 0;  // trên dây FB, trước cầu phân áp

// ---- Điều khiển ----

static void onDacFailure() {
  // Không tự khôi phục điện áp cũ khi DAC kết nối lại: người dùng phải đặt lại.
  dacOk = false;
  dacCode = 0;
  setpointVolts = 0;
  Serial.println("LOI: mat ket noi MCP4725, diem dat ve 0V");
}

// Trả về mã HTTP; message là nội dung báo cho người dùng.
static int applySetpoint(const char* text, String& message) {
  float volts;
  uint16_t code;
  if (!valve::parseNumber(text, volts)) {
    message = "Giá trị không hợp lệ";
    return 400;
  }
  if (!valve::voltsToCode(volts, DAC_VREF, DAC_LIMIT_V, code)) {
    message = "Ngoài dải cho phép: 0 - " +
              String(valve::maxOutput(DAC_VREF, DAC_LIMIT_V), 2) + " V";
    return 400;
  }
  if (!dacOk) {
    message = "MCP4725 không phản hồi";
    return 503;
  }
  if (!dac.write(code)) {
    onDacFailure();
    message = "Ghi MCP4725 thất bại";
    return 503;
  }
  dacCode = code;
  setpointVolts = volts;
  message = "Đã đặt " + String(volts, 2) + " V";
  return 200;
}

static void sampleFeedback() {
  uint32_t sumMv = 0;
  for (int i = 0; i < ADC_SAMPLES; ++i) sumMv += analogReadMilliVolts(PIN_FEEDBACK);
  adcVolts = sumMv / 1000.0f / ADC_SAMPLES;
  feedbackVolts = valve::pinToFeedback(adcVolts, FEEDBACK_CFG);
}

// ---- Giao diện ----

static String statusJson() {
  char buf[320];
  snprintf(buf, sizeof(buf),
           "{\"pressure_kpa\":%.2f,\"feedback_v\":%.3f,\"adc_v\":%.3f,\"feedback_ok\":%s,"
           "\"setpoint_v\":%.3f,\"max_v\":%.3f,\"dac_code\":%u,\"dac_ok\":%s,"
           "\"calibrated\":%s}",
           valve::feedbackToPressure(feedbackVolts, FEEDBACK_CFG), feedbackVolts, adcVolts,
           valve::feedbackOk(feedbackVolts, FEEDBACK_CFG) ? "true" : "false", setpointVolts,
           valve::maxOutput(DAC_VREF, DAC_LIMIT_V), static_cast<unsigned>(dacCode),
           dacOk ? "true" : "false", CALIBRATED ? "true" : "false");
  return String(buf);
}

static void setupServer() {
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", WEB_PAGE); });
  server.on("/api/status", HTTP_GET,
            [] { server.send(200, "application/json", statusJson()); });
  server.on("/api/setpoint", HTTP_POST, [] {
    String message;
    const int status = applySetpoint(server.arg("volts").c_str(), message);
    server.send(status, "text/plain; charset=utf-8", message);
  });
  server.begin();
}

// Serial: gõ một số để đặt điện áp DAC (V), gõ "?" để xem trạng thái.
static void handleSerial() {
  static String line;
  while (Serial.available()) {
    const char c = static_cast<char>(Serial.read());
    if (c != '\n' && c != '\r') {
      if (line.length() < 32) line += c;
      continue;
    }
    if (line.length() == 0) continue;
    if (line == "?") {
      Serial.println(statusJson());
    } else {
      String message;
      applySetpoint(line.c_str(), message);
      Serial.println(message);
    }
    line = "";
  }
}

static void handleWifi(uint32_t now) {
  static bool wasConnected = false;
  static uint32_t lastAttempt = 0;
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) {
    Serial.print("WiFi OK, mo http://");
    Serial.println(WiFi.localIP());
  } else if (!connected && wasConnected) {
    Serial.println("Mat WiFi, dang ket noi lai (giu nguyen dien ap dat)");
    lastAttempt = now;
  } else if (!connected && now - lastAttempt >= WIFI_RETRY_MS) {
    lastAttempt = now;
    Serial.println("Chua co WiFi, thu lai...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
  wasConnected = connected;
}

// ---- Arduino ----

void setup() {
  Serial.begin(115200);

  // Đưa DAC về 0 trước mọi việc khác.
  Wire.begin(PIN_SDA, PIN_SCL);
  dacOk = dac.begin();
  if (dacOk) {
    Serial.printf("MCP4725 tai 0x%02X\n", dac.address());
  } else {
    Serial.println("LOI: khong khoi tao duoc MCP4725 (0x60-0x67)");
  }
  if (!CALIBRATED) Serial.println("CANH BAO: chua hieu chuan, xem include/config.h");

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_FEEDBACK, ADC_11db);
  sampleFeedback();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  setupServer();
}

void loop() {
  static uint32_t lastSample = 0;
  static uint32_t lastRefresh = 0;
  const uint32_t now = millis();

  server.handleClient();
  handleSerial();
  handleWifi(now);

  if (now - lastSample >= SAMPLE_INTERVAL_MS) {
    lastSample = now;
    sampleFeedback();
  }

  // Ghi lại định kỳ để phát hiện DAC mất kết nối; nếu đã mất thì thử khởi tạo lại.
  if (now - lastRefresh >= DAC_REFRESH_MS) {
    lastRefresh = now;
    if (dacOk) {
      if (!dac.write(dacCode)) onDacFailure();
    } else {
      dacOk = dac.begin();
      if (dacOk) Serial.println("MCP4725 da ket noi lai");
    }
  }
}
