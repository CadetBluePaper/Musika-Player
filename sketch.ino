#include <SPI.h>
#include <Adafruit_VS1053.h>
#include <SD.h>
#include <LiquidCrystal.h>

/*VS1053 Pins*/
#define MP3CS 6 
#define XDCS 10 
#define DREQ 9
#define SD_CS 5 
#define RST -1

/*LCD Pins*/
LiquidCrystal lcd(2, 3, A0, A1, A2, A3);

/*Button Pins*/
#define PLAY A4
#define NEXT A5 
#define PREV 4 
#define SELECT 7

/*Adafruit Player*/
Adafruit_VS1053_FilePlayer musicPlayer =
Adafruit_VS1053_FilePlayer(RST, MP3CS, XDCS, DREQ, SD_CS);

#define MAX_TRACKS 20
char trackList[MAX_TRACKS][13];
int totalTracks = 0;
int currentTrack = 0; 
int menuIndex = 0;
int volume = 20;
bool isPlaying = false;
bool inMenu = true; 

#define DEBOUNCE 250
unsigned long lastBtnTime = 0; 

/*LCD Symbols*/
byte playChar[8] = {
  0b10000, 0b11000, 0b11100, 0b11110,
  0b11100, 0b11000, 0b10000, 0b00000
};
byte pauseChar[8] = {
  0b11011, 0b11011, 0b11011, 0b11011,
  0b11011, 0b11011, 0b11011, 0b00000
};
byte noteChar[8] = {
  0b00001, 0b00011, 0b00101, 0b01001,
  0b11001, 0b11000, 0b01000, 0b00000
};
byte arrowChar[8] = {
  0b00000, 0b00100, 0b00110, 0b11111,
  0b00110, 0b00100, 0b00000, 0b00000
};



int 
btnPressed(int pin) 
{
    if (digitalRead(pin) == LOW && millis() - lastBtnTime > DEBOUNCE) {
        lastBtnTime = millis();
        return 1; 
    }
    return 0;
}

void 
loadTracks() 
{
    File root = SD.open("/");
    File entry;
    totalTracks = 0;
    String name;

    while (totalTracks < MAX_TRACKS) {
        entry = root.openNextFile();
        if (!entry) break;
        name = entry.name();
        name.toUpperCase();
        if (!entry.isDirectory() && name.endsWith(".MP3")) {
            name = entry.name();
            name.toCharArray(trackList[totalTracks], 13);
            totalTracks++;
        }
        entry.close();
    }
    root.close();
}

void 
showPlaying() 
{
    String name;
    int bars;
    String pos;

    lcd.clear();

    lcd.setCursor(0,0);
    lcd.write(byte(2));
    lcd.print(" ");
    name = String(trackList[currentTrack]);

    int dot = name.lastIndexOf('.');
    if (dot > 0) name = name.substring(0, dot);

    if (name.length() > 13) name = name.substring(0, 13);
    lcd.print(name);

    lcd.setCursor(0, 1);
    if (isPlaying) {
        lcd.write(byte(0));
    } else {
        lcd.write(byte(1));
    }
    lcd.print(" Vol: ");

    bars = map(volume, 0, 100, 5, 0);
    for (int i = 0; i < 5; i++) {
        lcd.print(i < bars ? char(255) : '-');
    }

    lcd.setCursor(12, 1);
    pos = String(currentTrack + 1) + "/" + String(totalTracks);
    lcd.print(pos);
}

void 
showMenu() 
{   
    String name;
    int dot; 

    lcd.clear();

    for (int row = 0; row < 2; row++) {
        int idx = menuIndex - (menuIndex % 2) + row;
        if (idx >= totalTracks) break;
        lcd.setCursor(0, row);

        if (idx == menuIndex) 
            lcd.write(byte(3));
        else 
            lcd.print(" ");

        name = String(trackList[idx]);
        dot = name.lastIndexOf('.');
        if (dot > 0) name = name.substring(0, dot);
        if (name.length() > 14) name = name.substring(0, 14);
        lcd.print(name);
    }
}

void 
playTrack(int index) 
{
    musicPlayer.stopPlaying();
    char path[15];
    sprintf(path, "/%s", trackList[index]);
    musicPlayer.startPlayingFile(path);
    isPlaying = true;
    showPlaying();
}

void 
setup() 
{
    Serial.begin(9600);

    lcd.begin(16, 2);
    lcd.createChar(0, playChar);
    lcd.createChar(1, pauseChar);
    lcd.createChar(2, noteChar);
    lcd.createChar(3, arrowChar);

    lcd.clear();
    lcd.setCursor(3, 0);
    lcd.print("MUSIKA PLAYER");
    lcd.setCursor(4, 1);
    lcd.print("Loading...");
    delay(1500);

    pinMode(PLAY, INPUT_PULLUP);
    pinMode(NEXT, INPUT_PULLUP);
    pinMode(PREV, INPUT_PULLUP);
    pinMode(SELECT, INPUT_PULLUP);

    if (!musicPlayer.begin()) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("VS1053 error");
    }

    if (!SD.begin(SD_CS)) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("SD Card Error!");
        while (1);
    }

    musicPlayer.setVolume(volume, volume);
    musicPlayer.useInterrupt(VS1053_FILEPLAYER_PIN_INT);

    loadTracks();

    if (totalTracks == 0) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("No songs found!");
        while (1);
    }

    playTrack(0);
}

void 
loop() 
{
    if (isPlaying && musicPlayer.stopped()) {
        currentTrack = (currentTrack + 1) % totalTracks;
        playTrack(currentTrack);
    }

    if (btnPressed(PLAY)) {
        if (inMenu) {
            inMenu = false;
            showPlaying();
        } else {
            if (isPlaying) {
                musicPlayer.pausePlaying(true);
                isPlaying = false;
            } else {
                musicPlayer.pausePlaying(false);
                isPlaying = true;
            }
        }
        showPlaying();
    }

    if (btnPressed(NEXT)) {
        if (inMenu) {
            menuIndex = (menuIndex + 1) % totalTracks;
            showMenu();
        } else {
            currentTrack = (currentTrack + 1) % totalTracks;
            playTrack(currentTrack);
        }
    }

    if (btnPressed(PREV)) {
        if (inMenu) {
            menuIndex = (menuIndex - 1 + totalTracks) % totalTracks;
            showMenu();
        } else {
            currentTrack = (currentTrack - 1 + totalTracks) % totalTracks;
            playTrack(currentTrack);
        }
    }

    if (btnPressed(SELECT)) {
        if (!inMenu) {
            inMenu = true;
            menuIndex = currentTrack;
            showMenu();
        } else {
            currentTrack = menuIndex;
            inMenu = false;
            playTrack(currentTrack); 
        }
    }

    static unsigned long lastRefresh = 0;
    if (!inMenu && millis() - lastRefresh > 5000) {
        lastRefresh = millis();
        showPlaying();
    }
}
