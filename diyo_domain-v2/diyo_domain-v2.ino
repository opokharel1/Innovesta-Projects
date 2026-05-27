#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>

const byte DNS_PORT = 53;
DNSServer dnsServer;
ESP8266WebServer server(80);

const int relayPin1 = D1;
const int relayPin2 = D2;
bool relaysActive = false;
unsigned long relayOnTime = 0;
const unsigned long RELAY_DURATION = 30000;

const String baseStyle =
  "<style>"
  "body{margin:0;padding:0;font-family:'Segoe UI',sans-serif;"
  "display:flex;flex-direction:column;align-items:center;"
  "justify-content:center;min-height:100vh;"
  "background:#fff3e0;text-align:center;}"
  "h1,h2,p{margin:8px;}"
  "h1{font-size:36px;color:#ff6f00;font-weight:bold;}"
  "h2{font-size:32px;color:#ff6f00;font-weight:bold;}"
  "p{font-size:22px;color:#444;}"
  ".btn{display:inline-block;padding:16px 32px;background:#4CAF50;"
  "color:#fff;text-decoration:none;font-size:20px;border-radius:10px;margin-top:20px;}"
  ".btn:hover{background:#388E3C;}"
  ".btn-r{background:#e53935;}.btn-r:hover{background:#c62828;}"
  "</style>";

// ========== ROOT SVG: matchbox + 3 dancing sticks ==========
// Matchbox on right, scratch surface on its left face.
// Sticks are horizontal, red tips pointing RIGHT toward the scratch surface.
const String rootSVG =
  "<svg viewBox='0 0 340 220' style='width:300px;height:auto;display:block;margin:0 auto 16px'>"
  "<defs><style>"
  ".m,.m2,.m3{transform-box:fill-box;transform-origin:50% 50%;}"
  ".m{animation:d 1.4s ease-in-out infinite alternate;}"
  ".m2{animation:d 1.4s ease-in-out infinite alternate;animation-delay:.5s;}"
  ".m3{animation:d 1.4s ease-in-out infinite alternate;animation-delay:1s;}"
  "@keyframes d{0%{transform:rotate(-8deg) translateY(-5px);}100%{transform:rotate(8deg) translateY(5px);}}"
  "</style></defs>"
  "<rect x='172' y='68' width='140' height='94' rx='6' fill='#C4922A'/>"
  "<rect x='177' y='73' width='130' height='84' rx='4' fill='#D4A850'/>"
  "<rect x='177' y='73' width='130' height='13' rx='2' fill='#A0720E' opacity='.5'/>"
  "<rect x='177' y='150' width='130' height='13' rx='2' fill='#A0720E' opacity='.5'/>"
  "<rect x='162' y='70' width='13' height='90' rx='3' fill='#7B4F15'/>"
  "<line x1='163' y1='78' x2='174' y2='78' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='84' x2='174' y2='84' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='90' x2='174' y2='90' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='96' x2='174' y2='96' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='102' x2='174' y2='102' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='108' x2='174' y2='108' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='114' x2='174' y2='114' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='120' x2='174' y2='120' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='126' x2='174' y2='126' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='132' x2='174' y2='132' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='138' x2='174' y2='138' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='144' x2='174' y2='144' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='150' x2='174' y2='150' stroke='#5A3808' stroke-width='.9'/>"
  "<line x1='163' y1='156' x2='174' y2='156' stroke='#5A3808' stroke-width='.9'/>"
  "<g class='m'>"
  "<rect x='38' y='96' width='116' height='8' rx='4' fill='#D4B896'/>"
  "<ellipse cx='149' cy='100' rx='9' ry='5.5' fill='#5E1400'/>"
  "<ellipse cx='157' cy='100' rx='6' ry='4.5' fill='#CC2200'/>"
  "</g>"
  "<g class='m2'>"
  "<rect x='28' y='116' width='126' height='8' rx='4' fill='#D4B896'/>"
  "<ellipse cx='149' cy='120' rx='9' ry='5.5' fill='#5E1400'/>"
  "<ellipse cx='157' cy='120' rx='6' ry='4.5' fill='#CC2200'/>"
  "</g>"
  "<g class='m3'>"
  "<rect x='38' y='136' width='116' height='8' rx='4' fill='#D4B896'/>"
  "<ellipse cx='149' cy='140' rx='9' ry='5.5' fill='#5E1400'/>"
  "<ellipse cx='157' cy='140' rx='6' ry='4.5' fill='#CC2200'/>"
  "</g>"
  "</svg>";

// ========== ON SVG: horizontal matchstick, vertical flame ==========
// Stick is horizontal, red tip on LEFT, flame rises vertically from tip.
// Whole assembly sways gently. Flame flickers independently.
const String onSVG =
  "<svg viewBox='0 0 380 240' style='width:320px;height:auto;display:block;margin:0 auto 16px'>"
  "<defs><style>"
  ".mg{animation:sw 3s ease-in-out infinite;transform-box:fill-box;transform-origin:50% 50%;}"
  ".fg{animation:fk .45s ease-in-out infinite alternate;transform-box:fill-box;transform-origin:50% 100%;}"
  "@keyframes sw{0%,100%{transform:rotate(-2.5deg);}50%{transform:rotate(2.5deg);}}"
  "@keyframes fk{0%{transform:scaleX(.85) scaleY(1.06);}100%{transform:scaleX(1.1) scaleY(.92);}}"
  "</style></defs>"
  "<g class='mg'>"
  "<rect x='127' y='178' width='160' height='8' rx='4' fill='#D4B896'/>"
  "<rect x='127' y='178' width='22' height='8' rx='4' fill='#4A2800'/>"
  "<ellipse cx='135' cy='182' rx='10' ry='6' fill='#3A1200'/>"
  "<ellipse cx='127' cy='182' rx='7' ry='5.5' fill='#AA1A00'/>"
  "<g class='fg'>"
  "<path d='M112,179 C102,162 99,142 107,124 C111,108 113,94 115,82 C117,94 119,108 123,124 C127,142 124,163 128,178Z' fill='#FF4400'/>"
  "<path d='M114,179 C107,165 105,148 111,133 C114,120 116,108 117,97 C118,108 120,120 123,133 C127,148 125,165 127,178Z' fill='#FF7700'/>"
  "<path d='M116,179 C111,168 110,154 114,142 C117,132 118,122 118,112 C119,122 120,132 122,142 C126,154 125,168 126,178Z' fill='#FFCC00'/>"
  "<path d='M117,179 C114,170 113,160 116,151 C118,143 118,135 118,127 C119,135 120,143 121,151 C124,160 123,170 124,178Z' fill='#FFF5CC' opacity='.8'/>"
  "</g>"
  "</g>"
  "</svg>";

