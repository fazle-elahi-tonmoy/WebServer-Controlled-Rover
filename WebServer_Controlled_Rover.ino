/*
   ESP32 Mars Rover Web Controller
   --------------------------------

   FIXED:
   - Auto sensor updates now work properly
   - Browser cache issue solved
   - Professional dark UI
   - Continuous press/release control
   - Serial debugging
   - Fixed backward button

   AP Name: MarsRover
   Password: 13511678

   Open:
   http://192.168.4.1
*/

#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <DHT.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// ======================================================
// OBJECTS
// ======================================================

WebServer server(80);

DHT dht(19, DHT11);

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  -1
);

Servo servo[4];

// ======================================================
// PINS
// ======================================================

const int servo_pin[4] = {15, 5, 18, 23};
const int motor_pin[4] = {12, 13, 14, 27};
const int led_pin[2] = {33, 25};
const int gas_pin = 34;

// ======================================================
// WIFI
// ======================================================

const char* ssid = "MarsRover";
const char* password = "13511678";

IPAddress local_ip(192, 168, 4, 1);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

// ======================================================
// VARIABLES
// ======================================================

char command = 'S';

int dir[4] = {0, 0, 0, 0};

int pos[4] = {90, 90, 90, 90};

int pos_min[4] = {0, 10, 20, 40};
int pos_max[4] = {180, 170, 160, 140};

float temp = 0;
float hum = 0;

int aqi = 0;

uint32_t sense_timer = 0;
uint32_t servo_timer = 0;

// ======================================================
// WEBPAGE
// ======================================================

