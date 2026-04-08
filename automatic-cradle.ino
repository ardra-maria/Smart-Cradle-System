#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <Servo.h>

// OLED setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire);

// DHT11 setup
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Sensor and output pins
#define WET_PIN A1
#define SOUND_PIN A0
#define BUZZER 8
#define SERVO_PIN 9

// Thresholds
int wetThreshold = 1023;        
int humidityThreshold = 98;    
int soundThreshold = 50;     

// Servo rocking
Servo cradleServo;
unsigned long rockStartTime = 0;
bool rocking = false;
int rockDuration = 50000; // 50 seconds

void setup() {
  Serial.begin(9600);
  dht.begin();
  
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
  
  cradleServo.attach(SERVO_PIN);
  cradleServo.write(90);  // start at center

  // OLED initialization
  if(!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED allocation failed");
    for(;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("Smart Cradle");
  display.display();
  delay(2000);
}

void loop() {
  // --- Read sensors ---
  int soundVal = analogRead(SOUND_PIN);
  int wetVal = analogRead(WET_PIN);
  float humidity = dht.readHumidity();

  Serial.print("Sound: "); Serial.print(soundVal);
  Serial.print(" | Humidity: "); Serial.print(humidity);
  Serial.print("% | Wet: "); Serial.println(wetVal);

  // --- Display on OLED ---
  display.clearDisplay();
  display.setCursor(0,0);
  display.print("Humidity: "); display.print(humidity); display.println("%");
  display.print("Wet Sensor: "); display.println(wetVal);

  if (rocking) display.println("Status: Rocking");
  else if ((wetVal > wetThreshold) || (humidity > humidityThreshold)) display.println("Status: ALERT");
  else display.println("Status: Idle");

  display.display();

  // --- Cry detection & rocking ---
  if (soundVal > soundThreshold && !rocking) {
    rocking = true;
    rockStartTime = millis();
    Serial.println("Cry detected! Starting rocking...");
  }

  if (rocking) {
    int pos = 90 + 30 * sin((millis() - rockStartTime) / 200.0);
    cradleServo.write(pos);

    if (millis() - rockStartTime > rockDuration) {
      rocking = false;
      cradleServo.write(90);  // reset to center
      Serial.println("Rocking stopped.");
    }
  }

  // --- Buzzer alarm ---
  bool alert = false;
  if (!isnan(humidity) && humidity > humidityThreshold) alert = true;
  if (wetVal > wetThreshold) alert = true;

  if (alert) {
    for (int i=0; i<5; i++) {
      digitalWrite(BUZZER,HIGH);
      delay(200);
      digitalWrite(BUZZER,LOW);
      delay(200);
    }
  } else {
    digitalWrite(BUZZER, LOW);
  }

  delay(500);
}