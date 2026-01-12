#include <WiFi.h>
#include <ESP32Servo.h>

// --- WiFi credentials ---
const char* ssid = "It's Me";
const char* password = "01234567890";

// --- Web server ---
WiFiServer server(80);

// --- Servo Objects ---
Servo servo1, servo2, servo3, servo4;
Servo frontWheelServos, backWheelServos;

// --- Pin Definitions ---
int servoPin1 = 14;
int servoPin2 = 15;
int servoPin3 = 16;
int servoPin4 = 19;
int frontServoPin = 17;
int backServoPin = 18;

// --- Motor Pins ---
int motorR_fwd = 26;
int motorR_bwd = 27;
int motorL_fwd = 12;
int motorL_bwd = 13;

// --- Pump Pin ---
int pumpPin = 33;

// --- Servo Angles ---
int angle1 = 0;
int angle2 = 180;
int angle3 = 0;
int angle4 = 90;
int frontWheelAngle = 90;
int backWheelAngle = 90;

// --- Swing (Servo 3) ---
bool swingActive = false;
unsigned long lastMoveTime3 = 0;
int swingDirection = 1;
int swingDelay = 25;
const int minSwingAngle3 = 30;
const int maxSwingAngle3 = 120;

// --- Sweep (Servo 4) ---
bool sweepActive = false;
unsigned long lastMoveTime4 = 0;
int sweepDirection = -1;
int sweepDelay = 20;
const int minSweepAngle4 = 30;
const int maxSweepAngle4 = 120;

// --- Movement State ---
bool movingForward = false;
bool movingBackward = false;

// --- Stop motors ---
void stopMotors() {
  digitalWrite(motorL_fwd, LOW);
  digitalWrite(motorL_bwd, LOW);
  digitalWrite(motorR_fwd, LOW);
  digitalWrite(motorR_bwd, LOW);
  movingForward = false;
  movingBackward = false;
}

// --- Smooth servo movement ---
void moveServoSmoothly(Servo &servo, int &currentAngle, int targetAngle) {
  int step = (targetAngle > currentAngle) ? 1 : -1;
  for (int pos = currentAngle; pos != targetAngle; pos += step) {
    servo.write(pos);
    delay(10);
  }
  currentAngle = targetAngle;
}

void setup() {
  Serial.begin(115200);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  servo1.attach(servoPin1);
  servo2.attach(servoPin2);
  servo3.attach(servoPin3);
  servo4.attach(servoPin4);
  frontWheelServos.attach(frontServoPin);
  backWheelServos.attach(backServoPin);

  servo1.write(angle1);
  servo2.write(angle2);
  servo3.write(angle3);
  servo4.write(angle4);
  frontWheelServos.write(frontWheelAngle);
  backWheelServos.write(backWheelAngle);

  pinMode(motorR_fwd, OUTPUT);
  pinMode(motorR_bwd, OUTPUT);
  pinMode(motorL_fwd, OUTPUT);
  pinMode(motorL_bwd, OUTPUT);
  pinMode(pumpPin, OUTPUT);
  digitalWrite(pumpPin, LOW);
  stopMotors();

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ Connected!");
  Serial.println("🌐 IP: " + WiFi.localIP().toString());
  server.begin();
}

