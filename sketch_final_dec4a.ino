#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <Keypad.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// =================================================
// WIFI AND TELEGRAM
// =================================================

const char* WIFI_SSID = "Redmi A4 5G";
const char* WIFI_PASSWORD = "Srimathi";

#define BOT_TOKEN "9188558974:AAFF0gkEV4B8u36lBYskFFoetjIhPf_8uJ8"
#define CHAT_ID "6259313375"
#define ENABLE_PASSWORD "1234"

WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

// =================================================
// PIN CONFIGURATION
// =================================================

#define GREEN_LED 27
#define RED_LED   14
#define BUZZER    13
#define RELAY     26

#define RELAY_ON  LOW
#define RELAY_OFF HIGH

// =================================================
// LCD
// =================================================

LiquidCrystal_I2C lcd(0x27, 16, 2);

// =================================================
// KEYPAD
// =================================================

const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

byte rowPins[ROWS] = {18, 19, 16, 17};
byte colPins[COLS] = {23, 25, 32, 33};

Keypad keypad = Keypad(
  makeKeymap(keys),
  rowPins,
  colPins,
  ROWS,
  COLS
);

// =================================================
// VARIABLES
// =================================================

String generatedOTP = "";
String enteredOTP = "";

bool otpActive = false;
bool systemLocked = false;
bool accessGranted = false;

int wrongAttempts = 0;
const int MAX_ATTEMPTS = 2;

unsigned long otpStartTime = 0;
const unsigned long OTP_VALID_TIME = 60000;

// RELAY TIMER

bool relayActive = false;
unsigned long relayStartTime = 0;
const unsigned long UNLOCK_TIME = 5000;

// GREEN LED TIMER

bool greenLEDActive = false;
unsigned long greenLEDStartTime = 0;
const unsigned long GREEN_LED_TIME = 5000;

// RED LED TIMER

bool redBlinking = false;
bool redState = false;

unsigned long redBlinkEnd = 0;
unsigned long lastRedToggle = 0;

// LCD TEMPORARY MESSAGE

bool temporaryMessage = false;
unsigned long temporaryMessageEnd = 0;

// TELEGRAM TIMER

unsigned long lastTelegramCheck = 0;
const unsigned long TELEGRAM_INTERVAL = 1000;

// =================================================
// LCD FUNCTIONS
// =================================================

void lcdMessage(String line1, String line2) {

  lcd.setCursor(0, 0);
  lcd.print("                ");

  lcd.setCursor(0, 1);
  lcd.print("                ");

  lcd.setCursor(0, 0);
  lcd.print(line1.substring(0, 16));

  lcd.setCursor(0, 1);
  lcd.print(line2.substring(0, 16));
}

void displayEnteredDigits() {

  lcd.setCursor(0, 0);
  lcd.print("ENTER OTP:      ");

  lcd.setCursor(0, 1);
  lcd.print("                ");

  lcd.setCursor(0, 1);
  lcd.print(enteredOTP);
}

void showEntryScreen() {

  temporaryMessage = false;
  displayEnteredDigits();
}

void showTemporary(
  String line1,
  String line2,
  unsigned long duration
) {

  lcdMessage(line1, line2);

  temporaryMessage = true;
  temporaryMessageEnd = millis() + duration;
}

// =================================================
// BUZZER
// =================================================

void correctBeep() {

  digitalWrite(BUZZER, HIGH);
  delay(300);
  digitalWrite(BUZZER, LOW);
}

void wrongBeep() {

  digitalWrite(BUZZER, HIGH);
  delay(125);

  digitalWrite(BUZZER, LOW);
  delay(50);

  digitalWrite(BUZZER, HIGH);
  delay(125);

  digitalWrite(BUZZER, LOW);
}

// =================================================
// RELAY
// =================================================

void lockDoor() {

  digitalWrite(RELAY, RELAY_OFF);
  relayActive = false;
}

void unlockDoor() {

  digitalWrite(RELAY, RELAY_ON);

  relayActive = true;
  relayStartTime = millis();

  Serial.println("DOOR UNLOCKED");
}

void updateRelay() {

  if (relayActive &&
      millis() - relayStartTime >= UNLOCK_TIME) {

    lockDoor();

    Serial.println("DOOR LOCKED");
  }
}

