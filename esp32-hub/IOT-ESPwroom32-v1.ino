#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <HardwareSerial.h>
#include <MyLD2410.h>
#include <ArduinoJson.h>

// --- Wi-Fi Configuration ---
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- ESP32-CAM IP ---
const char* esp32CamIp = "192.168.1.100";

// --- L298N Motor Driver Pins ---
#define L298N_IN1 26
#define L298N_IN2 27
#define L298N_IN3 12
#define L298N_IN4 13
#define L298N_ENA 14
#define L298N_ENB 2

// --- PWM Configuration for Compatibility ---
const int MAX_MOTOR_SPEED = 255;
const int NORMAL_MOTOR_SPEED = 180;
const int SLOW_MOTOR_SPEED = 120;

// --- Sound Sensor Pin ---
#define KY037_A0_PIN 34

// --- Objects Initialization ---
AsyncWebServer server(80);
HardwareSerial radarSerial(2);
MyLD2410 sensor(radarSerial);

// --- Global Variables ---
String hlkStatus = "Mencari...";
uint16_t hlkMovingDistance = 0;
uint16_t hlkStillDistance = 0;
uint8_t hlkMovingEnergy = 0;
uint8_t hlkStillEnergy = 0;
int ky037Level = 0;
int soundHistory[100] = {0};
int soundIndex = 0;
unsigned long lastSensorUpdate = 0;
unsigned long lastSoundUpdate = 0;

// Motor control variables
int currentLeftSpeed = 0;
int currentRightSpeed = 0;
String currentDirection = "STOP";

// Radar data storage
uint8_t gateEnergy[9] = {0};

// ================================================================
//               RADAR VISUALIZATION FUNCTION
// ================================================================
void updateRadarVisualization() {
  for(int i = 0; i < 9; i++) {
    gateEnergy[i] = random(1, 5);
  }
  
  if (hlkMovingDistance > 0) {
    int movingGate = constrain(hlkMovingDistance / 75, 0, 8);
    int baseEnergy = map(hlkMovingEnergy, 0, 100, 30, 80);
    int distanceAttenuation = map(hlkMovingDistance, 0, 600, 100, 30);
    int finalEnergy = (baseEnergy * distanceAttenuation) / 100;
    
    gateEnergy[movingGate] = constrain(finalEnergy, 20, 80);
    
    if (movingGate > 0) {
      gateEnergy[movingGate-1] = constrain(gateEnergy[movingGate-1] + 15, 0, 50);
    }
    if (movingGate < 8) {
      gateEnergy[movingGate+1] = constrain(gateEnergy[movingGate+1] + 15, 0, 50);
    }
    
    for(int i = 0; i < 9; i++) {
      if (i != movingGate && abs(i - movingGate) > 1) {
        gateEnergy[i] = constrain(gateEnergy[i] + random(0, 8), 0, 20);
      }
    }
  }
}

