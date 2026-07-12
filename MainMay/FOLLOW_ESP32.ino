#include <WiFi.h>
#include <WebServer.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <TinyGPS++.h>

// ================= CONFIGURATION =================
const char* ssid = "SmartBag_WiFi";
const char* password = "password123";
const char* targetDeviceName = "realme P3 Ultra 5G"; 
#define BUZZER_PIN 25

WebServer server(80);
HardwareSerial ArduinoSerial(2); 
HardwareSerial GPSserial(1);     
TinyGPSPlus gps;

// Logic Variables
volatile int globalRSSI = -115; 
volatile int rawDelta = 0;       
volatile bool autoFollow = false;
unsigned long stateTimer = 0;
bool isBagMoving = false; 

// --- NEW CONSECUTIVE COUNTERS ---
int farCount = 0;   // For F_ON (needs 3)
int nearCount = 0;  // For F_OFF (needs 2)
const int RSSI_THRESHOLD = -77;

// Buzzer & Security State
int lastWifiClients = 0;
bool bleWasFoundOnce = false; 
unsigned long lastSeenTime = 0;

// ================= WEB PAGE UI (UNTOUCHED) =================
String getHTML() {
  return R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width, initial-scale=1">
<style>
  body { font-family: sans-serif; text-align: center; background: #0a0a0a; color: #00ff00; padding: 10px; }
  .card { background: #1e1e1e; padding: 15px; border-radius: 15px; margin: 10px auto; border: 1px solid #333; max-width: 400px; }
  .val { font-size: 45px; font-weight: bold; margin: 10px 0; }
  button { padding: 20px; width: 100%; font-size: 22px; border-radius: 15px; border: none; cursor: pointer; font-weight: bold; }
  .btn-on { background: #00ff00; color: black; } .btn-off { background: #444; color: white; }
  #msg { color: #ffbb00; font-weight: bold; margin: 15px; min-height: 40px; text-transform: uppercase; }
  .gps-txt { font-family: monospace; color: #38bdf8; font-size: 14px; line-height: 1.5; }
</style>
<script>
  let lastSentHeading = 0; let smoothedHeading = 0;
  function toggle() { 
    fetch('/toggle'); 
    if(!window.compStarted){
      if (typeof DeviceOrientationEvent.requestPermission === 'function') { DeviceOrientationEvent.requestPermission(); }
      window.addEventListener('deviceorientation', (e) => {
        let h = e.webkitCompassHeading || e.alpha;
        if (h != null) {
          let diff = h - smoothedHeading;
          if (diff > 180) diff -= 360; if (diff < -180) diff += 360;
          smoothedHeading = (smoothedHeading + diff * 0.3 + 360) % 360;
        }
      });
      setInterval(() => {
        let d = Math.round(smoothedHeading - lastSentHeading);
        if (d > 180) d -= 360; if (d < -180) d += 360;
        fetch("/comp?d=" + d);
        lastSentHeading = smoothedHeading;
      }, 1000); 
      window.compStarted = true;
    }
  }
  function update() {
    fetch('/get_data').then(r => r.json()).then(d => {
      document.getElementById('rssi_val').innerText = (d.rssi <= -110) ? "LOST" : d.rssi;
      document.getElementById('comp_val').innerText = d.raw_d + "°";
      document.getElementById('gps_val').innerHTML = d.gps;
      document.getElementById('msg').innerText = d.follow ? (d.ready ? (d.moving ? "MOVING" : "WAITING") : "STABILIZING...") : "SYSTEM STANDBY";
      document.getElementById('btn').innerText = d.follow ? "STOP SYSTEM" : "START FOLLOW";
      document.getElementById('btn').className = d.follow ? "btn-off" : "btn-on";
    });
  }
  setInterval(update, 200); 
</script></head>
<body>
  <h2>🎒 SMART BAG MASTER</h2>
  <div id="msg">Ready</div>
  <button id="btn" class="btn-on" onclick="toggle()">START FOLLOW</button>
  <div class="card"><div id="rssi_val" class="val">--</div><div style="color:#555">dBm</div></div>
  <div class="card"><div style="color:#888; font-size:12px;">ROTATION</div><div id="comp_val" style="font-size:25px; color:#ffbb00;">0°</div></div>
  <div class="card"><div style="color:#888; font-size:12px;">GPS</div><div id="gps_val" class="gps-txt">Searching...</div></div>
</body></html>)rawliteral";
}

// ================= CORE 0: THE SCANNER =================
void bleTask(void * pvParameters) {
  BLEDevice::init("");
  BLEScan* pBLEScan = BLEDevice::getScan();
  pBLEScan->setActiveScan(true);
  pBLEScan->setWindow(30); 
  for(;;) { 
    BLEScanResults results = pBLEScan->start(1, false); 
    for (int i = 0; i < results.getCount(); i++) {
      if (results.getDevice(i).getName() == targetDeviceName) {
        globalRSSI = results.getDevice(i).getRSSI(); 
        lastSeenTime = millis(); 
        break;
      }
    }
    pBLEScan->clearResults();
    delay(10); 
  }
}

// ================= CORE 1: MAIN LOOP =================
void setup() {
  Serial.begin(115200);
  ArduinoSerial.begin(9600, SERIAL_8N1, 16, 17); 
  GPSserial.begin(9600, SERIAL_8N1, 4, 2);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, HIGH); delay(200); digitalWrite(BUZZER_PIN, LOW);

  WiFi.softAP(ssid, password);
  server.on("/", []() { server.send(200, "text/html", getHTML()); });
  server.on("/toggle", []() { 
    autoFollow = !autoFollow; 
    stateTimer = millis();
    farCount = 0; nearCount = 0;
    if(!autoFollow) { ArduinoSerial.print("F_OFF\n"); isBagMoving = false; digitalWrite(BUZZER_PIN, LOW); }
    server.send(200); 
  });
  server.on("/get_data", []() {
    bool ready = (millis() - stateTimer > 10000);
    String g = gps.location.isValid() ? "LAT: " + String(gps.location.lat(),5) + "<br>LNG: " + String(gps.location.lng(),5) : "Waiting for fix...";
    String json = "{\"rssi\":" + String(globalRSSI) + ",\"raw_d\":" + String(rawDelta) + ",\"follow\":" + String(autoFollow) + ",\"ready\":" + String(ready) + ",\"moving\":" + String(isBagMoving) + ",\"gps\":\"" + g + "\"}";
    server.send(200, "application/json", json);
  });
  server.on("/comp", []() {
    if (server.hasArg("d")) {
      rawDelta = server.arg("d").toInt();
      int quantized = (round(rawDelta / 15.0)) * 15;
      if (quantized != 0 && isBagMoving) {
        char dir = (quantized > 0) ? 'R' : 'L';
        ArduinoSerial.print(String(dir) + String(abs(quantized)) + "\n");
      }
    }
    server.send(200);
  });
  server.begin();
  xTaskCreatePinnedToCore(bleTask, "BLE", 10000, NULL, 1, NULL, 0);
}

void loop() {
  server.handleClient();
  while (GPSserial.available()) gps.encode(GPSserial.read());

  int currentClients = WiFi.softAPgetStationNum();
  if (currentClients != lastWifiClients) {
    digitalWrite(BUZZER_PIN, HIGH); delay(150); digitalWrite(BUZZER_PIN, LOW);
    lastWifiClients = currentClients;
  }

  // BLE Security Buzzer
  if (millis() - lastSeenTime < 2000 && globalRSSI > -100) {
    if (!bleWasFoundOnce) { 
      digitalWrite(BUZZER_PIN, HIGH); delay(100); digitalWrite(BUZZER_PIN, LOW); delay(100);
      digitalWrite(BUZZER_PIN, HIGH); delay(100); digitalWrite(BUZZER_PIN, LOW);
      bleWasFoundOnce = true;
    }
  }

  // --- UPDATED MOVEMENT LOGIC ---
  if (autoFollow && (millis() - stateTimer > 10000)) {
    if (millis() - lastSeenTime > 2000) {
      if (isBagMoving) { ArduinoSerial.print("F_OFF\n"); isBagMoving = false; }
      globalRSSI = -115;
      farCount = 0; nearCount = 0;
      if (bleWasFoundOnce) digitalWrite(BUZZER_PIN, HIGH); 
    } 
    else {
      digitalWrite(BUZZER_PIN, LOW);

      if (globalRSSI <= RSSI_THRESHOLD) {
        farCount++;
        nearCount = 0;
      } 
      else {
        nearCount++;
        farCount = 0;
      }

      if (!isBagMoving && farCount >= 3) {
        ArduinoSerial.print("F_ON\n"); 
        isBagMoving = true;
        farCount = 0;
      } 
      else if (isBagMoving && nearCount >= 2) {
        ArduinoSerial.print("F_OFF\n"); 
        isBagMoving = false;
        nearCount = 0;
      }
    }
  }
}
