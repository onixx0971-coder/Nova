#include <WiFi.h>
#include <WebServer.h>

#define ONBOARD_LED 2

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* AP_SSID = "Nova-CodeAI";
const char* AP_PASSWORD = "12345678";

WebServer server(80);

bool wantBlink, wantServo, wantWifi, wantButton, wantFade, wantTone;
String lastReply = "Ready. Ask me to write code, e.g. 'blink led', 'servo control', 'led over wifi'.";
String lastCode = "";
unsigned long flashUntil = 0;

String normalize(String raw) {
  raw.toLowerCase();
  String out = "";
  for (size_t i = 0; i < raw.length(); i++) {
    char c = raw[i];
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ') {
      out += c;
    }
  }
  while (out.indexOf("  ") >= 0) out.replace("  ", " ");
  return out;
}

bool has(String text, String word) {
  return text.indexOf(word) >= 0;
}

void analyze(String s) {
  wantBlink = has(s, "blink") || has(s, "flash") || has(s, "pulse");
  wantServo = has(s, "servo") || has(s, "motor") || has(s, "rotate") || has(s, "sweep");
  wantFade = has(s, "fade") || has(s, "dim") || has(s, "pwm") || has(s, "brightness");
  wantTone = has(s, "buzzer") || has(s, "beep") || has(s, "tone") || has(s, "melody") || has(s, "alarm");
  wantButton = has(s, "button") || has(s, "switch") || has(s, "push") || has(s, "press");
  wantWifi = has(s, "wifi") || has(s, "web") || has(s, "remote") || has(s, "browser") ||
             has(s, "phone") || has(s, "internet") || has(s, "network") || has(s, "iot");
  if ((has(s, "led") || has(s, "light")) && !wantServo && !wantButton && (has(s, "on") || has(s, "off"))) {
    wantWifi = true;
  }
}

