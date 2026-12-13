#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <limits>
using namespace std;

const int MAX_WORDS = 50;
const int MAX_LEN = 50;

struct WordEntry {
	char category[MAX_LEN];
	char word[MAX_LEN];
};

struct WordBank {
	WordEntry entries[MAX_WORDS];
	int count;
};

struct HangmanGame {
	char secretWord[MAX_LEN];
	char displayWord[MAX_LEN];
	char wrongLetters[26];
	int wrongCount;
	bool guessedLetters[26];
	bool isGameOver;
};

bool IsItAlphaChar(char ch) {
	if ((ch >= 'A' and ch <= 'Z') or (ch >= 'a' and ch <= 'z')) {
		return true;
	}
	return false;
}

char toUpperChar(char ch) {
	if (ch >= 'a' and ch <= 'z') {
		return ch - 32;
	}
	return ch;
}

void initializeGame(HangmanGame* game, const char* word) {
	strcpy((*game).secretWord, word);

	int length = strlen(word);
	for (int i = 0; i < length; i++) {
		(*game).displayWord[i] = '_';
	}
	(*game).displayWord[length] = '\0';

	for (int i = 0; i < 26; i++) {
		(*game).wrongLetters[i] = '\0';
		(*game).guessedLetters[i] = false;
	}

	(*game).wrongCount = 0;
	(*game).isGameOver = false;
}

void printHangman(int wrongCount) {
	if (wrongCount == 0) {
		cout << "  +---+\n  |   |\n      |\n      |\n      |\n      |\n=========" << endl;
	}
	else if (wrongCount == 1) {
		cout << "  +---+\n  |   |\n  O   |\n      |\n      |\n      |\n=========" << endl;
	}
	else if (wrongCount == 2) {
		cout << "  +---+\n  |   |\n  O   |\n  |   |\n      |\n      |\n=========" << endl;
	}
	else if (wrongCount == 3) {
		cout << "  +---+\n  |   |\n  O   |\n /|   |\n      |\n      |\n=========" << endl;
	}
	else if (wrongCount == 4) {
		cout << "  +---+\n  |   |\n  O   |\n /|\\  |\n      |\n      |\n=========" << endl;
	}
	else if (wrongCount == 5) {
		cout << "  +---+\n  |   |\n  O   |\n /|\\  |\n /    |\n      |\n=========" << endl;
	}
	else {
		cout << "  +---+\n  |   |\n  O   |\n /|\\  |\n / \\  |\n      |\n=========" << endl;
	}
}

bool wordIsRevealed(const HangmanGame* game) {
	return strchr((*game).displayWord, '_') == NULL;
}

bool guessWholeWord(HangmanGame* game) {
	char guess[MAX_LEN];
	cout << "Enter the whole word: ";
	cin >> guess;

	int length = strlen(guess);
	for (int i = 0; i < length; i++) {
		guess[i] = toUpperChar(guess[i]);
	}
	guess[length] = '\0';

	if (strcmp(guess, (*game).secretWord) == 0) {
		strcpy((*game).displayWord, (*game).secretWord);
		return true;
	}

	(*game).wrongCount++;
	if ((*game).wrongCount > 6) {
		(*game).wrongCount = 6;
	}
	cout << "Wrong whole-word guess. You lose one wrong-guess penalty." << endl;
	return false;
}

void guessLetter(HangmanGame* game) {
	char input[100];
	cout << "Guess a letter: ";
	cin >> input;

	if (strlen(input) != 1 or !IsItAlphaChar(input[0])) {
		cout << "Please enter exactly one letter." << endl;
		return;
	}

	char letter = toUpperChar(input[0]);
	int index = letter - 'A';

	if ((*game).guessedLetters[index]) {
		cout << "You already guessed " << letter << "." << endl;
		return;
	}

	(*game).guessedLetters[index] = true;
	bool found = false;

	int length = strlen((*game).secretWord);
	for (int i = 0; i < length; i++) {
		if ((*game).secretWord[i] == letter) {
			(*game).displayWord[i] = letter;
			found = true;
		}
	}

	if (!found) {
		for (int i = 0; i < 26; i++) {
			if ((*game).wrongLetters[i] == '\0') {
				(*game).wrongLetters[i] = letter;
				break;
			}
		}
		(*game).wrongCount++;
		if ((*game).wrongCount > 6) {
			(*game).wrongCount = 6;
		}
		cout << "Wrong guess." << endl;
	}
	else {
		cout << "Good guess." << endl;
	}
}

