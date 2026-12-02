/*
 * WiFi Voting Machine with Customizable Names
 * Change candidate names directly from the website!
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <ESPmDNS.h>

// ===== WiFi Configuration =====
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// ===== Pin Definitions =====
#define SWITCH1 4
#define SWITCH2 5
#define SWITCH3 18
#define SWITCH4 19
#define SWITCH5 21
#define SWITCH6 22

#define LED1 13
#define LED2 14
#define LED3 26
#define LED4 27
#define LED5 33
#define LED6 32

#define BUZZER 23

// ===== Constants =====
const int NUM_CANDIDATES = 6;
const unsigned long VOTE_TIME_LIMIT = 30000;
const unsigned long DEBOUNCE_DELAY = 50;

// ===== Preferences Storage =====
Preferences preferences;

// ===== Default Names =====
const char* DEFAULT_NAMES[NUM_CANDIDATES] = {
  "Candidate 1",
  "Candidate 2",
  "Candidate 3",
  "Candidate 4",
  "Candidate 5",
  "Candidate 6"
};

// ===== Arrays =====
int switchPins[NUM_CANDIDATES] = {SWITCH1, SWITCH2, SWITCH3, SWITCH4, SWITCH5, SWITCH6};
int ledPins[NUM_CANDIDATES] = {LED1, LED2, LED3, LED4, LED5, LED6};
int votes[NUM_CANDIDATES] = {0, 0, 0, 0, 0, 0};
String candidateNames[NUM_CANDIDATES];

// ===== Variables =====
bool votingActive = false;
bool votingEnded = false;
unsigned long voteStartTime = 0;
bool voteCast[NUM_CANDIDATES] = {false, false, false, false, false, false};
unsigned long lastDebounceTime[NUM_CANDIDATES] = {0, 0, 0, 0, 0, 0};
bool lastButtonState[NUM_CANDIDATES] = {HIGH, HIGH, HIGH, HIGH, HIGH, HIGH};

// ===== Web Server =====
WebServer server(80);
bool wifiConnected = false;
bool apModeActive = false;

void setup() {
  Serial.begin(115200);
  Serial.println("\n\n========================================");
  Serial.println("   VOTING MACHINE - CUSTOM NAMES      ");
  Serial.println("========================================\n");
  
  // Initialize pins
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    pinMode(switchPins[i], INPUT_PULLUP);
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
  
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  
  // Load saved names from flash
  loadNames();
  
  // Startup sequence
  startupSequence();
  
  // Connect to WiFi
  setupWiFi();
  
  // Setup web server
  setupWebServer();
  
  // Setup mDNS
  setupMDNS();
  
  Serial.println("\n✓ Voting Machine Ready!");
  printConnectionInfo();
  printCurrentNames();
  
  buzzerBeep(300);
}

void loop() {
  server.handleClient();
  
  if (!votingActive && !votingEnded) {
    checkStartVote();
  } else if (votingActive) {
    handleVoting();
  }
  
  maintainWiFiConnection();
}

// ============================================
//  Name Management Functions
// ============================================

void loadNames() {
  preferences.begin("voting", false);
  
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    String key = "name" + String(i);
    candidateNames[i] = preferences.getString(key.c_str(), DEFAULT_NAMES[i]);
  }
  
  preferences.end();
  Serial.println("✅ Names loaded from memory");
}

void saveNames() {
  preferences.begin("voting", false);
  
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    String key = "name" + String(i);
    preferences.putString(key.c_str(), candidateNames[i]);
  }
  
  preferences.end();
  Serial.println("✅ Names saved to memory");
}

void resetToDefaultNames() {
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    candidateNames[i] = DEFAULT_NAMES[i];
  }
  saveNames();
  Serial.println("✅ Reset to default names");
}

void printCurrentNames() {
  Serial.println("\n📋 Current Candidate Names:");
  Serial.println("--------------------------");
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    Serial.printf("  %d. %s\n", i + 1, candidateNames[i].c_str());
  }
  Serial.println("--------------------------\n");
}

// ============================================
//  WiFi Functions (Same as before)
// ============================================

void setupWiFi() {
  Serial.println("\n📡 WiFi Connection Setup");
  Serial.println("----------------------");
  
  if (connectToWiFi()) {
    wifiConnected = true;
    apModeActive = false;
    Serial.println("✅ Connected to WiFi successfully!");
    return;
  }
  
  Serial.println("⚠️ Starting AP Mode as fallback...");
  WiFi.mode(WIFI_AP);
  WiFi.softAP("VotingMachine", "12345678");
  apModeActive = true;
  wifiConnected = true;
  Serial.println("📡 AP Mode Started:");
  Serial.println("   SSID: VotingMachine");
  Serial.println("   Password: 12345678");
  Serial.println("   IP: " + WiFi.softAPIP().toString());
}

bool connectToWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if (millis() - startTime > 15000) {
      Serial.println("\n❌ Connection timeout!");
      return false;
    }
  }
  
  Serial.println("\n✅ Connected!");
  Serial.println("   IP: " + WiFi.localIP().toString());
  return true;
}

void maintainWiFiConnection() {
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 10000) {
    lastCheck = millis();
    if (!apModeActive && WiFi.status() != WL_CONNECTED) {
      Serial.println("⚠️ WiFi disconnected! Reconnecting...");
      connectToWiFi();
    }
  }
}

void setupMDNS() {
  if (MDNS.begin("votingmachine")) {
    Serial.println("✅ mDNS: http://votingmachine.local");
  }
}

void printConnectionInfo() {
  Serial.println("\n🌐 Connection Information:");
  Serial.println("------------------------");
  if (apModeActive) {
    Serial.println("📡 Mode: Access Point");
    Serial.println("   http://" + WiFi.softAPIP().toString());
  } else {
    Serial.println("📡 Mode: Station");
    Serial.println("   http://" + WiFi.localIP().toString());
    Serial.println("   http://votingmachine.local");
  }
  Serial.println("------------------------\n");
}

void startupSequence() {
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    digitalWrite(ledPins[i], HIGH);
    buzzerBeep(50);
    delay(100);
    digitalWrite(ledPins[i], LOW);
  }
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    digitalWrite(ledPins[i], HIGH);
  }
  buzzerBeep(200);
  delay(300);
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    digitalWrite(ledPins[i], LOW);
  }
}

// ============================================
//  Web Server Setup
// ============================================

void setupWebServer() {
  // Main dashboard
  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", dashboardHTML());
  });
  
  // Get current names
  server.on("/api/names", HTTP_GET, []() {
    String json = "{\"names\":[";
    for (int i = 0; i < NUM_CANDIDATES; i++) {
      json += "\"" + candidateNames[i] + "\"";
      if (i < NUM_CANDIDATES - 1) json += ",";
    }
    json += "]}";
    server.send(200, "application/json", json);
  });
  
  // Update names
  server.on("/api/names", HTTP_POST, []() {
    if (server.hasArg("plain")) {
      String body = server.arg("plain");
      StaticJsonDocument<1024> doc;
      DeserializationError error = deserializeJson(doc, body);
      
      if (!error) {
        JsonArray names = doc["names"].as<JsonArray>();
        for (int i = 0; i < min((int)names.size(), NUM_CANDIDATES); i++) {
          candidateNames[i] = names[i].as<String>();
        }
        saveNames();
        printCurrentNames();
        
        server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Names updated\"}");
        return;
      }
    }
    server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid data\"}");
  });
  
  // Reset names to default
  server.on("/api/names/reset", HTTP_POST, []() {
    resetToDefaultNames();
    server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Reset to default names\"}");
  });
  
  // API endpoints for voting
  server.on("/api/status", HTTP_GET, []() {
    server.send(200, "application/json", getVoteStatusJSON());
  });
  
  server.on("/api/start", HTTP_POST, []() {
    if (!votingActive && !votingEnded) {
      startVoting();
      server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Voting started\"}");
    } else {
      server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Voting already active\"}");
    }
  });
  
  server.on("/api/reset", HTTP_POST, []() {
    resetSystem();
    server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"System reset\"}");
  });
  
  server.on("/api/end", HTTP_POST, []() {
    if (votingActive) {
      endVoting();
      server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Voting ended\"}");
    } else {
      server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"No active voting\"}");
    }
  });
  
  server.on("/api/results", HTTP_GET, []() {
    String json = "{\"results\":[";
    for (int i = 0; i < NUM_CANDIDATES; i++) {
      json += "{\"id\":" + String(i) + 
              ",\"name\":\"" + candidateNames[i] + 
              "\",\"votes\":" + String(votes[i]) + "}";
      if (i < NUM_CANDIDATES - 1) json += ",";
    }
    json += "],\"active\":" + String(votingActive ? "true" : "false") + 
            ",\"ended\":" + String(votingEnded ? "true" : "false") + "}";
    server.send(200, "application/json", json);
  });
  
  server.onNotFound([]() {
    server.send(404, "text/plain", "Not Found");
  });
  
  server.begin();
  Serial.println("✅ HTTP server started");
}

// ============================================
//  Voting Functions
// ============================================

void checkStartVote() {
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    int reading = digitalRead(switchPins[i]);
    if (reading == LOW && lastButtonState[i] == HIGH && 
        (millis() - lastDebounceTime[i] > DEBOUNCE_DELAY)) {
      startVoting();
      return;
    }
    lastButtonState[i] = reading;
  }
}

void startVoting() {
  votingActive = true;
  votingEnded = false;
  voteStartTime = millis();
  resetVotes();
  
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    digitalWrite(ledPins[i], LOW);
  }
  
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < NUM_CANDIDATES; j++) {
      digitalWrite(ledPins[j], HIGH);
    }
    buzzerBeep(100);
    delay(200);
    for (int j = 0; j < NUM_CANDIDATES; j++) {
      digitalWrite(ledPins[j], LOW);
    }
    delay(200);
  }
  
  Serial.println("\n=== VOTING STARTED ===");
  buzzerBeep(500);
}

void handleVoting() {
  if (millis() - voteStartTime > VOTE_TIME_LIMIT) {
    endVoting();
    return;
  }
  
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    int reading = digitalRead(switchPins[i]);
    
    if (reading == LOW && lastButtonState[i] == HIGH && 
        (millis() - lastDebounceTime[i] > DEBOUNCE_DELAY)) {
      if (!voteCast[i]) {
        registerVote(i);
      }
    }
    lastButtonState[i] = reading;
    
    if (voteCast[i]) {
      digitalWrite(ledPins[i], HIGH);
    } else {
      if ((millis() / 500) % 2 == 0) {
        digitalWrite(ledPins[i], HIGH);
      } else {
        digitalWrite(ledPins[i], LOW);
      }
    }
  }
}

void registerVote(int candidate) {
  votes[candidate]++;
  voteCast[candidate] = true;
  digitalWrite(ledPins[candidate], HIGH);
  buzzerBeep(300);
  
  Serial.print("Vote registered for ");
  Serial.print(candidateNames[candidate]);
  Serial.print(" (Total: ");
  Serial.print(votes[candidate]);
  Serial.println(" votes)");
}

void endVoting() {
  votingActive = false;
  votingEnded = true;
  buzzerBeep(500);
  
  Serial.println("\n=== VOTING ENDED ===");
  int maxVotes = 0;
  int winner = -1;
  bool tie = false;
  
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    Serial.print(candidateNames[i]);
    Serial.print(": ");
    Serial.print(votes[i]);
    Serial.println(" votes");
    digitalWrite(ledPins[i], votes[i] > 0 ? HIGH : LOW);
    
    if (votes[i] > maxVotes) {
      maxVotes = votes[i];
      winner = i;
      tie = false;
    } else if (votes[i] == maxVotes && maxVotes > 0) {
      tie = true;
    }
  }
  
  if (maxVotes == 0) {
    Serial.println("No votes were cast!");
  } else if (tie) {
    Serial.println("It's a TIE!");
  } else {
    Serial.print("WINNER: ");
    Serial.println(candidateNames[winner]);
    for (int j = 0; j < 10; j++) {
      digitalWrite(ledPins[winner], HIGH);
      delay(200);
      digitalWrite(ledPins[winner], LOW);
      delay(200);
    }
  }
  
  Serial.println("\nPress any switch to start new voting...");
  buzzerBeep(300);
}

void resetSystem() {
  votingActive = false;
  votingEnded = false;
  resetVotes();
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    digitalWrite(ledPins[i], LOW);
  }
  Serial.println("System Reset");
  buzzerBeep(200);
}

void resetVotes() {
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    votes[i] = 0;
    voteCast[i] = false;
    lastButtonState[i] = HIGH;
  }
}

void buzzerBeep(int duration) {
  digitalWrite(BUZZER, HIGH);
  delay(duration);
  digitalWrite(BUZZER, LOW);
}

// ============================================
//  Glassmorphism Dashboard with Name Editor
// ============================================

String dashboardHTML() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Voting Machine - Custom Names</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            min-height: 100vh;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 50%, #f093fb 100%);
            background-attachment: fixed;
            padding: 20px;
            display: flex;
            justify-content: center;
            align-items: flex-start;
        }
        .glass-container {
            max-width: 1400px;
            width: 100%;
            background: rgba(255, 255, 255, 0.08);
            backdrop-filter: blur(20px);
            -webkit-backdrop-filter: blur(20px);
            border-radius: 40px;
            padding: 30px;
            box-shadow: 0 25px 50px -12px rgba(0, 0, 0, 0.25);
            border: 1px solid rgba(255, 255, 255, 0.12);
        }
        .header {
            background: rgba(255, 255, 255, 0.06);
            backdrop-filter: blur(10px);
            border-radius: 30px;
            padding: 30px;
            margin-bottom: 30px;
            text-align: center;
            border: 1px solid rgba(255, 255, 255, 0.08);
        }
        .header h1 {
            font-size: 2.8em;
            font-weight: 700;
            background: linear-gradient(135deg, #ffffff 0%, #e0e0ff 100%);
            -webkit-background-clip: text;
            -webkit-text-fill-color: transparent;
            background-clip: text;
            margin-bottom: 10px;
        }
        .header-subtitle {
            color: rgba(255, 255, 255, 0.7);
            font-size: 1.1em;
        }
        .status-badge {
            display: inline-block;
            padding: 12px 30px;
            border-radius: 50px;
            font-weight: 600;
            font-size: 1.1em;
            margin: 15px 0;
            backdrop-filter: blur(10px);
            border: 1px solid rgba(255, 255, 255, 0.2);
            transition: all 0.3s ease;
        }
        .status-active { background: rgba(76, 175, 80, 0.25); color: #81c784; }
        .status-ended { background: rgba(244, 67, 54, 0.25); color: #ef9a9a; }
        .status-idle { background: rgba(255, 152, 0, 0.25); color: #ffcc80; }
        .timer {
            font-size: 1.8em;
            font-weight: 600;
            color: rgba(255, 255, 255, 0.9);
            margin: 10px 0;
        }
        .controls {
            display: flex;
            gap: 15px;
            justify-content: center;
            flex-wrap: wrap;
            margin: 20px 0 10px 0;
        }
        .btn {
            padding: 14px 35px;
            border: none;
            border-radius: 50px;
            font-weight: 600;
            font-size: 1em;
            cursor: pointer;
            transition: all 0.3s cubic-bezier(0.4, 0, 0.2, 1);
            backdrop-filter: blur(10px);
            border: 1px solid rgba(255, 255, 255, 0.15);
            letter-spacing: 1px;
        }
        .btn:hover {
            transform: translateY(-3px) scale(1.02);
            box-shadow: 0 20px 40px -10px rgba(0, 0, 0, 0.3);
        }
        .btn:active { transform: translateY(0) scale(0.98); }
        .btn-start { background: rgba(76, 175, 80, 0.25); color: #81c784; }
        .btn-end { background: rgba(244, 67, 54, 0.25); color: #ef9a9a; }
        .btn-reset { background: rgba(255, 152, 0, 0.25); color: #ffcc80; }
        .btn-save { background: rgba(33, 150, 243, 0.25); color: #64b5f6; }
        .btn-default { background: rgba(156, 39, 176, 0.25); color: #ce93d8; }
        .btn:disabled { opacity: 0.4; cursor: not-allowed; transform: none !important; }
        
        .network-info {
            margin-top: 15px;
            padding: 10px 20px;
            background: rgba(255, 255, 255, 0.05);
            border-radius: 20px;
            display: inline-block;
            backdrop-filter: blur(5px);
            border: 1px solid rgba(255, 255, 255, 0.06);
        }
        .network-info span { color: rgba(255, 255, 255, 0.6); font-size: 0.9em; }
        
        /* Name Editor Section */
        .name-editor {
            background: rgba(255, 255, 255, 0.05);
            backdrop-filter: blur(10px);
            border-radius: 25px;
            padding: 25px;
            margin-bottom: 30px;
            border: 1px solid rgba(255, 255, 255, 0.08);
        }
        .name-editor h2 {
            color: rgba(255, 255, 255, 0.9);
            font-size: 1.5em;
            margin-bottom: 15px;
            display: flex;
            align-items: center;
            gap: 10px;
        }
        .name-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
            gap: 15px;
            margin: 15px 0;
        }
        .name-input-group {
            display: flex;
            flex-direction: column;
            gap: 5px;
        }
        .name-input-group label {
            color: rgba(255, 255, 255, 0.7);
            font-size: 0.85em;
            font-weight: 600;
        }
        .name-input-group input {
            padding: 12px 15px;
            border-radius: 12px;
            border: 1px solid rgba(255, 255, 255, 0.15);
            background: rgba(255, 255, 255, 0.08);
            backdrop-filter: blur(5px);
            color: white;
            font-size: 1em;
            transition: all 0.3s;
        }
        .name-input-group input:focus {
            outline: none;
            border-color: rgba(255, 255, 255, 0.3);
            background: rgba(255, 255, 255, 0.12);
            box-shadow: 0 0 30px rgba(102, 126, 234, 0.1);
        }
        .name-input-group input::placeholder {
            color: rgba(255, 255, 255, 0.3);
        }
        .name-actions {
            display: flex;
            gap: 15px;
            flex-wrap: wrap;
            margin-top: 15px;
            justify-content: center;
        }
        
        /* Results Grid */
        .results-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(280px, 1fr));
            gap: 25px;
            margin-top: 30px;
        }
        .candidate-card {
            background: rgba(255, 255, 255, 0.06);
            backdrop-filter: blur(15px);
            border-radius: 25px;
            padding: 25px;
            border: 1px solid rgba(255, 255, 255, 0.08);
            box-shadow: 0 8px 32px 0 rgba(31, 38, 135, 0.15);
            transition: all 0.4s cubic-bezier(0.4, 0, 0.2, 1);
            position: relative;
            overflow: hidden;
        }
        .candidate-card:hover {
            transform: translateY(-8px);
            background: rgba(255, 255, 255, 0.08);
            border-color: rgba(255, 255, 255, 0.15);
        }
        .candidate-card.winner {
            background: rgba(255, 215, 0, 0.12);
            border-color: rgba(255, 215, 0, 0.3);
            box-shadow: 0 0 60px rgba(255, 215, 0, 0.1);
        }
        .candidate-card.winner::after {
            content: '👑';
            position: absolute;
            top: 10px;
            right: 15px;
            font-size: 1.5em;
            animation: float 2s ease-in-out infinite;
        }
        @keyframes float {
            0%, 100% { transform: translateY(0); }
            50% { transform: translateY(-5px); }
        }
        .candidate-number {
            position: absolute;
            top: 15px;
            right: 20px;
            font-size: 0.8em;
            color: rgba(255, 255, 255, 0.3);
            font-weight: 700;
        }
        .candidate-name {
            color: rgba(255, 255, 255, 0.9);
            font-size: 1.3em;
            font-weight: 600;
            margin-bottom: 10px;
            padding-right: 40px;
        }
        .vote-count {
            font-size: 3.5em;
            font-weight: 700;
            background: linear-gradient(135deg, #ffffff, #a8a8ff);
            -webkit-background-clip: text;
            -webkit-text-fill-color: transparent;
            background-clip: text;
            margin: 10px 0;
        }
        .vote-bar-container {
            width: 100%;
            height: 8px;
            background: rgba(255, 255, 255, 0.08);
            border-radius: 10px;
            overflow: hidden;
            margin-top: 15px;
        }
        .vote-bar-fill {
            height: 100%;
            background: linear-gradient(90deg, rgba(102, 126, 234, 0.6), rgba(118, 75, 162, 0.8));
            transition: width 0.8s cubic-bezier(0.4, 0, 0.2, 1);
            border-radius: 10px;
        }
        .candidate-card.winner .vote-bar-fill {
            background: linear-gradient(90deg, rgba(255, 215, 0, 0.6), rgba(255, 193, 7, 0.8));
        }
        .vote-status {
            margin-top: 15px;
            display: flex;
            justify-content: space-between;
            align-items: center;
            color: rgba(255, 255, 255, 0.5);
            font-size: 0.9em;
        }
        .winner-badge {
            background: rgba(255, 215, 0, 0.2);
            color: #ffd700;
            padding: 4px 15px;
            border-radius: 20px;
            font-weight: 600;
            font-size: 0.8em;
            border: 1px solid rgba(255, 215, 0, 0.2);
        }
        .toast {
            position: fixed;
            bottom: 30px;
            right: 30px;
            padding: 15px 25px;
            border-radius: 15px;
            background: rgba(0, 0, 0, 0.8);
            backdrop-filter: blur(10px);
            color: white;
            font-weight: 500;
            box-shadow: 0 10px 40px rgba(0, 0, 0, 0.3);
            transform: translateY(100px);
            opacity: 0;
            transition: all 0.5s cubic-bezier(0.4, 0, 0.2, 1);
            z-index: 1000;
        }
        .toast.show {
            transform: translateY(0);
            opacity: 1;
        }
        .toast.success { border-left: 4px solid #4CAF50; }
        .toast.error { border-left: 4px solid #f44336; }
        
        @media (max-width: 768px) {
            .glass-container { padding: 20px; border-radius: 25px; }
            .header h1 { font-size: 2em; }
            .results-grid { grid-template-columns: 1fr 1fr; gap: 15px; }
            .name-grid { grid-template-columns: 1fr 1fr; }
        }
        @media (max-width: 480px) {
            .results-grid { grid-template-columns: 1fr; }
            .name-grid { grid-template-columns: 1fr; }
            .header h1 { font-size: 1.5em; }
            .btn { padding: 12px 20px; font-size: 0.9em; }
        }
    </style>
</head>
<body>
    <div class="glass-container">
        <!-- Header -->
        <div class="header">
            <h1>🗳️ Custom Voting</h1>
            <div class="header-subtitle">Change Names Without Reprogramming!</div>
            
            <div id="statusBadge" class="status-badge status-idle">⏸️ IDLE</div>
            <div class="timer" id="timer">⏱️ Not Active</div>
            
            <div class="controls">
                <button class="btn btn-start" id="btnStart" onclick="startVoting()">▶️ Start Voting</button>
                <button class="btn btn-end" id="btnEnd" onclick="endVoting()">⏹️ End Voting</button>
                <button class="btn btn-reset" id="btnReset" onclick="resetSystem()">🔄 Reset Votes</button>
            </div>
            
            <div class="network-info">
                <span>🌐 <span id="ipAddress">Loading...</span> | 📡 <span id="wifiStatus">Connected</span></span>
            </div>
        </div>
        
        <!-- Name Editor -->
        <div class="name-editor">
            <h2>✏️ Edit Candidate Names</h2>
            <p style="color: rgba(255,255,255,0.5); margin-bottom: 15px; font-size: 0.9em;">
                Changes save automatically to ESP32 memory
            </p>
            <div class="name-grid" id="nameGrid">
                <!-- Name inputs will be loaded here -->
            </div>
            <div class="name-actions">
                <button class="btn btn-save" onclick="saveNames()">💾 Save Names</button>
                <button class="btn btn-default" onclick="resetNames()">🔄 Reset to Default</button>
            </div>
        </div>
        
        <!-- Results -->
        <div class="results-grid" id="resultsGrid"></div>
        
        <div style="margin-top: 20px; text-align: center; color: rgba(255,255,255,0.2); font-size: 0.8em;">
            🔄 Auto-refresh every 2 seconds
        </div>
    </div>
    
    <!-- Toast Notification -->
    <div id="toast" class="toast"></div>
    
    <script>
        // ============================================
        //  NAME MANAGEMENT
        // ============================================
        
        async function loadNames() {
            try {
                const response = await fetch('/api/names');
                const data = await response.json();
                const grid = document.getElementById('nameGrid');
                grid.innerHTML = '';
                
                data.names.forEach((name, index) => {
                    const div = document.createElement('div');
                    div.className = 'name-input-group';
                    div.innerHTML = `
                        <label for="name${index}">Candidate ${index + 1}</label>
                        <input type="text" id="name${index}" value="${escapeHtml(name)}" 
                               placeholder="Enter candidate name" maxlength="30">
                    `;
                    grid.appendChild(div);
                });
            } catch (error) {
                console.error('Error loading names:', error);
                showToast('Error loading names', 'error');
            }
        }
        
        async function saveNames() {
            const inputs = document.querySelectorAll('.name-grid input');
            const names = Array.from(inputs).map(input => input.value.trim() || input.placeholder);
            
            try {
                const response = await fetch('/api/names', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify({ names: names })
                });
                
                const data = await response.json();
                if (data.status === 'success') {
                    showToast('✅ Names saved successfully!', 'success');
                    fetchResults(); // Refresh display
                } else {
                    showToast('❌ Error: ' + data.message, 'error');
                }
            } catch (error) {
                console.error('Error saving names:', error);
                showToast('❌ Error saving names', 'error');
            }
        }
        
        async function resetNames() {
            if (!confirm('Reset all names to default?')) return;
            
            try {
                const response = await fetch('/api/names/reset', {
                    method: 'POST'
                });
                const data = await response.json();
                if (data.status === 'success') {
                    showToast('✅ Reset to default names!', 'success');
                    loadNames();
                    fetchResults();
                }
            } catch (error) {
                console.error('Error resetting names:', error);
                showToast('❌ Error resetting names', 'error');
            }
        }
        
        function escapeHtml(text) {
            const div = document.createElement('div');
            div.textContent = text;
            return div.innerHTML;
        }
        
        // ============================================
        //  VOTING FUNCTIONS
        // ============================================
        
        async function fetchResults() {
            try {
                const response = await fetch('/api/results');
                const data = await response.json();
                updateUI(data);
            } catch (error) {
                console.error('Error fetching results:', error);
            }
        }
        
        function updateUI(data) {
            // Status Badge
            const badge = document.getElementById('statusBadge');
            if (data.active) {
                badge.className = 'status-badge status-active';
                badge.innerHTML = '✅ VOTING ACTIVE';
            } else if (data.ended) {
                badge.className = 'status-badge status-ended';
                badge.innerHTML = '⏹️ VOTING ENDED';
            } else {
                badge.className = 'status-badge status-idle';
                badge.innerHTML = '⏸️ IDLE';
            }
            
            // Timer
            const timer = document.getElementById('timer');
            if (data.active) {
                const elapsed = Math.floor((Date.now() - votingStartTime) / 1000);
                const remaining = Math.max(0, 30 - elapsed);
                timer.innerHTML = `⏱️ Time Remaining: ${remaining}s`;
            } else if (data.ended) {
                timer.innerHTML = '⏹️ Voting Completed';
            } else {
                timer.innerHTML = '⏱️ Not Active';
            }
            
            // Results Grid
            const grid = document.getElementById('resultsGrid');
            let maxVotes = Math.max(...data.results.map(r => r.votes));
            let winners = data.results.filter(r => r.votes === maxVotes && maxVotes > 0);
            
            grid.innerHTML = '';
            data.results.forEach((candidate, index) => {
                const card = document.createElement('div');
                card.className = 'candidate-card';
                if (winners.some(w => w.id === candidate.id) && maxVotes > 0) {
                    card.classList.add('winner');
                }
                
                const percentage = maxVotes > 0 ? (candidate.votes / maxVotes) * 100 : 0;
                
                card.innerHTML = `
                    <div class="candidate-number">#${index + 1}</div>
                    <div class="candidate-name">${escapeHtml(candidate.name)}</div>
                    <div class="vote-count">${candidate.votes}</div>
                    <div class="vote-bar-container">
                        <div class="vote-bar-fill" style="width: ${percentage}%"></div>
                    </div>
                    <div class="vote-status">
                        <span>${candidate.votes} votes</span>
                        ${winners.some(w => w.id === candidate.id) && maxVotes > 0 ? 
                            '<span class="winner-badge">🏆 WINNER</span>' : ''}
                    </div>
                `;
                grid.appendChild(card);
            });
            
            // Button States
            document.getElementById('btnStart').disabled = data.active || data.ended;
            document.getElementById('btnEnd').disabled = !data.active;
        }
        
        async function startVoting() {
            try {
                const response = await fetch('/api/start', { method: 'POST' });
                const data = await response.json();
                if (data.status === 'success') {
                    votingStartTime = Date.now();
                    showToast('✅ Voting started!', 'success');
                    fetchResults();
                } else {
                    showToast('❌ ' + data.message, 'error');
                }
            } catch (error) {
                showToast('❌ Error starting voting', 'error');
            }
        }
        
        async function endVoting() {
            if (!confirm('End voting and show results?')) return;
            try {
                const response = await fetch('/api/end', { method: 'POST' });
                const data = await response.json();
                if (data.status === 'success') {
                    showToast('✅ Voting ended!', 'success');
                    fetchResults();
                }
            } catch (error) {
                showToast('❌ Error ending voting', 'error');
            }
        }
        
        async function resetSystem() {
            if (!confirm('Reset all votes? This cannot be undone!')) return;
            try {
                const response = await fetch('/api/reset', { method: 'POST' });
                const data = await response.json();
                if (data.status === 'success') {
                    showToast('✅ System reset!', 'success');
                    fetchResults();
                }
            } catch (error) {
                showToast('❌ Error resetting system', 'error');
            }
        }
        
        // ============================================
        //  TOAST NOTIFICATIONS
        // ============================================
        
        function showToast(message, type = 'success') {
            const toast = document.getElementById('toast');
            toast.textContent = message;
            toast.className = `toast ${type}`;
            
            // Trigger show
            setTimeout(() => toast.classList.add('show'), 10);
            
            // Auto hide
            clearTimeout(toast._timeout);
            toast._timeout = setTimeout(() => {
                toast.classList.remove('show');
            }, 3000);
        }
        
        // ============================================
        //  INITIALIZATION
        // ============================================
        
        let votingStartTime = 0;
        
        // Load names and results on startup
        loadNames();
        fetchResults();
        
        // Auto-refresh
        setInterval(fetchResults, 2000);
        
        // Timer update
        setInterval(() => {
            const badge = document.getElementById('statusBadge');
            if (badge.innerHTML.includes('VOTING ACTIVE')) {
                fetchResults();
            }
        }, 1000);
    </script>
</body>
</html>
)rawliteral";
  return html;
}

// ============================================
//  API Response
// ============================================

String getVoteStatusJSON() {
  StaticJsonDocument<1024> doc;
  doc["active"] = votingActive;
  doc["ended"] = votingEnded;
  
  JsonArray results = doc.createNestedArray("results");
  for (int i = 0; i < NUM_CANDIDATES; i++) {
    JsonObject obj = results.createNestedObject();
    obj["id"] = i;
    obj["name"] = candidateNames[i];
    obj["votes"] = votes[i];
  }
  
  String output;
  serializeJson(doc, output);
  return output;
}