#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>

const byte DNS_PORT = 53;
DNSServer dnsServer;
ESP8266WebServer server(80);

// Relay pins
const int relayPin1 = D1;
const int relayPin2 = D2;

bool relaysActive = false;
unsigned long relayOnTime = 0;
const unsigned long RELAY_DURATION = 5000; // 5 seconds

// ======= UI CSS (used in all pages) =========
const String baseStyle = 
  "<style>"
  "body {"
  "  margin: 0;"
  "  padding: 0;"
  "  font-family: 'Segoe UI', sans-serif;"
  "  display: flex;"
  "  flex-direction: column;"
  "  align-items: center;"
  "  justify-content: center;"
  "  height: 100vh;"
  "  background-color: #fff3e0;"
  "  text-align: center;"
  "}"
  "h1, h2, p { margin: 10px; }"
  "h1 { font-size: 36px; color: #ff6f00; }"
  "h2 { font-size: 32px; color: #ff6f00; }"
  "p { font-size: 22px; color: #444; }"
  ".button {"
  "  display: inline-block;"
  "  padding: 16px 32px;"
  "  background-color: #4CAF50;"
  "  color: white;"
  "  text-decoration: none;"
  "  font-size: 20px;"
  "  border-radius: 10px;"
  "  margin-top: 20px;"
  "}"
  ".button:hover { background-color: #388E3C; }"
  "</style>";

// ========== ROOT PAGE ==========
void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
                + baseStyle +
                "</head><body>"
                "<h1>Light on the Diyo</h1>"
                "<a href=\"/on\" class=\"button\">Turn ON</a>"
                "</body></html>";
  server.send(200, "text/html", html);
}

// ========== ON PAGE ==========
void handleOn() {
  if (!relaysActive) {
    Serial.println("Turning on both relays for 5 seconds");
    digitalWrite(relayPin1, HIGH);
    digitalWrite(relayPin2, HIGH);
    relaysActive = true;
    relayOnTime = millis();

    String html = "<!DOCTYPE html><html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
                  + baseStyle +
                  "<style>.button{background-color:#e53935;} .button:hover{background-color:#c62828;}</style>"
                  "</head><body>"
                  "<h2>Lighting the lamp...</h2>"
                  "<p id=\"timer\">Turning off in <span id='count'>5</span> seconds...</p>"
                  "<a href=\"/off\" class=\"button\">Turn Off Now</a>"
                  "<script>"
                  "let count = 5;"
                  "let interval = setInterval(function() {"
                  "  count--;"
                  "  if(count >= 0) {"
                  "    document.getElementById('count').textContent = count;"
                  "  } else {"
                  "    clearInterval(interval);"
                  "  }"
                  "}, 1000);"
                  "setTimeout(function(){ window.location.href = '/'; }, 5000);"
                  "</script>"
                  "</body></html>";
    server.send(200, "text/html", html);
  } else {
    server.send(200, "text/html",
                "<!DOCTYPE html><html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
                + baseStyle +
                "</head><body>"
                "<h2>The lamp is already ON.</h2><p>Redirecting...</p>"
                "<script>setTimeout(() => { window.location.href = '/'; }, 2000);</script>"
                "</body></html>");
  }
}

// ========== OFF PAGE ==========
void handleOff() {
  Serial.println("Turning off both relays");
  digitalWrite(relayPin1, LOW);
  digitalWrite(relayPin2, LOW);
  relaysActive = false;

  String html = "<!DOCTYPE html><html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
                + baseStyle +
                "</head><body>"
                "<h2>The lamp is turned off.</h2>"
                "<script>setTimeout(function(){ window.location.href = '/'; }, 2000);</script>"
                "</body></html>";
  server.send(200, "text/html", html);
}

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);

  pinMode(relayPin1, OUTPUT);
  pinMode(relayPin2, OUTPUT);
  digitalWrite(relayPin1, LOW);
  digitalWrite(relayPin2, LOW);

  WiFi.mode(WIFI_AP);
  WiFi.softAP("Diyo_Connect", "diyolight123");

  Serial.println("ESP Access Point Started!!!");
  Serial.println("IP of ESP AP is:");
  Serial.println(WiFi.softAPIP());

  dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/on", handleOn);
  server.on("/off", handleOff);
  server.onNotFound(handleRoot); // Captive portal redirect
  server.begin();

  Serial.println("Now, All is ready to light on!!!");
}

// ========== LOOP ==========
void loop() {
  dnsServer.processNextRequest();
  server.handleClient();

  if (relaysActive && millis() - relayOnTime >= RELAY_DURATION) {
    Serial.println("Turning off both relays after 5 seconds");
    digitalWrite(relayPin1, LOW);
    digitalWrite(relayPin2, LOW);
    relaysActive = false;
  }
}