String buildCode(String request) {
  String detected = "";
  if (wantBlink) detected += "blink, ";
  if (wantServo) detected += "servo, ";
  if (wantWifi) detected += "wifi-led, ";
  if (wantButton) detected += "button-led, ";
  if (wantFade) detected += "fade, ";
  if (wantTone) detected += "buzzer, ";
  if (detected.length() > 0) detected.remove(detected.length() - 2);
  lastReply = "Detected: " + detected + ". Here is your Arduino code:";

  String inc = "";
  String glob = "";
  String helpers = "";
  String setupB = "";
  String loopB = "";

  if (wantServo) {
    inc += "#include <Servo.h>\n";
  }
  if (wantWifi) {
    inc += "#include <WiFi.h>\n#include <WebServer.h>\n";
  }

  if (wantBlink) {
    glob += "#define LED_PIN 2\n\n";
    setupB += "  pinMode(LED_PIN, OUTPUT);\n";
    loopB += "  digitalWrite(LED_PIN, HIGH);\n";
    loopB += "  delay(500);\n";
    loopB += "  digitalWrite(LED_PIN, LOW);\n";
    loopB += "  delay(500);\n";
  }

  if (wantServo) {
    glob += "#define SERVO_PIN 15\n\nServo myServo;\n\n";
    setupB += "  myServo.attach(SERVO_PIN);\n";
    loopB += "  for (int angle = 0; angle <= 180; angle += 1) {\n";
    loopB += "    myServo.write(angle);\n";
    loopB += "    delay(15);\n";
    loopB += "  }\n";
    loopB += "  for (int angle = 180; angle >= 0; angle -= 1) {\n";
    loopB += "    myServo.write(angle);\n";
    loopB += "    delay(15);\n";
    loopB += "  }\n";
  }

  if (wantWifi) {
    glob += "const char* ssid = \"YOUR_WIFI_NAME\";\n";
    glob += "const char* password = \"YOUR_WIFI_PASSWORD\";\n\n";
    glob += "#define LED_PIN 2\n\nWebServer server(80);\n\n";
    helpers += "void handleRoot() {\n";
    helpers += "  server.send(200, \"text/html\", \"<h1>LED Control</h1>\"\n";
    helpers += "    \"<a href='/on'><button>LED ON</button></a> \"\n";
    helpers += "    \"<a href='/off'><button>LED OFF</button></a>\");\n";
    helpers += "}\n\n";
    helpers += "void handleLed(int state) {\n";
    helpers += "  digitalWrite(LED_PIN, state);\n";
    helpers += "  server.send(200, \"text/plain\", state ? \"ON\" : \"OFF\");\n";
    helpers += "}\n\n";
    setupB += "  Serial.begin(115200);\n";
    setupB += "  pinMode(LED_PIN, OUTPUT);\n";
    setupB += "  WiFi.begin(ssid, password);\n";
    setupB += "  while (WiFi.status() != WL_CONNECTED) {\n";
    setupB += "    delay(500);\n";
    setupB += "    Serial.print(\".\");\n";
    setupB += "  }\n";
    setupB += "  Serial.println(\"\\nConnected: \" + WiFi.localIP().toString());\n";
    setupB += "  server.on(\"/\", handleRoot);\n";
    setupB += "  server.on(\"/on\", []() { handleLed(HIGH); });\n";
    setupB += "  server.on(\"/off\", []() { handleLed(LOW); });\n";
    setupB += "  server.begin();\n";
    loopB += "  server.handleClient();\n";
  }

  if (wantButton) {
    glob += "#define LED_PIN 2\n#define BUTTON_PIN 4\n\nbool ledOn = false;\n\n";
    setupB += "  pinMode(LED_PIN, OUTPUT);\n";
    setupB += "  pinMode(BUTTON_PIN, INPUT_PULLUP);\n";
    loopB += "  if (digitalRead(BUTTON_PIN) == LOW) {\n";
    loopB += "    ledOn = !ledOn;\n";
    loopB += "    digitalWrite(LED_PIN, ledOn ? HIGH : LOW);\n";
    loopB += "    delay(200);\n";
    loopB += "  }\n";
  }

  if (wantFade) {
    glob += "#define LED_PIN 4\n\nconst int ledChannel = 0;\n\n";
    setupB += "  ledcSetup(ledChannel, 5000, 8);\n";
    setupB += "  ledcAttachPin(LED_PIN, ledChannel);\n";
    loopB += "  for (int b = 0; b <= 255; b++) {\n";
    loopB += "    ledcWrite(ledChannel, b);\n";
    loopB += "    delay(6);\n";
    loopB += "  }\n";
    loopB += "  for (int b = 255; b >= 0; b--) {\n";
    loopB += "    ledcWrite(ledChannel, b);\n";
    loopB += "    delay(6);\n";
    loopB += "  }\n";
  }

  if (wantTone) {
    glob += "#define BUZZER_PIN 4\n\nconst int buzzerChannel = 1;\n\n";
    setupB += "  pinMode(BUZZER_PIN, OUTPUT);\n";
    setupB += "  ledcSetup(buzzerChannel, 1000, 8);\n";
    setupB += "  ledcAttachPin(BUZZER_PIN, buzzerChannel);\n";
    loopB += "  ledcWriteTone(buzzerChannel, 1000);\n";
    loopB += "  delay(300);\n";
    loopB += "  ledcWriteTone(buzzerChannel, 600);\n";
    loopB += "  delay(300);\n";
    loopB += "  ledcWriteTone(buzzerChannel, 0);\n";
    loopB += "  delay(500);\n";
  }

  String code = "";
  code += "// Nova AI - generated Arduino sketch\n";
  code += "// Request: " + request + "\n\n";
  code += inc;
  code += "\n";
  code += glob;
  code += helpers;
  code += "\nvoid setup() {\n";
  code += setupB;
  code += "}\n\nvoid loop() {\n";
  code += loopB;
  code += "}\n";
  return code;
}

String processRequest(String raw) {
  String s = normalize(raw);
  if (s.length() == 0) return "Ask me to write code, boss.";

  if (has(s, "help")) {
    return "I write real Arduino code for your ESP32. Ask for: 'blink led', "
           "'servo control', 'led on and off over wifi', 'led with button', "
           "'led fade', 'buzzer beep', or combine them: 'blink and servo over wifi'.";
  }
  if (has(s, "who are you") || has(s, "your name")) {
    return "I am Nova, an offline code-writing AI that builds real Arduino code on your ESP32.";
  }

  analyze(s);
  if (!wantBlink && !wantServo && !wantWifi && !wantButton && !wantFade && !wantTone) {
    return "I can write code for: blink LED, servo motor, LED over WiFi, "
           "LED with button, LED fade, buzzer. Describe what you want, "
           "e.g. 'code to control a servo over wifi'.";
  }

  lastCode = buildCode(raw);
  return lastReply;
}

void thinkFlash() {
  digitalWrite(ONBOARD_LED, HIGH);
  flashUntil = millis() + 60;
}

void updateFlash() {
  if (flashUntil > 0 && millis() > flashUntil) {
    digitalWrite(ONBOARD_LED, LOW);
    flashUntil = 0;
  }
}

void handleSerial() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) return;
  thinkFlash();
  String reply = processRequest(line);
  Serial.println();
  Serial.println("You: " + line);
  Serial.println("Nova: " + reply);
  Serial.println("----------------------------------------");
  Serial.println(lastCode);
  Serial.println("----------------------------------------");
}

