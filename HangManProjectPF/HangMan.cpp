#include <array>
#include <cctype>
#include <climits>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

namespace {

const size_t MAX_ENTRY_LENGTH = 149;
const int MAX_WORDS = 50;
const int MAX_WRONG_GUESSES = 6;
const int LEADERBOARD_SIZE = 5;

struct WordEntry {
	string category;
	string word;
};

struct WordBank {
	WordEntry entries[MAX_WORDS];
	int count;

	WordBank() : count(0) {}
};

struct Game {
	string secretWord;
	string displayWord;
	bool hiddenPositions[MAX_ENTRY_LENGTH];
	array<bool, 26> guessedLetters;
	string wrongLetters;
	int wrongCount;

	Game() : wrongCount(0) {
		guessedLetters.fill(false);
	for (size_t i = 0; i < MAX_ENTRY_LENGTH; ++i) {
		hiddenPositions[i] = false;
	}
	}
};

struct ScoreEntry {
	string name;
	int score;

	ScoreEntry() : name("----"), score(0) {}
};

struct GameStats {
	int gamesPlayed;
	int wins;
	int currentStreak;
	int bestStreak;
	ScoreEntry leaderboard[LEADERBOARD_SIZE];

	GameStats() : gamesPlayed(0), wins(0), currentStreak(0), bestStreak(0) {}
};

bool isLetter(char ch) {
	return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
}

char toUpper(char ch) {
	return ch >= 'a' && ch <= 'z' ? static_cast<char>(ch - ('a' - 'A')) : ch;
}

string trim(const string& value) {
	size_t first = 0;
	while (first < value.size() && isspace(static_cast<unsigned char>(value[first]))) {
		++first;
	}
	size_t last = value.size();
	while (last > first && isspace(static_cast<unsigned char>(value[last - 1]))) {
		--last;
	}
	return value.substr(first, last - first);
}

string uppercase(string value) {
	for (size_t i = 0; i < value.size(); ++i) {
		value[i] = toUpper(value[i]);
	}
	return value;
}

bool containsLetter(const string& value) {
	for (size_t i = 0; i < value.size(); ++i) {
		if (isLetter(value[i])) {
			return true;
		}
	}
	return false;
}

bool isLettersOnly(const string& value) {
	if (value.empty()) {
		return false;
	}
	for (size_t i = 0; i < value.size(); ++i) {
		if (!isLetter(value[i])) {
			return false;
		}
	}
	return true;
}

bool readLine(istream& input, ostream& output, const string& prompt,
	string& line) {
	output << prompt;
	return static_cast<bool>(getline(input, line));
}

bool parseInteger(const string& text, int& value) {
	const string cleaned = trim(text);
	if (cleaned.empty()) {
		return false;
	}
	size_t index = 0;
	bool negative = false;
	if (cleaned[index] == '-' || cleaned[index] == '+') {
		negative = cleaned[index] == '-';
		if (++index == cleaned.size()) {
			return false;
		}
	}
	long long parsed = 0;
	for (; index < cleaned.size(); ++index) {
		if (cleaned[index] < '0' || cleaned[index] > '9') {
			return false;
		}
		parsed = parsed * 10 + (cleaned[index] - '0');
		if (parsed > static_cast<long long>(INT_MAX) + 1) {
			return false;
		}
	}
	if ((!negative && parsed > INT_MAX) || (negative && parsed > static_cast<long long>(INT_MAX) + 1)) {
		return false;
	}
	value = static_cast<int>(negative ? -parsed : parsed);
	return true;
}

bool readChoice(istream& input, ostream& output, const string& prompt,
	int& choice) {
	string line;
	if (!readLine(input, output, prompt, line)) {
		return false;
	}
	if (!parseInteger(line, choice)) {
		choice = -1;
	}
	return true;
}

int countLetters(const string& word) {
	int count = 0;
	for (size_t i = 0; i < word.size(); ++i) {
		if (isLetter(word[i])) {
			++count;
		}
	}
	return count;
}

int countRareLetters(const string& word) {
	const string rareLetters = "JQXZKVWY";
	bool seen[26] = {};
	int count = 0;
	for (size_t i = 0; i < word.size(); ++i) {
		const char letter = toUpper(word[i]);
		if (isLetter(letter) && rareLetters.find(letter) != string::npos &&
			!seen[letter - 'A']) {
			seen[letter - 'A'] = true;
			++count;
		}
	}
	return count;
}

bool matchesDifficulty(const string& word, int difficulty) {
	const int letters = countLetters(word);
	const int rare = countRareLetters(word);
	if (letters == 0) {
		return false;
	}
	const bool easy = letters <= 5 && rare <= 1;
	const bool hard = letters >= 9 || rare >= 3;
	if (difficulty == 1) {
		return easy;
	}
	if (difficulty == 2) {
		return !easy && !hard;
	}
	return difficulty == 3 && hard;
}

bool loadWordFile(const string& filename, WordBank& bank, ostream& output) {
	bank.count = 0;
	ifstream file(filename.c_str());
	if (!file) {
		output << "Error: Could not open file " << filename << ".\n";
		return false;
	}

	string line;
	int lineNumber = 0;
	while (getline(file, line)) {
		++lineNumber;
		if (trim(line).empty()) {
			continue;
		}
		if (line.size() > MAX_ENTRY_LENGTH) {
			output << "Warning (Line " << lineNumber << "): Entry is too long.\n";
			continue;
		}

		const size_t separator = line.find(':');
		if (separator == string::npos) {
			output << "Warning (Line " << lineNumber
				<< "): Invalid format. Expected category:word.\n";
			continue;
		}

		const string category = trim(line.substr(0, separator));
		const string word = trim(line.substr(separator + 1));
		if (category.empty() || !isLettersOnly(word)) {
			output << "Warning (Line " << lineNumber
				<< "): Category must not be empty and words must contain letters only.\n";
			continue;
		}

		if (bank.count == MAX_WORDS) {
			output << "Warning: Maximum word limit reached.\n";
			break;
		}
		bank.entries[bank.count].category = category;
		bank.entries[bank.count].word = uppercase(word);
		++bank.count;
	}

	if (file.bad()) {
		output << "Error: Could not read file " << filename << ".\n";
		bank.count = 0;
		return false;
	}
	return true;
}

bool loadPhraseFile(const string& filename, WordBank& bank, ostream& output) {
	bank.count = 0;
	ifstream file(filename.c_str());
	if (!file) {
		output << "Error: Could not open file " << filename << ".\n";
		return false;
	}

	string line;
	int lineNumber = 0;
	while (getline(file, line)) {
		++lineNumber;
		line = trim(line);
		if (line.empty()) {
			continue;
		}
		if (line.size() > MAX_ENTRY_LENGTH) {
			output << "Warning (Line " << lineNumber << "): Phrase is too long.\n";
			continue;
		}
		if (!containsLetter(line)) {
			output << "Warning (Line " << lineNumber
				<< "): Phrase must contain at least one letter.\n";
			continue;
		}

		if (bank.count == MAX_WORDS) {
			output << "Warning: Maximum phrase limit reached.\n";
			break;
		}
		bank.entries[bank.count].category = "Phrase";
		bank.entries[bank.count].word = uppercase(line);
		++bank.count;
	}

	if (file.bad()) {
		output << "Error: Could not read file " << filename << ".\n";
		bank.count = 0;
		return false;
	}
	return true;
}

int findRandomWord(const WordBank& bank, const string& category, int difficulty) {
	int candidates[MAX_WORDS];
	int count = 0;
	for (int i = 0; i < bank.count; ++i) {
		if ((category.empty() || bank.entries[i].category == category) &&
			matchesDifficulty(bank.entries[i].word, difficulty)) {
			candidates[count++] = i;
		}
	}
	return count == 0 ? -1 : candidates[rand() % count];
}

bool initializeGame(Game& game, const string& word) {
	if (word.empty() || word.size() > MAX_ENTRY_LENGTH || !containsLetter(word)) {
		return false;
	}
	game.secretWord = uppercase(word);
	game.displayWord.clear();
	for (size_t i = 0; i < game.secretWord.size(); ++i) {
		const bool hidden = isLetter(game.secretWord[i]);
		game.displayWord += hidden ? '_' : game.secretWord[i];
		game.hiddenPositions[i] = hidden;
	}
	game.guessedLetters.fill(false);
	game.wrongLetters.clear();
	game.wrongCount = 0;
	return true;
}

bool wordIsRevealed(const Game& game) {
	for (size_t i = 0; i < game.secretWord.size(); ++i) {
		if (game.hiddenPositions[i]) {
			return false;
		}
	}
	return true;
}

enum GuessResult {
	GUESS_INVALID,
	GUESS_REPEATED,
	GUESS_CORRECT,
	GUESS_WRONG
};

GuessResult guessLetter(Game& game, const string& input) {
	if (input.size() != 1 || !isLetter(input[0])) {
		return GUESS_INVALID;
	}
	const char letter = toUpper(input[0]);
	const int index = letter - 'A';
	if (game.guessedLetters[index]) {
		return GUESS_REPEATED;
	}

	game.guessedLetters[index] = true;
	bool found = false;
	for (size_t i = 0; i < game.secretWord.size(); ++i) {
		if (game.secretWord[i] == letter) {
			game.displayWord[i] = letter;
			game.hiddenPositions[i] = false;
			found = true;
		}
	}
	if (!found) {
		game.wrongLetters += letter;
		if (game.wrongCount < MAX_WRONG_GUESSES) ++game.wrongCount;
		return GUESS_WRONG;
	}
	return GUESS_CORRECT;
}

enum WordGuessResult {
	WORD_GUESS_EMPTY,
	WORD_GUESS_CORRECT,
	WORD_GUESS_WRONG
};

WordGuessResult guessWholeWord(Game& game, const string& input) {
	const string guess = uppercase(trim(input));
	if (guess.empty()) {
		return WORD_GUESS_EMPTY;
	}
	if (guess == game.secretWord) {
		game.displayWord = game.secretWord;
		for (size_t i = 0; i < game.secretWord.size(); ++i) {
			game.hiddenPositions[i] = false;
		}
		return WORD_GUESS_CORRECT;
	}
	if (game.wrongCount < MAX_WRONG_GUESSES) ++game.wrongCount;
	return WORD_GUESS_WRONG;
}

char useHint(Game& game) {
	bool hidden[26] = {};
	for (size_t i = 0; i < game.secretWord.size(); ++i) {
		const char letter = game.secretWord[i];
		if (isLetter(letter) && game.hiddenPositions[i]) {
			hidden[letter - 'A'] = true;
		}
	}

	int choices[26];
	int count = 0;
	for (int i = 0; i < 26; ++i) {
		if (hidden[i] && !game.guessedLetters[i]) {
			choices[count++] = i;
		}
	}
	if (count == 0) {
		return '\0';
	}

	const int index = choices[rand() % count];
	const char letter = static_cast<char>('A' + index);
	game.guessedLetters[index] = true;
	for (size_t i = 0; i < game.secretWord.size(); ++i) {
		if (game.secretWord[i] == letter) {
			game.displayWord[i] = letter;
			game.hiddenPositions[i] = false;
		}
	}
	if (game.wrongCount < MAX_WRONG_GUESSES) ++game.wrongCount;
	return letter;
}

void printHangman(int wrongCount, ostream& output) {
	static const char* drawings[] = {
		"  +---+\n  |   |\n      |\n      |\n      |\n      |\n=========\n",
		"  +---+\n  |   |\n  O   |\n      |\n      |\n      |\n=========\n",
		"  +---+\n  |   |\n  O   |\n  |   |\n      |\n      |\n=========\n",
		"  +---+\n  |   |\n  O   |\n /|   |\n      |\n      |\n=========\n",
		"  +---+\n  |   |\n  O   |\n /|\\  |\n      |\n      |\n=========\n",
		"  +---+\n  |   |\n  O   |\n /|\\  |\n /    |\n      |\n=========\n",
		"  +---+\n  |   |\n  O   |\n /|\\  |\n / \\  |\n      |\n=========\n"
	};
	int stage = wrongCount;
	if (stage < 0) stage = 0;
	if (stage > MAX_WRONG_GUESSES) stage = MAX_WRONG_GUESSES;
	output << drawings[stage];
}

int highScorePosition(const GameStats& stats, int score) {
	for (int i = 0; i < LEADERBOARD_SIZE; ++i) {
		if (score > stats.leaderboard[i].score) {
			return i;
		}
	}
	return -1;
}

void insertHighScore(GameStats& stats, int position, const string& name, int score) {
	for (int i = LEADERBOARD_SIZE - 1; i > position; --i) {
		stats.leaderboard[i] = stats.leaderboard[i - 1];
	}
	stats.leaderboard[position].name = uppercase(name);
	stats.leaderboard[position].score = score;
}

int recordGameResult(GameStats& stats, bool won, int wordLength, int wrongGuessesLeft) {
	if (stats.gamesPlayed < INT_MAX) {
		++stats.gamesPlayed;
	}
	if (!won) {
		stats.currentStreak = 0;
		return 0;
	}

	if (stats.wins < INT_MAX) {
		++stats.wins;
	}
	if (stats.currentStreak < INT_MAX) {
		++stats.currentStreak;
	}
	if (stats.bestStreak < stats.currentStreak) {
		stats.bestStreak = stats.currentStreak;
	}
	return 10 * wordLength + 20 * wrongGuessesLeft;
}

bool loadStats(GameStats& stats, const string& filename, ostream& output) {
	stats = GameStats();
	ifstream file(filename.c_str());
	if (!file) {
		return false;
	}

	long long games = 0;
	long long wins = 0;
	long long current = 0;
	long long best = 0;
	if (!(file >> games >> wins >> current >> best) || games < 0 || wins < 0 ||
		current < 0 || best < current || wins > games || current > wins || best > wins ||
		games > INT_MAX || wins > INT_MAX || current > INT_MAX || best > INT_MAX) {
		output << "Warning: Statistics file is invalid; starting with empty statistics.\n";
		stats = GameStats();
		return false;
	}
	stats.gamesPlayed = static_cast<int>(games);
	stats.wins = static_cast<int>(wins);
	stats.currentStreak = static_cast<int>(current);
	stats.bestStreak = static_cast<int>(best);

	for (int i = 0; i < LEADERBOARD_SIZE; ++i) {
		string name;
		long long score = 0;
		if (!(file >> name >> score) || score < 0 || score > INT_MAX ||
			(name != "----" && !isLettersOnly(name))) {
			output << "Warning: Statistics file is incomplete or invalid; starting fresh.\n";
			stats = GameStats();
			return false;
		}
		if (name != "----" && name.size() != 4) {
			output << "Warning: Statistics file has an invalid player name; starting fresh.\n";
			stats = GameStats();
			return false;
		}
		stats.leaderboard[i].name = uppercase(name);
		stats.leaderboard[i].score = static_cast<int>(score);
	}
	return true;
}

bool saveStats(const GameStats& stats, const string& filename, ostream& output) {
	ofstream file(filename.c_str());
	if (!file) {
		output << "Warning: Could not save statistics to " << filename << ".\n";
		return false;
	}
	file << stats.gamesPlayed << ' ' << stats.wins << ' ' << stats.currentStreak << ' '
		<< stats.bestStreak << '\n';
	for (int i = 0; i < LEADERBOARD_SIZE; ++i) {
		file << stats.leaderboard[i].name << ' ' << stats.leaderboard[i].score << '\n';
	}
	if (!file) {
		output << "Warning: Could not finish saving statistics to " << filename << ".\n";
		return false;
	}
	return true;
}

bool submitHighScore(GameStats& stats, int score, istream& input, ostream& output) {
	const int position = highScorePosition(stats, score);
	if (position < 0) {
		return true;
	}

	output << "NEW TOP-5 HIGH SCORE! (#" << position + 1 << ")\n";
	string name;
	while (readLine(input, output, "Enter a 4-letter name (letters only): ", name)) {
		if (name.size() == 4 && isLettersOnly(name)) {
			insertHighScore(stats, position, name, score);
			return true;
		}
		output << "Name must be exactly 4 letters.\n";
	}
	return false;
}

void printStats(const GameStats& stats, ostream& output) {
	output << "\n==============================\n"
		<< "     STATISTICS & TOP 5       \n"
		<< "==============================\n"
		<< "Games Played   : " << stats.gamesPlayed << '\n'
		<< "Wins           : " << stats.wins << '\n'
		<< "Current Streak : " << stats.currentStreak << '\n'
		<< "Best Streak    : " << stats.bestStreak << '\n'
		<< "------------------------------\n"
		<< "Rank   Name   Score\n";
	for (int i = 0; i < LEADERBOARD_SIZE; ++i) {
		output << " #" << i + 1 << "    " << stats.leaderboard[i].name << "    "
			<< stats.leaderboard[i].score << '\n';
	}
	output << "==============================\n";
}

void printCategorySummary(const WordBank& bank, ostream& output) {
	if (bank.count == 0) {
		output << "No valid words loaded.\n";
		return;
	}
	string categories[MAX_WORDS];
	int counts[MAX_WORDS] = {};
	int categoryCount = 0;
	for (int i = 0; i < bank.count; ++i) {
		int category = 0;
		while (category < categoryCount && categories[category] != bank.entries[i].category) {
			++category;
		}
		if (category == categoryCount) {
			categories[categoryCount] = bank.entries[i].category;
			++categoryCount;
		}
		++counts[category];
	}
	output << "\nLoaded Categories:\n";
	for (int i = 0; i < categoryCount; ++i) {
		output << "- " << categories[i] << ": " << counts[i] << " words\n";
	}
	output << "Total valid words: " << bank.count << '\n';
}

int collectCategories(const WordBank& bank, string categories[MAX_WORDS]) {
	int count = 0;
	for (int i = 0; i < bank.count; ++i) {
		int category = 0;
		while (category < count && categories[category] != bank.entries[i].category) {
			++category;
		}
		if (category == count) {
			categories[count++] = bank.entries[i].category;
		}
	}
	return count;
}

bool chooseCategory(const WordBank& bank, string& selected, istream& input,
	ostream& output) {
	string categories[MAX_WORDS];
	const int categoryCount = collectCategories(bank, categories);
	output << "\nChoose category:\n0. All categories\n";
	for (int i = 0; i < categoryCount; ++i) {
		output << i + 1 << ". " << categories[i] << '\n';
	}
	int choice = 0;
	if (!readChoice(input, output, "Choice: ", choice)) {
		return false;
	}
	if (choice == 0) {
		selected.clear();
	}
	else if (choice > 0 && choice <= categoryCount) {
		selected = categories[choice - 1];
	}
	else {
		output << "Invalid choice; keeping the current category.\n";
		return true;
	}
	output << "Active category: " << (selected.empty() ? "All categories" : selected) << '\n';
	return true;
}

bool setTwoPlayerGame(Game& game, string& category, istream& input,
	ostream& output) {
	output << "\n--- Two Player Mode ---\n";
	string word;
	bool validWord = false;
	const string secretPrompt =
		"Player 1, enter secret word (letters only): \033[8m";
	while (true) {
		const bool gotWord = readLine(input, output, secretPrompt, word);
		output << "\033[0m";
		if (!gotWord) {
			break;
		}
		word = trim(word);
		if (word.size() <= MAX_ENTRY_LENGTH && isLettersOnly(word)) {
			word = uppercase(word);
			validWord = true;
			break;
		}
		output << "Word must be 1-" << MAX_ENTRY_LENGTH << " letters with no spaces.\n";
	}
	if (!validWord) {
		return false;
	}

	string enteredCategory;
	if (!readLine(input, output, "Enter optional category (or press Enter for Custom): ",
		enteredCategory)) {
		return false;
	}
	category = trim(enteredCategory);
	if (category.empty()) {
		category = "Custom";
	}
	return initializeGame(game, word);
}

bool matchesPattern(const string& candidate, const Game& game) {
	if (candidate.size() != game.secretWord.size()) {
		return false;
	}
	for (size_t i = 0; i < candidate.size(); ++i) {
		if (!game.hiddenPositions[i]) {
			if (candidate[i] != game.displayWord[i]) {
				return false;
			}
		}
		else {
			const int index = candidate[i] - 'A';
			if (index >= 0 && index < 26 && game.guessedLetters[index]) {
				return false;
			}
		}
	}
	return true;
}

char chooseComputerLetter(const WordBank& bank, const Game& game, bool advanced,
	int& possibleCount) {
	bool possibleWords[MAX_WORDS] = {};
	possibleCount = 0;
	for (int i = 0; i < bank.count; ++i) {
		possibleWords[i] = matchesPattern(bank.entries[i].word, game);
		if (possibleWords[i]) ++possibleCount;
	}

	array<int, 26> scores = {{ 0 }};
	bool coveredPositions[26][MAX_ENTRY_LENGTH] = {};
	for (int i = 0; i < bank.count; ++i) {
		if (!possibleWords[i]) continue;
		bool seenInWord[26] = {};
		for (size_t position = 0; position < game.secretWord.size(); ++position) {
			if (!game.hiddenPositions[position]) {
				continue;
			}
			const int letter = bank.entries[i].word[position] - 'A';
			if (letter < 0 || letter >= 26 || game.guessedLetters[letter]) {
				continue;
			}
			if (advanced) {
				scores[letter] += 2;
				if (!coveredPositions[letter][position]) {
					++scores[letter];
					coveredPositions[letter][position] = true;
				}
			}
			else if (!seenInWord[letter]) {
				++scores[letter];
				seenInWord[letter] = true;
			}
		}
	}

	int bestLetter = -1;
	for (int i = 0; i < 26; ++i) {
		if (!game.guessedLetters[i] && scores[i] > 0 &&
			(bestLetter < 0 || scores[i] > scores[bestLetter])) {
			bestLetter = i;
		}
	}
	if (bestLetter >= 0) {
		return static_cast<char>('A' + bestLetter);
	}

	const string fallbackOrder = "ETAOINSHRDLCUMWFGYPBVKJXQZ";
	for (size_t i = 0; i < fallbackOrder.size(); ++i) {
		if (!game.guessedLetters[fallbackOrder[i] - 'A']) {
			return fallbackOrder[i];
		}
	}
	return '\0';
}

void runAdvancedBenchmark(const WordBank& bank, ostream& output) {
	if (bank.count == 0) {
		output << "No words are available for the benchmark.\n";
		return;
	}
	int advancedWrong = 0;
	int advancedWins = 0;
	int normalWrong = 0;
	int normalWins = 0;
	for (int word = 0; word < bank.count; ++word) {
		for (int mode = 0; mode < 2; ++mode) {
			Game game;
			initializeGame(game, bank.entries[word].word);
			while (game.wrongCount < MAX_WRONG_GUESSES && !wordIsRevealed(game)) {
				int possible = 0;
				const char guess = chooseComputerLetter(bank, game, mode == 0, possible);
				if (guess == '\0') {
					break;
				}
				guessLetter(game, string(1, guess));
			}
			if (mode == 0) {
				advancedWrong += game.wrongCount;
				advancedWins += wordIsRevealed(game) ? 1 : 0;
			}
			else {
				normalWrong += game.wrongCount;
				normalWins += wordIsRevealed(game) ? 1 : 0;
			}
		}
	}
	output << "\n=== Computer Guesser Benchmark (" << bank.count << " words) ===\n"
		<< "Advanced (Positional) : Solved " << advancedWins << '/' << bank.count
		<< " | Avg wrong guesses: "
		<< static_cast<double>(advancedWrong) / bank.count << '\n'
		<< "Normal (Frequency)    : Solved " << normalWins << '/' << bank.count
		<< " | Avg wrong guesses: "
		<< static_cast<double>(normalWrong) / bank.count << '\n';
}

bool runComputerGame(const WordBank& bank, bool advanced, istream& input,
	ostream& output) {
	output << (advanced ? "\n--- Computer Guesser (Advanced Mode) ---\n"
		: "\n--- Computer Guesser (Normal Mode) ---\n")
		<< "1. Pick a random word from words.txt\n"
		<< "2. Type your own secret word for the computer to guess\n";
	if (advanced) {
		output << "3. Benchmark average wrong guesses over whole word list\n";
	}
	int choice = 0;
	if (!readChoice(input, output, "Choose option: ", choice)) {
		return false;
	}
	if (advanced && choice == 3) {
		runAdvancedBenchmark(bank, output);
		return true;
	}
	if (choice != 1 && choice != 2) {
		output << "Invalid choice.\n";
		return true;
	}

	string targetWord;
	if (choice == 2) {
		bool validWord = false;
		while (readLine(input, output,
			"Enter a word for the computer to guess (letters only): ", targetWord)) {
			targetWord = trim(targetWord);
			if (targetWord.size() <= MAX_ENTRY_LENGTH && isLettersOnly(targetWord)) {
				targetWord = uppercase(targetWord);
				validWord = true;
				break;
			}
			output << "Word must contain 1-" << MAX_ENTRY_LENGTH << " letters only.\n";
		}
		if (!validWord) {
			return false;
		}
	}
	else {
		if (bank.count == 0) {
			output << "No words are available in words.txt. Type a word to use option 2.\n";
			return true;
		}
		const WordEntry& entry = bank.entries[rand() % bank.count];
		targetWord = entry.word;
		output << "Computer will guess a word from category: " << entry.category << '\n';
	}

	Game game;
	if (!initializeGame(game, targetWord)) {
		output << "Could not start the computer guessing round.\n";
		return true;
	}
	int turn = 1;
	while (game.wrongCount < MAX_WRONG_GUESSES && !wordIsRevealed(game)) {
		int possible = 0;
		const char guess = chooseComputerLetter(bank, game, advanced, possible);
		if (guess == '\0') {
			break;
		}
		output << "\nTurn " << turn << " | Possible words left: " << possible << '\n'
			<< "Word: " << game.displayWord << " | Computer guesses: " << guess << '\n';
		const GuessResult result = guessLetter(game, string(1, guess));
		if (result == GUESS_WRONG) {
			output << "-> Miss! (" << game.wrongCount << '/' << MAX_WRONG_GUESSES
				<< " wrong)\n";
		}
		else {
			output << "-> Hit!\n";
		}
		++turn;
	}
	printHangman(game.wrongCount, output);
	if (wordIsRevealed(game)) {
		output << (advanced ? "Advanced Computer WON! Guessed " : "Computer WON! Guessed ")
			<< game.secretWord << " with " << game.wrongCount << " wrong guesses.\n";
	}
	else {
		output << (advanced ? "Advanced Computer LOST! The word was " : "Computer LOST! The word was ")
			<< game.secretWord << ".\n";
	}
	return true;
}

bool playRound(Game& game, GameStats& stats, const string& category,
	const string& statsFile, istream& input, ostream& output) {
	output << "\nCategory: " << category << '\n'
		<< "Choose letters, guess the whole word/phrase, or use a hint.\n";
	while (game.wrongCount < MAX_WRONG_GUESSES && !wordIsRevealed(game)) {
		printHangman(game.wrongCount, output);
		output << "\nWord: " << game.displayWord << "\n"
			<< "Wrong guesses: " << game.wrongCount << '/' << MAX_WRONG_GUESSES << '\n'
			<< "1. Guess a letter\n2. Guess the whole word/phrase\n"
			<< "3. Hint (costs 1 wrong guess)\n";
		int choice = 0;
		if (!readChoice(input, output, "Choose: ", choice)) {
			return false;
		}
		if (choice == 1) {
			string guess;
			if (!readLine(input, output, "Guess a letter: ", guess)) {
				return false;
			}
			switch (guessLetter(game, trim(guess))) {
			case GUESS_INVALID: output << "Please enter exactly one letter.\n"; break;
			case GUESS_REPEATED: output << "You already guessed " << toUpper(trim(guess)[0]) << ".\n"; break;
			case GUESS_CORRECT: output << "Good guess.\n"; break;
			case GUESS_WRONG: output << "Wrong guess.\n"; break;
			}
		}
		else if (choice == 2) {
			string guess;
			if (!readLine(input, output, "Enter the whole word or phrase: ", guess)) {
				return false;
			}
			const WordGuessResult result = guessWholeWord(game, guess);
			if (result == WORD_GUESS_EMPTY) {
				output << "A whole-word guess cannot be empty.\n";
			}
			else if (result == WORD_GUESS_CORRECT) {
				output << "Correct whole-word guess.\n";
			}
			else {
				output << "Wrong whole-word guess. You lose one wrong-guess penalty.\n";
			}
		}
		else if (choice == 3) {
			const char hint = useHint(game);
			if (hint == '\0') {
				output << "There are no unrevealed letters to hint.\n";
			}
			else {
				output << "Hint revealed: " << hint << " (cost: 1 wrong guess).\n";
			}
		}
		else {
			output << "Invalid choice.\n";
		}
	}

	printHangman(game.wrongCount, output);
	output << "\nWord: " << game.displayWord << '\n';
	const bool won = wordIsRevealed(game);
	if (won) {
		output << "Congratulations! You won. The answer was " << game.secretWord << ".\n";
	}
	else {
		output << "You lost. The answer was " << game.secretWord << ".\n";
	}
	const int score = recordGameResult(stats, won, countLetters(game.secretWord),
		MAX_WRONG_GUESSES - game.wrongCount);
	if (won) {
		output << "Round Score: " << score << '\n';
		submitHighScore(stats, score, input, output);
	}
	saveStats(stats, statsFile, output);
	printStats(stats, output);
	return true;
}

int runApp(istream& input, ostream& output, const string& wordsFile,
	const string& phrasesFile, const string& statsFile) {
	srand(static_cast<unsigned int>(time(NULL)));
	WordBank bank;
	if (!loadWordFile(wordsFile, bank, output)) {
		output << "Continuing without the word list. Phrase and two-player modes are still available.\n";
	}
	if (bank.count == 0) {
		output << "Warning: No valid words loaded; word play and random computer guesses are unavailable.\n";
	}
	else {
		printCategorySummary(bank, output);
	}

	GameStats stats;
	loadStats(stats, statsFile, output);
	string selectedCategory;
	bool running = true;
	while (running) {
		output << "\n========== HANGMAN ==========\n"
			<< "1. Play\n2. Choose category\n3. Two players\n"
			<< "4. Computer guesser\n5. Statistics\n6. Quit\n";
		int mode = 0;
		if (!readChoice(input, output, "Select: ", mode) || mode == 6) {
			break;
		}

		if (mode == 1) {
			output << "\n1. Word mode\n2. Phrase mode\n3. Back to main menu\n";
			int playMode = 0;
			if (!readChoice(input, output, "Select: ", playMode)) {
				break;
			}
			if (playMode == 3) {
				continue;
			}
			if (playMode != 1 && playMode != 2) {
				output << "Invalid play option.\n";
				continue;
			}

			output << "\nChoose difficulty:\n"
				<< "1. Easy   (short words, few rare letters)\n"
				<< "2. Medium (moderate length and letter rarity)\n"
				<< "3. Hard   (long words or several rare letters)\n";
			int difficulty = 0;
			if (!readChoice(input, output, "Choice: ", difficulty)) {
				break;
			}
			if (difficulty < 1 || difficulty > 3) {
				output << "Invalid difficulty.\n";
				continue;
			}

			WordBank phraseBank;
			const WordBank* source = &bank;
			string category = selectedCategory.empty() ? "All categories" : selectedCategory;
			if (playMode == 2) {
				if (!loadPhraseFile(phrasesFile, phraseBank, output)) {
					continue;
				}
				source = &phraseBank;
				category = "Phrases";
			}
			else if (bank.count == 0) {
				output << "No words are available.\n";
				continue;
			}

			const string filter = playMode == 2 ? "" : selectedCategory;
			const int index = findRandomWord(*source, filter, difficulty);
			if (index < 0) {
				output << "No entries match that category and difficulty.\n";
				continue;
			}
			if (playMode == 1) {
			category = source->entries[index].category;
			}
			Game game;
			if (!initializeGame(game, source->entries[index].word)) {
				output << "Could not start a game with that entry.\n";
				continue;
			}
			if (!playRound(game, stats, category, statsFile, input, output)) {
				break;
			}
		}
		else if (mode == 2) {
			if (bank.count == 0) {
				output << "No words are available for category selection.\n";
				continue;
			}
			if (!chooseCategory(bank, selectedCategory, input, output)) {
				break;
			}
		}
		else if (mode == 3) {
			Game game;
			string category;
			if (!setTwoPlayerGame(game, category, input, output)) {
				break;
			}
			if (!playRound(game, stats, category, statsFile, input, output)) {
				break;
			}
		}
		else if (mode == 4) {
			output << "\n1. Normal Computer Guesser\n"
				<< "2. Advanced Computer Guesser (Positional + Benchmark)\n";
			int level = 0;
			if (!readChoice(input, output, "Choose computer level: ", level)) {
				break;
			}
			if (level == 1 || level == 2) {
				if (!runComputerGame(bank, level == 2, input, output)) {
					break;
				}
			}
			else {
				output << "Invalid choice.\n";
			}
		}
		else if (mode == 5) {
			printStats(stats, output);
		}
		else {
			output << "Invalid choice.\n";
		}
	}

	saveStats(stats, statsFile, output);
	output << "Thanks for playing!\n";
	return 0;
}

} 

#ifndef HANGMAN_TEST
int main() {
	return runApp(cin, cout, "words.txt", "phrase.txt", "stats.txt");
}
#endif