// =================================================
// LED FUNCTIONS
// =================================================

void LEDsOff() {

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);

  greenLEDActive = false;

  redState = false;
  redBlinking = false;
}

// GREEN LED AUTOMATIC OFF

void updateGreenLED() {

  if (greenLEDActive &&
      millis() - greenLEDStartTime >= GREEN_LED_TIME) {

    digitalWrite(GREEN_LED, LOW);

    greenLEDActive = false;

    Serial.println("GREEN LED OFF");
  }
}

// RED LED BLINKING

void startRedBlink(unsigned long duration) {

  redBlinking = true;

  redBlinkEnd = millis() + duration;
  lastRedToggle = millis();

  redState = true;
  digitalWrite(RED_LED, HIGH);
}

void updateRedLED() {

  // Continuous blinking during system lockout

  if (systemLocked) {

    if (millis() - lastRedToggle >= 500) {

      lastRedToggle = millis();

      redState = !redState;

      digitalWrite(RED_LED, redState);
    }

    return;
  }

  // Temporary blinking after incorrect OTP

  if (redBlinking) {

    if (millis() >= redBlinkEnd) {

      redBlinking = false;
      redState = false;

      digitalWrite(RED_LED, LOW);

      return;
    }

    if (millis() - lastRedToggle >= 250) {

      lastRedToggle = millis();

      redState = !redState;

      digitalWrite(RED_LED, redState);
    }
  }
}

// =================================================
// OTP GENERATION
// =================================================

String generateOTP() {

  return String(random(100000, 1000000));
}

void requestOTP(String chat_id) {

  if (systemLocked) {

    bot.sendMessage(
      chat_id,
      "SYSTEM LOCKED!\nUse /enable PASSWORD",
      ""
    );

    return;
  }

  generatedOTP = generateOTP();
  enteredOTP = "";

  otpActive = true;
  accessGranted = false;

  wrongAttempts = 0;

  otpStartTime = millis();

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);

  greenLEDActive = false;

  redBlinking = false;
  redState = false;

  lockDoor();

  showEntryScreen();

  bot.sendMessage(
    chat_id,
    "YOUR OTP: " + generatedOTP +
    "\nValid for 60 seconds." +
    "\nType on keypad and press #.",
    ""
  );

  Serial.println("OTP sent to Telegram");
}

// =================================================
// OTP EXPIRY
// =================================================

void checkOTPExpiry() {

  if (otpActive &&
      millis() - otpStartTime >= OTP_VALID_TIME) {

    otpActive = false;

    generatedOTP = "";
    enteredOTP = "";

    lockDoor();

    showTemporary(
      "OTP EXPIRED",
      "Request new OTP",
      2000
    );

    bot.sendMessage(
      CHAT_ID,
      "OTP EXPIRED.\nRequest a new OTP.",
      ""
    );
  }
}

// =================================================
// WRONG OTP
// =================================================

void handleWrongOTP() {

  wrongAttempts++;

  enteredOTP = "";

  lockDoor();

  digitalWrite(GREEN_LED, LOW);
  greenLEDActive = false;

  wrongBeep();

  // SECOND INCORRECT ATTEMPT

  if (wrongAttempts >= MAX_ATTEMPTS) {

    systemLocked = true;
    otpActive = false;

    generatedOTP = "";

    redBlinking = false;
    temporaryMessage = false;

    redState = false;
    lastRedToggle = millis();

    digitalWrite(RED_LED, LOW);

    lcdMessage(
      "SYSTEM LOCKED",
      "Use /enable"
    );

    bot.sendMessage(
      CHAT_ID,
      "SECURITY ALERT!\n"
      "2 incorrect OTP attempts.\n"
      "SYSTEM LOCKED.\n"
      "Use /enable PASSWORD",
      ""
    );

    return;
  }

  // FIRST INCORRECT ATTEMPT

  generatedOTP = generateOTP();

  bot.sendMessage(
    CHAT_ID,
    "INCORRECT OTP!\n"
    "Attempt 1 of 2.\n"
    "NEW OTP: " + generatedOTP +
    "\nOriginal expiry unchanged.",
    ""
  );

  startRedBlink(3000);

  showTemporary(
    "OTP INCORRECT",
    "NEW OTP SENT",
    1500
  );

  Serial.println("Incorrect OTP");
  Serial.println("Replacement OTP sent");
}

