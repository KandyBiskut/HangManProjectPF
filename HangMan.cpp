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

bool matchesPattern(const char candidate[], const HangmanGame* game) {
	int len = strlen((*game).secretWord);
	if ((int)strlen(candidate) != len) {
		return false;
	}

	for (int i = 0; i < len; i++) {
		char revealed = (*game).displayWord[i];
		if (revealed != '_') {
			if (candidate[i] != revealed) {
				return false;
			}
		}
		else {
			int idx = candidate[i] - 'A';
			if (idx >= 0 and idx < 26 and (*game).guessedLetters[idx]) {
				return false;
			}
		}
	}

	return true;
}

char chooseNormalComputerLetter(const WordBank* bank, const HangmanGame* game, int* possibleCountOut) {
	bool possible[MAX_WORDS];
	int possibleCount = 0;

	for (int i = 0; i < (*bank).count; i++) {
		if (matchesPattern((*bank).entries[i].word, game)) {
			possible[i] = true;
			possibleCount++;
		}
		else {
			possible[i] = false;
		}
	}

	*possibleCountOut = possibleCount;

	int wordCounts[26];
	for (int i = 0; i < 26; i++) {
		wordCounts[i] = 0;
	}

	if (possibleCount > 0) {
		int wordLen = strlen((*game).secretWord);

		for (int i = 0; i < (*bank).count; i++) {
			if (!possible[i]) {
				continue;
			}

			bool seenInWord[26];
			for (int k = 0; k < 26; k++) {
				seenInWord[k] = false;
			}

			for (int pos = 0; pos < wordLen; pos++) {
				char ch = (*bank).entries[i].word[pos];
				int idx = ch - 'A';
				if (idx >= 0 and idx < 26 and !(*game).guessedLetters[idx] and !seenInWord[idx]) {
					wordCounts[idx]++;
					seenInWord[idx] = true;
				}
			}
		}

		int bestIdx = -1;
		int bestCount = -1;
		for (int i = 0; i < 26; i++) {
			if (!(*game).guessedLetters[i] and wordCounts[i] > bestCount) {
				bestCount = wordCounts[i];
				bestIdx = i;
			}
		}

		if (bestIdx != -1 and bestCount > 0) {
			return (char)('A' + bestIdx);
		}
	}

	char fallbackOrder[] = "ETAOINSHRDLCUMWFGYPBVKJXQZ";
	for (int i = 0; i < 26; i++) {
		int idx = fallbackOrder[i] - 'A';
		if (!(*game).guessedLetters[idx]) {
			return fallbackOrder[i];
		}
	}

	return 'E';
}

void runNormalComputerGuesser(const WordBank* bank) {
	cout << endl << "--- Computer Guesser (Normal Mode) ---" << endl;
	cout << "1. Pick a random word from words.txt" << endl;
	cout << "2. Type your own secret word for the computer to guess" << endl;
	cout << "Choose option: ";

	int subChoice = 1;
	cin >> subChoice;
	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		subChoice = 1;
	}

	char targetWord[MAX_LEN] = "";
	if (subChoice == 2) {
		while (true) {
			cout << "Enter a word for the computer to guess (letters only): ";
			cin >> targetWord;

			int len = strlen(targetWord);
			bool valid = (len > 0 and len < MAX_LEN);
			for (int i = 0; i < len; i++) {
				if (!IsItAlphaChar(targetWord[i])) {
					valid = false;
					break;
				}
				targetWord[i] = toUpperChar(targetWord[i]);
			}

			if (valid) {
				break;
			}
			cout << "Word must contain letters only." << endl;
		}
	}
	else {
		int idx = rand() % (*bank).count;
		strcpy(targetWord, (*bank).entries[idx].word);
		cout << "Computer will guess a word from category: " << (*bank).entries[idx].category << endl;
	}

	HangmanGame aiGame;
	initializeGame(&aiGame, targetWord);

	int turn = 1;
	while (aiGame.wrongCount < 6 and !wordIsRevealed(&aiGame)) {
		int possibleLeft = 0;
		char guess = chooseNormalComputerLetter(bank, &aiGame, &possibleLeft);

		cout << endl << "Turn " << turn << " | Possible words left: " << possibleLeft << endl;
		cout << "Word: " << aiGame.displayWord << " | Computer guesses: " << guess << endl;

		int idx = guess - 'A';
		aiGame.guessedLetters[idx] = true;

		bool found = false;
		int len = strlen(aiGame.secretWord);
		for (int i = 0; i < len; i++) {
			if (aiGame.secretWord[i] == guess) {
				aiGame.displayWord[i] = guess;
				found = true;
			}
		}

		if (!found) {
			aiGame.wrongCount++;
			cout << "-> Miss! (" << aiGame.wrongCount << "/6 wrong)" << endl;
		}
		else {
			cout << "-> Hit!" << endl;
		}

		turn++;
	}

	printHangman(aiGame.wrongCount);
	if (wordIsRevealed(&aiGame)) {
		cout << "Computer WON! Guessed " << aiGame.secretWord << " with " << aiGame.wrongCount << " wrong guesses." << endl;
	}
	else {
		cout << "Computer LOST! The word was " << aiGame.secretWord << "." << endl;
	}
}

