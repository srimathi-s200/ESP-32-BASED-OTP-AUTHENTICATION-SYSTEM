# 🔐 ESP32 Telegram-Based Dynamic OTP Authentication System

An IoT-based smart door access control system using ESP32, Telegram Bot API, and dynamic One-Time Password (OTP) authentication. The system enables remote OTP generation, keypad-based verification, and automated door-lock control with real-time visual and audio feedback.

## 📌 Project Overview

This project implements a smart door security system in which an authorized user requests a six-digit OTP through a Telegram Bot. The ESP32 generates the OTP and sends it to the user's Telegram account through Wi-Fi.

The user enters the received OTP using a 4×4 matrix keypad. The ESP32 validates the entered password and controls an electronic door lock through a relay module.

An LCD displays authentication messages, while LEDs and a buzzer indicate the system status.

## 🎯 Key Features

- **Dynamic OTP Generation:** Generates a six-digit OTP on request.
- **Telegram Integration:** Sends OTPs and authentication notifications through Telegram.
- **Keypad Authentication:** Accepts OTP input through a 4×4 matrix keypad.
- **OTP Expiration:** OTP remains valid for 60 seconds.
- **Automatic Door Control:** Unlocks the door for five seconds after successful authentication.
- **Incorrect Attempt Detection:** Generates a replacement OTP after the first incorrect attempt.
- **System Lockout:** Locks authentication after the second incorrect attempt.
- **Visual Indication:** Uses green and red LEDs to indicate system status.
- **Audio Feedback:** Uses a buzzer for successful and unsuccessful authentication.
- **Remote System Control:** Supports Telegram commands for monitoring and controlling the system.

## 🛠️ Hardware Requirements

| Component | Purpose |
|---|---|
| ESP32 Development Board | Main controller |
| 4×4 Matrix Keypad | OTP input |
| 16×2 I2C LCD | Display and status messages |
| Relay Module | Door-lock control |
| 12V Electronic Door Lock | Physical locking mechanism |
| Green LED | Successful authentication |
| Red LED | Incorrect OTP and lockout indication |
| Buzzer | Audio feedback |
| Power Supply | Power distribution |

## 💻 Software Requirements

- Arduino IDE
- Embedded C/C++
- ESP32 Board Package
- Telegram Bot API
- UniversalTelegramBot Library
- WiFiClientSecure Library
- Keypad Library
- LiquidCrystal_I2C Library

## 🔌 Pin Configuration

| Component | ESP32 GPIO |
|---|---|
| LCD SDA | GPIO 21 |
| LCD SCL | GPIO 22 |
| Keypad Row 1 | GPIO 18 |
| Keypad Row 2 | GPIO 19 |
| Keypad Row 3 | GPIO 16 |
| Keypad Row 4 | GPIO 17 |
| Keypad Column 1 | GPIO 23 |
| Keypad Column 2 | GPIO 25 |
| Keypad Column 3 | GPIO 32 |
| Keypad Column 4 | GPIO 33 |
| Green LED | GPIO 27 |
| Red LED | GPIO 14 |
| Buzzer | GPIO 13 |
| Relay IN | GPIO 26 |

**Note:** The 12V electronic door lock uses a separate external power supply controlled through the relay. Do not power the lock directly from the ESP32.

## 🧠 System Architecture

```text
       AUTHORIZED USER
              |
              | /otp command
              v
        TELEGRAM BOT
              |
              | Wi-Fi / HTTPS
              v
        ESP32 CONTROLLER
              |
       +------+-------+
       |      |       |
       v      v       v
     Keypad   LCD   Indicators
       |              |
       |          LED + Buzzer
       v
   OTP Verification
       |
   +---+---+
   |       |
 Correct  Incorrect
   |       |
   v       v
 Relay   Retry / Lockout
   |
 Door Lock
```

## ⚙️ Working Principle

### 1. System Initialization
- ESP32 initializes the keypad, LCD, LEDs, buzzer, and relay.
- Connects to the configured Wi-Fi network.
- Initializes Telegram Bot communication.
- Enters the system-ready state.

### 2. OTP Generation
- Authorized user sends `/otp` through Telegram.
- ESP32 verifies the authorized Telegram chat ID.
- Generates a six-digit OTP.
- Records the OTP generation time.
- Sends the OTP to the authorized user through Telegram.
- LCD displays `ENTER OTP:`.

### 3. OTP Entry and Verification
- User enters the OTP through the keypad.
- Entered digits are displayed on the LCD.
- `*` clears the entered digits.
- `#` submits the OTP for verification.
- ESP32 checks the entered OTP and its validity.

### 4. Successful Authentication

When the OTP is correct:

- Green LED turns ON.
- Buzzer produces one confirmation beep.
- Relay activates the door-lock mechanism.
- Door remains unlocked for five seconds.
- Door automatically locks again.
- Telegram sends an access-granted notification.

### 5. Incorrect Authentication

**First incorrect attempt:**
- Red LED blinks for three seconds.
- Buzzer produces two short beeps.
- A replacement OTP is generated and sent through Telegram.
- Original OTP expiration timer is preserved.

