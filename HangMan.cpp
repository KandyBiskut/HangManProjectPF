#include <iostream>
#include <fstream>
#include <cstring>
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

int main() {
	WordBank bank;

	if (!loadWordFile(&bank, "words.txt")) {
		return 1;
	}

	printCategorySummary(&bank);

	return 0;
}