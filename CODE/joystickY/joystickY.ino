
/*
  Project: ESP32 Wi-Fi Joystick RC Car
  Controller: ESP32
  Motor Driver: MX1508
  Control: Web-based virtual joystick
  Access Point: ESP32_Joystick_Car
  Default URL: http://192.168.4.1

  Motor connections:
  IN1 -> GPIO 25
  IN2 -> GPIO 26
  IN3 -> GPIO 27
  IN4 -> GPIO 14
*/

#include <WiFi.h>
#include <WebServer.h>

const char* AP_SSID = "ESP32_Joystick_Car";
const char* AP_PASSWORD = "12345678";

WebServer server(80);

// MX1508 motor driver pins
#define IN1 25
#define IN2 26
#define IN3 27
#define IN4 14

// PWM settings for ESP32 Arduino Core 2.x
const int PWM_FREQ = 1000;
const int PWM_RESOLUTION = 8;

const int CH_IN1 = 0;
const int CH_IN2 = 1;
const int CH_IN3 = 2;
const int CH_IN4 = 3;

int motorSpeed = 180;

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32 Joystick RC Car</title>
<style>
*{box-sizing:border-box}
body{
  margin:0;background:#08111f;color:#eaf3ff;
  font-family:Arial,sans-serif;text-align:center
}
header{padding:20px;background:#101d30;border-bottom:1px solid #263b57}
h1{font-size:23px;margin:0;color:#58d7ff}
p{color:#a9bdd5}
.panel{
  max-width:500px;margin:18px auto;padding:18px;
  background:#101d30;border:1px solid #263b57;border-radius:18px
}
#joystick{
  width:260px;height:260px;max-width:80vw;max-height:80vw;
  margin:20px auto;position:relative;border-radius:50%;
  background:radial-gradient(circle,#1b3854,#0b1728);
  border:3px solid #315474;touch-action:none;
  box-shadow:inset 0 0 25px #0008
}
#stick{
  width:86px;height:86px;position:absolute;left:50%;top:50%;
  transform:translate(-50%,-50%);border-radius:50%;
  background:linear-gradient(145deg,#67e5ff,#1788dc);
  border:3px solid #b8f3ff;box-shadow:0 0 20px #26baff88;
  pointer-events:none
}
label{display:block;margin:12px}
input[type=range]{width:90%;accent-color:#35caff}
button{
  border:0;border-radius:10px;padding:12px 20px;
  color:white;background:#1679c7;font-weight:bold;cursor:pointer
}
.stop{background:#d9364f}
#status{color:#55e6a5;font-weight:bold}
.small{font-size:12px;color:#9cb0c8}
</style>
</head>
<body>
<header>
  <h1>ESP32 JOYSTICK RC CAR</h1>
  <p>Wireless motion control dashboard</p>
</header>

<div class="panel">
  <h3>Virtual Joystick</h3>
  <div id="joystick">
    <div id="stick"></div>
  </div>
  <p id="direction">Direction: STOP</p>
  <p id="status">Connected to dashboard</p>
  <label>Motor Speed: <span id="speedValue">180</span>/255</label>
  <input id="speed" type="range" min="0" max="255" value="180">
  <br><br>
  <button class="stop" onclick="emergencyStop()">STOP</button>
  <p class="small">Drag the joystick to move. Release it to stop.</p>
</div>

<script>
const pad = document.getElementById('joystick');
const stick = document.getElementById('stick');
const directionText = document.getElementById('direction');
const statusText = document.getElementById('status');
const speedSlider = document.getElementById('speed');
const speedValue = document.getElementById('speedValue');

let active = false;
let lastCommand = '';
let sendTimer = null;

function sendCommand(x, y) {
  const speed = Number(speedSlider.value);
  const deadzone = 0.18;
  let command = 'stop';

  if (Math.abs(x) < deadzone && Math.abs(y) < deadzone) {
    command = 'stop';
  } else if (Math.abs(y) >= Math.abs(x)) {
    command = y < 0 ? 'forward' : 'backward';
  } else {
    command = x < 0 ? 'left' : 'right';
  }

  // Diagonal movement uses a combined command.
  if (Math.abs(x) >= deadzone && Math.abs(y) >= deadzone) {
    if (y < 0 && x < 0) command = 'forward-left';
    else if (y < 0 && x > 0) command = 'forward-right';
    else if (y > 0 && x < 0) command = 'backward-left';
    else if (y > 0 && x > 0) command = 'backward-right';
  }

  directionText.textContent =
    'Direction: ' + command.toUpperCase().replaceAll('-', ' ');

  const request = command + '&speed=' + speed;

  if (request !== lastCommand) {
    lastCommand = request;
    fetch('/move?dir=' + command + '&speed=' + speed)
      .then(() => statusText.textContent = 'Command sent')
      .catch(() => statusText.textContent = 'Connection error');
  }
}

function updateJoystick(event) {
  const rect = pad.getBoundingClientRect();
  const cx = rect.left + rect.width / 2;
  const cy = rect.top + rect.height / 2;
  const maxRadius = rect.width * 0.34;

  let dx = event.clientX - cx;
  let dy = event.clientY - cy;

  const distance = Math.hypot(dx, dy);
  if (distance > maxRadius) {
    dx = dx / distance * maxRadius;
    dy = dy / distance * maxRadius;
  }

  stick.style.left = (50 + dx / rect.width * 100) + '%';
  stick.style.top = (50 + dy / rect.height * 100) + '%';

  sendCommand(dx / maxRadius, dy / maxRadius);
}

function resetJoystick() {
  active = false;
  stick.style.left = '50%';
  stick.style.top = '50%';
  lastCommand = '';
  directionText.textContent = 'Direction: STOP';
  fetch('/move?dir=stop&speed=' + speedSlider.value).catch(() => {});
}

pad.addEventListener('pointerdown', event => {
  active = true;
  pad.setPointerCapture(event.pointerId);
  updateJoystick(event);
});

pad.addEventListener('pointermove', event => {
  if (active) updateJoystick(event);
});

pad.addEventListener('pointerup', resetJoystick);
pad.addEventListener('pointercancel', resetJoystick);
pad.addEventListener('lostpointercapture', resetJoystick);

speedSlider.addEventListener('input', () => {
  speedValue.textContent = speedSlider.value;
  lastCommand = '';
});

function emergencyStop() {
  resetJoystick();
  fetch('/move?dir=stop&speed=' + speedSlider.value).catch(() => {});
}
</script>
</body>
</html>
)rawliteral";

void setMotor(int chA, int chB, int speedValue) {
  speedValue = constrain(speedValue, -255, 255);

  if (speedValue > 0) {
    ledcWrite(chA, speedValue);
    ledcWrite(chB, 0);
  } else if (speedValue < 0) {
    ledcWrite(chA, 0);
    ledcWrite(chB, -speedValue);
  } else {
    ledcWrite(chA, 0);
    ledcWrite(chB, 0);
  }
}

void stopCar() {
  setMotor(CH_IN1, CH_IN2, 0);
  setMotor(CH_IN3, CH_IN4, 0);
}

void moveCar(String direction, int speedValue) {
  speedValue = constrain(speedValue, 0, 255);

  int left = 0;
  int right = 0;

  if (direction == "forward") {
    left = speedValue;
    right = speedValue;
  } else if (direction == "backward") {
    left = -speedValue;
    right = -speedValue;
  } else if (direction == "left") {
    left = -speedValue;
    right = speedValue;
  } else if (direction == "right") {
    left = speedValue;
    right = -speedValue;
  } else if (direction == "forward-left") {
    left = speedValue / 2;
    right = speedValue;
  } else if (direction == "forward-right") {
    left = speedValue;
    right = speedValue / 2;
  } else if (direction == "backward-left") {
    left = -speedValue / 2;
    right = -speedValue;
  } else if (direction == "backward-right") {
    left = -speedValue;
    right = -speedValue / 2;
  }

  setMotor(CH_IN1, CH_IN2, left);
  setMotor(CH_IN3, CH_IN4, right);
}

void handleMove() {
  String direction = server.arg("dir");
  int speedValue = server.hasArg("speed")
                     ? server.arg("speed").toInt()
                     : motorSpeed;

  speedValue = constrain(speedValue, 0, 255);

  moveCar(direction, speedValue);

  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);

  ledcSetup(CH_IN1, PWM_FREQ, PWM_RESOLUTION);
  ledcSetup(CH_IN2, PWM_FREQ, PWM_RESOLUTION);
  ledcSetup(CH_IN3, PWM_FREQ, PWM_RESOLUTION);
  ledcSetup(CH_IN4, PWM_FREQ, PWM_RESOLUTION);

  ledcAttachPin(IN1, CH_IN1);
  ledcAttachPin(IN2, CH_IN2);
  ledcAttachPin(IN3, CH_IN3);
  ledcAttachPin(IN4, CH_IN4);

  stopCar();

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);

  Serial.println();
  Serial.println("ESP32 Joystick RC Car");
  Serial.print("Connect to Wi-Fi: ");
  Serial.println(AP_SSID);
  Serial.print("Open: http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", webpage);
  });

  server.on("/move", HTTP_GET, handleMove);

  server.on("/stop", HTTP_GET, []() {
    stopCar();
    server.send(200, "text/plain", "STOPPED");
  });

  server.begin();
}

void loop() {
  server.handleClient();
}
