// Konfiguracja biblioteki TFT_eSPI: ESP32 DevKit (ESP-32D) + ekran 3,5" 320x480 SPI.
// Skopiuj ten plik do: Dokumenty/Arduino/libraries/TFT_eSPI/User_Setup.h (zastap istniejacy).

#define USER_SETUP_INFO "ESP32-32D + ILI9488 3.5"

// Sterownik obrazu. ILI9488 znamy tylko z karteczki na ekranie.
// Jesli ekran swieci, ale nie ma obrazu: zakomentuj pierwsza linie, odkomentuj druga.
#define ILI9488_DRIVER
// #define ST7796_DRIVER

// Piny ESP32 (numer = opis na plytce)
#define TFT_MISO 19   // tylko dotyk (TDO); pinu SDO ekranu nie podlaczamy
#define TFT_MOSI 23   // SDI + TDI
#define TFT_SCLK 18   // SCK + TCK
#define TFT_CS   15   // CS
#define TFT_DC    2   // D/C  (pin "2", NIE "D2"!)
#define TFT_RST   4   // RST
#define TOUCH_CS 21   // TCS
// BL jest podlaczony na stale do 3V3, wiec nie ma tu swojego pinu.

// Czcionki
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4

// Predkosc SPI. Przy smieciach na ekranie zmniejsz pierwsza do 10000000.
#define SPI_FREQUENCY       27000000
#define SPI_TOUCH_FREQUENCY  2500000
