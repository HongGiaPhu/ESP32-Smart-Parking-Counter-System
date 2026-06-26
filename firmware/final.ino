#include <ESP32Servo.h>
#include <WebServer.h>
#include <WiFi.h>

#define ssid "TEKY OFFICE"
#define pass "Teky@2023"

String deviceName = "ESP32 SMART PARKING COUNTER SYSTEM";


enum State{
  NONE,
  IN,
  OUT
};



String barrier = "CLOSED";

int countIn,countOut,countRejected = 0;


const int minCarIn = 5;
const int maxCarIn = 15;
const int minCarOut = 15;
const int maxCarOut = 25;


int slot = 10;
int empty;

#define TRIG_PIN 14
#define ECHO_PIN 12

Servo gate;

#define servoPin 27

State lastState=NONE;

unsigned long previousTime = 0;
unsigned long Interval = 500;

long duration;
float distanceCm;

String rgbcolor = "RED";

String lastEvent = "NONE";


String parkinginfo = "waiting";

//==================================================
WebServer server(80);

String getHtmlPage(){
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>ESP32 Smart Parking</title>
  <meta name="viewport" content="width=device-width, initial-scale=1.0">

  <style>
    * {
      box-sizing: border-box;
    }

    body {
      margin: 0;
      font-family: Arial, sans-serif;
      background: #eef2f7;
      color: #1f2937;
    }

    .container {
      max-width: 1100px;
      margin: auto;
      padding: 20px;
    }

    .header {
      margin-bottom: 20px;
    }

    .header h1 {
      margin: 0;
      font-size: 28px;
    }

    .header p {
      margin-top: 6px;
      color: #6b7280;
    }

    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(230px, 1fr));
      gap: 16px;
    }

    .card {
      background: white;
      border-radius: 16px;
      padding: 18px;
      box-shadow: 0 4px 14px rgba(0,0,0,0.08);
    }

    .main-card {
      grid-column: span 2;
    }

    .label {
      font-size: 14px;
      color: #6b7280;
      margin-bottom: 8px;
    }

    .big-number {
      font-size: 56px;
      font-weight: bold;
      margin: 0;
    }

    .value {
      font-size: 24px;
      font-weight: bold;
    }

    .row {
      display: flex;
      justify-content: space-between;
      align-items: center;
      gap: 12px;
      margin: 9px 0;
    }

    .row span:first-child {
      color: #6b7280;
    }

    .badge {
      display: inline-block;
      padding: 8px 14px;
      border-radius: 999px;
      font-weight: bold;
      color: white;
      font-size: 14px;
      min-width: 90px;
      text-align: center;
    }

    .badge-empty {
      background: #22c55e;
    }

    .badge-available {
      background: #3b82f6;
    }

    .badge-full {
      background: #ef4444;
    }

    .badge-error {
      background: #a855f7;
    }

    .badge-open {
      background: #22c55e;
    }

    .badge-closed {
      background: #64748b;
    }

    .badge-unknown {
      background: #6b7280;
    }

    .rgb-dot {
      width: 18px;
      height: 18px;
      border-radius: 50%;
      display: inline-block;
      background: #9ca3af;
      margin-right: 8px;
      vertical-align: middle;
      border: 1px solid #ddd;
    }

    .rgb-red {
      background: #ef4444;
    }

    .rgb-green {
      background: #22c55e;
    }

    .rgb-blue {
      background: #3b82f6;
    }

    .rgb-yellow {
      background: #facc15;
    }

    .progress-wrap {
      width: 100%;
      height: 18px;
      background: #e5e7eb;
      border-radius: 999px;
      overflow: hidden;
      margin-top: 14px;
    }

    .progress-bar {
      height: 100%;
      width: 0%;
      background: #3b82f6;
      transition: width 0.3s ease;
    }

    .message {
      font-size: 18px;
      font-weight: bold;
      line-height: 1.4;
    }

    .controls button {
      border: none;
      padding: 12px 16px;
      border-radius: 10px;
      cursor: pointer;
      font-weight: bold;
      margin: 4px;
      color: white;
    }

    .btn-reset {
      background: #ef4444;
    }

    .btn-open {
      background: #22c55e;
    }

    .btn-close {
      background: #334155;
    }

    .connection {
      display: none;
      padding: 12px 14px;
      margin-bottom: 16px;
      border-radius: 12px;
      background: #fee2e2;
      color: #b91c1c;
      font-weight: bold;
    }

    .connection.show {
      display: block;
    }

    .small {
      font-size: 13px;
      color: #6b7280;
      margin-top: 8px;
    }

    @media (max-width: 650px) {
      .main-card {
        grid-column: span 1;
      }

      .big-number {
        font-size: 44px;
      }
    }
  </style>