**Second incorrect attempt:**
- System enters lockout state.
- Red LED continuously blinks.
- Authentication is disabled.
- Telegram sends a security notification.
- Authorized user must re-enable the system.

### 6. OTP Expiration

- OTP is valid for 60 seconds.
- Expired OTP is invalidated.
- Door remains locked.
- LCD displays an expiration message.
- Telegram sends an expiration notification.

## 📱 Telegram Bot Commands

| Command | Function |
|---|---|
| `/start` | Displays available commands |
| `/otp` | Generates and sends a new OTP |
| `/status` | Checks the system status |
| `/disable` | Disables authentication |
| `/enable PASSWORD` | Re-enables the locked system |

Only the configured authorized Telegram chat ID is permitted to control the system.

## 🔄 Authentication Flow

```text
        SYSTEM READY
             |
        Request OTP
             |
       Generate OTP
             |
      Send via Telegram
             |
       Enter OTP
             |
       Validate OTP
             |
        OTP Match?
         /     \
       Yes      No
        |        |
   Access       Wrong Attempt
   Granted          |
        |       First Attempt?
   Green LED       /     \
   Buzzer        Yes      No
   Relay ON       |        |
        |      New OTP   System
   Unlock 5s     Sent     Locked
        |                  |
   Auto Lock           /enable
```

## 📂 Repository Structure

```text
ESP32-Telegram-OTP-Door-Access-Control/
│
├── README.md
├── ESP32_Telegram_OTP.ino
│
├── diagrams/
│   ├── block_diagram.png
│   ├── communication_flow.png
│   ├── authentication_flowchart.png
│   └── main_loop_flowchart.png
│
├── images/
│   ├── hardware_setup.jpg
│   └── project_working.jpg
│
└── docs/
    └── project_report.pdf
```

*The folders and filenames above are suggested; add them as the corresponding files become available.*

## 🚀 Setup and Installation

### Step 1: Install Arduino IDE
Install Arduino IDE and configure the ESP32 board package.

### Step 2: Install Required Libraries
Install:
- UniversalTelegramBot
- Keypad
- LiquidCrystal_I2C

### Step 3: Configure Telegram Bot
1. Create a Telegram Bot using BotFather.
2. Obtain the bot token.
3. Identify the authorized Telegram chat ID.

### Step 4: Configure Credentials

Update the following variables in the Arduino code:

```cpp
#define WIFI_SSID "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define BOT_TOKEN "YOUR_TELEGRAM_BOT_TOKEN"
#define CHAT_ID "YOUR_AUTHORIZED_CHAT_ID"
#define ENABLE_PASSWORD "YOUR_ENABLE_PASSWORD"
```

**Security:** Never upload actual Wi-Fi credentials, bot tokens, or enable passwords to a public GitHub repository.

### Step 5: Connect Hardware
Connect the keypad, LCD, LEDs, buzzer, and relay according to the pin configuration.

### Step 6: Upload and Test
- Select the appropriate ESP32 board and COM port.
- Upload the program.
- Open Serial Monitor.
- Verify Wi-Fi connectivity.
- Test Telegram communication.
- Request an OTP and test authentication.

## 🧪 Testing

The following functionalities are covered by the project:

- Wi-Fi connectivity.
- Telegram Bot communication.
- OTP generation and delivery.
- Keypad input and LCD display.
- Correct OTP verification.
- Incorrect OTP handling.
- OTP expiration.
- Relay activation and automatic locking.
- LED and buzzer indications.
- System lockout and remote re-enabling.

## 🌍 Applications

- Smart home security.
- Office access control.
- College laboratories.
- Restricted-access rooms.
- IoT-based authentication systems.
- Small commercial establishments.

## 🔮 Future Enhancements

- Fingerprint-based authentication.
- RFID-based access control.
- Face recognition integration.
- Cloud-based access logs.
- Mobile application integration.
- Camera-based visitor monitoring.
- Battery backup and power-failure alerts.
- Stronger cryptographic OTP generation and security mechanisms.

## ⚠️ Security Considerations

This project is an educational IoT prototype. The current implementation uses basic random OTP generation and has security limitations.

For real-world deployment, improvements are required in cryptographic randomness, TLS certificate verification, secure credential storage, request rate limiting, and authentication-session management.

## 👩‍💻 Learning Outcomes

Through this project, the following technical concepts were explored:

- ESP32 microcontroller programming.
- Wi-Fi and HTTP/HTTPS communication.
- Telegram Bot API integration.
- Keypad and I2C LCD interfacing.
- Embedded system logic and OTP validation.
- Relay-based electronic control.
- Hardware and software integration.
- Modular project development and debugging.

The project also demonstrates how an embedded system can combine wireless communication, authentication logic, and physical hardware control into a single IoT application.

## 🙏 Acknowledgement

Developed as part of the internship learning experience at **Yadhronics Private Limited**, with practical exposure to embedded systems, hardware interfacing, project development, and system integration.

---

**Project:** Telegram-Based Dynamic OTP Authentication System Using ESP32  
**Domain:** Embedded Systems | IoT | Wireless Communication | Access Control  
**Platform:** ESP32 | Arduino IDE | Telegram Bot API