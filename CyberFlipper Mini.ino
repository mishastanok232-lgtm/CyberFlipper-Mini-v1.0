
#include <SPI.h>
#include <RF24.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// CYBERFLIPPER MINI
// ESP32-C3 SuperMini

#define OLED_SDA 8
#define OLED_SCL 9

#define CE_PIN   4
#define CSN_PIN  7
#define SCK_PIN  6
#define MOSI_PIN 5
#define MISO_PIN 3

#define BTN_LEFT  0
#define BTN_OK    1
#define BTN_RIGHT 2

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT,
  &Wire, -1
);

RF24 radio(CE_PIN, CSN_PIN);

const byte address[][6] = {
  "CYB01",
  "CYB02"
};

enum MenuItem {
  NRF_TOOLS,
  RADIO_CHAT,
  ANALYZER,
  PACKET_LAB,
  PASSWORDS,
  GAMES,
  SYSTEM_INFO,
  MENU_COUNT
};

const char* menuNames[] = {
  "NRF Tools",
  "Radio Chat",
  "Analyzer",
  "Packet Lab",
  "Passwords",
  "Mini Games",
  "System Info"
};

int selected = 0;
int page = 0;
bool radioOK = false;

unsigned long lastButton = 0;
unsigned long packetsSent = 0;
unsigned long packetsReceived = 0;

char message[32] = "HELLO CYBER";
char receivedMessage[32] = "";

bool pressed(int pin) {
  return digitalRead(pin) == LOW;
}

void header(const char* title) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("CYBERFLIPPER");
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);
  display.setCursor(0, 14);
  display.print(title);
}