char chooseAdvancedComputerLetter(const WordBank* bank, const HangmanGame* game, int* possibleCountOut) {
	bool possible[MAX_WORDS];
	int possibleCount = 0;

	for (int i = 0; i < (*bank).count; i++) {
		if (matchesPattern((*bank).entries[i].word, game)) {
			possible[i] = true;
			possibleCount++;
		}
		else {
			possible[i] = false;
		}
	}

	*possibleCountOut = possibleCount;

	int positionScores[26];
	int slotCoverage[26][MAX_LEN];
	for (int i = 0; i < 26; i++) {
		positionScores[i] = 0;
		for (int p = 0; p < MAX_LEN; p++) {
			slotCoverage[i][p] = 0;
		}
	}

	if (possibleCount > 0) {
		int wordLen = strlen((*game).secretWord);

		for (int i = 0; i < (*bank).count; i++) {
			if (!possible[i]) {
				continue;
			}

			for (int pos = 0; pos < wordLen; pos++) {
				if ((*game).displayWord[pos] != '_') {
					continue;
				}

				char ch = (*bank).entries[i].word[pos];
				int idx = ch - 'A';
				if (idx >= 0 and idx < 26 and !(*game).guessedLetters[idx]) {
					positionScores[idx] += 2;
					if (slotCoverage[idx][pos] == 0) {
						positionScores[idx] += 1;
						slotCoverage[idx][pos] = 1;
					}
				}
			}
		}

		int bestIdx = -1;
		int bestScore = -1;
		for (int i = 0; i < 26; i++) {
			if (!(*game).guessedLetters[i] and positionScores[i] > bestScore) {
				bestScore = positionScores[i];
				bestIdx = i;
			}
		}

		if (bestIdx != -1 and bestScore > 0) {
			return (char)('A' + bestIdx);
		}
	}

	char fallbackOrder[] = "ETAOINSHRDLCUMWFGYPBVKJXQZ";
	for (int i = 0; i < 26; i++) {
		int idx = fallbackOrder[i] - 'A';
		if (!(*game).guessedLetters[idx]) {
			return fallbackOrder[i];
		}
	}

	return 'E';
}

