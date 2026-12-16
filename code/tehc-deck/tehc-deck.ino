#include <NimBLEDevice.h>
#include "keycodes.h"
#include "Audio.h"
#include "SD.h"
#include "SPI.h"
#include "Wire.h"
#include "Adafruit_ST7735.h"
#include "Adafruit_GFX.h"
#include "Arduino.h"


#define BATT_SW 8
#define BATT_SENS 18

#define TFT_CS 4
#define TFT_RST 5
#define TFT_AO 7
#define TFT_SDA 6
#define TFT_SCK 15
#define TFT_BL 16

#define I2S_DOUT 42
#define I2S_BCLK 41
#define I2S_LRC 40

#define SD_SCK 10
#define SD_MOSI 11
#define SD_MISO 12
#define SD_CS 9

Audio audio;
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_AO, TFT_SDA, TFT_SCK, TFT_RST);



String tracks[200];
int trackCount = 0;
int currentTrack = 0;
bool isPaused = false;
int volume = 14;
bool shiftHeld = false;
#define ZONE_TITLE_Y 0
#define ZONE_TITLE_H 16
#define ZONE_SONG_Y 20
#define ZONE_SONG_H 16
#define ZONE_INDEX_Y 38
#define ZONE_INDEX_H 14
#define ZONE_BAR_Y 58
#define ZONE_BAR_H 8
#define ZONE_TIME_Y 70
#define ZONE_TIME_H 12
#define ZONE_STATUS_Y 88
#define ZONE_STATUS_H 14
#define ZONE_HINT_Y 106
#define ZONE_HINT_H 22

#define SCREEN_W 160

unsigned long lastUITick = 0;
String lastSongDrawn = "";


bool isMusicFile(const char *filename) {
  String f = String(filename);
  f.toLowerCase();
  return f.endsWith(".mp3") || f.endsWith(".m4a");
}

String getSongName(const char *filepath) {
  String f = String(filepath);

  int lastSlash = f.lastIndexOf('/');
  String filename = f.substring(lastSlash + 1);

  int lastDot = filename.lastIndexOf('.');
  return filename.substring(0, lastDot);
}

void scanSD(fs::FS &fs, const char *dirname) {
  File root = fs.open(dirname);
  if (!root || !root.isDirectory()) return;

  File file = root.openNextFile();
  while (file) {
    if (file.isDirectory()) {
      scanSD(fs, file.path());
    } else {
      if (isMusicFile(file.name())) {
        tracks[trackCount++] = String(file.path());
        Serial.printf("Found: %s\n", file.path());
      }
    }
    file = root.openNextFile();
  }
}

String formatTime(uint32_t seconds) {
  uint32_t m = seconds / 60;
  uint32_t s = seconds % 60;
  char buf[8];
  snprintf(buf, sizeof(buf), "%02lu:%02lu", (unsigned long)m, (unsigned long)s);
  return String(buf);
}

void playTrack(int index) {
  Serial.printf("Playing: %s\n", tracks[index].c_str());
  isPaused = false;
  audio.connecttoFS(SD, tracks[index].c_str());
  drawFullUI();
}

void nextTrack() {
  currentTrack++;
  if (currentTrack >= trackCount) currentTrack = 0;
  playTrack(currentTrack);
}

void prevTrack() {
  currentTrack--;
  if (currentTrack < 0) currentTrack = trackCount - 1;
  playTrack(currentTrack);
}

void togglePause() {
  isPaused = !isPaused;
  audio.pauseResume();
  drawStatus();
}

void volumeUp() {
  if (volume < 21) volume++;
  audio.setVolume(volume);
  drawTrackIndex();
}

void volumeDown() {
  if (volume > 0) volume--;
  audio.setVolume(volume);
  drawTrackIndex();
}

void seekBack() {
  uint32_t cur = audio.getAudioCurrentTime();
  uint32_t target = (cur > 10) ? (cur - 10) : 0;
  audio.setAudioFilePosition(target);
}

void seekForward() {
  uint32_t cur = audio.getAudioCurrentTime();
  uint32_t tot = audio.getAudioFileDuration();
  uint32_t target = cur + 10;
  if (tot > 0 && target > tot) target = tot;
  audio.setAudioFilePosition(target);
}