// =================================================
// CORRECT OTP
// =================================================

void handleCorrectOTP() {

  otpActive = false;

  generatedOTP = "";
  enteredOTP = "";

  wrongAttempts = 0;

  accessGranted = true;

  redBlinking = false;
  redState = false;

  digitalWrite(RED_LED, LOW);

  // Buzzer confirmation

  correctBeep();

  temporaryMessage = false;

  lcdMessage(
    "OTP VERIFIED",
    "ACCESS GRANTED"
  );

  // Unlock door

  unlockDoor();

  // Turn ON green LED at the same time
  // as the door unlocks

  digitalWrite(GREEN_LED, HIGH);

  greenLEDActive = true;
  greenLEDStartTime = millis();

  Serial.println("GREEN LED ON");
  Serial.println("GREEN LED TIMER STARTED");

  bot.sendMessage(
    CHAT_ID,
    "AUTHENTICATION SUCCESSFUL!\n"
    "ACCESS GRANTED.\n"
    "Door unlocked for 5 seconds.",
    ""
  );
}

// =================================================
// SUBMIT OTP
// =================================================

void submitOTP() {

  if (!otpActive || systemLocked) {
    return;
  }

  if (enteredOTP.length() != 6) {

    enteredOTP = "";

    showTemporary(
      "ENTER 6 DIGITS",
      "Try again",
      1200
    );

    return;
  }

  if (millis() - otpStartTime >= OTP_VALID_TIME) {

    checkOTPExpiry();

    return;
  }

  if (enteredOTP == generatedOTP) {

    handleCorrectOTP();
  }
  else {

    handleWrongOTP();
  }
}

// =================================================
// KEYPAD INPUT
// =================================================

void processKeypad() {

  char key = keypad.getKey();

  if (key == NO_KEY) {
    return;
  }

  Serial.print("KEY PRESSED: ");
  Serial.println(key);

  if (systemLocked) {
    return;
  }

  if (!otpActive) {
    return;
  }

  temporaryMessage = false;

  // CLEAR BUTTON

  if (key == '*') {

    enteredOTP = "";

    displayEnteredDigits();

    return;
  }

  // SUBMIT BUTTON

  if (key == '#') {

    submitOTP();

    return;
  }

  // NUMERIC INPUT

  if (key >= '0' && key <= '9') {

    if (enteredOTP.length() < 6) {

      enteredOTP += key;

      displayEnteredDigits();

      Serial.print("Entered OTP: ");
      Serial.println(enteredOTP);
    }
  }
}

// =================================================
// ENABLE SYSTEM
// =================================================

void enableSystem(
  String chat_id,
  String password
) {

  if (!systemLocked) {

    bot.sendMessage(
      chat_id,
      "System is already enabled.",
      ""
    );

    return;
  }

  if (password == ENABLE_PASSWORD) {

    systemLocked = false;

    wrongAttempts = 0;

    otpActive = false;

    generatedOTP = "";
    enteredOTP = "";

    accessGranted = false;

    lockDoor();

    LEDsOff();

    temporaryMessage = false;

    lcdMessage(
      "SYSTEM ENABLED",
      "Request OTP"
    );

    bot.sendMessage(
      chat_id,
      "SYSTEM ENABLED.\n"
      "Send /otp to generate OTP.",
      ""
    );
  }

  else {

    bot.sendMessage(
      chat_id,
      "INCORRECT PASSWORD.",
      ""
    );
  }
}

// =================================================
// DISABLE SYSTEM
// =================================================

void disableSystem(String chat_id) {

  systemLocked = true;

  otpActive = false;

  generatedOTP = "";
  enteredOTP = "";

  accessGranted = false;

  lockDoor();

  digitalWrite(GREEN_LED, LOW);
  greenLEDActive = false;

  redBlinking = false;
  temporaryMessage = false;

  redState = false;
  lastRedToggle = millis();

  digitalWrite(RED_LED, LOW);

  lcdMessage(
    "SYSTEM DISABLED",
    "Access blocked"
  );

  bot.sendMessage(
    chat_id,
    "SYSTEM DISABLED.\n"
    "Use /enable PASSWORD.",
    ""
  );
}