</head>

<body>
  <div class="container">
    <div class="header">
      <h1 id="deviceName">ESP32 Smart Parking</h1>
      <p>Realtime dashboard from ESP32 WebServer</p>
    </div>

    <div id="connectionStatus" class="connection">
      Lost connection to ESP32 server
    </div>

    <div class="grid">

      <div class="card main-card">
        <div class="label">Available Slots</div>
        <p id="availableSlots" class="big-number">--</p>

        <div class="row">
          <span>Current Cars</span>
          <strong id="currentCars">--</strong>
        </div>

        <div class="row">
          <span>Total Slots</span>
          <strong id="totalSlots">--</strong>
        </div>

        <div class="progress-wrap">
          <div id="occupancyBar" class="progress-bar"></div>
        </div>

        <div class="row">
          <span>Occupancy</span>
          <strong id="occupancyPercent">--%</strong>
        </div>
      </div>

      <div class="card">
        <div class="label">Parking Status</div>
        <span id="parkingStatus" class="badge badge-unknown">--</span>
        <div class="small">EMPTY / AVAILABLE / FULL</div>
      </div>

      <div class="card">
        <div class="label">Barrier Status</div>
        <span id="barrierStatus" class="badge badge-unknown">--</span>
        <div class="small">Servo gate state</div>
      </div>

      <div class="card">
        <div class="label">RGB Status</div>
        <div class="value">
          <span id="rgbDot" class="rgb-dot"></span>
          <span id="rgbStatus">--</span>
        </div>
      </div>

      <div class="card">
        <div class="label">Distance</div>
        <div class="value"><span id="distanceCm">--</span> cm</div>
      </div>

      <div class="card">
        <div class="label">Last Event</div>
        <div id="lastEvent" class="value">--</div>
      </div>

      <div class="card">
        <div class="label">Statistics</div>

        <div class="row">
          <span>Total Cars In</span>
          <strong id="totalCarsIn">--</strong>
        </div>

        <div class="row">
          <span>Total Cars Out</span>
          <strong id="totalCarsOut">--</strong>
        </div>

        <div class="row">
          <span>Rejected Entries</span>
          <strong id="rejectedEntries">--</strong>
        </div>
      </div>

      <div class="card">
        <div class="label">Device Health</div>

        <div class="row">
          <span>Sensor OK</span>
          <strong id="sensorOk">--</strong>
        </div>

        <div class="row">
          <span>WiFi RSSI</span>
          <strong id="wifiRSSI">--</strong>
        </div>

        <div class="row">
          <span>Uptime</span>
          <strong id="uptimeMS">--</strong>
        </div>
      </div>

      <div class="card main-card">
        <div class="label">System Message</div>
        <div id="message" class="message">Waiting for data...</div>
      </div>

      <div class="card main-card controls">
        <div class="label">Controls</div>
        <button class="btn-reset" onclick="handleReset()">Reset</button>
        <button class="btn-open" onclick="handleOpen()">Open Barrier</button>
        <button class="btn-close" onclick="handleClose()">Close Barrier</button>
      </div>

    </div>
  </div>

  <script>
    function setText(id, value) {
      const el = document.getElementById(id);
      if (!el) return;

      if (value === undefined || value === null || Number.isNaN(value)) {
        el.innerText = "--";
      } else {
        el.innerText = value;
      }
    }

    function toNumber(value, fallback = 0) {
      const n = Number(value);
      return Number.isFinite(n) ? n : fallback;
    }

    function formatUptime(ms) {
      ms = toNumber(ms, 0);

      let seconds = Math.floor(ms / 1000);
      let minutes = Math.floor(seconds / 60);
      let hours = Math.floor(minutes / 60);

      seconds = seconds % 60;
      minutes = minutes % 60;

      return hours + "h " + minutes + "m " + seconds + "s";
    }

    function getParkingBadgeClass(status) {
      if (status === "EMPTY") return "badge badge-empty";
      if (status === "AVAILABLE") return "badge badge-available";
      if (status === "FULL") return "badge badge-full";
      if (status === "ERROR") return "badge badge-error";
      return "badge badge-unknown";
    }

    function getBarrierBadgeClass(status) {
      if (status === "OPEN") return "badge badge-open";
      if (status === "CLOSED") return "badge badge-closed";
      return "badge badge-unknown";
    }

    function updateRgbDot(rgbStatus) {
      const dot = document.getElementById("rgbDot");
      if (!dot) return;

      dot.className = "rgb-dot";

      if (rgbStatus === "RED") dot.classList.add("rgb-red");
      else if (rgbStatus === "GREEN") dot.classList.add("rgb-green");
      else if (rgbStatus === "BLUE") dot.classList.add("rgb-blue");
      else if (rgbStatus === "YELLOW") dot.classList.add("rgb-yellow");
    }

    function showConnectionError(show) {
      const el = document.getElementById("connectionStatus");
      if (!el) return;

      if (show) el.classList.add("show");
      else el.classList.remove("show");
    }

    function updateDashboard(data) {
      console.log("DATA:", data);

      showConnectionError(false);

      const deviceName = data.deviceName;
      const uptimeMS = data.uptimeMS;
      const WiFiRSSI = data.WiFiRSSI;
      const sensorOk = data.sensorOk;

      const distanceCm = data.distanceCm;
      const totalSlots = data.totalSlots;
      const currentCars = data.currentcar;
      const availableSlots = data.availableslots;

      const parkingStatus = data.parkingStatus;
      const barrierStatus = data.barrierStatus;
      const lastEvent = data.lastEvent;

      const totalCarsIn = data.totalCarsIn;
      const totalCarsOut = data.totalCarsOut;
      const rejectedEntries = data.rejectedEntries;

      const rgbStatus = data.rgbstatus;
      const message = data.message;

      setText("deviceName", deviceName);
      setText("uptimeMS", formatUptime(uptimeMS));

      if (WiFiRSSI === undefined || WiFiRSSI === null) {
        setText("wifiRSSI", "--");
      } else {
        setText("wifiRSSI", WiFiRSSI + " dBm");
      }

      setText("sensorOk", sensorOk ? "OK" : "ERROR");

      setText("distanceCm", toNumber(distanceCm, 0).toFixed(1));
      setText("totalSlots", totalSlots);
      setText("currentCars", currentCars);
      setText("availableSlots", availableSlots);

      const parkingBadge = document.getElementById("parkingStatus");
      parkingBadge.innerText = parkingStatus || "--";
      parkingBadge.className = getParkingBadgeClass(parkingStatus);

      const barrierBadge = document.getElementById("barrierStatus");
      barrierBadge.innerText = barrierStatus || "--";
      barrierBadge.className = getBarrierBadgeClass(barrierStatus);

      setText("lastEvent", lastEvent);
      setText("totalCarsIn", totalCarsIn);
      setText("totalCarsOut", totalCarsOut);
      setText("rejectedEntries", rejectedEntries);

      setText("rgbStatus", rgbStatus);
      updateRgbDot(rgbStatus);

      setText("message", message);

      const total = toNumber(totalSlots, 0);
      const current = toNumber(currentCars, 0);

      let occupancyPercent = 0;

      if (total > 0) {
        occupancyPercent = Math.round((current / total) * 100);
      }

      if (occupancyPercent < 0) occupancyPercent = 0;
      if (occupancyPercent > 100) occupancyPercent = 100;

      document.getElementById("occupancyBar").style.width = occupancyPercent + "%";
      setText("occupancyPercent", occupancyPercent + "%");
    }

    function fetchJsonSafe(url) {
      return fetch(url)
        .then(response => response.text())
        .then(text => {
          try {
            return JSON.parse(text);
          } catch (error) {
            console.log("INVALID JSON FROM", url, text);
            return {
              ok: false,
              message: text
            };
          }
        });
    }

    function updateData() {
      fetchJsonSafe("/data")
        .then(data => {
          updateDashboard(data);
        })
        .catch(error => {
          console.log("FETCH DATA ERROR:", error);
          showConnectionError(true);
        });
    }

    function handleReset() {
      fetchJsonSafe("/reset")
        .then(reset => {
          console.log("RESET:", reset);

          setText("message", reset.message || "Reset done");

          setText("currentCars", reset.currentcar);
          setText("availableSlots", reset.availableslots);
          setText("totalCarsIn", reset.totalCarsIn);
          setText("totalCarsOut", reset.totalCarsOut);
          setText("rejectedEntries", reset.rejectedEntries);
          setText("lastEvent", reset.lastEvent || "NONE");

          const parkingBadge = document.getElementById("parkingStatus");
          parkingBadge.innerText = reset.parkingStatus || "--";
          parkingBadge.className = getParkingBadgeClass(reset.parkingStatus);

          const barrierBadge = document.getElementById("barrierStatus");
          barrierBadge.innerText = reset.barrierStatus || "--";
          barrierBadge.className = getBarrierBadgeClass(reset.barrierStatus);

          const total = toNumber(document.getElementById("totalSlots").innerText, 0);
          const current = toNumber(reset.currentcar, 0);

          let occupancyPercent = 0;

          if (total > 0) {
            occupancyPercent = Math.round((current / total) * 100);
          }

          if (occupancyPercent < 0) occupancyPercent = 0;
          if (occupancyPercent > 100) occupancyPercent = 100;

          document.getElementById("occupancyBar").style.width = occupancyPercent + "%";
          setText("occupancyPercent", occupancyPercent + "%");

          updateData();
        })
        .catch(error => {
          console.log("RESET ERROR:", error);
          setText("message", "Reset failed");
        });
    }

    function handleOpen() {
      fetchJsonSafe("/open")
        .then(data => {
          console.log("OPEN:", data);

          if (data.barrierStatus) {
            const badge = document.getElementById("barrierStatus");
            badge.innerText = data.barrierStatus;
            badge.className = getBarrierBadgeClass(data.barrierStatus);
          }

          setText("message", data.message || "Barrier opened");
          updateData();
        })
        .catch(error => {
          console.log("OPEN ERROR:", error);
          setText("message", "Open barrier failed");
        });
    }

    function handleClose() {
      fetchJsonSafe("/close")
        .then(data => {
          console.log("CLOSE:", data);

          if (data.barrierStatus) {
            const badge = document.getElementById("barrierStatus");
            badge.innerText = data.barrierStatus;
            badge.className = getBarrierBadgeClass(data.barrierStatus);
          }

          setText("message", data.message || "Barrier closed");
          updateData();
        })
        .catch(error => {
          console.log("CLOSE ERROR:", error);
          setText("message", "Close barrier failed");
        });
    }

    updateData();
    setInterval(updateData, 1000);
  </script>