bool loadWordFile(WordBank* bank, const char* filename) {
	(*bank).count = 0;

	ifstream fin(filename);
	if (!fin) {
		cout << "Error: Could not open file " << filename << endl;
		return false;
	}

	char line[150];
	int lineNum = 0;

	while (fin.getline(line, 150)) {
		lineNum++;

		int len = strlen(line);

		if (len == 0) {
			continue;
		}

		int colonPos = -1;
		for (int i = 0; i < len; i++) {
			if (line[i] == ':') {
				colonPos = i;
				break;
			}
		}

		if (colonPos <= 0 or colonPos >= len - 1) {
			cout << "Warning (Line " << lineNum << "): Invalid format. Expected (category:word)" << endl;
			continue;
		}

		char tempCat[MAX_LEN];
		char tempWord[MAX_LEN];

		if (colonPos >= MAX_LEN or (len - colonPos - 1) >= MAX_LEN) {
			cout << "Warning (Line " << lineNum << "): Category or word too long." << endl;
			continue;
		}

		for (int i = 0; i < colonPos; i++) {
			tempCat[i] = line[i];
		}
		tempCat[colonPos] = '\0';

		int letterIndex = 0;
		bool validWord = true;
		for (int i = colonPos + 1; i < len; i++) {
			if (!IsItAlphaChar(line[i])) {
				validWord = false;
				break;
			}
			tempWord[letterIndex] = toUpperChar(line[i]);
			letterIndex++;
		}
		tempWord[letterIndex] = '\0';

		if (!validWord or letterIndex == 0) {
			cout << "Warning (Line " << lineNum << "): Word must contain letters only." << endl;
			continue;
		}

		if ((*bank).count >= MAX_WORDS) {
			cout << "Warning (Line " << lineNum << "): Maximum word limit reached." << endl;
			break;
		}

		int currentSlot = (*bank).count;
		strcpy((*bank).entries[currentSlot].category, tempCat);
		strcpy((*bank).entries[currentSlot].word, tempWord);
		(*bank).count++;
	}

	fin.close();
	return true;
}

void printCategorySummary(const WordBank* bank) {
	if ((*bank).count == 0) {
		cout << "No valid words loaded." << endl;
		return;
	}

	int animals = 0;
	int countries = 0;
	int science = 0;
	int sports = 0;

	for (int i = 0; i < (*bank).count; i++) {
		if ((*bank).entries[i].category[0] == 'A') {
			animals++;
		}
		else if ((*bank).entries[i].category[0] == 'C') {
			countries++;
		}
		else if ((*bank).entries[i].category[0] == 'S' and (*bank).entries[i].category[1] == 'c') {
			science++;
		}
		else if ((*bank).entries[i].category[0] == 'S' and (*bank).entries[i].category[1] == 'p') {
			sports++;
		}
	}

	cout << endl << "Loaded Categories:" << endl;
	cout << "- Animals: " << animals << " words" << endl;
	cout << "- Countries: " << countries << " words" << endl;
	cout << "- Science: " << science << " words" << endl;
	cout << "- Sports: " << sports << " words" << endl;
	cout << "Total valid words: " << (*bank).count << endl;
}

void setTwoPlayerGame(HangmanGame* game, char categoryOut[]) {
	categoryOut[0] = '\0';
	char tempWord[MAX_LEN] = "";

	cout << endl << "--- Two Player Mode ---" << endl;

	while (true) {
		cout << "Player 1, enter secret word (hidden): \033[8m";
		cin >> tempWord;
		cout << "\033[0m";

		int len = strlen(tempWord);
		cout << "\033[1A\033[2KPlayer 1, enter secret word (hidden): ";
		for (int i = 0; i < len; i++) {
			cout << "*";
		}
		cout << endl;

		if (len == 0 or len >= MAX_LEN) {
			cout << "Word should be between 1 and " << MAX_LEN - 1 << " letters." << endl;
			continue;
		}

		bool validWord = true;
		for (int i = 0; i < len; i++) {
			if (!IsItAlphaChar(tempWord[i])) {
				validWord = false;
				break;
			}
			tempWord[i] = toUpperChar(tempWord[i]);
		}

		if (!validWord) {
			cout << "Word should contain letters only." << endl;
			continue;
		}

		break;
	}

	cin.ignore(numeric_limits<streamsize>::max(), '\n');
	cout << "Enter optional category (or press Enter for Custom): ";
	cin.getline(categoryOut, MAX_LEN);

	if (strlen(categoryOut) == 0) {
		strcpy(categoryOut, "Custom");
	}

	initializeGame(game, tempWord);
}