void runAdvancedBenchmark(const WordBank* bank) {
	int advTotalWrong = 0;
	int advWins = 0;
	int normTotalWrong = 0;
	int normWins = 0;

	for (int w = 0; w < (*bank).count; w++) {
		HangmanGame advGame;
		initializeGame(&advGame, (*bank).entries[w].word);

		while (advGame.wrongCount < 6 and !wordIsRevealed(&advGame)) {
			int possibleLeft = 0;
			char guess = chooseAdvancedComputerLetter(bank, &advGame, &possibleLeft);
			int idx = guess - 'A';
			advGame.guessedLetters[idx] = true;

			bool found = false;
			int len = strlen(advGame.secretWord);
			for (int i = 0; i < len; i++) {
				if (advGame.secretWord[i] == guess) {
					advGame.displayWord[i] = guess;
					found = true;
				}
			}
			if (!found) {
				advGame.wrongCount++;
			}
		}

		advTotalWrong += advGame.wrongCount;
		if (wordIsRevealed(&advGame)) {
			advWins++;
		}

		HangmanGame normGame;
		initializeGame(&normGame, (*bank).entries[w].word);

		while (normGame.wrongCount < 6 and !wordIsRevealed(&normGame)) {
			int possibleLeft = 0;
			char guess = chooseNormalComputerLetter(bank, &normGame, &possibleLeft);
			int idx = guess - 'A';
			normGame.guessedLetters[idx] = true;

			bool found = false;
			int len = strlen(normGame.secretWord);
			for (int i = 0; i < len; i++) {
				if (normGame.secretWord[i] == guess) {
					normGame.displayWord[i] = guess;
					found = true;
				}
			}
			if (!found) {
				normGame.wrongCount++;
			}
		}

		normTotalWrong += normGame.wrongCount;
		if (wordIsRevealed(&normGame)) {
			normWins++;
		}
	}

	double advAvgWrong = (double)advTotalWrong / (*bank).count;
	double normAvgWrong = (double)normTotalWrong / (*bank).count;

	cout << endl << "=== Computer Guesser Benchmark (" << (*bank).count << " words) ===" << endl;
	cout << "Advanced (Positional) : Solved " << advWins << "/" << (*bank).count
		<< " | Avg wrong guesses: " << advAvgWrong << endl;
	cout << "Normal (Frequency)    : Solved " << normWins << "/" << (*bank).count
		<< " | Avg wrong guesses: " << normAvgWrong << endl;
}

void runAdvancedComputerGuesser(const WordBank* bank) {
	cout << endl << "--- Computer Guesser (Advanced Mode) ---" << endl;
	cout << "1. Pick a random word from words.txt" << endl;
	cout << "2. Type your own secret word for the computer to guess" << endl;
	cout << "3. Benchmark average wrong guesses over whole word list" << endl;
	cout << "Choose option: ";

	int subChoice = 1;
	cin >> subChoice;
	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		subChoice = 1;
	}

	if (subChoice == 3) {
		runAdvancedBenchmark(bank);
		return;
	}

	char targetWord[MAX_LEN] = "";
	if (subChoice == 2) {
		while (true) {
			cout << "Enter a word for the computer to guess (letters only): ";
			cin >> targetWord;

			int len = strlen(targetWord);
			bool valid = (len > 0 and len < MAX_LEN);
			for (int i = 0; i < len; i++) {
				if (!IsItAlphaChar(targetWord[i])) {
					valid = false;
					break;
				}
				targetWord[i] = toUpperChar(targetWord[i]);
			}

			if (valid) {
				break;
			}
			cout << "Word must contain letters only." << endl;
		}
	}
	else {
		int idx = rand() % (*bank).count;
		strcpy(targetWord, (*bank).entries[idx].word);
		cout << "Computer will guess a word from category: " << (*bank).entries[idx].category << endl;
	}

	HangmanGame aiGame;
	initializeGame(&aiGame, targetWord);

	int turn = 1;
	while (aiGame.wrongCount < 6 and !wordIsRevealed(&aiGame)) {
		int possibleLeft = 0;
		char guess = chooseAdvancedComputerLetter(bank, &aiGame, &possibleLeft);

		cout << endl << "Turn " << turn << " | Possible words left: " << possibleLeft << endl;
		cout << "Word: " << aiGame.displayWord << " | Computer guesses: " << guess << endl;

		int idx = guess - 'A';
		aiGame.guessedLetters[idx] = true;

		bool found = false;
		int len = strlen(aiGame.secretWord);
		for (int i = 0; i < len; i++) {
			if (aiGame.secretWord[i] == guess) {
				aiGame.displayWord[i] = guess;
				found = true;
			}
		}

		if (!found) {
			aiGame.wrongCount++;
			cout << "-> Miss! (" << aiGame.wrongCount << "/6 wrong)" << endl;
		}
		else {
			cout << "-> Hit!" << endl;
		}

		turn++;
	}

	printHangman(aiGame.wrongCount);
	if (wordIsRevealed(&aiGame)) {
		cout << "Advanced Computer WON! Guessed " << aiGame.secretWord << " with " << aiGame.wrongCount << " wrong guesses." << endl;
	}
	else {
		cout << "Advanced Computer LOST! The word was " << aiGame.secretWord << "." << endl;
	}
}