String jsonEscape(String in) {
  String out = "";
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    if (c == '"') out += "\\\"";
    else if (c == '\\') out += "\\\\";
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "";
    else if (c == '\t') out += "\\t";
    else out += c;
  }
  return out;
}

void connectWifi() {
  Serial.print("Connecting to WiFi");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 20) {
    delay(500);
    tries++;
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Connected! Open your browser at: http://" + WiFi.localIP().toString());
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    Serial.println("WiFi failed. Started AP mode instead.");
    Serial.println("Connect your phone to '" + String(AP_SSID) + "' (password " + String(AP_PASSWORD) + ")");
    Serial.println("Then open: http://192.168.4.1");
  }
}

const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Nova - ESP32 Code AI</title>
<style>
  * { box-sizing: border-box; }
  body { font-family: system-ui, sans-serif; background: #0b1220; color: #e2e8f0; margin: 0; padding: 16px; }
  h1 { color: #38bdf8; font-size: 22px; }
  .card { background: #16213a; border-radius: 12px; padding: 16px; margin-bottom: 14px; }
  .row { display: flex; flex-wrap: wrap; gap: 8px; margin-top: 8px; }
  button { flex: 0 0 auto; padding: 12px 18px; border: 0; border-radius: 8px; font-size: 15px; cursor: pointer; color: white; }
  .blue { background: #2563eb; }
  .gray { background: #475569; }
  input[type=text] { flex: 1 1 auto; min-width: 200px; padding: 12px; border: 1px solid #334155; border-radius: 8px; background: #0b1220; color: #e2e8f0; font-size: 15px; }
  .code { background: #0b1220; border: 1px solid #334155; border-radius: 8px; padding: 12px; font-size: 13px; overflow-x: auto; white-space: pre-wrap; color: #a5f3fc; max-height: 480px; overflow-y: auto; }
  #reply { min-height: 20px; color: #38bdf8; }
  .hint { font-size: 13px; color: #94a3b8; }
</style>
</head>
<body>
<h1>Nova &mdash; ESP32 Code AI</h1>
<div class="card">
  <div class="row">
    <input type="text" id="q" placeholder="Ask for code: e.g. blink led, servo control, led over wifi" onkeydown="if(event.key==='Enter')ask()">
    <button class="blue" onclick="ask()">Generate</button>
  </div>
  <p class="hint">Examples: blink led &nbsp;|&nbsp; servo control &nbsp;|&nbsp; led on and off over wifi &nbsp;|&nbsp; led with button &nbsp;|&nbsp; led fade &nbsp;|&nbsp; buzzer beep &nbsp;|&nbsp; blink and servo over wifi</p>
</div>
<div class="card">
  <b>Nova says:</b>
  <div id="reply">Ready. Ask me for code.</div>
</div>
<div class="card">
  <b>Generated code</b>
  <button class="gray" onclick="copyCode()">Copy</button>
  <pre class="code" id="code">Ask for something and the code will appear here.</pre>
</div>
<script>
function ask() {
  var q = document.getElementById('q').value;
  if (!q.trim()) return;
  fetch('/gen?q=' + encodeURIComponent(q)).then(function(r) { return r.json(); }).then(function(j) {
    document.getElementById('reply').textContent = j.reply;
    document.getElementById('code').textContent = j.code;
  });
}
function copyCode() {
  var c = document.getElementById('code').textContent;
  if (navigator.clipboard) {
    navigator.clipboard.writeText(c).then(function() {
      document.getElementById('reply').textContent = 'Code copied to clipboard!';
    });
  }
}
</script>
</body>
</html>
)rawliteral";

void handleGen() {
  thinkFlash();
  if (server.hasArg("q")) {
    processRequest(server.arg("q"));
  } else {
    lastReply = "Ask me for code, e.g. 'blink led'.";
  }
  String json = "{\"reply\":\"" + jsonEscape(lastReply) + "\",\"code\":\"" + jsonEscape(lastCode) + "\"}";
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  pinMode(ONBOARD_LED, OUTPUT);
  digitalWrite(ONBOARD_LED, LOW);

  Serial.println();
  Serial.println("=== Nova: offline code-writing AI on ESP32 ===");
  connectWifi();

  server.on("/", []() { server.send(200, "text/html", PAGE); });
  server.on("/gen", HTTP_GET, handleGen);
  server.begin();

  Serial.println("Ask me for code, e.g.: blink led, servo control, led over wifi, help");
  Serial.println();
}

void loop() {
  server.handleClient();
  handleSerial();
  updateFlash();
}
