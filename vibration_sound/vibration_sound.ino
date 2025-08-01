#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

#define MP3_RX 10  
#define MP3_TX 11
#define BUSY_PIN 13 

#define BUTTON_PIN1 2
#define BUTTON_PIN2 4
#define TRIG_PIN 8
#define ECHO_PIN 7
#define VIBRATION_PIN 3  // Must support interrupt (D2 or D3 on Uno)

SoftwareSerial mySerial(MP3_RX, MP3_TX);
DFRobotDFPlayerMini mp3;

bool lastButtonState1 = HIGH;
bool lastButtonState2 = HIGH;
unsigned long lastUltrasonicPlay = 0;
const unsigned long ultrasonicCooldown = 3000;

volatile bool vibrationDetected = false;

void vibrationISR() {
  vibrationDetected = true;
}

void setup() {
  Serial.begin(9600);
  mySerial.begin(9600);

  pinMode(BUSY_PIN, INPUT);
  pinMode(BUTTON_PIN1, INPUT_PULLUP);
  pinMode(BUTTON_PIN2, INPUT_PULLUP);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(VIBRATION_PIN, INPUT);

  attachInterrupt(digitalPinToInterrupt(VIBRATION_PIN), vibrationISR, FALLING);

  Serial.println("Initializing MP3-TF-16P...");
  if (!mp3.begin(mySerial)) {
    Serial.println("Failed to communicate with DFPlayer.");
    while (1);
  }

  mp3.volume(20);
  Serial.println("Ready: Vibration → 0002.mp3 | Button1/Ultrasonic → 0001.mp3 | Button2 → 0002.mp3");
}

void playTrack(int trackNumber) {
  Serial.print("Trying to play track ");
  Serial.println(trackNumber);

  mp3.play(trackNumber);

  unsigned long start = millis();
  bool isPlaying = false;

  while (millis() - start < 3000) {
    if (digitalRead(BUSY_PIN) == LOW) {
      isPlaying = true;
      break;
    }
    delay(100);
  }

  if (isPlaying) {
    Serial.println("Track is playing.");
  } else {
    Serial.println("Track not found or failed to play.");
  }
}

long readUltrasonicDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 20000);
  long distance = duration * 0.034 / 2;

  return distance;
}

void loop() {
  // Vibration detected via interrupt
  if (vibrationDetected) {
    Serial.println("Vibration detected! Playing 0002.mp3");
    playTrack(2);  // Play 0002.mp3
    vibrationDetected = false;
    delay(1000);  // debounce delay
  }

  // // Push Button logic
  // bool currentButtonState = digitalRead(BUTTON_PIN);
  // if (lastButtonState == HIGH && currentButtonState == LOW) {
  //   Serial.println("Button pressed. Playing 0001.mp3");
  //   playTrack(1);  // Play 0001.mp3
  // }
  // lastButtonState = currentButtonState;


  // --------------------Modified------------------------
    // Push Button logic
  bool currentButtonState1 = digitalRead(BUTTON_PIN1);
  bool currentButtonState2 = digitalRead(BUTTON_PIN2);
  if (lastButtonState1 == HIGH && currentButtonState1 == LOW) {
    Serial.println("Button1 pressed. Playing 0001.mp3");
    playTrack(1);  // Play 0001.mp3
  }
  else if(lastButtonState2==HIGH && currentButtonState2==LOW){
    Serial.println("Button2 pressed. Playing 0002.mp3");
    playTrack(3);
  }
  lastButtonState1 = currentButtonState1;
  lastButtonState2= currentButtonState2;


  // ----------------------------------------------

  // Ultrasonic logic
  long distance = readUltrasonicDistance();
  if (distance > 0 && distance < 10) {
    if (millis() - lastUltrasonicPlay > ultrasonicCooldown) {
      Serial.println("Ultrasonic triggered. Playing 0001.mp3");
      playTrack(1);  // Play 0001.mp3
      lastUltrasonicPlay = millis();
    }
  }

  delay(100);  // loop delay
}