</body>
</html>
  )rawliteral";

  return html;
}

void handleRoot(){
  server.send(200, "text/html", getHtmlPage());
}

bool sensorOk() {
  if(duration != 0)
    return true;
  return false;
}

bool deviceOk() {
  if((sensorOk() == true && WiFi.status() == WL_CONNECTED) && millis() >= 500)
    return true;
  return false;
}

void handleHealth() {
  String json = "{";
  json += "\"ok\":" + String(deviceOk() ? "true" : "false") + ",";
  json += "\"deviceName\":\"" + deviceName + "\",";
  json += "\"uptimeMS\":" + String(millis()) + ",";
  json += "\"WiFiRSSI\":" + String(WiFi.RSSI()) + ",";
  json += "\"sensorOk\":" + String(sensorOk() ? "true" : "false");
  json += "}";

  server.send(200, "application/json", json);
}

String message[]{
  "waiting",
  "Statistics Reset Successfully",
  "Barrier Opened",
  "Barrier Closed"
};


void handleReset(){
  empty = slot;
  countIn = 0;
  countOut = 0;
  countRejected = 0;

  lastEvent = "NONE";
  parkinginfo = "Statistic Reset Successfully";

  barrier = "CLOSED";
  gate.write(0);

  String json = "{";
  json += "\"ok\":" + String(deviceOk() ? "true" : "false") + ",";
  json += "\"message\":\"" + message[1] + "\",";
  json += "\"currentcar\":" + String(slot - empty) + ",";
  json += "\"availableslots\":" + String(empty) + ",";
  json += "\"totalCarsIn\":" + String(countIn) + ",";
  json += "\"totalCarsOut\":" + String(countOut) + ",";
  json += "\"rejectedEntries\":" + String(countRejected) + ",";
  json += "\"parkingStatus\":\"" + updateparkingStatus() + "\",";
  json += "\"barrierStatus\":\"" + barrier + "\",";
  json += "\"lastEvent\":\"" + lastEvent + "\"";
  json += "}";

  server.send(200, "application/json", json);
}