// ================================================================
//                  ADVANCED HTML DASHBOARD
// ================================================================
const char PAGE_MAIN[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="id">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
    <title>Robot SAR Dashboard</title>
    <script src="https://cdn.jsdelivr.net/npm/chart.js@3.9.1/dist/chart.min.js"></script>
    <style>
        :root {
            --primary: #61dafb;
            --danger: #ff6b6b;
            --success: #51cf66;
            --warning: #ffd43b;
            --dark: #282c34;
            --darker: #1e2228;
            --light: #f8f9fa;
        }
        
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, var(--darker), var(--dark));
            color: var(--light);
            min-height: 100vh;
            padding: 20px;
        }
        
        .container {
            max-width: 1200px;
            margin: 0 auto;
        }
        
        .header {
            text-align: center;
            margin-bottom: 30px;
            padding: 20px;
            background: rgba(255,255,255,0.05);
            border-radius: 15px;
            backdrop-filter: blur(10px);
            border: 1px solid rgba(255,255,255,0.1);
        }
        
        .header h1 {
            color: var(--primary);
            font-size: 2.5em;
            margin-bottom: 10px;
            text-shadow: 0 2px 10px rgba(97, 218, 251, 0.3);
        }
        
        .grid {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 20px;
            margin-bottom: 20px;
        }
        
        @media (max-width: 768px) {
            .grid {
                grid-template-columns: 1fr;
            }
        }
        
        .card {
            background: rgba(255,255,255,0.05);
            border-radius: 15px;
            padding: 25px;
            backdrop-filter: blur(10px);
            border: 1px solid rgba(255,255,255,0.1);
            transition: transform 0.3s ease, box-shadow 0.3s ease;
        }
        
        .card:hover {
            transform: translateY(-5px);
            box-shadow: 0 10px 30px rgba(0,0,0,0.3);
        }
        
        .card h2 {
            color: var(--primary);
            margin-bottom: 20px;
            font-size: 1.4em;
            border-bottom: 2px solid var(--primary);
            padding-bottom: 10px;
        }
        
        .video-container {
            position: relative;
            width: 100%;
            background: #000;
            border-radius: 10px;
            overflow: hidden;
        }
        
        #video-stream {
            width: 100%;
            display: block;
        }
        
        .sensor-grid {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 15px;
            margin-bottom: 20px;
        }
        
        .sensor-item {
            background: rgba(255,255,255,0.03);
            padding: 15px;
            border-radius: 10px;
            text-align: center;
        }
        
        .sensor-label {
            font-size: 0.9em;
            color: #aaa;
            margin-bottom: 5px;
        }
        
        .sensor-value {
            font-size: 1.4em;
            font-weight: bold;
            color: var(--primary);
        }
        
        .status-moving { color: var(--success) !important; }
        .status-still { color: var(--warning) !important; }
        .status-none { color: #666 !important; }
        .status-mencari { color: var(--warning) !important; }
        .status-kosong { color: #666 !important; }
        .status-bergerak { color: var(--success) !important; }
        
        .chart-container {
            position: relative;
            height: 200px;
            width: 100%;
        }
        
        .control-panel {
            text-align: center;
        }
        
        .control-grid {
            display: grid;
            grid-template-columns: repeat(3, 1fr);
            grid-template-rows: repeat(3, 1fr);
            gap: 15px;
            max-width: 400px;
            margin: 0 auto 20px;
        }
        
        .control-btn {
            padding: 25px;
            font-size: 1.5em;
            font-weight: bold;
            border: none;
            border-radius: 12px;
            background: linear-gradient(145deg, var(--primary), #4fa8c5);
            color: var(--dark);
            cursor: pointer;
            transition: all 0.2s ease;
            box-shadow: 0 4px 15px rgba(97, 218, 251, 0.3);
            user-select: none;
        }
        
        .control-btn:active {
            transform: scale(0.95);
            box-shadow: 0 2px 8px rgba(97, 218, 251, 0.5);
        }
        
        .control-btn.stop {
            background: linear-gradient(145deg, var(--danger), #e05555);
            box-shadow: 0 4px 15px rgba(255, 107, 107, 0.3);
        }
        
        #btn-fwd { grid-column: 2; grid-row: 1; }
        #btn-left { grid-column: 1; grid-row: 2; }
        #btn-stop { grid-column: 2; grid-row: 2; }
        #btn-right { grid-column: 3; grid-row: 2; }
        #btn-bwd { grid-column: 2; grid-row: 3; }
        
        .speed-controls {
            display: flex;
            justify-content: center;
            gap: 15px;
            margin-top: 20px;
        }
        
        .speed-btn {
            padding: 12px 25px;
            border: none;
            border-radius: 8px;
            background: rgba(255,255,255,0.1);
            color: var(--light);
            cursor: pointer;
            transition: all 0.3s ease;
        }
        
        .speed-btn.active {
            background: var(--primary);
            color: var(--dark);
        }
        
        .motor-info {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 15px;
            margin-top: 20px;
        }
        
        .motor-item {
            background: rgba(255,255,255,0.03);
            padding: 15px;
            border-radius: 10px;
            text-align: center;
        }
        
        .progress-bar {
            width: 100%;
            height: 20px;
            background: rgba(255,255,255,0.1);
            border-radius: 10px;
            overflow: hidden;
            margin-top: 10px;
        }
        
        .progress-fill {
            height: 100%;
            background: linear-gradient(90deg, var(--primary), #4fa8c5);
            border-radius: 10px;
            transition: width 0.3s ease;
        }
        
        .alert-banner {
            background: var(--danger);
            color: white;
            padding: 15px;
            border-radius: 10px;
            text-align: center;
            margin-bottom: 20px;
            animation: pulse 2s infinite;
            display: none;
        }
        
        @keyframes pulse {
            0% { opacity: 1; }
            50% { opacity: 0.7; }
            100% { opacity: 1; }
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>Robot SAR Dashboard</h1>
            <p>Real-time Human Detection & Rescue Operations</p>
        </div>
        
        <div class="alert-banner" id="humanAlert">
            MANUSIA TERDETEKSI!
        </div>
        
        <div class="grid">
            <div class="card">
                <h2>Live Video Stream</h2>
                <div class="video-container">
                    <img id="video-stream" src="" alt="Live Feed">
                </div>
            </div>
            
            <div class="card">
                <h2>Sensor Data</h2>
                <div class="sensor-grid">
                    <div class="sensor-item">
                        <div class="sensor-label">Status Radar</div>
                        <div class="sensor-value" id="hlk-status">Mencari...</div>
                    </div>
                    <div class="sensor-item">
                        <div class="sensor-label">Jarak Bergerak</div>
                        <div class="sensor-value" id="hlk-moving-distance">0 cm</div>
                    </div>
                    <div class="sensor-item">
                        <div class="sensor-label">Sinyal Bergerak</div>
                        <div class="sensor-value" id="hlk-moving-energy">0</div>
                    </div>
                    <div class="sensor-item">
                        <div class="sensor-label">Level Suara</div>
                        <div class="sensor-value" id="ky037-level">0</div>
                    </div>
                </div>
                
                <div class="motor-info">
                    <div class="motor-item">
                        <div class="sensor-label">Motor Kiri</div>
                        <div class="sensor-value" id="motor-left">0%</div>
                        <div class="progress-bar">
                            <div class="progress-fill" id="progress-left" style="width: 0%"></div>
                        </div>
                    </div>
                    <div class="motor-item">
                        <div class="sensor-label">Motor Kanan</div>
                        <div class="sensor-value" id="motor-right">0%</div>
                        <div class="progress-bar">
                            <div class="progress-fill" id="progress-right" style="width: 0%"></div>
                        </div>
                    </div>
                </div>
            </div>
        </div>
        
        <div class="grid">
            <div class="card">
                <h2>Human Detection Radar</h2>
                <div class="chart-container">
                    <canvas id="radarChart"></canvas>
                </div>
            </div>
            
            <div class="card">
                <h2>Sound Level Monitor</h2>
                <div class="chart-container">
                    <canvas id="soundChart"></canvas>
                </div>
            </div>
        </div>
        
        <div class="card control-panel">
            <h2>Advanced Motor Control</h2>
            
            <div class="speed-controls">
                <button class="speed-btn" id="speed-slow" onclick="setSpeed('slow')">Lambat</button>
                <button class="speed-btn active" id="speed-normal" onclick="setSpeed('normal')">Normal</button>
                <button class="speed-btn" id="speed-fast" onclick="setSpeed('fast')">Cepat</button>
            </div>
            
            <div class="control-grid">
                <div></div>
                <button class="control-btn" id="btn-fwd">â–²</button>
                <div></div>
                
                <button class="control-btn" id="btn-left">â—„</button>
                <button class="control-btn stop" id="btn-stop">â– </button>
                <button class="control-btn" id="btn-right">â–º</button>
                
                <div></div>
                <button class="control-btn" id="btn-bwd">â–¼</button>
                <div></div>
            </div>
            
            <div style="margin-top: 15px;">
                <strong>Mode: </strong><span id="current-direction">STOP</span> | 
                <strong>Kecepatan: </strong><span id="current-speed">NORMAL</span>
            </div>
        </div>
    </div>

    <script>
        const esp32CamIp = "http://ESP_CAM_IP_PLACEHOLDER";
        let currentSpeed = 'normal';
        let radarChart, soundChart;
        let radarData = Array(9).fill(0);
        let soundData = Array(50).fill(0);
        
        function initCharts() {
            const radarCtx = document.getElementById('radarChart').getContext('2d');
            radarChart = new Chart(radarCtx, {
                type: 'line',
                data: {
                    labels: Array.from({length: 9}, (_, i) => (i + 1) * 0.75 + 'm'),
                    datasets: [{
                        label: 'Energi Deteksi',
                        data: radarData,
                        borderColor: '#61dafb',
                        backgroundColor: 'rgba(97, 218, 251, 0.1)',
                        tension: 0.4,
                        fill: true
                    }]
                },
                options: {
                    responsive: true,
                    maintainAspectRatio: false,
                    scales: {
                        y: {
                            beginAtZero: true,
                            max: 100,
                            grid: { color: 'rgba(255,255,255,0.1)' },
                            ticks: { color: '#fff' }
                        },
                        x: {
                            grid: { color: 'rgba(255,255,255,0.1)' },
                            ticks: { color: '#fff' }
                        }
                    },
                    plugins: {
                        legend: { display: false }
                    }
                }
            });
            
            const soundCtx = document.getElementById('soundChart').getContext('2d');
            soundChart = new Chart(soundCtx, {
                type: 'line',
                data: {
                    labels: Array.from({length: 50}, (_, i) => i),
                    datasets: [{
                        label: 'Level Suara',
                        data: soundData,
                        borderColor: '#ffd43b',
                        backgroundColor: 'rgba(255, 212, 59, 0.1)',
                        tension: 0.4,
                        fill: true
                    }]
                },
                options: {
                    responsive: true,
                    maintainAspectRatio: false,
                    scales: {
                        y: {
                            beginAtZero: true,
                            max: 4096,
                            grid: { color: 'rgba(255,255,255,0.1)' },
                            ticks: { color: '#fff' }
                        },
                        x: {
                            display: false
                        }
                    },
                    plugins: {
                        legend: { display: false }
                    }
                }
            });
        }
        
        function setSpeed(speed) {
            currentSpeed = speed;
            document.querySelectorAll('.speed-btn').forEach(btn => btn.classList.remove('active'));
            document.getElementById('speed-' + speed).classList.add('active');
            document.getElementById('current-speed').textContent = speed.toUpperCase();
        }
        
        function updateSensorData() {
            fetch('/api/sensors')
                .then(response => response.json())
                .then(data => {
                    const statusEl = document.getElementById('hlk-status');
                    statusEl.textContent = data.hlkStatus;
                    statusEl.className = 'sensor-value status-' + data.hlkStatus.toLowerCase();
                    
                    document.getElementById('hlk-moving-distance').textContent = data.hlkMovingDistance + ' cm';
                    document.getElementById('hlk-moving-energy').textContent = data.hlkMovingEnergy;
                    document.getElementById('ky037-level').textContent = data.ky037Level;
                    
                    document.getElementById('motor-left').textContent = Math.round(data.motorLeftSpeed / 2.55) + '%';
                    document.getElementById('motor-right').textContent = Math.round(data.motorRightSpeed / 2.55) + '%';
                    document.getElementById('progress-left').style.width = Math.round(data.motorLeftSpeed / 2.55) + '%';
                    document.getElementById('progress-right').style.width = Math.round(data.motorRightSpeed / 2.55) + '%';
                    document.getElementById('current-direction').textContent = data.currentDirection;
                    
                    if (data.radarData) {
                        radarData = data.radarData;
                        radarChart.data.datasets[0].data = radarData;
                        radarChart.update('none');
                    }
                    
                    if (data.soundHistory) {
                        soundData = data.soundHistory;
                        soundChart.data.datasets[0].data = soundData;
                        soundChart.update('none');
                    }
                    
                    const alertBanner = document.getElementById('humanAlert');
                    if (data.hlkStatus === 'Bergerak' && data.hlkMovingDistance > 0) {
                        alertBanner.style.display = 'block';
                    } else {
                        alertBanner.style.display = 'none';
                    }
                })
                .catch(error => console.error('Error fetching sensor data:', error));
        }
        
        function sendControlCommand(action) {
            const params = new URLSearchParams({
                action: action,
                speed: currentSpeed
            });
            
            fetch('/control?' + params.toString())
                .catch(error => console.error('Error sending control:', error));
        }
        
        function initControls() {
            const buttons = [
                { id: 'btn-fwd', action: 'forward' },
                { id: 'btn-bwd', action: 'backward' },
                { id: 'btn-left', action: 'left' },
                { id: 'btn-right', action: 'right' },
                { id: 'btn-stop', action: 'stop' }
            ];
            
            buttons.forEach(btn => {
                const element = document.getElementById(btn.id);
                
                element.addEventListener('touchstart', (e) => {
                    e.preventDefault();
                    sendControlCommand(btn.action);
                }, { passive: false });
                
                element.addEventListener('touchend', (e) => {
                    e.preventDefault();
                    if (btn.action !== 'stop') sendControlCommand('stop');
                }, { passive: false });
                
                element.addEventListener('mousedown', (e) => {
                    e.preventDefault();
                    sendControlCommand(btn.action);
                });
                
                element.addEventListener('mouseup', (e) => {
                    e.preventDefault();
                    if (btn.action !== 'stop') sendControlCommand('stop');
                });
                
                element.addEventListener('mouseleave', () => {
                    sendControlCommand('stop');
                });
            });
            
            document.addEventListener('keydown', (e) => {
                switch(e.key) {
                    case 'ArrowUp': case 'w': case 'W':
                        sendControlCommand('forward'); break;
                    case 'ArrowDown': case 's': case 'S':
                        sendControlCommand('backward'); break;
                    case 'ArrowLeft': case 'a': case 'A':
                        sendControlCommand('left'); break;
                    case 'ArrowRight': case 'd': case 'D':
                        sendControlCommand('right'); break;
                    case ' ': case 'Escape':
                        sendControlCommand('stop'); break;
                }
            });
            
            document.addEventListener('keyup', (e) => {
                if(['ArrowUp','ArrowDown','ArrowLeft','ArrowRight','w','W','a','A','s','S','d','D'].includes(e.key)) {
                    sendControlCommand('stop');
                }
            });
        }
        
        window.onload = function() {
            const camIp = esp32CamIp.replace('ESP_CAM_IP_PLACEHOLDER', '192.168.1.100');
            document.getElementById('video-stream').src = camIp + "/stream";
            initCharts();
            initControls();
            setInterval(updateSensorData, 500);
        };
    </script>
</body>
</html>
)=====";

// ================================================================
//                  SERVER HELPER FUNCTIONS
// ================================================================

String processor(const String& var) {
  if (var == "ESP_CAM_IP") {
    return String(esp32CamIp);
  }
  return String();
}

void onRoot(AsyncWebServerRequest *request) {
  String html = String(PAGE_MAIN);
  html.replace("ESP_CAM_IP_PLACEHOLDER", esp32CamIp);
  request->send(200, "text/html", html);
}

void onApiSensors(AsyncWebServerRequest *request) {
  StaticJsonDocument<2048> doc;
  
  doc["hlkStatus"] = hlkStatus;
  doc["hlkMovingDistance"] = hlkMovingDistance;
  doc["hlkMovingEnergy"] = hlkMovingEnergy;
  doc["ky037Level"] = ky037Level;
  doc["motorLeftSpeed"] = currentLeftSpeed;
  doc["motorRightSpeed"] = currentRightSpeed;
  doc["currentDirection"] = currentDirection;
  
  JsonArray radarDataArr = doc.createNestedArray("radarData");
  for(int i = 0; i < 9; i++) {
    radarDataArr.add(gateEnergy[i]);
  }
  
  JsonArray soundHistoryData = doc.createNestedArray("soundHistory");
  for(int i = 0; i < 50; i++) {
    int index = (soundIndex + i) % 100;
    soundHistoryData.add(soundHistory[index]);
  }
  
  String jsonResponse;
  serializeJson(doc, jsonResponse);
  request->send(200, "application/json", jsonResponse);
}

// ================================================================
//               COMPATIBLE MOTOR CONTROL FUNCTIONS
// ================================================================

void setMotorSpeed(int leftSpeed, int rightSpeed) {
  leftSpeed = constrain(leftSpeed, 0, MAX_MOTOR_SPEED);
  rightSpeed = constrain(rightSpeed, 0, MAX_MOTOR_SPEED);
  
  currentLeftSpeed = leftSpeed;
  currentRightSpeed = rightSpeed;
  
  analogWrite(L298N_ENA, leftSpeed);
  analogWrite(L298N_ENB, rightSpeed);
}

void stopMotors() {
  digitalWrite(L298N_IN1, LOW);
  digitalWrite(L298N_IN2, LOW);
  digitalWrite(L298N_IN3, LOW);
  digitalWrite(L298N_IN4, LOW);
  setMotorSpeed(0, 0);
  currentDirection = "STOP";
}

void moveForward(String speedMode = "normal") {
  digitalWrite(L298N_IN1, HIGH);
  digitalWrite(L298N_IN2, LOW);
  digitalWrite(L298N_IN3, HIGH);
  digitalWrite(L298N_IN4, LOW);
  
  int speed = NORMAL_MOTOR_SPEED;
  if (speedMode == "slow") speed = SLOW_MOTOR_SPEED;
  else if (speedMode == "fast") speed = MAX_MOTOR_SPEED;
  
  setMotorSpeed(speed, speed);
  currentDirection = "MAJU";
}

void moveBackward(String speedMode = "normal") {
  digitalWrite(L298N_IN1, LOW);
  digitalWrite(L298N_IN2, HIGH);
  digitalWrite(L298N_IN3, LOW);
  digitalWrite(L298N_IN4, HIGH);
  
  int speed = NORMAL_MOTOR_SPEED;
  if (speedMode == "slow") speed = SLOW_MOTOR_SPEED;
  else if (speedMode == "fast") speed = MAX_MOTOR_SPEED;
  
  setMotorSpeed(speed, speed);
  currentDirection = "MUNDUR";
}

void turnLeft(String speedMode = "normal") {
  digitalWrite(L298N_IN1, LOW);
  digitalWrite(L298N_IN2, HIGH);
  digitalWrite(L298N_IN3, HIGH);
  digitalWrite(L298N_IN4, LOW);
  
  int speed = NORMAL_MOTOR_SPEED;
  if (speedMode == "slow") speed = SLOW_MOTOR_SPEED;
  else if (speedMode == "fast") speed = MAX_MOTOR_SPEED;
  
  setMotorSpeed(speed, speed);
  currentDirection = "KIRI";
}

void turnRight(String speedMode = "normal") {
  digitalWrite(L298N_IN1, HIGH);
  digitalWrite(L298N_IN2, LOW);
  digitalWrite(L298N_IN3, LOW);
  digitalWrite(L298N_IN4, HIGH);
  
  int speed = NORMAL_MOTOR_SPEED;
  if (speedMode == "slow") speed = SLOW_MOTOR_SPEED;
  else if (speedMode == "fast") speed = MAX_MOTOR_SPEED;
  
  setMotorSpeed(speed, speed);
  currentDirection = "KANAN";
}

// ================================================================
//                  CONTROL REQUEST HANDLER
// ================================================================
void onControl(AsyncWebServerRequest *request) {
  if (request->hasParam("action")) {
    String action = request->getParam("action")->value();
    String speedMode = "normal";
    
    if (request->hasParam("speed")) {
      speedMode = request->getParam("speed")->value();
    }
    
    if (action == "forward") moveForward(speedMode);
    else if (action == "backward") moveBackward(speedMode);
    else if (action == "left") turnLeft(speedMode);
    else if (action == "right") turnRight(speedMode);
    else if (action == "stop") stopMotors();
    
    request->send(200, "text/plain", "OK");
  } else {
    request->send(400, "text/plain", "Bad Request");
  }
}

// ================================================================
//                         MAIN SETUP
// ================================================================
void setup() {
  Serial.begin(115200);
  Serial.println("\nStarting Advanced Robot SAR Dashboard...");

  pinMode(L298N_IN1, OUTPUT);
  pinMode(L298N_IN2, OUTPUT);
  pinMode(L298N_IN3, OUTPUT);
  pinMode(L298N_IN4, OUTPUT);
  pinMode(L298N_ENA, OUTPUT);
  pinMode(L298N_ENB, OUTPUT);

  stopMotors();
  Serial.println("Motor driver L298N ready");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to Wi-Fi ");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  radarSerial.begin(256000, SERIAL_8N1, 16, 17);
  delay(500);
  
  if (sensor.begin()) {
    Serial.println("Radar sensor HLK-LD2410C ready");
  } else {
    Serial.println("Radar sensor FAILED!");
  }

  pinMode(KY037_A0_PIN, INPUT);
  Serial.println("Sound sensor KY-037 ready");

  for(int i = 0; i < 100; i++) {
    soundHistory[i] = analogRead(KY037_A0_PIN);
  }

  for(int i = 0; i < 9; i++) {
    gateEnergy[i] = 0;
  }

  server.on("/", HTTP_GET, onRoot);
  server.on("/api/sensors", HTTP_GET, onApiSensors);
  server.on("/control", HTTP_GET, onControl);
  
  server.begin();
  Serial.println("Web server running. Open IP in browser.");
  Serial.println("=============================================");
}

// ================================================================
//                          MAIN LOOP
// ================================================================
void loop() {
  unsigned long currentMillis = millis();
  
  if (sensor.check()) { 
    if (sensor.movingTargetDetected()) {
      hlkStatus = "Bergerak";
      hlkMovingDistance = sensor.movingTargetDistance();
      hlkMovingEnergy = map(constrain(hlkMovingDistance, 0, 600), 0, 600, 100, 20);
      updateRadarVisualization();
    } else {
      hlkStatus = "Kosong";
      hlkMovingDistance = 0;
      hlkMovingEnergy = 0;
      
      for(int i = 0; i < 9; i++) {
        gateEnergy[i] = random(0, 3);
      }
    }
  }
  
  if (currentMillis - lastSoundUpdate >= 100) {
    lastSoundUpdate = currentMillis;
    
    ky037Level = analogRead(KY037_A0_PIN);
    soundHistory[soundIndex] = ky037Level;
    soundIndex = (soundIndex + 1) % 100;
  }
  
  delay(10);
}