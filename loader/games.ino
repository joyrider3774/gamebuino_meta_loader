// From Gamebuino's Loader-META 1.2.6 (https://github.com/Gamebuino/Loader-META),
// by Sorunome, Aurelien Rodot, Julien Giovinazzo and leo-rp. Rewritten for the list loader
// from the part of loader.ino that finds the games and keeps the favorites.

// Finding the games on the card: every folder in its root with a .bin in it.
//
// The list is sorted by name with the favorites first. It is kept on the card
// and only the two blocks of it that are on the screen are in memory.

const char GAMELIST_FILE[] = "GAMELIST.CACHE";

struct ListHeader {
  uint32_t nameLength;
  uint32_t games;
  uint32_t favs;
  uint32_t check;   // of the names in their order: the same list is not written again
};

// A name to open the file with. A name that is too long, or that has letters
// the library cannot give, is replaced by its short one (NAME~1).
bool getUsableName(File& entry, char* name, size_t size) {
  if (entry.getName(name, size) && strlen(name) < size - 1 && !strchr(name, '?')) {
    return true;
  }
  return size >= 13 && entry.getSFN(name);
}

// Puts the path of the folder's program in path (NAMEBUFFER_LENGTH long): the one
// with the folder's name when it is there, otherwise the first.
bool findBin(File& dir, const char* folder, char* path) {
  char name[NAMEBUFFER_LENGTH];
  const size_t start = strlen(folder) + 1;
  bool found = false;
  File entry;
  dir.rewindDirectory();
  while (entry = dir.openNextFile()) {
    if (!entry.isFile() || !getUsableName(entry, name, NAMEBUFFER_LENGTH - start)) {
      continue;
    }
    const size_t len = strlen(name);
    if (len < 5 || name[0] == '.' || strcasecmp(name + len - 4, ".bin")) {
      continue;
    }
    const bool same = len - 4 == start - 2 && !strncasecmp(name, folder + 1, len - 4);
    if (!found || same) {
      strcpy(path, folder);
      strcat(path, "/");
      strcat(path, name);
      found = true;
    }
    if (same) {
      break;
    }
  }
  entry.close();
  return found;
}

bool getBinPath(char* path) {
  File dir = SD.open(folderName);
  const bool found = dir && findBin(dir, folderName, path);
  dir.close();
  return found;
}

// Finds the games and makes the list.
void buildGameList() {
  // The display's buffer is the memory to sort in: names from its start, where
  // each begins (in order) from its end. A title screen can have made it smaller.
  gb.display.init(80, 64, ColorMode::rgb565);
  char* names = (char*)gb.display._buffer;
  uint16_t* order = (uint16_t*)(names + 80 * 64 * 2);
  uint32_t used = 0;
  totalGames = 0;

  File root = SD.open("/");
  File entry;
  while (entry = root.openNextFile()) {
    if (!entry.isDirectory()) {
      continue;
    }
    folderName[0] = '/';
    if (!getUsableName(entry, folderName + 1, MAX_FOLDER_NAME_LENGTH - 1) || !findBin(entry, folderName, nameBuffer)) {
      continue;
    }
    const uint32_t len = strlen(folderName) + 1;
    if (used + len + (totalGames + 1) * 2 > 80 * 64 * 2) {
      break; // about 700 games
    }
    strcpy(names + used, folderName);
    // order[-1] is the first game, order[-totalGames] the last
    uint32_t low = 0;
    uint32_t high = totalGames;
    while (low < high) {
      const uint32_t middle = (low + high) / 2;
      if (strcasecmp(names + order[-1 - (int32_t)middle], folderName) < 0) {
        low = middle + 1;
      } else {
        high = middle;
      }
    }
    for (uint32_t i = totalGames; i > low; i--) {
      order[-1 - (int32_t)i] = order[-(int32_t)i];
    }
    order[-1 - (int32_t)low] = used;
    used += len;
    totalGames++;
  }
  entry.close();
  root.close();

  // the favorites to the front, in the order they were added; those that are
  // not on the card any more are forgotten
  const uint8_t savedFavs = gb.save.get(SAVE_NUM_FAVS);
  numFavs = 0;
  for (uint8_t f = 0; f < savedFavs; f++) {
    gb.save.get(SAVE_FAVOFFSET + f, folderName);
    uint32_t i = numFavs;
    while (i < totalGames && strcmp(names + order[-1 - (int32_t)i], folderName)) {
      i++;
    }
    if (i >= totalGames) {
      continue;
    }
    const uint16_t fav = order[-1 - (int32_t)i];
    for (; i > numFavs; i--) {
      order[-1 - (int32_t)i] = order[-(int32_t)i];
    }
    order[-1 - (int32_t)numFavs] = fav;
    if (numFavs != f) {
      gb.save.set(SAVE_FAVOFFSET + numFavs, folderName);
    }
    numFavs++;
  }
  if (numFavs != savedFavs) {
    for (uint8_t f = numFavs; f < savedFavs; f++) {
      gb.save.del(SAVE_FAVOFFSET + f);
    }
    gb.save.set(SAVE_NUM_FAVS, numFavs);
  }

  ListHeader header = { MAX_FOLDER_NAME_LENGTH, totalGames, numFavs, 2166136261u };
  for (uint32_t i = 0; i < totalGames; i++) {
    const char* s = names + order[-1 - (int32_t)i];
    do {
      header.check = (header.check ^ (uint8_t)*s) * 16777619u;
    } while (*s++);
  }

  blocksLoaded[0] = blocksLoaded[1] = NO_BLOCK;
  ListHeader old;
  File cache = SD.open(GAMELIST_FILE, FILE_WRITE);
  cache.rewind();
  if (cache.size() != sizeof header + totalGames * MAX_FOLDER_NAME_LENGTH
      || cache.read(&old, sizeof old) != sizeof old || memcmp(&old, &header, sizeof old)) {
    cache.close();
    SD.remove(GAMELIST_FILE);
    cache = SD.open(GAMELIST_FILE, FILE_WRITE);
    cache.write(&header, sizeof header);
    for (uint32_t i = 0; i < totalGames; i++) {
      memset(folderName, 0, MAX_FOLDER_NAME_LENGTH);
      strcpy(folderName, names + order[-1 - (int32_t)i]);
      cache.write(folderName, MAX_FOLDER_NAME_LENGTH);
    }
  }
  cache.close();
  gb.display.clear();
}