void clearZone(int y, int h) {
  tft.fillRect(0, y, SCREEN_W, h, ST7735_BLACK);
}
void drawTitleBar() {
  tft.fillRect(0, ZONE_TITLE_Y, SCREEN_W, ZONE_TITLE_H, ST7735_BLUE);
  tft.setCursor(4, ZONE_TITLE_Y + 4);
  tft.setTextColor(ST7735_WHITE, ST7735_BLUE);
  tft.setTextSize(1);
  tft.print("TECH-DECK");
}
void drawSongName() {
  clearZone(ZONE_SONG_Y, ZONE_SONG_H);
  String songname = getSongName(tracks[currentTrack].c_str());
  if (songname.length() > 26) songname = songname.substring(0, 24) + "..";
  tft.setCursor(4, ZONE_SONG_Y + 2);
  tft.setTextColor(ST7735_WHITE, ST7735_BLACK);
  tft.setTextSize(1);
  tft.print(songname);
  lastSongDrawn = songname;
}
void drawTrackIndex() {
  clearZone(ZONE_INDEX_Y, ZONE_INDEX_H);
  tft.setCursor(4, ZONE_INDEX_Y + 2);
  tft.setTextColor(ST7735_CYAN, ST7735_BLACK);
  tft.print(currentTrack + 1);
  tft.print(" / ");
  tft.print(trackCount);

  // volume indicator on the right side of same line
  tft.setCursor(100, ZONE_INDEX_Y + 2);
  tft.setTextColor(ST7735_YELLOW, ST7735_BLACK);
  tft.print("Vol:");
  tft.print(volume);
}

void drawProgressBar(uint32_t current, uint32_t total) {
  int barX = 4;
  int barW = SCREEN_W - 8;
  int barY = ZONE_BAR_Y;
  int barH = ZONE_BAR_H;

  // outline
  tft.drawRect(barX, barY, barW, barH, ST7735_WHITE);

  int fillW = 0;
  if (total > 0) {
    fillW = (int)((float)(barW - 2) * current / total);
    if (fillW > barW - 2) fillW = barW - 2;
  }

  // fill (only redraw fill region to avoid flicker on the outline)
  tft.fillRect(barX + 1, barY + 1, barW - 2, barH - 2, ST7735_BLACK);
  if (fillW > 0) {
    tft.fillRect(barX + 1, barY + 1, fillW, barH - 2, ST7735_GREEN);
  }
}

void drawTimeLabels(uint32_t current, uint32_t total) {
  clearZone(ZONE_TIME_Y, ZONE_TIME_H);
  tft.setCursor(4, ZONE_TIME_Y);
  tft.setTextColor(ST7735_WHITE, ST7735_BLACK);
  tft.print(formatTime(current));

  String totalStr = formatTime(total);
  int xpos = SCREEN_W - 4 - (totalStr.length() * 6);
  tft.setCursor(xpos, ZONE_TIME_Y);
  tft.print(totalStr);
}

void drawStatus() {
  clearZone(ZONE_STATUS_Y, ZONE_STATUS_H);
  tft.setCursor(4, ZONE_STATUS_Y + 2);
  tft.setTextColor(isPaused ? ST7735_YELLOW : ST7735_GREEN, ST7735_BLACK);
  tft.print(isPaused ? "PAUSED" : "PLAYING");

  if (shiftHeld) {
    tft.setCursor(100, ZONE_STATUS_Y + 2);
    tft.setTextColor(ST7735_MAGENTA, ST7735_BLACK);
    tft.print("[SHIFT]");
  }
}

void drawHints() {
  clearZone(ZONE_HINT_Y, ZONE_HINT_H);
  tft.setCursor(4, ZONE_HINT_Y);
  tft.setTextColor(ST7735_WHITE, ST7735_BLACK);
  tft.print("N:next P:prev ENT:play");
  tft.setCursor(4, ZONE_HINT_Y + 10);
  tft.print("U/H:vol SHIFT+J/L:seek");
}

void drawFullUI() {
  tft.fillScreen(ST7735_BLACK);
  drawTitleBar();
  drawSongName();
  drawTrackIndex();
  drawProgressBar(0, 1);
  drawTimeLabels(0, 0);
  drawStatus();
  drawHints();
}
void refreshPlaybackUI() {
  uint32_t cur = audio.getAudioCurrentTime();
  uint32_t tot = audio.getAudioFileDuration();
  drawProgressBar(cur, tot);
  drawTimeLabels(cur, tot);
}

NimBLEClient *client;
NimBLERemoteCharacteristic *keys;

