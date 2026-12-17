#include <Arduino.h>
#include "FS.h"
#include "SD.h"
#include "SPI.h"

static constexpr int SD_SCK = 7;
static constexpr int SD_MOSI = 8;
static constexpr int SD_MISO = 5;
static constexpr int SD_CS = 10;
static constexpr int LCD_CS = 9;
static constexpr uint32_t SD_SPI_FREQ = 20000000;

void listDir(fs::FS &fs, const char *dirname, uint8_t levels)
{
  Serial.printf("Listing directory: %s\n", dirname);
  File root = fs.open(dirname);
  if (!root || !root.isDirectory()) {
    Serial.println("Failed to open directory");
    return;
  }

  File file = root.openNextFile();
  while (file) {
    if (file.isDirectory()) {
      Serial.print("  DIR : ");
      Serial.println(file.name());
      if (levels) {
        listDir(fs, file.path(), levels - 1);
      }
    } else {
      Serial.print("  FILE: ");
      Serial.print(file.name());
      Serial.print("  SIZE: ");
      Serial.println(file.size());
    }
    file = root.openNextFile();
  }
}

void createDir(fs::FS &fs, const char *path)
{
  Serial.printf("Creating Dir: %s\n", path);
  Serial.println(fs.mkdir(path) ? "Dir created" : "mkdir failed");
}

void readFile(fs::FS &fs, const char *path)
{
  Serial.printf("Reading file: %s\n", path);
  File file = fs.open(path);
  if (!file) {
    Serial.println("Failed to open file for reading");
    return;
  }
  while (file.available()) {
    Serial.write(file.read());
  }
  file.close();
}

void writeFile(fs::FS &fs, const char *path, const char *message)
{
  Serial.printf("Writing file: %s\n", path);
  File file = fs.open(path, FILE_WRITE);
  if (!file) {
    Serial.println("Failed to open file for writing");
    return;
  }
  Serial.println(file.print(message) ? "File written" : "Write failed");
  file.close();
}

void appendFile(fs::FS &fs, const char *path, const char *message)
{
  Serial.printf("Appending to file: %s\n", path);
  File file = fs.open(path, FILE_APPEND);
  if (!file) {
    Serial.println("Failed to open file for appending");
    return;
  }
  Serial.println(file.print(message) ? "Message appended" : "Append failed");
  file.close();
}

void renameFile(fs::FS &fs, const char *path1, const char *path2)
{
  Serial.printf("Renaming file %s to %s\n", path1, path2);
  Serial.println(fs.rename(path1, path2) ? "File renamed" : "Rename failed");
}

void testFileIO(fs::FS &fs, const char *path)
{
  static uint8_t buf[512];
  memset(buf, 0x5A, sizeof(buf));

  File file = fs.open(path, FILE_WRITE);
  if (!file) {
    Serial.println("Failed to open file for writing");
    return;
  }
  uint32_t start = millis();
  for (size_t i = 0; i < 2048; i++) {
    file.write(buf, sizeof(buf));
  }
  uint32_t elapsed = millis() - start;
  file.close();
  Serial.printf("%u bytes written for %lu ms\n", 2048U * 512U, elapsed);

  file = fs.open(path);
  if (!file) {
    Serial.println("Failed to open file for reading");
    return;
  }
  start = millis();
  while (file.available()) {
    file.read(buf, sizeof(buf));
  }
  elapsed = millis() - start;
  Serial.printf("%u bytes read for %lu ms\n", (unsigned)file.size(), elapsed);
  file.close();
}

void setup()
{
  Serial.begin(115200);
  delay(1000);
  Serial.println("\nESP32-C5-Touch-LCD-1.54 TF card SDSPI test");

  pinMode(LCD_CS, OUTPUT);
  digitalWrite(LCD_CS, HIGH);
  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);

  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  if (!SD.begin(SD_CS, SPI, SD_SPI_FREQ, "/sd", 5)) {
    Serial.println("Card Mount Failed");
    return;
  }

  uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE) {
    Serial.println("No SD card attached");
    return;
  }

  Serial.print("SD Card Type: ");
  if (cardType == CARD_MMC) Serial.println("MMC");
  else if (cardType == CARD_SD) Serial.println("SDSC");
  else if (cardType == CARD_SDHC) Serial.println("SDHC");
  else Serial.println("UNKNOWN");

  Serial.printf("SD Card Size: %lluMB\n", SD.cardSize() / (1024 * 1024));
  listDir(SD, "/", 2);
  createDir(SD, "/arduino_test");
  writeFile(SD, "/arduino_test/hello.txt", "ESP32-C5 TF card read/write test OK!\n");
  appendFile(SD, "/arduino_test/hello.txt", "Append line OK.\n");
  readFile(SD, "/arduino_test/hello.txt");
  renameFile(SD, "/arduino_test/hello.txt", "/arduino_test/result.txt");
  readFile(SD, "/arduino_test/result.txt");
  testFileIO(SD, "/arduino_test/perf.bin");
  Serial.printf("Total space: %lluMB\n", SD.totalBytes() / (1024 * 1024));
  Serial.printf("Used space: %lluMB\n", SD.usedBytes() / (1024 * 1024));
  Serial.println("TF card test complete");
}

void loop()
{
  delay(10);
}