void handleConfig(){
  String json = "{";
  json += "\"totalSlots\":" + String(slot) + ",";
  json += "\"carInMinCm\":" + String(minCarIn) + ",";
  json += "\"carInMaxCm\":" + String(maxCarIn) + ",";
  json += "\"carOutMinCm\":" + String(minCarOut) + ",";
  json += "\"CarOutMaxCm\":" + String(maxCarOut) + ",";
  json += "\"sensorReadIntervalMs\":" + String(Interval) + "";
  json += "}";

  server.send(200, "application/json", json);
}

void handleOpen(){
  gate.write(90);
  barrier = "OPEN";
  String json = "{";
  json += "\"ok\":" + String(deviceOk() ? "true" : "false") + ",";
  json += "\"barrierStatus\":\"" + barrier + "\",";
  json += "\"message\":\"" + message[2] + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

void handleClose(){
  gate.write(0);
  barrier = "CLOSED";

  String json = "{";
  json += "\"ok\":" + String(deviceOk() ? "true" : "false") + ",";
  json += "\"deviceName\":\"" + deviceName + "\",";
  json += "\"barrierStatus\":\"" + barrier + "\",";
  json += "\"message\":\"" + message[3] + "\"";
  json += "}";

  server.send(200, "application/json", json);
}


void handleData(){
  String json = "{";
  json += "\"deviceName\":\"" + deviceName + "\",";
  json += "\"uptimeMS\":" + String(millis()) + ",";
  json += "\"WiFiRSSI\":" + String(WiFi.RSSI()) + ",";
  json += "\"sensorOk\":" + String(sensorOk() ? "true" : "false") + ",";
  json += "\"distanceCm\":" + String(checkDistance()) + ",";
  json += "\"totalSlots\":" + String(slot) + ",";
  json += "\"currentcar\":" + String(slot-empty) + ",";
  json += "\"availableslots\":" + String(empty) + ",";  
  json += "\"parkingStatus\":\"" + updateparkingStatus() +"\",";
  json += "\"barrierStatus\":\"" + barrier + "\",";
  json += "\"lastEvent\":\"" + lastEvent +"\",";
  json += "\"totalCarsIn\":" + String(countIn) + ",";
  json += "\"totalCarsOut\":" + String(countOut) + ",";
  json += "\"rejectedEntries\":" + String(countRejected) + ",";
  json += "\"rgbstatus\":\"" + rgbcolor + "\",";  
  json += "\"message\":\"" + parkinginfo +"\"";
  json += "}";
  server.send(200, "application/json", json);
}
//==================================================

String updateparkingStatus(){
  if(empty == slot) return "EMPTY";
  if(empty > 0) return "AVAILABLE";
  if(empty == 0) return "FULL";
  if(empty<0||empty>slot) return "ERROR";
}

void color(int r, int g, int b){
  analogWrite(2,r);
  analogWrite(0,g);
  analogWrite(4,b);
}



State checkState(float distance){
  if(distance >= minCarIn && distance < maxCarIn)
  {
    return IN;
  }
  else if (distance >= minCarOut && distance < maxCarOut)
        {
          return OUT;
        }
        else return NONE;
}


float checkDistance(){
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return 0;
  } else {
    distanceCm = duration * 0.0343 / 2;
    return distanceCm;
  }

}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);

  empty=slot;

  gate.attach(servoPin);
  gate.write(0);

  WiFi.begin(ssid,pass);
  while(WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/health", handleHealth);
  server.on("/reset", handleReset);
  server.on("/config", handleConfig);
  server.on("/open", handleOpen);
  server.on("/close", handleClose);
  server.on("/data",handleData);
  server.begin();
}

