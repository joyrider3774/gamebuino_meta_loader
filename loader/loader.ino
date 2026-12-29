// From Gamebuino's Loader-META 1.2.6 (https://github.com/Gamebuino/Loader-META),
// by Sorunome, Aurelien Rodot, Julien Giovinazzo and leo-rp. Changed for the list loader:
// the icon grid and the code that finds the games are now list.ino and games.ino.

#include <Gamebuino-Meta.h>
#include "language.h"

const char LOADER_VERSION[] = "1.2.6 LIST";

#define RAM_FLAG_ADDRESS (0x20007FFCul)
#define RAM_FLAG_VALUE (*((volatile uint32_t *)RAM_FLAG_ADDRESS))
#define LOADER_MAGIC 0x242A0000

const uint32_t MAX_FOLDER_NAME_LENGTH = 40;
const uint8_t NAMEBUFFER_LENGTH = (MAX_FOLDER_NAME_LENGTH * 2);
const uint8_t BLOCK_LENGTH = 8; // as many as there are rows on the screen
const uint16_t NO_BLOCK = 0xFFFF;
uint16_t blocksLoaded[2] = { NO_BLOCK, NO_BLOCK };
uint32_t totalGames = 0;
char folderName[MAX_FOLDER_NAME_LENGTH];
char nameBuffer[NAMEBUFFER_LENGTH];
char gameFolders[2][BLOCK_LENGTH][MAX_FOLDER_NAME_LENGTH];
uint32_t currentGame = 0;
uint8_t numFavs = 0;
const uint8_t SAVE_DEMO_MODE = 40;

const uint8_t MAX_FAV_GAMES = 10;
const uint8_t SAVE_NUM_FAVS = 0;
const uint8_t SAVE_FAVOFFSET = 1;
const SaveDefault savefileDefaults[] = {
  { SAVE_NUM_FAVS, SAVETYPE_INT, 0, 0 },
  { 1, SAVETYPE_BLOB, MAX_FOLDER_NAME_LENGTH, 0 },
  { 2, SAVETYPE_BLOB, MAX_FOLDER_NAME_LENGTH, 0 },
  { 3, SAVETYPE_BLOB, MAX_FOLDER_NAME_LENGTH, 0 },
  { 4, SAVETYPE_BLOB, MAX_FOLDER_NAME_LENGTH, 0 },
  { 5, SAVETYPE_BLOB, MAX_FOLDER_NAME_LENGTH, 0 },
  { 6, SAVETYPE_BLOB, MAX_FOLDER_NAME_LENGTH, 0 },
  { 7, SAVETYPE_BLOB, MAX_FOLDER_NAME_LENGTH, 0 },
  { 8, SAVETYPE_BLOB, MAX_FOLDER_NAME_LENGTH, 0 },
  { 9, SAVETYPE_BLOB, MAX_FOLDER_NAME_LENGTH, 0 },
  {10, SAVETYPE_BLOB, MAX_FOLDER_NAME_LENGTH, 0 },
  { SAVE_DEMO_MODE, SAVETYPE_INT, 1, 0 },
};

extern bool demoModeActive;

const uint8_t GAMEBUINO_LOGO[] = {80, 10,
                                  0b00111100, 0b00111111, 0b00111111, 0b11110011, 0b11110011, 0b11110011, 0b00110011, 0b00111111, 0b00111111, 0b00011100,
                                  0b00111100, 0b00111111, 0b00111111, 0b11110011, 0b11110011, 0b11110011, 0b00110011, 0b00111111, 0b00111111, 0b00100110,
                                  0b00110000, 0b00110011, 0b00110011, 0b00110011, 0b00000011, 0b00110011, 0b00110011, 0b00110011, 0b00110011, 0b00100110,
                                  0b00110000, 0b00110011, 0b00110011, 0b00110011, 0b00000011, 0b00110011, 0b00110011, 0b00110011, 0b00110011, 0b00101010,
                                  0b00110011, 0b00111111, 0b00110011, 0b00110011, 0b11110011, 0b11000011, 0b00110011, 0b00110011, 0b00110011, 0b00011100,
                                  0b00110011, 0b00111111, 0b00110011, 0b00110011, 0b11110011, 0b11000011, 0b00110011, 0b00110011, 0b00110011, 0b00000000,
                                  0b00110011, 0b00110011, 0b00110011, 0b00110011, 0b00000011, 0b00110011, 0b00110011, 0b00110011, 0b00110011, 0b00000000,
                                  0b00110011, 0b00110011, 0b00110011, 0b00110011, 0b00000011, 0b00110011, 0b00110011, 0b00110011, 0b00110011, 0b00000000,
                                  0b00111111, 0b00110011, 0b00110011, 0b00110011, 0b11110011, 0b11110011, 0b11110011, 0b00110011, 0b00111111, 0b00000000,
                                  0b00111111, 0b00110011, 0b00110011, 0b00110011, 0b11110011, 0b11110011, 0b11110011, 0b00110011, 0b00111111, 0b00000000,
                                 };