int selectTimedSubMode() {
	cout << endl << "--- Timed Mode (Letter Guessing Only) ---" << endl;
	cout << "1. Normal Timed (15 seconds per guess)" << endl;
	cout << "2. Blitz Mode (7 seconds per guess)" << endl;
	cout << "Choose speed: ";

	int timerChoice = 1;
	cin >> timerChoice;
	if (cin.fail()) {
		cin.clear();
		cin.ignore(numeric_limits<streamsize>::max(), '\n');
		timerChoice = 1;
	}

	if (timerChoice == 2) {
		cout << "Blitz Mode active: 7 seconds per letter!" << endl;
		return 7;
	}

	cout << "Normal Timed active: 15 seconds per letter!" << endl;
	return 15;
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

void guessLetter(HangmanGame* game, int timeLimit) {
	if (timeLimit > 0) {
		cout << "[Timer: " << timeLimit << "s] ";
	}

	time_t startTime = time(0);
	char input[100];
	cout << "Guess a letter: ";
	cin >> input;
	time_t endTime = time(0);

	int elapsed = (int)difftime(endTime, startTime);
	if (timeLimit > 0 and elapsed > timeLimit) {
		(*game).wrongCount++;
		if ((*game).wrongCount > 6) {
			(*game).wrongCount = 6;
		}
		cout << "TIME'S UP! (" << elapsed << "s / " << timeLimit << "s). Counts as 1 wrong guess." << endl;
		return;
	}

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
	int timeLimit = 0;

	cout << endl << "1. Single Player" << endl;
	cout << "2. Two Players" << endl;
	cout << "3. View Statistics & High Scores" << endl;
	cout << "4. Computer Guesser" << endl;
	cout << "5. Timed Mode (Normal / Blitz)" << endl;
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
	else if (modeChoice == 4) {
		cout << endl << "1. Normal Computer Guesser" << endl;
		cout << "2. Advanced Computer Guesser (Positional + Benchmark)" << endl;
		cout << "Choose computer level: ";

		int aiChoice = 1;
		cin >> aiChoice;
		if (cin.fail()) {
			cin.clear();
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			aiChoice = 1;
		}

		if (aiChoice == 2) {
			runAdvancedComputerGuesser(&bank);
		}
		else {
			runNormalComputerGuesser(&bank);
		}
		return 0;
	}
	else if (modeChoice == 5) {
		timeLimit = selectTimedSubMode();
		int selectedIndex = rand() % bank.count;
		initializeGame(&game, bank.entries[selectedIndex].word);
		strcpy(activeCategory, bank.entries[selectedIndex].category);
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
	if (timeLimit > 0) {
		cout << "Timed Mode: Guess one letter at a time before the clock runs out!" << endl;
	}
	else {
		cout << "Guess the word, or guess the whole word for a chance to win immediately." << endl;
	}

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

		if (timeLimit > 0) {
			cout << endl;
			guessLetter(&game, timeLimit);
		}
		else {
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
				guessLetter(&game, 0);
			}
			else if (choice == 2) {
				guessWholeWord(&game);
			}
			else {
				cout << "Invalid choice. Please enter 1 or 2." << endl;
			}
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
