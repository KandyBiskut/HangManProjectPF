#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <climits>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

using namespace std;

namespace {

	const size_t MAX_ENTRY_LENGTH = 149;
	const int MAX_WORDS = 50;
	const int MAX_WRONG_GUESSES = 6;
	const int LEADERBOARD_SIZE = 5;

	// --- RETRO ARCADE COLOR PALETTE (PURE ANSI) ---
	const string RESET = "\033[0m";
	const string BOLD = "\033[1m";
	const string MAZE_BLUE = "\033[1;34m"; // Retro blue borders
	const string ARC_YELLOW = "\033[1;33m"; // Bright arcade yellow
	const string ARC_RED = "\033[1;31m"; // Retro red
	const string ARC_PINK = "\033[1;35m"; // Retro magenta/pink
	const string ARC_CYAN = "\033[1;36m"; // Retro cyan
	const string WHITE = "\033[37m";
	const string DIM_GRAY = "\033[90m";

	// Centers a ~44-character wide UI block in a standard terminal window
	const string PAD = "                      "; // 22 spaces

	mutex consoleMutex;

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
			{
				lock_guard<mutex> lock(consoleMutex);
				output << prompt;
				output.flush();
			}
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
			output << PAD << ARC_RED << "Error: Could not open file " << filename << ".\n" << RESET;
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
				output << PAD << ARC_YELLOW << "Warning (Line " << lineNumber << "): Entry is too long.\n" << RESET;
				continue;
			}

			const size_t separator = line.find(':');
			if (separator == string::npos) {
				output << PAD << ARC_YELLOW << "Warning (Line " << lineNumber
					<< "): Invalid format. Expected category:word.\n" << RESET;
				continue;
			}

			const string category = trim(line.substr(0, separator));
			const string word = trim(line.substr(separator + 1));
			if (category.empty() || !isLettersOnly(word)) {
				output << PAD << ARC_YELLOW << "Warning (Line " << lineNumber
					<< "): Category must not be empty and words must contain letters only.\n" << RESET;
				continue;
			}

			if (bank.count == MAX_WORDS) {
				output << PAD << ARC_YELLOW << "Warning: Maximum word limit reached.\n" << RESET;
				break;
			}
			bank.entries[bank.count].category = category;
			bank.entries[bank.count].word = uppercase(word);
			++bank.count;
		}

		if (file.bad()) {
			output << PAD << ARC_RED << "Error: Could not read file " << filename << ".\n" << RESET;
			bank.count = 0;
			return false;
		}
		return true;
	}

	bool loadPhraseFile(const string& filename, WordBank& bank, ostream& output) {
		bank.count = 0;
		ifstream file(filename.c_str());
		if (!file) {
			output << PAD << ARC_RED << "Error: Could not open file " << filename << ".\n" << RESET;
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
				output << PAD << ARC_YELLOW << "Warning (Line " << lineNumber << "): Phrase is too long.\n" << RESET;
				continue;
			}
			if (!containsLetter(line)) {
				output << PAD << ARC_YELLOW << "Warning (Line " << lineNumber
					<< "): Phrase must contain at least one letter.\n" << RESET;
				continue;
			}

			if (bank.count == MAX_WORDS) {
				output << PAD << ARC_YELLOW << "Warning: Maximum phrase limit reached.\n" << RESET;
				break;
			}
			bank.entries[bank.count].category = "Phrase";
			bank.entries[bank.count].word = uppercase(line);
			++bank.count;
		}

		if (file.bad()) {
			output << PAD << ARC_RED << "Error: Could not read file " << filename << ".\n" << RESET;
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

	// Clean centered ASCII gallows with smooth left-center-right oscillation
	// swingPhase: 0 = center, 1 = left, 2 = center, 3 = right
	string buildHangmanFrame(int wrongCount, int swingPhase) {
		int stage = wrongCount;
		if (stage < 0) stage = 0;
		if (stage > MAX_WRONG_GUESSES) stage = MAX_WRONG_GUESSES;

		const string bodyColor = (stage >= 4) ? ARC_RED : ARC_YELLOW;

		string rope = "  |   ";
		string head = (stage >= 1) ? "  O   " : "      ";
		string torso = "      ";
		string legs = "      ";

		if (stage == 2) torso = "  |   ";
		else if (stage == 3) torso = " /|   ";
		else if (stage >= 4) torso = " /|\\  ";

		if (stage == 5) legs = " /    ";
		else if (stage >= 6) legs = " / \\  ";

		if (stage >= 1 && swingPhase == 1) {
			rope = " /    ";
			head = "O     ";
			if (stage == 2) torso = "|     ";
			else if (stage == 3) torso = "/|    ";
			else if (stage >= 4) torso = "/|\\   ";
			if (stage == 5) legs = "/     ";
			else if (stage >= 6) legs = "/ \\   ";
		}
		else if (stage >= 1 && swingPhase == 3) {
			rope = "   \\  ";
			head = "    O ";
			if (stage == 2) torso = "    | ";
			else if (stage == 3) torso = "   /| ";
			else if (stage >= 4) torso = "   /|\\";
			if (stage == 5) legs = "   /  ";
			else if (stage >= 6) legs = "   / \\";
		}

		const string centerOffset = PAD + "               ";
		string frame;
		frame += centerOffset + MAZE_BLUE + "+---+" + RESET + "\n";
		frame += centerOffset + bodyColor + rope + MAZE_BLUE + "|" + RESET + "\n";
		frame += centerOffset + bodyColor + head + MAZE_BLUE + "|" + RESET + "\n";
		frame += centerOffset + bodyColor + torso + MAZE_BLUE + "|" + RESET + "\n";
		frame += centerOffset + bodyColor + legs + MAZE_BLUE + "|" + RESET + "\n";
		frame += centerOffset + "      " + MAZE_BLUE + "|" + RESET + "\n";
		frame += centerOffset + MAZE_BLUE + "=========" + RESET + "\n";
		return frame;
	}

	void printHangman(int wrongCount, ostream& output, int swingPhase = 0) {
		output << buildHangmanFrame(wrongCount, swingPhase);
	}

	string formatDisplayWord(const Game& game) {
		string styled;
		for (size_t i = 0; i < game.displayWord.size(); ++i) {
			if (game.hiddenPositions[i]) {
				styled += DIM_GRAY + "_ " + RESET;
			}
			else if (game.displayWord[i] == ' ') {
				styled += "  ";
			}
			else {
				styled += ARC_YELLOW + string(1, game.displayWord[i]) + " " + RESET;
			}
		}
		return styled;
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
			output << PAD << ARC_YELLOW << "Warning: Statistics file is invalid; starting with empty statistics.\n" << RESET;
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
				output << PAD << ARC_YELLOW << "Warning: Statistics file is incomplete or invalid; starting fresh.\n" << RESET;
				stats = GameStats();
				return false;
			}
			if (name != "----" && name.size() != 4) {
				output << PAD << ARC_YELLOW << "Warning: Statistics file has an invalid player name; starting fresh.\n" << RESET;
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
			output << PAD << ARC_YELLOW << "Warning: Could not save statistics to " << filename << ".\n" << RESET;
			return false;
		}
		file << stats.gamesPlayed << ' ' << stats.wins << ' ' << stats.currentStreak << ' '
			<< stats.bestStreak << '\n';
		for (int i = 0; i < LEADERBOARD_SIZE; ++i) {
			file << stats.leaderboard[i].name << ' ' << stats.leaderboard[i].score << '\n';
		}
		if (!file) {
			output << PAD << ARC_YELLOW << "Warning: Could not finish saving statistics to " << filename << ".\n" << RESET;
			return false;
		}
		return true;
	}

	bool submitHighScore(GameStats& stats, int score, istream& input, ostream& output) {
		const int position = highScorePosition(stats, score);
		if (position < 0) {
			return true;
		}

		output << PAD << ARC_YELLOW << "* NEW TOP-5 HIGH SCORE! (#" << position + 1 << ") *\n" << RESET;
		string name;
		while (readLine(input, output, PAD + ARC_CYAN + "Enter a 4-letter name (letters only): " + RESET, name)) {
			if (name.size() == 4 && isLettersOnly(name)) {
				insertHighScore(stats, position, name, score);
				return true;
			}
			output << PAD << ARC_RED << "Name must be exactly 4 letters.\n" << RESET;
		}
		return false;
	}

	void printStats(const GameStats& stats, ostream& output) {
		output << "\n"
			<< PAD << MAZE_BLUE << "+====================================+\n"
			<< PAD << "|     " << ARC_YELLOW << "STATISTICS & TOP 5 SCORES" << MAZE_BLUE << "      |\n"
			<< PAD << "+====================================+\n" << RESET
			<< PAD << MAZE_BLUE << "| " << WHITE << "Games Played   : " << ARC_CYAN << stats.gamesPlayed << "\n"
			<< PAD << MAZE_BLUE << "| " << WHITE << "Wins           : " << ARC_YELLOW << stats.wins << "\n"
			<< PAD << MAZE_BLUE << "| " << WHITE << "Current Streak : " << ARC_PINK << stats.currentStreak << "\n"
			<< PAD << MAZE_BLUE << "| " << WHITE << "Best Streak    : " << ARC_YELLOW << stats.bestStreak << "\n"
			<< PAD << MAZE_BLUE << "+------------------------------------+\n"
			<< PAD << "|   " << ARC_YELLOW << "RANK     PLAYER     SCORE" << MAZE_BLUE << "        |\n" << RESET;
		for (int i = 0; i < LEADERBOARD_SIZE; ++i) {
			output << PAD << MAZE_BLUE << "|    " << ARC_CYAN << "#" << i + 1 << "       "
				<< ARC_YELLOW << stats.leaderboard[i].name << "       "
				<< WHITE << stats.leaderboard[i].score << "\n" << RESET;
		}
		output << PAD << MAZE_BLUE << "+====================================+\n" << RESET;
	}

	void printCategorySummary(const WordBank& bank, ostream& output) {
		if (bank.count == 0) {
			output << PAD << ARC_RED << "No valid words loaded.\n" << RESET;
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
		output << "\n" << PAD << ARC_CYAN << "Loaded Categories:\n" << RESET;
		for (int i = 0; i < categoryCount; ++i) {
			output << PAD << ARC_YELLOW << " - " << WHITE << categories[i] << ": "
				<< ARC_CYAN << counts[i] << " words\n" << RESET;
		}
		output << PAD << ARC_YELLOW << "Total valid words: " << bank.count << "\n" << RESET;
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
		output << "\n" << PAD << ARC_YELLOW << "Choose category:\n" << RESET
			<< PAD << ARC_CYAN << "0." << WHITE << " All categories\n";
		for (int i = 0; i < categoryCount; ++i) {
			output << PAD << ARC_CYAN << i + 1 << "." << WHITE << " " << categories[i] << '\n';
		}
		int choice = 0;
		if (!readChoice(input, output, PAD + ARC_YELLOW + "Choice: " + RESET, choice)) {
			return false;
		}
		if (choice == 0) {
			selected.clear();
		}
		else if (choice > 0 && choice <= categoryCount) {
			selected = categories[choice - 1];
		}
		else {
			output << PAD << ARC_RED << "Invalid choice; keeping the current category.\n" << RESET;
			return true;
		}
		output << PAD << ARC_CYAN << "Active category: " << ARC_YELLOW
			<< (selected.empty() ? "All categories" : selected) << "\n" << RESET;
		return true;
	}

	bool setTwoPlayerGame(Game& game, string& category, istream& input,
		ostream& output) {
		output << "\n" << PAD << ARC_PINK << "--- Two Player Mode ---\n" << RESET;
		string word;
		bool validWord = false;
		const string secretPrompt =
			PAD + ARC_YELLOW + "Player 1, enter secret word (letters only): \033[8m";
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
			output << PAD << ARC_RED << "Word must be 1-" << MAX_ENTRY_LENGTH << " letters with no spaces.\n" << RESET;
		}
		if (!validWord) {
			return false;
		}

		string enteredCategory;
		if (!readLine(input, output, PAD + ARC_CYAN + "Enter optional category (or press Enter for Custom): " + RESET,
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

		array<int, 26> scores = { { 0 } };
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
			output << PAD << ARC_RED << "No words are available for the benchmark.\n" << RESET;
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
		output << "\n" << PAD << MAZE_BLUE << "=== Computer Guesser Benchmark (" << bank.count << " words) ===\n" << RESET
			<< PAD << ARC_CYAN << "Advanced (Positional) : " << WHITE << "Solved " << advancedWins << '/' << bank.count
			<< " | Avg wrong guesses: "
			<< static_cast<double>(advancedWrong) / bank.count << '\n'
			<< PAD << ARC_YELLOW << "Normal (Frequency)    : " << WHITE << "Solved " << normalWins << '/' << bank.count
			<< " | Avg wrong guesses: "
			<< static_cast<double>(normalWrong) / bank.count << '\n' << RESET;
	}

	bool runComputerGame(const WordBank& bank, bool advanced, istream& input,
		ostream& output) {
		output << (advanced ? "\n" + PAD + ARC_CYAN + "--- Computer Guesser (Advanced Mode) ---\n" + RESET
			: "\n" + PAD + ARC_YELLOW + "--- Computer Guesser (Normal Mode) ---\n" + RESET)
			<< PAD << ARC_CYAN << "1." << WHITE << " Pick a random word from words.txt\n"
			<< PAD << ARC_CYAN << "2." << WHITE << " Type your own secret word for the computer to guess\n";
		if (advanced) {
			output << PAD << ARC_CYAN << "3." << WHITE << " Benchmark average wrong guesses over whole word list\n";
		}
		int choice = 0;
		if (!readChoice(input, output, PAD + ARC_YELLOW + "Choose option: " + RESET, choice)) {
			return false;
		}
		if (advanced && choice == 3) {
			runAdvancedBenchmark(bank, output);
			return true;
		}
		if (choice != 1 && choice != 2) {
			output << PAD << ARC_RED << "Invalid choice.\n" << RESET;
			return true;
		}

		string targetWord;
		if (choice == 2) {
			bool validWord = false;
			while (readLine(input, output,
				PAD + ARC_YELLOW + "Enter a word for the computer to guess (letters only): " + RESET, targetWord)) {
				targetWord = trim(targetWord);
				if (targetWord.size() <= MAX_ENTRY_LENGTH && isLettersOnly(targetWord)) {
					targetWord = uppercase(targetWord);
					validWord = true;
					break;
				}
				output << PAD << ARC_RED << "Word must contain 1-" << MAX_ENTRY_LENGTH << " letters only.\n" << RESET;
			}
			if (!validWord) {
				return false;
			}
		}
		else {
			if (bank.count == 0) {
				output << PAD << ARC_RED << "No words are available in words.txt. Type a word to use option 2.\n" << RESET;
				return true;
			}
			const WordEntry& entry = bank.entries[rand() % bank.count];
			targetWord = entry.word;
			output << PAD << ARC_CYAN << "Computer will guess a word from category: " << ARC_YELLOW << entry.category << "\n" << RESET;
		}

		Game game;
		if (!initializeGame(game, targetWord)) {
			output << PAD << ARC_RED << "Could not start the computer guessing round.\n" << RESET;
			return true;
		}
		int turn = 1;
		while (game.wrongCount < MAX_WRONG_GUESSES && !wordIsRevealed(game)) {
			int possible = 0;
			const char guess = chooseComputerLetter(bank, game, advanced, possible);
			if (guess == '\0') {
				break;
			}
			output << "\n" << PAD << ARC_CYAN << "Turn " << turn << WHITE << " | Possible words left: " << ARC_YELLOW << possible << '\n'
				<< PAD << WHITE << "Word: " << formatDisplayWord(game) << WHITE << " | Computer guesses: " << ARC_PINK << guess << '\n' << RESET;
			const GuessResult result = guessLetter(game, string(1, guess));
			if (result == GUESS_WRONG) {
				output << PAD << ARC_RED << "-> Miss! (" << game.wrongCount << '/' << MAX_WRONG_GUESSES
					<< " wrong)\n" << RESET;
			}
			else {
				output << PAD << ARC_YELLOW << "-> Hit!\n" << RESET;
			}
			++turn;
		}
		printHangman(game.wrongCount, output, 0);
		if (wordIsRevealed(game)) {
			output << PAD << ARC_YELLOW << (advanced ? "Advanced Computer WON! Guessed " : "Computer WON! Guessed ")
				<< game.secretWord << " with " << game.wrongCount << " wrong guesses.\n" << RESET;
		}
		else {
			output << PAD << ARC_RED << (advanced ? "Advanced Computer LOST! The word was " : "Computer LOST! The word was ")
				<< game.secretWord << ".\n" << RESET;
		}
		return true;
	}

	bool playRound(Game& game, GameStats& stats, const string& category,
		const string& statsFile, istream& input, ostream& output) {

		string statusMsg = ARC_CYAN + "Guess a letter, the whole word, or use a hint." + RESET;

		while (game.wrongCount < MAX_WRONG_GUESSES && !wordIsRevealed(game)) {
			{
				lock_guard<mutex> lock(consoleMutex);
				output << "\033[2J\033[H";
				output << PAD << MAZE_BLUE << "+========================================+\n"
					<< PAD << "|   " << ARC_YELLOW << "HANGMAN" << MAZE_BLUE
					<< "   |   Category: " << ARC_CYAN << category << "\n"
					<< PAD << "+========================================+\n" << RESET;

				// Rows 4..10 hold the oscillating hangman!
				printHangman(game.wrongCount, output, 0);

				output << "\n" << PAD << ARC_YELLOW << "WORD  : " << RESET << formatDisplayWord(game) << "\n";
				output << PAD << ARC_RED << "WRONG : " << RESET
					<< (game.wrongLetters.empty() ? DIM_GRAY + "(none)" : ARC_RED + game.wrongLetters)
					<< RESET << "  [" << ARC_PINK << game.wrongCount << '/' << MAX_WRONG_GUESSES << RESET << "]\n";
				output << PAD << WHITE << "STATUS: " << statusMsg << "\n";
				output << PAD << MAZE_BLUE << "------------------------------------------\n" << RESET
					<< PAD << ARC_CYAN << "1." << WHITE << " Guess a letter\n"
					<< PAD << ARC_CYAN << "2." << WHITE << " Guess the whole word/phrase\n"
					<< PAD << ARC_CYAN << "3." << WHITE << " Hint (costs 1 wrong guess)\n" << RESET;
				output.flush();
			}

			// Live background oscillating animation while waiting for user input
			atomic<bool> keepSwinging(true);
			atomic<int> currentWrong(game.wrongCount);
			thread swingThread([&]() {
				int phase = 1;
				while (keepSwinging.load()) {
					this_thread::sleep_for(chrono::milliseconds(240));
					if (!keepSwinging.load()) break;
					lock_guard<mutex> lock(consoleMutex);
					output << "\033[s\033[4;1H"
						<< buildHangmanFrame(currentWrong.load(), phase)
						<< "\033[u";
					output.flush();
					phase = (phase + 1) % 4;
				}
				});

			int choice = 0;
			const bool gotChoice = readChoice(input, output, PAD + ARC_YELLOW + "Choose: " + RESET, choice);
			keepSwinging.store(false);
			if (swingThread.joinable()) {
				swingThread.join();
			}

			if (!gotChoice) {
				return false;
			}

			if (choice == 1) {
				string guess;
				if (!readLine(input, output, PAD + ARC_CYAN + "Guess a letter: " + RESET, guess)) {
					return false;
				}
				switch (guessLetter(game, trim(guess))) {
				case GUESS_INVALID:  statusMsg = ARC_RED + "Please enter exactly one letter." + RESET; break;
				case GUESS_REPEATED: statusMsg = ARC_YELLOW + "You already guessed " + string(1, toUpper(trim(guess)[0])) + "." + RESET; break;
				case GUESS_CORRECT:  statusMsg = ARC_YELLOW + "Good guess!" + RESET; break;
				case GUESS_WRONG:    statusMsg = ARC_RED + "Wrong guess." + RESET; break;
				}
			}
			else if (choice == 2) {
				string guess;
				if (!readLine(input, output, PAD + ARC_CYAN + "Enter the whole word or phrase: " + RESET, guess)) {
					return false;
				}
				const WordGuessResult result = guessWholeWord(game, guess);
				if (result == WORD_GUESS_EMPTY) {
					statusMsg = ARC_RED + "A whole-word guess cannot be empty." + RESET;
				}
				else if (result == WORD_GUESS_CORRECT) {
					statusMsg = ARC_YELLOW + "Correct whole-word guess!" + RESET;
				}
				else {
					statusMsg = ARC_RED + "Wrong whole-word guess. You lose one wrong-guess penalty." + RESET;
				}
			}
			else if (choice == 3) {
				const char hint = useHint(game);
				if (hint == '\0') {
					statusMsg = ARC_YELLOW + "There are no unrevealed letters to hint." + RESET;
				}
				else {
					statusMsg = ARC_PINK + "Hint revealed: " + string(1, hint) + " (cost: 1 wrong guess)." + RESET;
				}
			}
			else {
				statusMsg = ARC_RED + "Invalid choice." + RESET;
			}
		}

		output << "\033[2J\033[H";
		const bool won = wordIsRevealed(game);
		if (!won) {
			for (int cycle = 0; cycle < 3; ++cycle) {
				for (int p = 0; p < 4; ++p) {
					output << "\033[H";
					printHangman(game.wrongCount, output, p);
					output.flush();
					this_thread::sleep_for(chrono::milliseconds(160));
				}
			}
		}
		else {
			printHangman(game.wrongCount, output, 0);
		}

		output << "\n" << PAD << ARC_YELLOW << "WORD: " << RESET << formatDisplayWord(game) << '\n';
		if (won) {
			output << PAD << ARC_YELLOW << "Congratulations! You won. The answer was " << game.secretWord << ".\n" << RESET;
		}
		else {
			output << PAD << ARC_RED << "You lost. The answer was " << game.secretWord << ".\n" << RESET;
		}
		const int score = recordGameResult(stats, won, countLetters(game.secretWord),
			MAX_WRONG_GUESSES - game.wrongCount);
		if (won) {
			output << PAD << ARC_CYAN << "Round Score: " << ARC_YELLOW << score << "\n" << RESET;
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
			output << PAD << ARC_YELLOW << "Continuing without the word list. Phrase and two-player modes are still available.\n" << RESET;
		}
		if (bank.count == 0) {
			output << PAD << ARC_YELLOW << "Warning: No valid words loaded; word play and random computer guesses are unavailable.\n" << RESET;
		}
		else {
			printCategorySummary(bank, output);
		}

		GameStats stats;
		loadStats(stats, statsFile, output);
		string selectedCategory;
		bool running = true;
		while (running) {
			output << "\n"
				<< PAD << MAZE_BLUE << "+====================================+\n"
				<< PAD << "|              " << ARC_YELLOW << "HANGMAN" << MAZE_BLUE << "               |\n"
				<< PAD << "+====================================+\n" << RESET
				<< PAD << MAZE_BLUE << "| " << ARC_CYAN << "1." << WHITE << " Play                            " << MAZE_BLUE << "|\n"
				<< PAD << MAZE_BLUE << "| " << ARC_CYAN << "2." << WHITE << " Choose category                 " << MAZE_BLUE << "|\n"
				<< PAD << MAZE_BLUE << "| " << ARC_CYAN << "3." << WHITE << " Two players                     " << MAZE_BLUE << "|\n"
				<< PAD << MAZE_BLUE << "| " << ARC_CYAN << "4." << WHITE << " Computer guesser                " << MAZE_BLUE << "|\n"
				<< PAD << MAZE_BLUE << "| " << ARC_CYAN << "5." << WHITE << " Statistics                      " << MAZE_BLUE << "|\n"
				<< PAD << MAZE_BLUE << "| " << ARC_RED << "6." << WHITE << " Quit                            " << MAZE_BLUE << "|\n"
				<< PAD << MAZE_BLUE << "+====================================+\n" << RESET;
			int mode = 0;
			if (!readChoice(input, output, PAD + ARC_YELLOW + "Select: " + RESET, mode) || mode == 6) {
				break;
			}

			if (mode == 1) {
				output << "\n" << PAD << ARC_CYAN << "1." << WHITE << " Word mode\n"
					<< PAD << ARC_CYAN << "2." << WHITE << " Phrase mode\n"
					<< PAD << ARC_CYAN << "3." << WHITE << " Back to main menu\n" << RESET;
				int playMode = 0;
				if (!readChoice(input, output, PAD + ARC_YELLOW + "Select: " + RESET, playMode)) {
					break;
				}
				if (playMode == 3) {
					continue;
				}
				if (playMode != 1 && playMode != 2) {
					output << PAD << ARC_RED << "Invalid play option.\n" << RESET;
					continue;
				}

				output << "\n" << PAD << ARC_YELLOW << "Choose difficulty:\n" << RESET
					<< PAD << ARC_CYAN << "1." << WHITE << " Easy   (short words, few rare letters)\n"
					<< PAD << ARC_YELLOW << "2." << WHITE << " Medium (moderate length and letter rarity)\n"
					<< PAD << ARC_RED << "3." << WHITE << " Hard   (long words or several rare letters)\n" << RESET;
				int difficulty = 0;
				if (!readChoice(input, output, PAD + ARC_YELLOW + "Choice: " + RESET, difficulty)) {
					break;
				}
				if (difficulty < 1 || difficulty > 3) {
					output << PAD << ARC_RED << "Invalid difficulty.\n" << RESET;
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
					output << PAD << ARC_RED << "No words are available.\n" << RESET;
					continue;
				}

				const string filter = playMode == 2 ? "" : selectedCategory;
				const int index = findRandomWord(*source, filter, difficulty);
				if (index < 0) {
					output << PAD << ARC_RED << "No entries match that category and difficulty.\n" << RESET;
					continue;
				}
				if (playMode == 1) {
					category = source->entries[index].category;
				}
				Game game;
				if (!initializeGame(game, source->entries[index].word)) {
					output << PAD << ARC_RED << "Could not start a game with that entry.\n" << RESET;
					continue;
				}
				if (!playRound(game, stats, category, statsFile, input, output)) {
					break;
				}
			}
			else if (mode == 2) {
				if (bank.count == 0) {
					output << PAD << ARC_RED << "No words are available for category selection.\n" << RESET;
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
				output << "\n" << PAD << ARC_YELLOW << "1." << WHITE << " Normal Computer Guesser\n"
					<< PAD << ARC_CYAN << "2." << WHITE << " Advanced Computer Guesser (Positional + Benchmark)\n" << RESET;
				int level = 0;
				if (!readChoice(input, output, PAD + ARC_YELLOW + "Choose computer level: " + RESET, level)) {
					break;
				}
				if (level == 1 || level == 2) {
					if (!runComputerGame(bank, level == 2, input, output)) {
						break;
					}
				}
				else {
					output << PAD << ARC_RED << "Invalid choice.\n" << RESET;
				}
			}
			else if (mode == 5) {
				printStats(stats, output);
			}
			else {
				output << PAD << ARC_RED << "Invalid choice.\n" << RESET;
			}
		}

		saveStats(stats, statsFile, output);
		output << PAD << ARC_YELLOW << "Thanks for playing!\n" << RESET;
		return 0;
	}

}

#ifndef HANGMAN_TEST
int main() {
	return runApp(cin, cout, "words.txt", "phrase.txt", "stats.txt");
}
#endif
