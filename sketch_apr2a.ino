#include <SoftwareSerial.h>

// -------------------- PIN DEFINITIONS --------------------
#define BT_RX_PIN 2      // Arduino receives from Bluetooth TXD
#define BT_TX_PIN 3      // Arduino sends to Bluetooth RXD through resistor divider

#define TRIG_PIN 9       // HC-SR04 TRIG
#define ECHO_PIN 10      // HC-SR04 ECHO
#define BUZZER_PIN 8     // Buzzer I/O pin

// -------------------- SETTINGS --------------------
#define MAX_WARNING_DISTANCE 100   // cm; buzzer silent after this distance
#define MIN_VALID_DISTANCE 2        // HC-SR04 is unreliable below about 2 cm

#define BUZZER_ON_TIME 60           // ms
#define MIN_CLICK_DELAY 100         // fastest clicking delay; safer than ultra-fast clicking
#define MAX_CLICK_DELAY 1000        // slowest clicking delay

#define SEND_INTERVAL 300           // ms between Bluetooth/Serial distance messages

SoftwareSerial BT(BT_RX_PIN, BT_TX_PIN); // RX, TX

bool buzzerEnabled = true;
unsigned long lastSendTime = 0;

// -------------------- SETUP --------------------
void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);

  Serial.begin(9600);
  BT.begin(9600);

  Serial.println("Smart Distance Assistant Started");
  Serial.println("Commands: 0 = mute buzzer, 1 = enable buzzer");

  BT.println("Smart Distance Assistant Started");
  BT.println("Commands: 0 = mute buzzer, 1 = enable buzzer");
}

// -------------------- MAIN LOOP --------------------
void loop() {
  readCommands();

  float distance = measureDistance();

  sendDistance(distance);

  controlBuzzer(distance);
}

// -------------------- READ BLUETOOTH / SERIAL COMMANDS --------------------
void readCommands() {
  while (BT.available() > 0) {
    char command = BT.read();
    handleCommand(command);
  }

  while (Serial.available() > 0) {
    char command = Serial.read();
    handleCommand(command);
  }
}

void handleCommand(char command) {
  if (command == '0') {
    buzzerEnabled = false;
    digitalWrite(BUZZER_PIN, LOW);

    Serial.println("Buzzer muted");
    BT.println("Buzzer muted");
  }

  else if (command == '1') {
    buzzerEnabled = true;

    Serial.println("Buzzer enabled");
    BT.println("Buzzer enabled");
  }
}

// -------------------- DISTANCE MEASUREMENT --------------------
float measureDistance() {
  long totalDuration = 0;
  int validReadings = 0;

  // Take multiple readings for more stable distance
  for (int i = 0; i < 3; i++) {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);

    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    long duration = pulseIn(ECHO_PIN, HIGH, 30000);

    if (duration > 0) {
      totalDuration += duration;
      validReadings++;
    }

    delay(10);
  }

  // If no echo was received
  if (validReadings == 0) {
    return -1;
  }

  long averageDuration = totalDuration / validReadings;

  // Speed of sound is approximately 0.0343 cm per microsecond
  float distance = averageDuration * 0.0343 / 2;

  // HC-SR04 is not reliable below ~2 cm.
  // Clamp tiny readings so the buzzer/communication stays stable.
  if (distance > 0 && distance < MIN_VALID_DISTANCE) {
    distance = MIN_VALID_DISTANCE;
  }

  return distance;
}

// -------------------- SEND DATA TO COMPUTER AND PHONE --------------------
void sendDistance(float distance) {
  unsigned long currentTime = millis();

  // Only send every SEND_INTERVAL ms to avoid spamming Bluetooth
  if (currentTime - lastSendTime < SEND_INTERVAL) {
    return;
  }

  lastSendTime = currentTime;

  if (distance < 0) {
    Serial.println("Distance: Out of range");
    BT.println("Distance: Out of range");
  } else {
    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.println(" cm");

    BT.print("Distance: ");
    BT.print(distance);
    BT.println(" cm");
  }
}

// -------------------- BUZZER CONTROL --------------------
void controlBuzzer(float distance) {
  // If buzzer is muted, keep it off
  if (!buzzerEnabled) {
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
    return;
  }

  // If no valid distance or object is too far, stay silent
  if (distance < 0 || distance > MAX_WARNING_DISTANCE) {
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
    return;
  }

  // Closer object = smaller delay = faster clicking
  int clickDelay = distance * 10;

  if (clickDelay < MIN_CLICK_DELAY) {
    clickDelay = MIN_CLICK_DELAY;
  }

  if (clickDelay > MAX_CLICK_DELAY) {
    clickDelay = MAX_CLICK_DELAY;
  }

  digitalWrite(BUZZER_PIN, HIGH);
  delay(BUZZER_ON_TIME);

  digitalWrite(BUZZER_PIN, LOW);
  delay(clickDelay);
}