void showMenu() {
  header("MAIN MENU");

  for (int i = 0; i < 4; i++) {
    int index = (selected / 4) * 4 + i;

    if (index >= MENU_COUNT) break;

    int y = 27 + i * 9;

    if (index == selected) {
      display.fillRect(0, y - 1, 128, 9,
                       SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    } else {
      display.setTextColor(SSD1306_WHITE);
    }

    display.setCursor(4, y);
    display.print(index + 1);
    display.print(". ");
    display.print(menuNames[index]);
  }

  display.setTextColor(SSD1306_WHITE);
  display.display();
}

void showMessage(const char* title,
                 const char* text) {
  header(title);
  display.setCursor(0, 32);
  display.println(text);
  display.display();
}

void radioTools() {
  header("NRF TOOLS");

  display.println();
  display.println("OK: Send test packet");
  display.println("RIGHT: Receive mode");
  display.println("LEFT: Back");
  display.display();

  while (true) {
    if (pressed(BTN_LEFT)) {
      delay(180);
      return;
    }

    if (pressed(BTN_OK)) {
      const char test[] = "CYBER TEST";

      radio.stopListening();
      bool success = radio.write(&test, sizeof(test));

      if (success) packetsSent++;

      showMessage("NRF TRANSMIT",
        success ? "Packet sent!" : "No ACK received");

      delay(800);
      radio.startListening();
      showMessage("NRF TOOLS",
        "OK: Send packet");
      delay(180);
    }

    if (pressed(BTN_RIGHT)) {
      radio.startListening();
      showMessage("RECEIVER", "Listening...");
      delay(300);

      unsigned long start = millis();

      while (millis() - start < 3000) {
        if (radio.available()) {
          char data[32] = {0};
          radio.read(&data, sizeof(data));
          packetsReceived++;

          header("PACKET RECEIVED");
          display.setCursor(0, 30);
          display.println(data);
          display.display();
          delay(1200);
          break;
        }
      }

      radio.stopListening();
      delay(180);
    }
  }
}

void analyzer() {
  header("CHANNEL ANALYZER");
  display.println();
  display.println("Scanning 2.4GHz...");
  display.display();

  radio.stopListening();

  for (int channel = 0; channel < 126; channel++) {
    radio.setChannel(channel);
    radio.startListening();
    delayMicroseconds(150);
    bool busy = radio.testRPD();
    radio.stopListening();

    int x = channel;
    int height = busy ? 35 : 3;

    display.drawFastVLine(x, 60 - height,
                          height, SSD1306_WHITE);
  }

  display.display();

  while (!pressed(BTN_LEFT)) {
    delay(20);
  }

  delay(180);
}

void packetLab() {
  header("PACKET LAB");

  display.println();
  display.print("Sent: ");
  display.println(packetsSent);
  display.print("Received: ");
  display.println(packetsReceived);
  display.println();
  display.println("LEFT: Back");
  display.display();

  while (!pressed(BTN_LEFT)) delay(20);
  delay(180);
}

void passwords() {
  const char chars[] =
    "ABCDEFGHJKLMNPQRSTUVWXYZ"
    "abcdefghijkmnopqrstuvwxyz"
    "23456789!@#$";

  char password[17];

  for (int i = 0; i < 16; i++) {
    password[i] = chars[random(sizeof(chars) - 1)];
  }

  password[16] = '\0';

  header("PASSWORD GENERATOR");
  display.setCursor(0, 30);
  display.println(password);
  display.println();
  display.println("OK: New password");
  display.println("LEFT: Back");
  display.display();

  while (true) {
    if (pressed(BTN_LEFT)) {
      delay(180);
      return;
    }

    if (pressed(BTN_OK)) {
      randomSeed(esp_random());

      for (int i = 0; i < 16; i++) {
        password[i] = chars[random(sizeof(chars) - 1)];
      }

      header("NEW PASSWORD");
      display.setCursor(0, 30);
      display.println(password);
      display.display();
      delay(200);
    }
  }
}

void games() {
  int x = 60;
  int direction = 1;

  while (true) {
    if (pressed(BTN_LEFT)) {
      delay(180);
      return;
    }

    if (pressed(BTN_OK)) direction = -direction;
    if (pressed(BTN_RIGHT)) direction = -direction;

    x += direction * 2;

    if (x > 120 || x < 5) direction = -direction;

    header("PIXEL RUNNER");
    display.drawRect(0, 40, 128, 20, SSD1306_WHITE);
    display.fillRect(x, 47, 7, 7, SSD1306_WHITE);
    display.display();

    delay(45);
  }
}

void systemInfo() {
  header("SYSTEM INFO");

  display.println();
  display.println("ESP32-C3");
  display.print("NRF24: ");
  display.println(radioOK ? "READY" : "ERROR");
  display.print("Packets TX: ");
  display.println(packetsSent);
  display.print("Packets RX: ");
  display.println(packetsReceived);
  display.println();
  display.println("LEFT: Back");
  display.display();

  while (!pressed(BTN_LEFT)) delay(20);
  delay(180);
}

void openSelected() {
  switch (selected) {
    case NRF_TOOLS: radioTools(); break;
    case RADIO_CHAT:
      showMessage("RADIO CHAT",
        "Use NRF Tools for RX/TX");
      delay(1400);
      break;
    case ANALYZER: analyzer(); break;
    case PACKET_LAB: packetLab(); break;
    case PASSWORDS: passwords(); break;
    case GAMES: games(); break;
    case SYSTEM_INFO: systemInfo(); break;
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(BTN_LEFT, INPUT_PULLUP);
  pinMode(BTN_OK, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);

  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(
    SSD1306_SWITCHCAPVCC, 0x3C)) {
    while (true) delay(100);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(10, 18);
  display.println("CYBER");
  display.println("FLIPPER");
  display.display();
  delay(1500);

  SPI.begin(SCK_PIN, MISO_PIN,
            MOSI_PIN, CSN_PIN);

  radioOK = radio.begin();

  if (radioOK) {
    radio.setPALevel(RF24_PA_LOW);
    radio.setDataRate(RF24_1MBPS);
    radio.setChannel(76);
    radio.setRetries(5, 15);
    radio.openWritingPipe(address[1]);
    radio.openReadingPipe(1, address[0]);
    radio.startListening();
  }

  randomSeed(esp_random());
  showMenu();
}

void loop() {
  if (millis() - lastButton < 150) return;

  if (pressed(BTN_LEFT)) {
    selected--;
    if (selected < 0) selected = MENU_COUNT - 1;
    lastButton = millis();
    showMenu();
  }

  if (pressed(BTN_RIGHT)) {
    selected++;
    if (selected >= MENU_COUNT) selected = 0;
    lastButton = millis();
    showMenu();
  }

  if (pressed(BTN_OK)) {
    lastButton = millis();
    openSelected();
    showMenu();
  }
}
