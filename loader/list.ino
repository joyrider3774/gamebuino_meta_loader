// From Gamebuino's Loader-META 1.2.6 (https://github.com/Gamebuino/Loader-META),
// by Sorunome, Aurelien Rodot, Julien Giovinazzo and leo-rp. New for the list loader, in
// place of its grid.ino; the empty card screen and the meta mode colors are from there.

// The list of games: a row for each folder, instead of the original's icons.

const uint8_t LIST_ROWS = BLOCK_LENGTH;
const uint8_t LIST_TOP = 8;       // the header is above it
const uint8_t ROW_HEIGHT = 7;
const uint8_t ROW_CHARS = 19;     // 4 pixels each; the scroll bar is to their right
const uint8_t SCROLL_WAIT = 20;   // frames before a long name starts to move
const uint8_t SCROLL_SPEED = 5;   // frames for each character

uint32_t listTop = 0;

// keeps the selected game on the screen
void adjustListTop() {
	if (currentGame < listTop) {
		listTop = currentGame;
	} else if (currentGame >= listTop + LIST_ROWS) {
		listTop = currentGame - LIST_ROWS + 1;
	}
	uint32_t last = totalGames > LIST_ROWS ? totalGames - LIST_ROWS : 0;
	if (listTop > last) {
		listTop = last;
	}
}

// the part of a name that fits; a long one moves to its end and back when selected
void printRowName(const char* name, bool selected, uint16_t frames) {
	char row[ROW_CHARS + 1];
	uint8_t len = strlen(name);
	uint8_t offset = 0;
	if (selected && len > ROW_CHARS) {
		uint8_t extra = len - ROW_CHARS;
		uint16_t way = extra * SCROLL_SPEED;
		uint16_t t = frames % (2 * (way + SCROLL_WAIT));
		if (t < SCROLL_WAIT) {
			offset = 0;
		} else if (t < SCROLL_WAIT + way) {
			offset = (t - SCROLL_WAIT) / SCROLL_SPEED;
		} else if (t < 2 * SCROLL_WAIT + way) {
			offset = extra;
		} else {
			offset = extra - (t - 2 * SCROLL_WAIT - way) / SCROLL_SPEED;
		}
	}
	strncpy(row, name + offset, ROW_CHARS);
	row[ROW_CHARS] = '\0';
	gb.display.print(row);
}

void drawList(uint16_t selectedFrames) {
	gb.display.clear();
	gb.display.fontSize = 1;

	// header: which game of how many
	char counter[24];
	sprintf(counter, "%u/%u", (unsigned)(currentGame + 1), (unsigned)totalGames);
	gb.display.setColor(BEIGE);
	gb.display.setCursor(1, 1);
	gb.display.print("GAMEBUINO");
	gb.display.setCursor(gb.display.width() - 4 * strlen(counter), 1);
	gb.display.print(counter);

	for (uint8_t i = 0; i < LIST_ROWS && listTop + i < totalGames; i++) {
		uint32_t game = listTop + i;
		uint8_t y = LIST_TOP + i * ROW_HEIGHT;
		bool selected = game == currentGame;
		if (selected) {
			gb.display.setColor(DARKBLUE);
			gb.display.fillRect(0, y, gb.display.width() - 3, ROW_HEIGHT);
		}
		gb.display.setColor(game < numFavs ? YELLOW : WHITE); // favorites come first
		gb.display.setCursor(1, y + 1);
		printRowName(getGameFolder(game) + 1, selected, selectedFrames);
	}

	if (totalGames > LIST_ROWS) {
		const uint8_t height = LIST_ROWS * ROW_HEIGHT;
		uint8_t bar = height * LIST_ROWS / totalGames;
		if (bar < 4) {
			bar = 4;
		}
		uint8_t y = (height - bar) * listTop / (totalGames - LIST_ROWS);
		gb.display.setColor(DARKGRAY);
		gb.display.fillRect(gb.display.width() - 2, LIST_TOP, 2, height);
		gb.display.setColor(WHITE);
		gb.display.fillRect(gb.display.width() - 2, LIST_TOP + y, 2, bar);
	}
}

void listView() {
	uint16_t selectedFrames = 0;
	while (1) {
		while (!gb.update());

		if (testDemoMode()) {
			demoMode();
		}

		if (!totalGames) {
			gb.display.clear();
			gb.display.setColor(WHITE);
			gb.display.drawBitmap(0, 2, GAMEBUINO_LOGO);
			gb.display.setColor(RED);
			gb.display.setCursor(0, 18);
			gb.display.println(lang_no_games);
			if (gb.buttons.released(BUTTON_MENU)) {
				settingsView();
			}
			continue;
		}

		// up and down go round, left and right move a page
		uint32_t before = currentGame;
		if (gb.buttons.repeat(BUTTON_UP, 4)) {
			currentGame = currentGame ? currentGame - 1 : totalGames - 1;
		}
		if (gb.buttons.repeat(BUTTON_DOWN, 4)) {
			currentGame = currentGame < totalGames - 1 ? currentGame + 1 : 0;
		}
		if (gb.buttons.repeat(BUTTON_LEFT, 4)) {
			currentGame = currentGame > LIST_ROWS ? currentGame - LIST_ROWS : 0;
			listTop = listTop > LIST_ROWS ? listTop - LIST_ROWS : 0;
		}
		if (gb.buttons.repeat(BUTTON_RIGHT, 4)) {
			currentGame = min(currentGame + LIST_ROWS, totalGames - 1);
			listTop += LIST_ROWS;
		}
		selectedFrames = currentGame == before ? selectedFrames + 1 : 0;
		adjustListTop();

		drawList(selectedFrames);

		if (gb.buttons.released(BUTTON_A)) {
			detailedView();
			gb.display.init(80, 64, ColorMode::rgb565); // it may have been a title screen
			adjustListTop();
			selectedFrames = 0;
			continue;
		}
		if (gb.buttons.released(BUTTON_MENU)) {
			settingsView();
		}

		SPI.beginTransaction(SPISettings(24000000, MSBFIRST, SPI_MODE0));
		gb.tft.commandMode();
		SPI.transfer(gb.metaMode.isActive() ? 0x21 : 0x20);
		gb.tft.idleMode();
		SPI.endTransaction();
	}
}
