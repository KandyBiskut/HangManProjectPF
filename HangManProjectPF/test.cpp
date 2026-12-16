#define HANGMAN_TEST
#include "HangMan.cpp"

#include <cstdio>
#include <stdexcept>

using namespace std;

namespace {

int checks = 0;

void expect(bool condition, const string& description) {
	++checks;
	if (!condition) {
		throw runtime_error("FAILED: " + description);
	}
}

void writeFile(const string& filename, const string& contents) {
	ofstream file(filename.c_str(), ios::binary);
	if (!file) {
		throw runtime_error("Could not create test file: " + filename);
	}
	file << contents;
}

string readTextFile(const string& filename) {
	ifstream file(filename.c_str());
	string contents;
	string line;
	while (getline(file, line)) contents += line + '\n';
	return contents;
}

string runApplication(const string& inputText, const string& words,
	const string& phrases, const string& stats) {
	const string inputName = "__hangman_test_input.tmp";
	const string outputName = "__hangman_test_output.tmp";
	writeFile(inputName, inputText);
	ifstream input(inputName.c_str());
	ofstream output(outputName.c_str());
	const int result = runApp(input, output, words, phrases, stats);
	input.close();
	output.close();
	expect(result == 0, "application exits successfully");
	ifstream captured(outputName.c_str());
	string text;
	string line;
	while (getline(captured, line)) text += line + '\n';
	captured.close();
	remove(inputName.c_str());
	remove(outputName.c_str());
	return text;
}

void testWordFiles() {
	const string filename = "__hangman_test_words.tmp";
	ofstream output("__hangman_diagnostics.tmp");
	writeFile(filename,
		" Animals : cat \n"
		"Countries:JAPAN\n"
		"MissingColon\n"
		":EMPTYCATEGORY\n"
		"Animals:\n"
		"Animals:BAD-WORD\n"
		"   \n" + string(151, 'X') + "\n");
	WordBank bank;
	expect(loadWordFile(filename, bank, output), "word file opens despite invalid rows");
	expect(bank.count == 2, "invalid, empty, and oversized word rows are skipped");
	expect(bank.entries[0].category == "Animals" && bank.entries[0].word == "CAT",
		"word rows are trimmed and normalized");
	expect(bank.entries[1].word == "JAPAN", "valid words are uppercased");

	writeFile(filename, "\n  \n");
	expect(loadWordFile(filename, bank, output) && bank.count == 0, "empty word file is safe");
	string manyWords;
	for (int i = 0; i <= MAX_WORDS; ++i) manyWords += "Animals:CAT\n";
	writeFile(filename, manyWords);
	expect(loadWordFile(filename, bank, output) && bank.count == MAX_WORDS,
		"word bank safely stops at its fixed capacity");
	expect(!loadWordFile("__hangman_missing_words.tmp", bank, output) && bank.count == 0,
		"missing word file reports failure and clears prior entries");
	output.close();
	remove(filename.c_str());
	remove("__hangman_diagnostics.tmp");
}

void testPhraseFiles() {
	const string filename = "__hangman_test_phrases.tmp";
	ofstream output("__hangman_diagnostics.tmp");
	writeFile(filename, " \n!!!\n A B! \nTHE CAT OWNS THE KEYBOARD\n" +
		string(151, 'A') + "\n");
	WordBank phrases;
	expect(loadPhraseFile(filename, phrases, output), "phrase file opens");
	expect(phrases.count == 2, "blank, punctuation-only, and oversized phrases are skipped");
	expect(phrases.entries[0].word == "A B!" && phrases.entries[1].word == "THE CAT OWNS THE KEYBOARD",
		"phrase punctuation and spaces are retained");
	writeFile(filename, "\n  \n!!!\n");
	expect(loadPhraseFile(filename, phrases, output) && phrases.count == 0,
		"empty or non-letter phrase files do not create instant-win entries");
	string manyPhrases;
	for (int i = 0; i <= MAX_WORDS; ++i) manyPhrases += "HELLO\n";
	writeFile(filename, manyPhrases);
	expect(loadPhraseFile(filename, phrases, output) && phrases.count == MAX_WORDS,
		"phrase bank safely stops at its fixed capacity");
	expect(!loadPhraseFile("__hangman_missing_phrases.tmp", phrases, output) && phrases.count == 0,
		"missing phrase file fails safely");
	output.close();
	remove(filename.c_str());
	remove("__hangman_diagnostics.tmp");
}

void testGameRules() {
	Game game;
	expect(!initializeGame(game, ""), "empty secret words are rejected");
	expect(!initializeGame(game, "!!!"), "phrases without letters are rejected");
	expect(initializeGame(game, string(MAX_ENTRY_LENGTH, 'A')),
		"maximum-length secret fits in the hidden-letter array");
	expect(!initializeGame(game, string(MAX_ENTRY_LENGTH + 1, 'A')),
		"secret longer than the supported limit is rejected");
	expect(initializeGame(game, "cat!"), "valid phrase-like secret initializes");
	expect(game.secretWord == "CAT!" && game.displayWord == "___!",
		"letters hide while punctuation is immediately visible");
	expect(initializeGame(game, "a_b"), "underscore phrase initializes");
	guessLetter(game, "A");
	guessLetter(game, "B");
	expect(wordIsRevealed(game) && game.displayWord == "A_B",
		"literal underscores are not mistaken for hidden letters");

	expect(initializeGame(game, "cat!"), "reset game after underscore case");
	expect(guessLetter(game, "") == GUESS_INVALID && game.wrongCount == 0,
		"empty letter guess does not change the game");
	expect(guessLetter(game, "AB") == GUESS_INVALID && guessLetter(game, "1") == GUESS_INVALID,
		"multi-character and non-letter guesses are rejected");
	expect(guessLetter(game, "a") == GUESS_CORRECT && game.displayWord == "_A_!",
		"case-insensitive correct letter reveals all matching positions");
	expect(guessLetter(game, "A") == GUESS_REPEATED && game.wrongCount == 0,
		"duplicate guesses do not cost a miss");
	expect(guessLetter(game, "z") == GUESS_WRONG && game.wrongCount == 1 &&
		game.wrongLetters == "Z", "wrong guesses are recorded once");
	game.wrongCount = MAX_WRONG_GUESSES;
	expect(guessLetter(game, "w") == GUESS_WRONG && game.wrongCount == MAX_WRONG_GUESSES,
		"wrong-guess counter never exceeds its limit");

	expect(initializeGame(game, "CAT!"), "game can be reset");
	expect(guessWholeWord(game, "   ") == WORD_GUESS_EMPTY && game.wrongCount == 0,
		"empty whole-word guess is not penalized");
	expect(guessWholeWord(game, "dog") == WORD_GUESS_WRONG && game.wrongCount == 1,
		"incorrect whole-word guess costs one miss");
	expect(guessWholeWord(game, " cat! ") == WORD_GUESS_CORRECT && wordIsRevealed(game),
		"whole-word guess ignores surrounding whitespace and case");

	expect(initializeGame(game, "BANANA"), "hint test game initializes");
	srand(1);
	const char hint = useHint(game);
	expect((hint == 'B' || hint == 'A' || hint == 'N') && game.wrongCount == 1,
		"hint reveals a hidden letter and costs one miss");
	while (!wordIsRevealed(game)) {
		int next = 0;
		for (; next < 26 && game.guessedLetters[next]; ++next) {}
		if (next == 26) break;
		guessLetter(game, string(1, static_cast<char>('A' + next)));
	}
	const int missesBeforeEmptyHint = game.wrongCount;
	expect(useHint(game) == '\0' && game.wrongCount == missesBeforeEmptyHint,
		"hint with no hidden letters is harmless");
}

void testDifficultyAndComputer() {
	expect(matchesDifficulty("CAT", 1), "short common word is easy");
	expect(matchesDifficulty("ELEPHANT", 2), "medium-length common word is medium");
	expect(matchesDifficulty("JAZZQUIZZ", 3), "long word with rare letters is hard");
	expect(!matchesDifficulty("", 1), "empty word matches no difficulty");

	WordBank bank;
	WordEntry entry;
	entry.category = "Animals";
	entry.word = "CAT";
	bank.entries[bank.count++] = entry;
	entry.word = "DOG";
	bank.entries[bank.count++] = entry;
	srand(2);
	expect(findRandomWord(bank, "Animals", 1) >= 0, "matching category yields a random word");
	expect(findRandomWord(bank, "Countries", 1) == -1, "missing category yields no match");

	Game game;
	initializeGame(game, "CAT");
	int possible = -1;
	const char firstGuess = chooseComputerLetter(bank, game, false, possible);
	expect(firstGuess >= 'A' && firstGuess <= 'Z' && possible == 2,
		"normal computer picks an unused letter and counts candidates");
	const char advancedGuess = chooseComputerLetter(bank, game, true, possible);
	expect(advancedGuess >= 'A' && advancedGuess <= 'Z',
		"advanced computer picks an unused letter");

	WordBank exactWord;
	exactWord.entries[0] = bank.entries[0];
	exactWord.count = 1;
	for (int mode = 0; mode < 2; ++mode) {
		Game target;
		initializeGame(target, "CAT");
		int turns = 0;
		while (!wordIsRevealed(target) && target.wrongCount < MAX_WRONG_GUESSES && turns < 26) {
			int left = 0;
			const char guess = chooseComputerLetter(exactWord, target, mode == 1, left);
			expect(guess != '\0' && !target.guessedLetters[guess - 'A'],
				"computer never repeats a letter");
			guessLetter(target, string(1, guess));
			++turns;
		}
		expect(wordIsRevealed(target), "both computer strategies solve a dictionary word");
	}
	WordBank empty;
	Game unknown;
	initializeGame(unknown, "CAT");
	expect(chooseComputerLetter(empty, unknown, false, possible) == 'E' && possible == 0,
		"empty dictionary falls back safely to common letters");
	ofstream benchmarkFile("__hangman_benchmark.tmp");
	runAdvancedBenchmark(empty, benchmarkFile);
	benchmarkFile.close();
	const string benchmark = readTextFile("__hangman_benchmark.tmp");
	expect(benchmark.find("No words are available") != string::npos,
		"empty benchmark avoids division by zero");
	remove("__hangman_benchmark.tmp");
}

void testGameInvariants() {
	for (char letter = 'A'; letter <= 'Z'; ++letter) {
		Game game;
		const string target(1, letter);
		expect(initializeGame(game, target), "single-letter word initializes");
		expect(guessLetter(game, string(1, static_cast<char>(letter + ('a' - 'A')))) ==
			GUESS_CORRECT && wordIsRevealed(game), "every alphabet letter can be guessed");
	}

	srand(71);
	for (int trial = 0; trial < 100; ++trial) {
		string target;
		const int length = 1 + rand() % 30;
		for (int i = 0; i < length; ++i) {
			if (i % 7 == 3) {
				target += (i % 2 == 0 ? '-' : '_');
			}
			else {
				target += static_cast<char>('A' + rand() % 26);
			}
		}
		Game game;
		expect(initializeGame(game, target), "generated mixed phrase initializes");
		for (char letter = 'A'; letter <= 'Z'; ++letter) {
			guessLetter(game, string(1, letter));
			expect(game.wrongCount >= 0 && game.wrongCount <= MAX_WRONG_GUESSES,
				"wrong-guess counter remains in range");
		}
		expect(wordIsRevealed(game), "guessing the alphabet reveals every generated phrase");
	}
}

void testStatistics() {
	GameStats stats;
	stats.gamesPlayed = 3;
	stats.wins = 3;
	stats.currentStreak = 2;
	stats.bestStreak = 3;
	expect(recordGameResult(stats, false, 4, 0) == 0 && stats.gamesPlayed == 4 &&
		stats.currentStreak == 0, "loss updates games and resets current streak");
	const int score = recordGameResult(stats, true, 4, 2);
	expect(score == 80 && stats.gamesPlayed == 5 && stats.wins == 4 &&
		stats.currentStreak == 1 && stats.bestStreak == 3,
		"win updates streaks and computes score");
	expect(highScorePosition(stats, score) == 0, "new score finds the first leaderboard slot");
	insertHighScore(stats, 0, "abcd", score);
	expect(stats.leaderboard[0].name == "ABCD" && stats.leaderboard[0].score == 80,
		"leaderboard names normalize to uppercase");
	expect(highScorePosition(stats, 80) == 1,
		"equal score is placed behind an existing equal score");

	const string filename = "__hangman_test_stats.tmp";
	ofstream output("__hangman_diagnostics.tmp");
	expect(saveStats(stats, filename, output), "statistics save succeeds");
	GameStats loaded;
	expect(loadStats(loaded, filename, output) && loaded.gamesPlayed == 5 &&
		loaded.wins == 4 && loaded.leaderboard[0].name == "ABCD" &&
		loaded.leaderboard[0].score == 80, "statistics round-trip correctly");
	GameStats maximumStats;
	maximumStats.gamesPlayed = INT_MAX;
	maximumStats.wins = INT_MAX;
	maximumStats.currentStreak = INT_MAX;
	maximumStats.bestStreak = INT_MAX;
	recordGameResult(maximumStats, true, 4, 0);
	expect(maximumStats.gamesPlayed == INT_MAX && maximumStats.wins == INT_MAX &&
		maximumStats.currentStreak == INT_MAX,
		"statistics counters saturate instead of overflowing");
	writeFile(filename, "-1 0 0 0\n");
	expect(!loadStats(loaded, filename, output) && loaded.gamesPlayed == 0,
		"corrupt negative statistics reset safely");
	writeFile(filename, "1 1 1 1\nBROKEN\n");
	expect(!loadStats(loaded, filename, output) && loaded.wins == 0,
		"truncated statistics reset safely");
	writeFile(filename, "2 2 2 1\n---- 0\n---- 0\n---- 0\n---- 0\n---- 0\n");
	expect(!loadStats(loaded, filename, output) && loaded.currentStreak == 0,
		"inconsistent streak statistics reset safely");
	output.close();
	remove(filename.c_str());
	remove("__hangman_diagnostics.tmp");
}

void testApplicationScenarios() {
	const string words = "__hangman_app_words.tmp";
	const string phrases = "__hangman_app_phrases.tmp";
	const string stats = "__hangman_app_stats.tmp";
	ofstream sink("__hangman_diagnostics.tmp");
	writeFile(words, "Animals:CAT\n");
	writeFile(phrases, "A B!\n");
	remove(stats.c_str());

	string output = runApplication("nonsense\n1\n3\n6\n", words, phrases, stats);
	expect(output.find("Invalid choice") != string::npos &&
		output.find("Thanks for playing") != string::npos,
		"invalid menu text recovers and the user can quit");
	expect(output.find("\n1. Word mode\n2. Phrase mode\n3. Back to main menu\nSelect: ") !=
		string::npos, "play menu contains only the remaining game modes");

	output = runApplication("1\n1\n1\n1\nC\n1\nA\n1\nT\n!!!\nABCD\n6\n",
		words, phrases, stats);
	GameStats loaded;
	loadStats(loaded, stats, sink);
	expect(output.find("Congratulations! You won") != string::npos &&
		loaded.gamesPlayed == 1 && loaded.wins == 1 &&
		loaded.leaderboard[0].name == "ABCD",
		"full word-mode round saves a win and high score");
	expect(output.find("Name must be exactly 4 letters") != string::npos,
		"invalid high-score names are rejected before accepting a valid name");

	writeFile(stats, "0 0 0 0\n---- 0\n---- 0\n---- 0\n---- 0\n---- 0\n");
	output = runApplication("1\n2\n1\n2\n\n2\nA B!\nWXYZ\n6\n",
		words, phrases, stats);
	loadStats(loaded, stats, sink);
	expect(output.find("A whole-word guess cannot be empty") != string::npos &&
		loaded.gamesPlayed == 1 && loaded.wins == 1 && loaded.currentStreak == 1,
		"empty phrase guess is harmless and phrase mode can win");

	writeFile(stats, "0 0 0 0\n---- 0\n---- 0\n---- 0\n---- 0\n---- 0\n");
	output = runApplication("3\n123\nCAT\n\n2\nCAT\nEFGH\n6\n", words, phrases, stats);
	loadStats(loaded, stats, sink);
	expect(output.find("Word must be 1-") != string::npos &&
		output.find("Congratulations! You won") != string::npos && loaded.wins == 1,
		"two-player mode retries invalid words and accepts valid input");

	output = runApplication("1\n1\n1\n6\n", "__hangman_missing_words.tmp", phrases,
		"__hangman_missing_stats.tmp");
	expect(output.find("Continuing without the word list") != string::npos &&
		output.find("No words are available.") != string::npos &&
		output.find("Thanks for playing") != string::npos,
		"missing words.txt does not crash or block other menus");

	writeFile("__hangman_empty_words.tmp", "\n  \n");
	output = runApplication("1\n1\n1\n6\n", "__hangman_empty_words.tmp", phrases,
		"__hangman_empty_words_stats.tmp");
	expect(output.find("No valid words loaded") != string::npos &&
		output.find("No words are available.") != string::npos &&
		output.find("Thanks for playing") != string::npos,
		"empty words.txt is handled separately from a missing file");

	writeFile(phrases, " \n!!!\n");
	output = runApplication("1\n2\n1\n6\n", words, phrases,
		"__hangman_empty_phrase_stats.tmp");
	expect(output.find("No entries match that category and difficulty") != string::npos,
		"empty phrase file reports no playable entries");

	output = runApplication("4\n2\n3\n6\n", "__hangman_missing_words.tmp", phrases,
		"__hangman_empty_benchmark_stats.tmp");
	expect(output.find("No words are available for the benchmark") != string::npos,
		"benchmark handles missing word list");

	output = runApplication("1\n2\n1\n6\n", words, "__hangman_missing_phrases.tmp",
		"__hangman_missing_phrase_stats.tmp");
	expect(output.find("Could not open file __hangman_missing_phrases.tmp") != string::npos,
		"missing phrase file reports an error and returns to the menu");

	output = runApplication("3\n123\n", words, phrases,
		"__hangman_eof_two_player_stats.tmp");
	expect(output.find("Word must be 1-") != string::npos &&
		output.find("Enter optional category") == string::npos &&
		output.find("Thanks for playing") != string::npos,
		"EOF after invalid two-player input exits without using invalid data");

	output = runApplication("4\n1\n2\n123\n", words, phrases,
		"__hangman_eof_computer_stats.tmp");
	expect(output.find("Word must contain 1-") != string::npos &&
		output.find("Computer WON! Guessed .") == string::npos &&
		output.find("Thanks for playing") != string::npos,
		"EOF after invalid computer word cannot start an empty round");

	output = runApplication("1\n1\n1\n", words, phrases,
		"__hangman_eof_round_stats.tmp");
	loadStats(loaded, "__hangman_eof_round_stats.tmp", sink);
	expect(output.find("Category: Animals") != string::npos &&
		output.find("Thanks for playing") != string::npos && loaded.gamesPlayed == 0,
		"EOF during a round exits cleanly without recording an unfinished game");

	output = runApplication("1\n1\n1\n1\nC\n1\nA\n1\nT\n", words, phrases,
		"__hangman_eof_highscore_stats.tmp");
	loadStats(loaded, "__hangman_eof_highscore_stats.tmp", sink);
	expect(output.find("Enter a 4-letter name") != string::npos &&
		output.find("Thanks for playing") != string::npos && loaded.wins == 1 &&
		loaded.leaderboard[0].name == "----",
		"EOF at the high-score prompt saves the completed game without hanging");

	string longSecret(150, 'A');
	output = runApplication("3\n" + longSecret + "\nCAT\n\n2\nCAT\nIJKL\n6\n",
		words, phrases, "__hangman_long_input_stats.tmp");
	expect(output.find("Word must be 1-") != string::npos &&
		output.find("Congratulations! You won") != string::npos,
		"overlong interactive secret is rejected before a valid retry");

	output = runApplication("4\n1\n2\nCAT\n", "__hangman_missing_words.tmp", phrases,
		"__hangman_custom_ai_stats.tmp");
	expect(output.find("Computer guesses: ") != string::npos &&
		output.find("Computer LOST! The word was CAT.") != string::npos &&
		output.find("Thanks for playing") != string::npos,
		"computer can play a typed word with an empty dictionary using safe fallback guesses");

	ifstream realWordList("words.txt");
	if (realWordList.good()) {
		realWordList.close();
		WordBank realWords;
		ofstream diagnostics("__hangman_diagnostics.tmp");
	expect(loadWordFile("words.txt", realWords, diagnostics) && realWords.count > 0,
			"project word list loads in its normal working directory");
		diagnostics.close();
		ofstream realBenchmarkFile("__hangman_real_benchmark.tmp");
		runAdvancedBenchmark(realWords, realBenchmarkFile);
		realBenchmarkFile.close();
		const string realBenchmark = readTextFile("__hangman_real_benchmark.tmp");
		expect(realBenchmark.find("Advanced (Positional)") != string::npos &&
			realBenchmark.find("Normal (Frequency)") != string::npos &&
			realBenchmark.find("nan") == string::npos,
			"benchmark completes for the project's real word list");
		remove("__hangman_real_benchmark.tmp");
		remove("__hangman_diagnostics.tmp");
	}

	remove(words.c_str());
	remove(phrases.c_str());
	remove(stats.c_str());
	remove("__hangman_missing_stats.tmp");
	remove("__hangman_empty_phrase_stats.tmp");
	remove("__hangman_empty_benchmark_stats.tmp");
	remove("__hangman_missing_phrase_stats.tmp");
	remove("__hangman_eof_two_player_stats.tmp");
	remove("__hangman_eof_computer_stats.tmp");
	remove("__hangman_long_input_stats.tmp");
	remove("__hangman_custom_ai_stats.tmp");
	remove("__hangman_empty_words.tmp");
	remove("__hangman_empty_words_stats.tmp");
	remove("__hangman_eof_round_stats.tmp");
	remove("__hangman_eof_highscore_stats.tmp");
	sink.close();
	remove("__hangman_diagnostics.tmp");
}

} // namespace

int main() {
	try {
		testWordFiles();
		testPhraseFiles();
		testGameRules();
		testDifficultyAndComputer();
		testGameInvariants();
		testStatistics();
		testApplicationScenarios();
		cout << "All " << checks << " Hangman checks passed.\n";
		return 0;
	}
	catch (const exception& error) {
		cerr << error.what() << '\n';
		return 1;
	}
}