// ========== OFF SVG: horizontal burnt matchstick, smoke rising ==========
// Stick horizontal, burnt (black) tip on LEFT, smoke wisps rise vertically.
const String offSVG =
  "<svg viewBox='0 0 380 240' style='width:320px;height:auto;display:block;margin:0 auto 16px'>"
  "<defs><style>"
  ".sk{animation:sr 2.4s ease-out infinite;}"
  ".sk2{animation:sr 2.4s ease-out infinite;animation-delay:.8s;}"
  ".sk3{animation:sr 2.4s ease-out infinite;animation-delay:1.6s;}"
  "@keyframes sr{0%{opacity:0;transform:translateY(0);}15%{opacity:.65;}100%{opacity:0;transform:translateY(-72px);}}"
  "</style></defs>"
  "<rect x='127' y='178' width='158' height='8' rx='4' fill='#D4B896'/>"
  "<rect x='127' y='178' width='36' height='8' rx='4' fill='#1E1E1E'/>"
  "<ellipse cx='135' cy='182' rx='10' ry='6' fill='#1A1A1A'/>"
  "<ellipse cx='127' cy='182' rx='7' ry='5' fill='#2A2A2A'/>"
  "<path d='M121,178 C115,165 124,152 117,140 C110,128 119,116 112,104' stroke='#AAAAAA' stroke-width='3.5' fill='none' stroke-linecap='round' class='sk'/>"
  "<path d='M127,178 C134,165 123,151 130,139 C137,127 126,114 133,102' stroke='#BBBBBB' stroke-width='2.8' fill='none' stroke-linecap='round' class='sk2'/>"
  "<path d='M118,178 C111,163 121,149 114,137 C107,125 117,111 110,99' stroke='#999999' stroke-width='2' fill='none' stroke-linecap='round' class='sk3'/>"
  "</svg>";

// ========== ROOT PAGE ==========
void handleRoot() {
  String html = "<!DOCTYPE html><html><head>"
                "<meta name='viewport' content='width=device-width,initial-scale=1.0'>"
                + baseStyle +
                "</head><body>"
                + rootSVG +
                "<h1>Light the Diyo</h1>"
                "<a href='/on' class='btn'>Turn ON</a>"
                "</body></html>";
  server.send(200, "text/html", html);
}

// ========== ON PAGE ==========
void handleOn() {
  if (!relaysActive) {
    Serial.println("Turning on both relays for 30 seconds");
    digitalWrite(relayPin1, HIGH);
    digitalWrite(relayPin2, HIGH);
    relaysActive = true;
    relayOnTime = millis();

    String html = "<!DOCTYPE html><html><head>"
                  "<meta name='viewport' content='width=device-width,initial-scale=1.0'>"
                  + baseStyle +
                  "</head><body>"
                  + onSVG +
                  "<h2>Lighting the lamp...</h2>"
                  "<p>Turning off in <span id='c'>30</span> seconds...</p>"
                  "<a href='/off' class='btn btn-r'>Turn Off Now</a>"
                  "<script>"
                  "let n=30;"
                  "let iv=setInterval(()=>{"
                  "n--;if(n>=0)document.getElementById('c').textContent=n;"
                  "else clearInterval(iv);"
                  "},1000);"
                  "setTimeout(()=>window.location.href='/',30000);"
                  "</script>"
                  "</body></html>";
    server.send(200, "text/html", html);
  } else {
    server.send(200, "text/html",
                "<!DOCTYPE html><html><head>"
                "<meta name='viewport' content='width=device-width,initial-scale=1.0'>"
                + baseStyle +
                "</head><body>"
                "<h2>Lamp is already ON.</h2>"
                "<script>setTimeout(()=>window.location.href='/',2000);</script>"
                "</body></html>");
  }
}

// ========== OFF PAGE ==========
void handleOff() {
  Serial.println("Turning off both relays");
  digitalWrite(relayPin1, LOW);
  digitalWrite(relayPin2, LOW);
  relaysActive = false;

  String html = "<!DOCTYPE html><html><head>"
                "<meta name='viewport' content='width=device-width,initial-scale=1.0'>"
                + baseStyle +
                "</head><body>"
                + offSVG +
                "<h2>The lamp is turned off.</h2>"
                "<script>setTimeout(()=>window.location.href='/',3500);</script>"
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
  server.onNotFound(handleRoot);
  server.begin();

  Serial.println("Now, All is ready to light on!!!");
}

// ========== LOOP ==========
void loop() {
  dnsServer.processNextRequest();
  server.handleClient();

  if (relaysActive && millis() - relayOnTime >= RELAY_DURATION) {
    Serial.println("Turning off both relays after 30 seconds");
    digitalWrite(relayPin1, LOW);
    digitalWrite(relayPin2, LOW);
    relaysActive = false;
  }
}