void loop() {
    server.handleClient();
    if(millis()-previousTime >= Interval)
    {
      previousTime = millis();
      State currentState = checkState(checkDistance()); 
      if(currentState != lastState){
        if (currentState == IN) 
          {
            if (empty > 0)
              {
                empty-=1;
                if(empty > 1)
                  parkinginfo = "Car has entered, " + String(empty) + " slots available";
                else parkinginfo = "Car has entered, " + String(empty) + " slot available";
                Serial.println("Xe vao");
                Serial.print(slot - empty); Serial.print("/"); Serial.println(slot);
                countIn += 1;
                gate.write(90);
                barrier = "OPEN";
                lastEvent = "CAR_IN";
              }
            else 
              {
                Serial.println("Het cho, vui long doi");
                Serial.print(slot - empty); Serial.print("/"); Serial.println(slot);
                countRejected += 1;
                barrier = "CLOSED";
                gate.write(0);
                lastEvent = "ENTRY_REJECTED";
                parkinginfo = "Entry rejected. No available slots";
              }
          }
         else if(currentState == OUT) 
                {
                  Serial.println("Xe ra");
                  if (empty < slot)
                    {
                      empty+=1;
                      countOut+=1;
                      lastEvent = "CAR_OUT";
                      parkinginfo = "Car has left, " + String(empty) + " slot available";
                      Serial.print(slot - empty); Serial.print("/"); Serial.println(slot);
                    }
                  else if (empty >= slot)
                          {
                            Serial.println("Tin hieu sai");
                            lastEvent = "EXIT_IGNORED";
                          }
                        
                }
                else {
                  Serial.println("NONE");
                  barrier = "CLOSED";
                  gate.write(0);
                } 
      lastState = currentState; 
      }
      if(empty == 0) {
        color(4095,0,0);
        rgbcolor = "RED";
      }
      else {
        color(0,4095,0);
        rgbcolor = "GREEN";
      }
    }

}