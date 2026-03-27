#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// ================= pins =================
const int buttonPin = 13;
const int ledPins[] = {12, 14, 2};

// ================= Svitlodiods =================
int currentLed = 0;             
unsigned long previousMillis = 0; 
volatile unsigned long switchInterval = 500;

// ================= pererivannya =================
volatile unsigned long pressTime = 0;    
volatile unsigned long releaseTime = 0;  
volatile bool clickDetected = false;     

const unsigned long debounceTime = 50;  
const unsigned long maxClickTime = 500;   
const unsigned long doubleClickWait = 300; 

int clickCount = 0;
unsigned long lastClickTimeLoop = 0;

ESP8266WebServer server(80);

void ICACHE_RAM_ATTR handleButtonInterrupt() {
  unsigned long currentTime = millis();
  int buttonState = digitalRead(buttonPin); 

  if (buttonState == LOW) { 
    if (currentTime - releaseTime > debounceTime) {
      pressTime = currentTime;
    }
  } else { 
    releaseTime = currentTime;
    if (pressTime > 0) {
      unsigned long pressDuration = releaseTime - pressTime; 
      
      if (pressDuration > debounceTime && pressDuration < maxClickTime) {
        clickDetected = true; 
      }
      pressTime = 0; 
    }
  }
}

void executeAlgorithm7_Web() {
  switchInterval += 200; 
  if (switchInterval > 2000) {
    switchInterval = 200; 
  }
  Serial.print("Algorithm 7 (through Wi-Fi)! New Time: ");
  Serial.print(switchInterval);
  Serial.println(" ms");
}

void handleRoot() {
  String html = "<html><head><meta charset='UTF-8'></head><body>";
  html += "<h1>Laboratorna robota (V15)</h1>";
  html += "<p>Current switching time of diodes: <b>" + String(switchInterval) + " ms</b></p>";
  html += "<form action='/trigger' method='POST'>";
  html += "<input type='submit' value='Execute Algorithm 7'>";
  html += "</form></body></html>";
  server.send(200, "text/html", html);
}

void handleTrigger() {
  executeAlgorithm7_Web();
  server.sendHeader("Location", "/");
  server.send(303); 
}

void setup() {
  Serial.begin(115200);
  delay(100);

  pinMode(buttonPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(buttonPin), handleButtonInterrupt, CHANGE);

  for (int i = 0; i < 3; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
  digitalWrite(ledPins[0], HIGH);

  WiFi.softAP("ESP8266_Pavlyshyn", "09090909"); 
  Serial.println("\nWi-Fi запущено!");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/trigger", HTTP_POST, handleTrigger);
  server.begin();
}

void loop() {
  server.handleClient(); 

  if (clickDetected) {
    clickDetected = false;
    clickCount++;                 
    lastClickTimeLoop = millis(); 
  }

  if (clickCount > 0 && (millis() - lastClickTimeLoop > doubleClickWait)) {
    
    if (clickCount == 1) {
      switchInterval += 200; 
      if (switchInterval > 2000) switchInterval = 200; 
      
      Serial.print("Strict Single Click! New time: ");
      Serial.print(switchInterval);
      Serial.println(" ms");
    } 
    else {
      Serial.println("Double click detected and IGNORED.");
    }
    
    clickCount = 0; 
  }

  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= switchInterval) {
    previousMillis = currentMillis;

    digitalWrite(ledPins[currentLed], LOW); 
    
    currentLed++; 
    if (currentLed >= 3) {
      currentLed = 0; 
    }
    
    digitalWrite(ledPins[currentLed], HIGH);
  }
}