// the block in memory (0 or 1) that holds block b of the list
uint8_t getBlock(uint16_t b) {
  if (blocksLoaded[0] == b) {
    return 0;
  }
  if (blocksLoaded[1] == b) {
    return 1;
  }
  // the screen shows two that are next to each other: keep the neighbour
  const int32_t diff = (int32_t)blocksLoaded[0] - b;
  const uint8_t slot = diff <= 1 && diff >= -1 ? 1 : 0;
  File cache = SD.open(GAMELIST_FILE);
  cache.seekSet(sizeof(ListHeader) + (uint32_t)b * BLOCK_LENGTH * MAX_FOLDER_NAME_LENGTH);
  cache.read(gameFolders[slot], BLOCK_LENGTH * MAX_FOLDER_NAME_LENGTH);
  cache.close();
  blocksLoaded[slot] = b;
  return slot;
}

char* getGameFolder(uint32_t game) {
  const uint8_t slot = getBlock(game / BLOCK_LENGTH);
  return gameFolders[slot][game % BLOCK_LENGTH];
}

char* getCurrentGameFolder() {
  return getGameFolder(currentGame);
}

// makes the list again, with the same game selected
void rebuildKeepingGame() {
  char game[MAX_FOLDER_NAME_LENGTH];
  strcpy(game, getCurrentGameFolder());
  buildGameList();
  for (currentGame = 0; currentGame + 1 < totalGames && strcmp(getCurrentGameFolder(), game); currentGame++);
}

bool isGameFavorite() {
  return currentGame < numFavs; // they are the first in the list
}

void unfavoriteGame() {
  for (uint8_t i = currentGame; i + 1 < numFavs; i++) {
    gb.save.get(SAVE_FAVOFFSET + i + 1, nameBuffer);
    gb.save.set(SAVE_FAVOFFSET + i, nameBuffer);
  }
  gb.save.del(SAVE_FAVOFFSET + numFavs - 1);
  gb.save.set(SAVE_NUM_FAVS, numFavs - 1);
  rebuildKeepingGame();
}

bool favoriteGame() {
  if (isGameFavorite()) {
    return true;
  }
  if (numFavs >= MAX_FAV_GAMES) {
    return false;
  }
  gb.save.set(SAVE_FAVOFFSET + numFavs, getCurrentGameFolder());
  gb.save.set(SAVE_NUM_FAVS, numFavs + 1);
  rebuildKeepingGame();
  return true;
}
