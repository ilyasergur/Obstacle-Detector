import processing.serial.*;

Serial arduinoPort;

String receivedText = "Waiting for data...";
String distanceText = "---";
float distanceValue = -1;

int lastSpeechTime = 0;
int speechInterval = 3000; // speak every 3 seconds

void setup() {
  size(700, 400);
  textAlign(CENTER, CENTER);

  println("Available serial ports:");
  printArray(Serial.list());

  // IMPORTANT:
  // If this chooses the wrong port, change [0] to [1], [2], etc.
  arduinoPort = new Serial(this, Serial.list()[1], 9600);
  arduinoPort.bufferUntil('\n');
}

void draw() {
  background(240);

  fill(0);
  textSize(32);
  text("Smart Distance Assistant", width / 2, 60);

  textSize(22);
  text("Arduino Distance Reading", width / 2, 125);

  textSize(42);
  text(distanceText, width / 2, 190);

  drawWarningText();

  if (millis() - lastSpeechTime > speechInterval) {
    speakDistance();
    lastSpeechTime = millis();
  }
}

void serialEvent(Serial port) {
  receivedText = port.readStringUntil('\n');

  if (receivedText != null) {
    receivedText = trim(receivedText);

    distanceText = receivedText;
    distanceValue = extractDistance(receivedText);

    println(receivedText);
  }
}

float extractDistance(String textLine) {
  try {
    String cleaned = textLine;
    cleaned = cleaned.replace("Distance:", "");
    cleaned = cleaned.replace("cm", "");
    cleaned = trim(cleaned);

    if (cleaned.equals("Out of range")) {
      return -1;
    }

    return float(cleaned);
  }
  catch (Exception e) {
    return -1;
  }
}

void drawWarningText() {
  textSize(28);

  if (distanceValue < 0) {
    fill(80);
    text("Out of range", width / 2, 285);
  }
  else if (distanceValue < 20) {
    fill(0);
    text("Warning: Very close obstacle!", width / 2, 285);
  }
  else if (distanceValue < 50) {
    fill(0);
    text("Obstacle nearby", width / 2, 285);
  }
  else if (distanceValue <= 100) {
    fill(0);
    text("Obstacle detected", width / 2, 285);
  }
  else {
    fill(0);
    text("Safe distance", width / 2, 285);
  }
}

void speakDistance() {
  if (distanceValue < 0) {
    speak("Distance out of range");
  }
  else if (distanceValue < 20) {
    speak("Warning. Very close obstacle. Distance " + int(distanceValue) + " centimeters");
  }
  else if (distanceValue < 50) {
    speak("Obstacle nearby. Distance " + int(distanceValue) + " centimeters");
  }
  else if (distanceValue <= 100) {
    speak("Obstacle detected. Distance " + int(distanceValue) + " centimeters");
  }
}

void speak(String message) {
  // Windows text-to-speech using PowerShell
  try {
    String command =
      "Add-Type -AssemblyName System.Speech; " +
      "$speak = New-Object System.Speech.Synthesis.SpeechSynthesizer; " +
      "$speak.Speak('" + message + "');";

    String[] cmd = {
      "powershell",
      "-Command",
      command
    };

    exec(cmd);
  }
  catch (Exception e) {
    println("Speech error: " + e);
  }
}