void loop() {
  // --- Swing (Servo 3) ---
  if (swingActive) {
    unsigned long now = millis();
    if (now - lastMoveTime3 > swingDelay) {
      lastMoveTime3 = now;
      angle3 += swingDirection;
      if (angle3 >= maxSwingAngle3) swingDirection = -1;
      else if (angle3 <= minSwingAngle3) swingDirection = 1;
      servo3.write(angle3);
    }
  }

  // --- Sweep (Servo 4) ---
  if (sweepActive) {
    unsigned long now = millis();
    if (now - lastMoveTime4 > sweepDelay) {
      lastMoveTime4 = now;
      angle4 += sweepDirection;
      if (angle4 <= minSweepAngle4) sweepDirection = 1;
      else if (angle4 >= maxSweepAngle4) sweepDirection = -1;
      servo4.write(angle4);
    }
  }

  WiFiClient client = server.available();
  if (!client) return;

  String req = "";
  while (client.connected()) {
    if (client.available()) {
      char c = client.read();
      req += c;
      if (c == '\n' && req.endsWith("\r\n\r\n")) break;
    }
  }

  // --- Movement Controls (toggle style) ---
  if (req.indexOf("GET /F") >= 0) {
    if (!movingForward) {
      stopMotors();
      digitalWrite(motorL_fwd, HIGH);
      digitalWrite(motorR_fwd, HIGH);
      movingForward = true;
      movingBackward = false;
    } else {
      stopMotors();
    }
  }

  if (req.indexOf("GET /B") >= 0) {
    if (!movingBackward) {
      stopMotors();
      digitalWrite(motorL_bwd, HIGH);
      digitalWrite(motorR_bwd, HIGH);
      movingBackward = true;
      movingForward = false;
    } else {
      stopMotors();
    }
  }

  if (req.indexOf("GET /S") >= 0) stopMotors();

  // --- Pump toggle ---
  if (req.indexOf("GET /P") >= 0) {
    digitalWrite(pumpPin, !digitalRead(pumpPin));
  }

  // --- Servo manual control ---
  if (req.indexOf("/servo1?angle=") >= 0)
    {int v=req.substring(req.indexOf("angle=")+6).toInt(); angle1=constrain(v,0,180); servo1.write(angle1);}
  if (req.indexOf("/servo2?angle=") >= 0)
    {int v=req.substring(req.indexOf("angle=")+6).toInt(); angle2=constrain(v,0,180); servo2.write(angle2);}
  if (req.indexOf("/servo3?angle=") >= 0)
    {int v=req.substring(req.indexOf("angle=")+6).toInt(); angle3=constrain(v,0,180); servo3.write(angle3);}
  if (req.indexOf("/servo4?angle=") >= 0)
    {int v=req.substring(req.indexOf("angle=")+6).toInt(); angle4=constrain(v,0,180); servo4.write(angle4);}
  if (req.indexOf("/front_wheels?angle=") >= 0)
    {int v=req.substring(req.indexOf("angle=")+6).toInt(); frontWheelAngle=constrain(v,0,180); frontWheelServos.write(frontWheelAngle);}
  if (req.indexOf("/back_wheels?angle=") >= 0)
    {int v=req.substring(req.indexOf("angle=")+6).toInt(); backWheelAngle=constrain(v,0,180); backWheelServos.write(backWheelAngle);}

  // --- Swing & Sweep Toggles ---
  if (req.indexOf("/swing?state=on") >= 0) swingActive = true;
  if (req.indexOf("/swing?state=off") >= 0) { swingActive = false; moveServoSmoothly(servo3, angle3, 90); }
  if (req.indexOf("/sweep?state=on") >= 0) sweepActive = true;
  if (req.indexOf("/sweep?state=off") >= 0) { sweepActive = false; moveServoSmoothly(servo4, angle4, 90); }

  // --- Reset ---
  if (req.indexOf("/reset") >= 0) {
    moveServoSmoothly(servo1, angle1, 0);
    moveServoSmoothly(servo2, angle2, 180);
    moveServoSmoothly(servo3, angle3, 0);
    moveServoSmoothly(servo4, angle4, 90);
    stopMotors();
  }

  // --- Web Page ---
  client.println("HTTP/1.1 200 OK");
  client.println("Content-type:text/html\nConnection: close\n");
  client.println("<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1'>");
  client.println("<style>body{text-align:center;font-family:sans-serif;background:#111;color:white;}input{width:80%;margin:10px;}button{padding:10px 20px;margin:5px;font-size:18px;border:none;border-radius:10px;cursor:pointer;}button:active{opacity:0.7;}#stop{background:#dc3545;}#fwd{background:#28a745;}#bwd{background:#007bff;}#pump{background:#ffc107;}</style>");
  client.println("<script>function updateServo(id,v){fetch('/'+id+'?angle='+v);}function sendCmd(c){fetch('/'+c);}function toggleSwing(chk){fetch('/swing?state='+(chk.checked?'on':'off'));}function toggleSweep(chk){fetch('/sweep?state='+(chk.checked?'on':'off'));}function resetServos(){fetch('/reset');}</script>");
  client.println("</head><body><h2>🚙 Rover Control Panel</h2>");
  client.println("<button id='fwd' onclick=\"sendCmd('F')\">▲ Forward</button>");
  client.println("<button id='bwd' onclick=\"sendCmd('B')\">▼ Backward</button>");
  client.println("<button id='stop' onclick=\"sendCmd('S')\">🟥 STOP</button>");
  client.println("<h3>Front Wheels</h3><input type='range' min='0' max='180' value='"+String(frontWheelAngle)+"' oninput='updateServo(\"front_wheels\",this.value)'>");
  client.println("<h3>Back Wheels</h3><input type='range' min='0' max='180' value='"+String(backWheelAngle)+"' oninput='updateServo(\"back_wheels\",this.value)'>");
  client.println("<h3>Servo 1</h3><input type='range' min='0' max='180' value='"+String(angle1)+"' oninput='updateServo(\"servo1\",this.value)'>");
  client.println("<h3>Servo 2</h3><input type='range' min='0' max='180' value='"+String(angle2)+"' oninput='updateServo(\"servo2\",this.value)'>");
  client.println("<h3>Servo 3 (Swing 30°–120°)</h3><input type='range' min='0' max='180' value='"+String(angle3)+"' oninput='updateServo(\"servo3\",this.value)'><br><label><input type='checkbox' onchange='toggleSwing(this)'> Swing Mode</label>");
  client.println("<h3>Servo 4 (Sweep 120°–30°)</h3><input type='range' min='0' max='180' value='"+String(angle4)+"' oninput='updateServo(\"servo4\",this.value)'><br><label><input type='checkbox' onchange='toggleSweep(this)'> Sweep Mode</label>");
  client.println("<br><button id='pump' onclick=\"sendCmd('P')\">💧 Toggle Pump</button>");
  client.println("<br><br><button onclick='resetServos()'>🔄 Reset Frame</button>");
  client.println("</body></html>");

  client.stop();
}