struct GameStats {
	int gamesPlayed;
	int wins;
	int currentStreak;
	int bestStreak;
	char topNames[5][5];
	int topScores[5];
};

void initStats(GameStats* stats) {
	(*stats).gamesPlayed = 0;
	(*stats).wins = 0;
	(*stats).currentStreak = 0;
	(*stats).bestStreak = 0;

	for (int i = 0; i < 5; i++) {
		strcpy((*stats).topNames[i], "----");
		(*stats).topScores[i] = 0;
	}
}

void loadStats(GameStats* stats, const char* filename) {
	initStats(stats);

	ifstream fin(filename);
	if (!fin) {
		return;
	}

	fin >> (*stats).gamesPlayed;
	fin >> (*stats).wins;
	fin >> (*stats).currentStreak;
	fin >> (*stats).bestStreak;

	if (fin.fail()) {
		initStats(stats);
		fin.close();
		return;
	}

	for (int i = 0; i < 5; i++) {
		char tempName[20] = "";
		int tempScore = 0;
		fin >> tempName >> tempScore;

		if (fin.fail()) {
			break;
		}

		for (int j = 0; j < 4; j++) {
			if (tempName[j] != '\0') {
				(*stats).topNames[i][j] = tempName[j];
			}
			else {
				(*stats).topNames[i][j] = '-';
			}
		}
		(*stats).topNames[i][4] = '\0';
		(*stats).topScores[i] = tempScore;
	}

	fin.close();
}

void saveStats(const GameStats* stats, const char* filename) {
	ofstream fout(filename);
	if (!fout) {
		cout << "Warning: Could not save statistics to " << filename << endl;
		return;
	}

	fout << (*stats).gamesPlayed << " "
		<< (*stats).wins << " "
		<< (*stats).currentStreak << " "
		<< (*stats).bestStreak << endl;

	for (int i = 0; i < 5; i++) {
		fout << (*stats).topNames[i] << " " << (*stats).topScores[i] << endl;
	}

	fout.close();
}

void recordGameResult(GameStats* stats, bool won, int wordLength, int wrongGuessesLeft) {
	(*stats).gamesPlayed++;

	if (!won) {
		(*stats).currentStreak = 0;
		return;
	}

	(*stats).wins++;
	(*stats).currentStreak++;
	if ((*stats).currentStreak > (*stats).bestStreak) {
		(*stats).bestStreak = (*stats).currentStreak;
	}

	int score = (10 * wordLength) + (20 * wrongGuessesLeft);
	cout << "Round Score: " << score << endl;

	int insertPos = -1;
	for (int i = 0; i < 5; i++) {
		if (score > (*stats).topScores[i]) {
			insertPos = i;
			break;
		}
	}

	if (insertPos != -1) {
		char tagInput[50] = "";
		char cleanTag[5] = "AAAA";

		cout << "NEW TOP-5 HIGH SCORE! (#" << (insertPos + 1) << ")" << endl;
		while (true) {
			cout << "Enter a 4-letter name (letters only): ";
			cin >> tagInput;

			if (strlen(tagInput) != 4) {
				cout << "Name must be exactly 4 letters." << endl;
				continue;
			}

			bool validTag = true;
			for (int i = 0; i < 4; i++) {
				if (!IsItAlphaChar(tagInput[i])) {
					validTag = false;
					break;
				}
				cleanTag[i] = toUpperChar(tagInput[i]);
			}
			cleanTag[4] = '\0';

			if (!validTag) {
				cout << "Name must contain letters only." << endl;
				continue;
			}

			break;
		}

		for (int i = 4; i > insertPos; i--) {
			(*stats).topScores[i] = (*stats).topScores[i - 1];
			strcpy((*stats).topNames[i], (*stats).topNames[i - 1]);
		}

		(*stats).topScores[insertPos] = score;
		strcpy((*stats).topNames[insertPos], cleanTag);
	}
}