// =================================================
// TELEGRAM COMMANDS
// =================================================

void handleTelegramMessages() {

  int count = bot.getUpdates(
    bot.last_message_received + 1
  );

  while (count > 0) {

    for (int i = 0; i < count; i++) {

      String chat_id = bot.messages[i].chat_id;
      String messageText = bot.messages[i].text;

      if (chat_id != CHAT_ID) {

        continue;
      }

      messageText.trim();

      // START

      if (messageText == "/start") {

        bot.sendMessage(
          chat_id,
          "OTP DOOR ACCESS SYSTEM\n\n"
          "/otp - Generate OTP\n"
          "/status - Status\n"
          "/disable - Disable\n"
          "/enable PASSWORD - Enable",
          ""
        );
      }

      // GENERATE OTP

      else if (messageText == "/otp") {

        requestOTP(chat_id);
      }

      // STATUS

      else if (messageText == "/status") {

        String s;

        if (systemLocked)
          s = "SYSTEM LOCKED";

        else if (otpActive)
          s = "OTP ACTIVE";

        else if (accessGranted)
          s = "ACCESS GRANTED";

        else
          s = "SYSTEM READY";

        s += "\nWrong attempts: ";
        s += String(wrongAttempts);

        s += "\nDoor: ";
        s += relayActive ? "UNLOCKED" : "LOCKED";

        bot.sendMessage(chat_id, s, "");
      }

      // DISABLE

      else if (messageText == "/disable") {

        disableSystem(chat_id);
      }

      // ENABLE WITH PASSWORD

      else if (messageText.startsWith("/enable ")) {

        String password = messageText.substring(8);

        password.trim();

        enableSystem(chat_id, password);
      }

      else if (messageText == "/enable") {

        bot.sendMessage(
          chat_id,
          "Use:\n/enable PASSWORD",
          ""
        );
      }

      else {

        bot.sendMessage(
          chat_id,
          "Unknown command.\nUse /start.",
          ""
        );
      }
    }

    count = bot.getUpdates(
      bot.last_message_received + 1
    );
  }
}

// =================================================
// WIFI CONNECTION
// =================================================

void connectWiFi() {

  WiFi.mode(WIFI_STA);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  lcdMessage(
    "CONNECTING WIFI",
    "Please wait"
  );

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);

    Serial.print(".");
  }

  Serial.println();

  Serial.println("WiFi connected");

  Serial.println(WiFi.localIP());
}

// =================================================
// SETUP
// =================================================

void setup() {

  Serial.begin(115200);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(RELAY, OUTPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER, LOW);

  digitalWrite(RELAY, RELAY_OFF);

  Wire.begin(21, 22);

  lcd.init();
  lcd.backlight();

  lcdMessage(
    "OTP DOOR ACCESS",
    "Starting..."
  );

  randomSeed(esp_random());

  connectWiFi();

  secured_client.setInsecure();

  lcdMessage(
    "SYSTEM READY",
    "Request OTP"
  );

  Serial.println("System ready");
}

// =================================================
// MAIN LOOP
// =================================================

void loop() {

  // Read keypad frequently

  processKeypad();

  // Check OTP expiry

  checkOTPExpiry();

  // Automatically lock door after 5 seconds

  updateRelay();

  // Automatically turn OFF green LED after 5 seconds

  updateGreenLED();

  // Update red LED blinking

  updateRedLED();

  // Restore LCD after temporary messages

  if (temporaryMessage &&
      millis() >= temporaryMessageEnd) {

    temporaryMessage = false;

    if (systemLocked) {

      lcdMessage(
        "SYSTEM LOCKED",
        "Use /enable"
      );
    }

    else if (otpActive) {

      displayEnteredDigits();
    }

    else if (accessGranted) {

      lcdMessage(
        "OTP VERIFIED",
        "ACCESS GRANTED"
      );
    }

    else {

      lcdMessage(
        "SYSTEM READY",
        "Request OTP"
      );
    }
  }

  // Telegram polling only when OTP is inactive

  if (!otpActive &&
      millis() - lastTelegramCheck >= TELEGRAM_INTERVAL) {

    lastTelegramCheck = millis();

    if (WiFi.status() == WL_CONNECTED) {

      handleTelegramMessages();
    }
  }
}