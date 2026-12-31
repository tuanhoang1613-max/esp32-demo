#include <Arduino.h>
#include <ESPmDNS.h>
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
static bool running = false;  // chỉ xuất áp sau khi người dùng đặt ngưỡng max và Start
static float maxKpa = 0;      // ngưỡng của lần chạy hiện tại
static float setpointKpa = 0;
static uint16_t dacCode = 0;
static uint32_t sampleMs = 0;    // thời điểm lấy mẫu ADC gần nhất
static float adcVolts = 0;       // tại chân GPIO34
static float feedbackVolts = 0;  // trên dây FB của van

// ---- Điều khiển ----

static void clearOutputState() {
  running = false;
  maxKpa = 0;
  setpointKpa = OUTPUT_CFG.pMin;
  dacCode = 0;
}

static void onDacFailure() {
  // Đứt I2C thì MCP4725 vẫn giữ điện áp cũ, firmware không thể hạ về 0 cho tới khi nối lại.
  // Không tự khôi phục áp suất cũ khi DAC kết nối lại: người dùng phải Start lại.
  dacOk = false;
  clearOutputState();
  Serial.println("LOI: mat ket noi MCP4725, van co the con giu ap cu");
}

// Các lệnh trả về mã HTTP; message là nội dung báo cho người dùng.

static int setPressure(float kpa, String& message) {
  uint16_t code;
  if (!running) {
    message = "Chưa Start";
    return 409;
  }
  if (!valve::pressureToCode(kpa, maxKpa, OUTPUT_CFG, code)) {
    message = "Ngoài dải cho phép: " + String(OUTPUT_CFG.pMin, 1) + " - " +
              String(maxKpa, 1) + " kPa";
    return 400;
  }
  if (!dac.write(code)) {
    onDacFailure();
    message = "Ghi MCP4725 thất bại! Van có thể vẫn giữ áp cũ, hãy khóa nguồn khí";
    return 503;
  }
  dacCode = code;
  setpointKpa = kpa;
  message = "Đã đặt " + String(kpa, 1) + " kPa";
  return 200;
}

static int cmdSet(const char* text, String& message) {
  float kpa;
  if (!valve::parseNumber(text, kpa)) {
    message = "Giá trị không hợp lệ";
    return 400;
  }
  return setPressure(kpa, message);
}

static int cmdStart(const char* text, String& message) {
  float limit;
  if (running) {
    message = "Đang chạy, hãy Stop trước khi đổi áp an toàn";
    return 409;
  }
  if (!valve::parseNumber(text, limit) || !valve::validMaxPressure(limit, OUTPUT_CFG)) {
    message = "Áp an toàn phải lớn hơn " + String(OUTPUT_CFG.pMin, 1) + " và không quá " +
              String(valve::reachablePressure(OUTPUT_CFG), 1) + " kPa";
    return 400;
  }
  if (!dacOk) {
    message = "MCP4725 không phản hồi";
    return 503;
  }
  running = true;
  maxKpa = limit;
  const int status = setPressure(OUTPUT_CFG.pMin, message);
  if (status == 200) message = "Đã Start, áp an toàn " + String(limit, 1) + " kPa";
  return status;
}

static int cmdStop(String& message) {
  clearOutputState();
  if (!dac.write(0)) {
    onDacFailure();
    message = "Không gửi được 0V tới MCP4725! Van có thể vẫn giữ áp cũ, hãy khóa nguồn khí";
    return 503;
  }
  message = "Đã Stop, ngõ ra về 0V";
  return 200;
}

static void sampleFeedback() {
  sampleMs = millis();
  uint32_t sumMv = 0;
  for (int i = 0; i < ADC_SAMPLES; ++i) sumMv += analogReadMilliVolts(PIN_FEEDBACK);
  adcVolts = sumMv / 1000.0f / ADC_SAMPLES;
  feedbackVolts = valve::pinToFeedback(adcVolts, FEEDBACK_CFG);
}

// ---- Giao diện ----

static String statusJson() {
  char buf[384];
  snprintf(buf, sizeof(buf),
           "{\"t_ms\":%lu,\"pressure_kpa\":%.2f,\"feedback_v\":%.3f,\"adc_v\":%.3f,\"feedback_ok\":%s,"
           "\"running\":%s,\"max_kpa\":%.2f,\"setpoint_kpa\":%.2f,\"reachable_kpa\":%.2f,"
           "\"dac_v\":%.3f,\"dac_ok\":%s,\"calibrated\":%s}",
           static_cast<unsigned long>(sampleMs),
           valve::feedbackToPressure(feedbackVolts, FEEDBACK_CFG), feedbackVolts, adcVolts,
           valve::feedbackOk(feedbackVolts, FEEDBACK_CFG) ? "true" : "false",
           running ? "true" : "false", maxKpa, setpointKpa,
           valve::reachablePressure(OUTPUT_CFG), valve::codeToVolts(dacCode, OUTPUT_CFG.vref),
           dacOk ? "true" : "false", CALIBRATED ? "true" : "false");
  return String(buf);
}

static void setupServer() {
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", WEB_PAGE); });
  server.on("/api/status", HTTP_GET,
            [] { server.send(200, "application/json", statusJson()); });
  server.on("/api/start", HTTP_POST, [] {
    String message;
    const int status = cmdStart(server.arg("max_kpa").c_str(), message);
    server.send(status, "text/plain; charset=utf-8", message);
  });
  server.on("/api/stop", HTTP_POST, [] {
    String message;
    const int status = cmdStop(message);
    server.send(status, "text/plain; charset=utf-8", message);
  });
  server.on("/api/setpoint", HTTP_POST, [] {
    String message;
    const int status = cmdSet(server.arg("kpa").c_str(), message);
    server.send(status, "text/plain; charset=utf-8", message);
  });
  server.begin();
}

// Serial: "start <max kPa>", "stop", một số để đặt áp suất (kPa), "?" để xem trạng thái.
static void handleSerial() {
  static String line;
  while (Serial.available()) {
    const char c = static_cast<char>(Serial.read());
    if (c != '\n' && c != '\r') {
      if (line.length() < 32) line += c;
      continue;
    }
    line.trim();
    line.toLowerCase();
    if (line.length() == 0) continue;
    if (line == "?") {
      Serial.println(statusJson());
    } else {
      String message;
      if (line == "stop") {
        cmdStop(message);
      } else if (line.startsWith("start ")) {
        cmdStart(line.c_str() + 6, message);
      } else {
        cmdSet(line.c_str(), message);
      }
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
    Serial.println("Mat WiFi, dang ket noi lai (giu nguyen ap suat dat)");
    lastAttempt = now;
  } else if (!connected && now - lastAttempt >= WIFI_RETRY_MS &&
             WiFi.softAPgetStationNum() == 0) {
    // Dò hotspot làm gián đoạn WiFi riêng, nên không dò khi đang có máy nối vào đó.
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

  // Vừa phát WiFi riêng (IP luôn là 192.168.4.1), vừa kết nối hotspot.
  WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(false);  // handleWifi() tự kết nối lại
  if (WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    Serial.print("WiFi rieng \"" AP_SSID "\", mo http://");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("LOI: khong phat duoc WiFi rieng (mat khau phai tu 8 ky tu)");
  }
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  if (!MDNS.begin(MDNS_NAME)) Serial.println("LOI: khong khoi tao duoc mDNS");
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