void printStats(const GameStats* stats) {
	cout << endl << "==============================" << endl;
	cout << "     STATISTICS & TOP 5       " << endl;
	cout << "==============================" << endl;
	cout << "Games Played   : " << (*stats).gamesPlayed << endl;
	cout << "Wins           : " << (*stats).wins << endl;
	cout << "Current Streak : " << (*stats).currentStreak << endl;
	cout << "Best Streak    : " << (*stats).bestStreak << endl;
	cout << "------------------------------" << endl;
	cout << "Rank   Name   Score" << endl;
	for (int i = 0; i < 5; i++) {
		cout << " #" << (i + 1) << "    " << (*stats).topNames[i] << "    " << (*stats).topScores[i] << endl;
	}
	cout << "==============================" << endl;
}


int main() {
	WordBank bank;

	if (!loadWordFile(&bank, "words.txt")) {
		return 1;
	}

	printCategorySummary(&bank);

	if (bank.count == 0) {
		cout << "No words available to play." << endl;
		return 1;
	}

	GameStats stats;
	loadStats(&stats, "stats.txt");

	srand((unsigned int)time(0));

	HangmanGame game;
	char activeCategory[MAX_LEN] = "";

	cout << endl << "1. Single Player" << endl;
	cout << "2. Two Players" << endl;
	cout << "3. View Statistics & High Scores" << endl;
	cout << "Select mode: ";

	int modeChoice = 1;
	cin >> modeChoice;
	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		modeChoice = 1;
	}

	if (modeChoice == 3) {
		printStats(&stats);
		return 0;
	}
	else if (modeChoice == 2) {
		setTwoPlayerGame(&game, activeCategory);
	}
	else {
		int selectedIndex = rand() % bank.count;
		initializeGame(&game, bank.entries[selectedIndex].word);
		strcpy(activeCategory, bank.entries[selectedIndex].category);
	}

	cout << endl << "Category: " << activeCategory << endl;
	cout << "Guess the word, or guess the whole word for a chance to win immediately." << endl;

	while (game.wrongCount < 6 and !wordIsRevealed(&game)) {
		printHangman(game.wrongCount);
		cout << endl << "Word: " << game.displayWord << endl;

		if (game.wrongCount > 0) {
			cout << "Wrong letters: ";
			bool first = true;
			for (int i = 0; i < 26; i++) {
				if (game.wrongLetters[i] != '\0') {
					if (!first) {
						cout << ", ";
					}
					cout << game.wrongLetters[i];
					first = false;
				}
			}
			if (first) {
				cout << "(none)";
			}
			cout << "  (" << game.wrongCount << "/6 wrong)" << endl;
		}

		cout << endl << "1. Guess a letter" << endl;
		cout << "2. Guess the whole word" << endl;
		cout << "Choose 1 or 2: ";

		int choice;
		cin >> choice;
		if (cin.fail()) {
			cin.clear();
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			cout << "Invalid choice. Please enter 1 or 2." << endl;
			continue;
		}

		if (choice == 1) {
			guessLetter(&game);
		}
		else if (choice == 2) {
			guessWholeWord(&game);
		}
		else {
			cout << "Invalid choice. Please enter 1 or 2." << endl;
		}
	}

	printHangman(game.wrongCount);
	cout << endl << "Word: " << game.displayWord << endl;
	game.isGameOver = true;

	bool won = wordIsRevealed(&game);
	if (won) {
		cout << "Congratulations! You won. The word was " << game.secretWord << "." << endl;
	}
	else {
		cout << "You lost. The word was " << game.secretWord << "." << endl;
	}

	int wordLength = strlen(game.secretWord);
	int wrongGuessesLeft = 6 - game.wrongCount;
	recordGameResult(&stats, won, wordLength, wrongGuessesLeft);
	saveStats(&stats, "stats.txt");
	printStats(&stats);

	return 0;
}