String webpage() {

  String page = R"rawliteral(

<!DOCTYPE html>
<html>

<head>

<meta name="viewport" content="width=device-width, initial-scale=1.0">

<style>

*{
  margin:0;
  padding:0;
  box-sizing:border-box;
  user-select:none;
  -webkit-tap-highlight-color:transparent;
}

body{

  background:
  linear-gradient(135deg,#0f172a,#111827,#1e293b);

  font-family:Arial;
  color:white;

  min-height:100vh;
  padding:14px;
}

.container{

  display:grid;

  grid-template-columns:
  1fr 1.4fr 1fr;

  gap:14px;
}

.panel{

  background:rgba(255,255,255,0.06);

  border:1px solid rgba(255,255,255,0.15);

  border-radius:22px;

  backdrop-filter:blur(10px);

  box-shadow:
  0 8px 32px rgba(0,0,0,0.35);

  display:flex;
  align-items:center;
  justify-content:center;
}

.moveCol{

  display:flex;
  flex-direction:column;
  gap:14px;
}

.middle{

  display:flex;
  flex-direction:column;
  gap:14px;
}

.row{
  display:flex;
  gap:14px;
}

.ctrlBtn{

  flex:1;

  height:72px;

  border:none;

  border-radius:18px;

  font-size:28px;

  color:white;

  background:
  linear-gradient(145deg,#1e293b,#334155);

  box-shadow:
  0 6px 18px rgba(0,0,0,0.4);

  transition:0.08s;
}

.ctrlBtn:active{

  transform:scale(0.96);

  background:
  linear-gradient(145deg,#0f172a,#1e293b);
}

.bigPanel{

  height:320px;
}

.circle{

  width:170px;
  height:170px;

  border-radius:50%;

  display:flex;
  align-items:center;
  justify-content:center;

  font-size:90px;

  background:
  linear-gradient(145deg,#1e293b,#334155);

  box-shadow:
  inset 0 0 20px rgba(255,255,255,0.05),
  0 10px 25px rgba(0,0,0,0.5);

  transition:0.08s;
}

.circle:active{

  transform:scale(0.95);
}

.sensorRow{

  display:flex;
  gap:14px;
}

.sensor{

  flex:1;

  padding:22px;

  border-radius:20px;

  background:rgba(255,255,255,0.06);

  border:1px solid rgba(255,255,255,0.15);

  text-align:center;
}

.sensorTitle{

  font-size:28px;
  color:#cbd5e1;
}

.sensorValue{

  margin-top:18px;

  font-size:40px;

  font-weight:bold;
}

.aqi{

  padding:22px;

  border-radius:20px;

  background:rgba(255,255,255,0.06);

  border:1px solid rgba(255,255,255,0.15);

  text-align:center;
}

.aqiTitle{

  font-size:40px;
}

.aqiValue{

  margin-top:18px;

  font-size:64px;

  font-weight:bold;
}

@media(max-width:900px){

  .container{
    grid-template-columns:1fr;
  }

  .bigPanel{
    height:220px;
  }

  .circle{
    width:130px;
    height:130px;
    font-size:70px;
  }

}

</style>

</head>

<body>

<div class="container">

<!-- LEFT -->
<div class="moveCol">

  <!-- FORWARD -->
  <div class="panel bigPanel">

    <div class="circle"

      onmousedown="send('F')"
      onmouseup="send('S')"

      ontouchstart="send('F')"
      ontouchend="send('S')">

      ▲

    </div>

  </div>

  <!-- BACKWARD -->
  <div class="panel bigPanel">

    <div class="circle"

      onmousedown="send('B')"
      onmouseup="send('S')"

      ontouchstart="send('B')"
      ontouchend="send('S')">

      ▼

    </div>

  </div>

</div>

<!-- CENTER -->
<div class="middle">

  <div class="row">

    <button class="ctrlBtn"
      onmousedown="send('q')"
      onmouseup="send('x')"
      ontouchstart="send('q')"
      ontouchend="send('x')">
      Base -
    </button>

    <button class="ctrlBtn"
      onmousedown="send('Q')"
      onmouseup="send('x')"
      ontouchstart="send('Q')"
      ontouchend="send('x')">
      Base +
    </button>

  </div>

  <div class="row">

    <button class="ctrlBtn"
      onmousedown="send('w')"
      onmouseup="send('x')"
      ontouchstart="send('w')"
      ontouchend="send('x')">
      Arm 1 -
    </button>

    <button class="ctrlBtn"
      onmousedown="send('W')"
      onmouseup="send('x')"
      ontouchstart="send('W')"
      ontouchend="send('x')">
      Arm 1 +
    </button>

  </div>

  <div class="row">

    <button class="ctrlBtn"
      onmousedown="send('e')"
      onmouseup="send('x')"
      ontouchstart="send('e')"
      ontouchend="send('x')">
      Arm 2 -
    </button>

    <button class="ctrlBtn"
      onmousedown="send('E')"
      onmouseup="send('x')"
      ontouchstart="send('E')"
      ontouchend="send('E')">
      Arm 2 +
    </button>

  </div>

  <div class="row">

    <button class="ctrlBtn"
      onmousedown="send('r')"
      onmouseup="send('x')"
      ontouchstart="send('r')"
      ontouchend="send('x')">
      Grab -
    </button>

    <button class="ctrlBtn"
      onmousedown="send('R')"
      onmouseup="send('x')"
      ontouchstart="send('R')"
      ontouchend="send('x')">
      Grab +
    </button>

  </div>

  <div class="sensorRow">

    <div class="sensor">

      <div class="sensorTitle">
        TEMP
      </div>

      <div class="sensorValue">
        <span id="temp">0</span>°C
      </div>

    </div>

    <div class="sensor">

      <div class="sensorTitle">
        HUM
      </div>

      <div class="sensorValue">
        <span id="hum">0</span>%
      </div>

    </div>

  </div>

  <div class="aqi">

    <div class="aqiTitle">
      AQI
    </div>

    <div class="aqiValue" id="aqi">
      0
    </div>

  </div>

</div>

<!-- RIGHT -->
<div class="moveCol">

  <!-- LEFT -->
  <div class="panel bigPanel">

    <div class="circle"

      onmousedown="send('L')"
      onmouseup="send('S')"

      ontouchstart="send('L')"
      ontouchend="send('S')">

      ◀

    </div>

  </div>

  <!-- RIGHT -->
  <div class="panel bigPanel">

    <div class="circle"

      onmousedown="send('RoverR')"
      onmouseup="send('S')"

      ontouchstart="send('RoverR')"
      ontouchend="send('S')">

      ▶

    </div>

  </div>

</div>

</div>

<script>

function send(cmd){

  fetch("/control?cmd="+cmd);

}

// AUTO SENSOR UPDATE
setInterval(()=>{

  fetch('/sensor?t=' + Date.now(), {
    cache: "no-store"
  })

  .then(res => res.json())

  .then(data => {

    document.getElementById("temp").innerHTML = data.temp;

    document.getElementById("hum").innerHTML = data.hum;

    document.getElementById("aqi").innerHTML = data.aqi;

  });

}, 5000);

</script>

</body>
</html>

)rawliteral";

  return page;
}

// ======================================================
// SETUP
// ======================================================

void setup() {

  Serial.begin(115200);

  dht.begin();

  init_disp();

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  for (byte i = 0; i < 4; i++) {

    servo[i].setPeriodHertz(50);

    servo[i].attach(servo_pin[i]);

    servo[i].write(pos[i]);

    pinMode(motor_pin[i], OUTPUT);

    if (i < 2)
      pinMode(led_pin[i], OUTPUT);
  }

  digitalWrite(led_pin[0], 1);
  digitalWrite(led_pin[1], 0);

  // WIFI AP
  WiFi.softAPConfig(local_ip, gateway, subnet);

  bool result = WiFi.softAP(ssid, password);

  if (result)
    Serial.println("AP Started Successfully");
  else
    Serial.println("AP Failed!");

  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  // WEBPAGE
  server.on("/", []() {

    server.send(200, "text/html", webpage());
  });

  // CONTROL
  server.on("/control", handle_control);

  // SENSOR DATA
  server.on("/sensor", []() {

    String json = "{";

    json += "\"temp\":" + String(temp, 1) + ",";
    json += "\"hum\":" + String(hum, 1) + ",";
    json += "\"aqi\":" + String(aqi);

    json += "}";

    server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    server.sendHeader("Pragma", "no-cache");
    server.sendHeader("Expires", "-1");

    server.send(200, "application/json", json);
  });

  server.begin();

  Serial.println("Web Server Started");

  sense_timer = millis();
}

// ======================================================
// LOOP
// ======================================================

void loop() {

  server.handleClient();

  rover_control();

  move_servo();

  sensor_read();
}

// ======================================================
// CONTROL
// ======================================================

void handle_control() {

  if (server.hasArg("cmd")) {

    String c = server.arg("cmd");

    Serial.println();
    Serial.println("========= TOUCH EVENT =========");

    Serial.println("Incoming CMD: " + c);

    if (c == "F") {
      command = 'F';
      Serial.println("Forward");
    }

    else if (c == "B") {
      command = 'B';
      Serial.println("Backward");
    }

    else if (c == "L") {
      command = 'L';
      Serial.println("Left");
    }

    else if (c == "RoverR") {
      command = 'R';
      Serial.println("Right");
    }

    else if (c == "S") {
      command = 'S';
      Serial.println("Stop");
    }

    else if (c == "q") dir[0] = -1;
    else if (c == "Q") dir[0] = 1;

    else if (c == "w") dir[1] = -1;
    else if (c == "W") dir[1] = 1;

    else if (c == "e") dir[2] = -1;
    else if (c == "E") dir[2] = 1;

    else if (c == "r") dir[3] = -1;
    else if (c == "R") dir[3] = 1;

    else if (c == "x") {

      for (byte i = 0; i < 4; i++)
        dir[i] = 0;
    }

    Serial.print("Servo Positions: ");

    for (byte i = 0; i < 4; i++) {

      Serial.print(pos[i]);
      Serial.print(" ");
    }

    Serial.println();
    Serial.println("===============================");
  }

  server.send(200, "text/plain", "OK");
}

// ======================================================
// MOTOR CONTROL
// ======================================================

void rover_control() {

  if (command == 'F')
    motor(1, 1);

  else if (command == 'B')
    motor(-1, -1);

  else if (command == 'L')
    motor(-1, 1);

  else if (command == 'R')
    motor(1, -1);

  else if (command == 'S')
    motor(0, 0);
}

// ======================================================
// MOTOR DRIVER
// ======================================================

void motor(int a, int b) {

  digitalWrite(motor_pin[0], (a > 0));
  digitalWrite(motor_pin[1], (a < 0));

  digitalWrite(motor_pin[2], (b > 0));
  digitalWrite(motor_pin[3], (b < 0));
}

// ======================================================
// SERVO CONTROL
// ======================================================

void move_servo() {

  if (millis() - servo_timer > 15) {

    servo_timer = millis();

    for (byte i = 0; i < 4; i++) {

      if (dir[i] != 0) {

        pos[i] += dir[i];

        pos[i] = constrain(
                   pos[i],
                   pos_min[i],
                   pos_max[i]
                 );

        servo[i].write(pos[i]);
      }
    }
  }
}

// ======================================================
// SENSOR
// ======================================================

void sensor_read() {

  if (millis() - sense_timer > 5000) {

    hum = dht.readHumidity();

    temp = dht.readTemperature();

    int raw = analogRead(gas_pin);

    float percent = (raw / 4095.0) * 100.0;

    aqi = map(percent, 0, 100, 0, 300);

    Serial.println();
    Serial.println("========= SENSOR UPDATE =========");

    Serial.print("Temperature: ");
    Serial.println(temp);

    Serial.print("Humidity: ");
    Serial.println(hum);

    Serial.print("Raw MQ135: ");
    Serial.println(raw);

    Serial.print("AQI: ");
    Serial.println(aqi);

    Serial.println("=================================");

    sense_timer = millis();
  }
}

// ======================================================
// OLED
// ======================================================

void init_disp() {

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(2);

  display.setCursor(12, 10);
  display.println("MARS");

  display.setCursor(5, 38);
  display.println("ROVER");

  display.display();
}