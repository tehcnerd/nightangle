#include <NimBLEDevice.h>
#include "Wire.h"
#include "keycodes.h"

#define PCF8575_ADDR 0x20
#define SDA 1
#define SCL 0

const uint8_t rows[5] = { 12, 10, 11, 9, 8 };
const uint8_t cols[9] = { 13, 6, 5, 4, 3, 2, 1, 0, 15 };

bool isShift =  false;

const KeyCode keymap[5][9] = {
  { KEY_NONE, KEY_NONE, KEY_NONE,
    KEY_NONE, KEY_NONE, KEY_NONE,
    KEY_ENTER, KEY_SHIFT, KEY_0 },

  { KEY_1, KEY_2, KEY_3,
    KEY_4, KEY_5, KEY_6,
    KEY_7, KEY_8, KEY_9 },

  { KEY_Q, KEY_W, KEY_E,
    KEY_R, KEY_T, KEY_Y,
    KEY_U, KEY_I, KEY_O },

  { KEY_P, KEY_A, KEY_S,
    KEY_D, KEY_F, KEY_G,
    KEY_H, KEY_J, KEY_K },

  { KEY_L, KEY_Z, KEY_X,
    KEY_C, KEY_SPACE, KEY_V,
    KEY_B, KEY_N, KEY_M }
};

bool lastState[5][9];

void pcfWrite(uint16_t value) {
  Wire.beginTransmission(PCF8575_ADDR);
  Wire.write(value & 0xFF);
  Wire.write(value >> 8);
  Wire.endTransmission();
}

uint16_t pcfRead() {
  Wire.requestFrom(PCF8575_ADDR, (uint8_t)2);
  if (Wire.available() < 2) return 0xFFFF;
  uint8_t low = Wire.read();
  uint8_t high = Wire.read();
  return ((uint16_t)high << 8) | low;
}

NimBLECharacteristic *keys;

struct keyData {
  uint8_t keycode;
  bool shift;
  bool pressed;
};

class ServerCallbacks : public NimBLEServerCallbacks {

  void onConnect(NimBLEServer *server,
                 NimBLEConnInfo &connInfo) override {
    Serial.println("Connected!");
    Serial.println(connInfo.getAddress().toString().c_str());
  }
  void onDisconnect(NimBLEServer *server,
                    NimBLEConnInfo &connInfo,
                    int reason) override {
    Serial.printf("\nDisconnected! Advertising again...", reason);
    NimBLEDevice::startAdvertising();
  }
} serverCallbacks;

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA, SCL);
  Wire.setClock(100000);
  pcfWrite(0xFFFF);
  memset(lastState, false, sizeof(lastState));
  NimBLEDevice::init("tehc-keyb");

  NimBLEServer *server = NimBLEDevice::createServer();
  server->setCallbacks(&serverCallbacks);
  NimBLEService *service = server->createService("1234");

  keys = service->createCharacteristic(
    "5678",
    NIMBLE_PROPERTY::NOTIFY | NIMBLE_PROPERTY::READ);

  service->start();

  NimBLEAdvertising *advertising = NimBLEDevice::getAdvertising();

  advertising->addServiceUUID("1234");
  advertising->setName("tehc-keyb");
  advertising->start();
  Serial.println("Keyboard Ready!");
}

void loop() {
  
  String key_state;

  for (int r = 0; r < 5; r++) {
    uint16_t state = 0xFFFF;
    state &= ~(1 << rows[r]);
    pcfWrite(state);
    delayMicroseconds(200);

    uint16_t input = pcfRead();

    for (int c = 0; c < 9; c++) {
      if (r == 0 && c < 6) continue;

      bool pressed = !(input & (1 << cols[c]));
      if (r==0 && c==7) {
        isShift = pressed;
        lastState[r][c] = pressed;
        continue;
      }
      if (pressed != lastState[r][c]) {

        lastState[r][c] = pressed;
        if (pressed) {
          key_state = "pressed";
        } else {
          key_state = "released";
        }

        keyData packet = {
          .keycode = keymap[r][c],
          .shift = isShift,
          .pressed = pressed
        };


        keys->setValue((uint8_t *)&packet, sizeof(packet));
        keys->notify();
      }
    }
  }
}