struct keyData {
  uint8_t keycode;
  bool shift;
  bool pressed;
};
const char *keyName(KeyCode key) {

  switch (key) {
    case KEY_ENTER: return "ENTER";
    case KEY_SHIFT: return "SHIFT";
    case KEY_SPACE: return "SPACE";

    case KEY_0: return "0";
    case KEY_1: return "1";
    case KEY_2: return "2";
    case KEY_3: return "3";
    case KEY_4: return "4";
    case KEY_5: return "5";
    case KEY_6: return "6";
    case KEY_7: return "7";
    case KEY_8: return "8";
    case KEY_9: return "9";

    case KEY_A: return "A";
    case KEY_B: return "B";
    case KEY_C: return "C";
    case KEY_D: return "D";
    case KEY_E: return "E";
    case KEY_F: return "F";
    case KEY_G: return "G";
    case KEY_H: return "H";
    case KEY_I: return "I";
    case KEY_J: return "J";
    case KEY_K: return "K";
    case KEY_L: return "L";
    case KEY_M: return "M";
    case KEY_N: return "N";
    case KEY_O: return "O";
    case KEY_P: return "P";
    case KEY_Q: return "Q";
    case KEY_R: return "R";
    case KEY_S: return "S";
    case KEY_T: return "T";
    case KEY_U: return "U";
    case KEY_V: return "V";
    case KEY_W: return "W";
    case KEY_X: return "X";
    case KEY_Y: return "Y";
    case KEY_Z: return "Z";

    default:
      return NULL;
  }
}
void notifyCallback(
  NimBLERemoteCharacteristic *keys,
  uint8_t *data,
  size_t length,
  bool isNotify) {

  if (length != sizeof(keyData)) return;

  keyData packet;

  memcpy(&packet, data, sizeof(packet));

  shiftHeld = packet.shift;
  drawStatus();

  if (!packet.pressed) return;

  switch ((KeyCode)packet.keycode) {

    case KEY_N:
      nextTrack();
      break;
    case KEY_P:
      prevTrack();
      break;
    case KEY_SPACE:
      togglePause();
      break;
    case KEY_U:
      volumeUp();
      break;

    case KEY_H:
      volumeDown();
      break;

    case KEY_J:
      if (shiftHeld) seekBack();
      break;

    case KEY_L:
      if (shiftHeld) seekForward();
      break;
    case KEY_1:
    case KEY_2:
    case KEY_3:
    case KEY_4:
    case KEY_5:
    case KEY_6:
    case KEY_7:
    case KEY_8:
    case KEY_9:
      {
        int idx = packet.keycode - KEY_1;
        if (idx < trackCount) {
          currentTrack = idx;
          playTrack(currentTrack);
        }
        break;
      }

    case KEY_0:
      if (trackCount > 9) {
        currentTrack = 9;
        playTrack(currentTrack);
      }
      break;
  }
}



void setup() {
  Serial.begin(115200);

  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  tft.initR(INITR_BLACKTAB);
  tft.fillScreen(ST7735_BLACK);
  tft.setRotation(1);
  tft.setTextSize(1);
  tft.setTextColor(ST7735_WHITE, ST7735_BLACK);

  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  if (!SD.begin(SD_CS)) {
    Serial.println("SD Mount Failed...");
    return;
  };

  audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audio.setVolume(20);

  scanSD(SD, "/");
  Serial.printf("\nFound %d tracks!\n", trackCount);

  if (trackCount > 0) playTrack(0);

  NimBLEDevice::init("tehc-deck");
  client = NimBLEDevice::createClient();
  NimBLEScan *scan = NimBLEDevice::getScan();
  scan->setActiveScan(true);
  scan->setMaxResults(20);

  NimBLEScanResults results = scan->getResults(10 * 1000);
  Serial.print("Scanning\nFound:");
  Serial.println(results.getCount());

  for (int i = 0; i < results.getCount(); i++) {
    const NimBLEAdvertisedDevice *device = results.getDevice(i);
    Serial.println(device->toString().c_str());
    if (device->getName() == "tehc-keyb") {
      Serial.println("Attempting connection...");

      bool ok = false;
      for (int attempt = 0; attempt < 3 && !ok; attempt++) {
        Serial.printf("Connect attempt %d...\n", attempt + 1);
        ok = client->connect(device->getAddress());
        if (ok) {
          NimBLERemoteService *service = client->getService("1234");
          if (service) {
            keys = service->getCharacteristic("5678");
            if (keys) {
              if (keys->canNotify()) {
                keys->subscribe(true, notifyCallback);
                Serial.println("Subscribed to notifications");

              } else {
                Serial.println("Subscription failed");
              }
            } else {
              Serial.println("Characteristic not found");
            }
          } else {
            Serial.println("Service not found");
          }
        }

        else {
          Serial.printf("Failed, error: %d\n", client->getLastError());
          delay(500);
        }
      }

      Serial.print("Connect returned: ");
      Serial.println(ok);
    }
  }
}

void loop() {
  audio.loop();
  if (!isPaused && millis() - lastUITick > 1000)
    {
        lastUITick = millis();
        refreshPlaybackUI();
    }
}

void handleNextTrack() {
  currentTrack++;
  if (currentTrack >= trackCount) currentTrack = 0;
  playTrack(currentTrack);
}

void audio_eof_mp3(const char *info) {
  handleNextTrack();
}
void audio_eof_aac(const char *info) {
  handleNextTrack();
}
void audio_eof_m4a(const char *info) {
  handleNextTrack();
}