extern const uint8_t numLangEntries;
extern const MultiLang langEntries[];

void runInitialSetup() {
  // first we let the user pick their language
  uint8_t curLangIndex = 0;
  for (; (curLangIndex < numLangEntries) && (langEntries[curLangIndex].code != gb.language.getCurrentLang()); curLangIndex++);
  if (curLangIndex >= numLangEntries) {
    curLangIndex = 0;
  }
  while (1) {
    while (!gb.update());
    gb.display.clear();
    gb.display.drawBitmap(0, 2, GAMEBUINO_LOGO);

    const char* lang = gb.language.get(lang_settings_language);
    const char* langstr = gb.language.get(lang_languages);
    uint8_t lang_len = strlen(lang);
    uint8_t langstr_len = strlen(langstr);
    gb.display.setColor(WHITE);
    gb.display.setCursor(40 - lang_len * 2, 64 / 2 - 7);
    gb.display.print(lang);
    gb.display.setCursor(40 - langstr_len * 2, 64 / 2 + 2);
    gb.display.print(langstr);
    gb.display.setColor(BROWN);
    gb.display.drawFastHLine(0, 64 / 2, gb.display.width());
    if ((gb.frameCount % 8) >= 4) {
      gb.display.setCursor(40 - langstr_len * 2 - 5, 64 / 2 + 2);
      gb.display.print("<");
      gb.display.setCursorX(40 + langstr_len * 2 + 1);
      gb.display.print(">");
    }

    if (gb.buttons.released(BUTTON_RIGHT) || gb.buttons.released(BUTTON_LEFT)) {
      if (gb.buttons.released(BUTTON_LEFT)) {
        if (curLangIndex == 0) {
          curLangIndex = numLangEntries - 1;
        } else {
          curLangIndex--;
        }
      } else {
        curLangIndex++;
        if (curLangIndex >= numLangEntries) {
          curLangIndex = 0;
        }
      }
      gb.language.setCurrentLang(langEntries[curLangIndex].code);
      gb.sound.playTick();
    }
    if (gb.buttons.released(BUTTON_A)) {
      gb.sound.playOK();
      break;
    }
  }
  gb.settings.set(SETTING_LANGUAGE, (int32_t)langEntries[curLangIndex].code);

  // now we let them pick their default name
  char defaultName[13];
  gb.getDefaultName(defaultName);
  gb.gui.keyboard(lang_enter_name, defaultName);
  gb.settings.set(SETTING_DEFAULTNAME, defaultName, 13);

  // aaaand we are done with our setup
  delay(300); // let the sound play
  gb.settings.set(SETTING_SETUP, 1);
}

void setup() {
  gb.begin();
  gb.save.config(savefileDefaults);
  demoModeActive = gb.save.get(SAVE_DEMO_MODE);
  SerialUSB.begin(115200);
  //	while(!SerialUSB);
  if ((RAM_FLAG_VALUE & 0xFFFF0000) == LOADER_MAGIC) {
    uint16_t error = RAM_FLAG_VALUE & 0x0000FFFF;
    if (error && error != 0xD87A) {
      gb.display.clear();
      gb.display.clear();
      gb.display.print("OOPS! ERROR ");
      gb.display.print(error);
      gb.display.println(" :(");
      gb.display.setColor(BROWN);
      switch (error) {
        case 0:
          gb.display.println("NO ERROR\n");
          break;
        case 1:
          gb.display.println("NMI FAULT\n");
          break;
        case 2:
          gb.display.println("HARD FAULT\n");
          gb.display.println("RAM OVERFLOW?");
          gb.display.println("MEMORY ALIGNMENT?");
          gb.display.println("UNDEFINED INSTRUC?");
          gb.display.println("EXEC XN ADDRESS?");
          break;
        case 3:
          gb.display.println("WATCHDOG RESET\n");
          gb.display.println("DID YOU PUT\ngb.begin() FIRST\nIN setup()?");
          break;
        case 4:
          gb.display.println("INVALID PROGRAM\n");
          gb.display.println("DID YOU COMPILE FOR\nGAMEBUINO META?");
          break;
        default:
          gb.display.println("UNKNOWN\n");
      }
      while (1) {
        while (!gb.update());
        gb.display.setCursor(0,gb.display.height() - gb.display.fontHeight);
        if((gb.frameCount%20) > 10){
          gb.display.setColor(BLACK);
        } else {
          gb.display.setColor(WHITE);
        }
        gb.display.print("PRESS A TO CONTINUE");

        if (gb.buttons.released(BUTTON_A)) {
          break;
        }
      }
    }
    RAM_FLAG_VALUE = 0; // make sure we don't get weird stuff
  }

  if (gb.sdInited && !gb.settings.get(SETTING_SETUP)) {
    runInitialSetup();
  }

  gb.display.clear();
  gb.display.drawBitmap(0, 2, GAMEBUINO_LOGO);
  gb.display.setCursor(0, 18);
  gb.display.println(lang_loading);
  gb.updateDisplay();
  buildGameList();

  listView();
}

void loop() {

}
