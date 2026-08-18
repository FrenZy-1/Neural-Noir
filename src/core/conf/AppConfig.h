// =================================================================================
// File: AppConfig.h (Combined and Corrected)
// =================================================================================
#pragma once

#include <string>

namespace AppConfig {
// --- Text Effect & UI Constants (from our earlier UIManager setup) ---
const int FLICKER_DURATION_DEFAULT = 10;
const int MIN_RANDOM_DELAY_MS = 0;
const int MAX_RANDOM_DELAY_MS = 150;
const int TEXT_EFFECT_BRIGHTNESS_STEP = 25;
const int TEXT_EFFECT_MAX_BRIGHTNESS = 1000;
const int TEXT_ANIMATION_SLEEP_MS = 15;

const int FADE_IO_SLEEP_MS = 25;
const int FADE_IO_BRIGHTNESS_STEP = 25;

const short FINAL_WHITE_COLOR_ID = 89;
const short FINAL_WHITE_PAIR_ID = 90;

const short FADE_IO_COLOR_ID = 20;
const short FADE_IO_PAIR_ID = 45;

const short DYNAMIC_BRIGHTNESS_COLOR_START_ID = 50;
const short DYNAMIC_BRIGHTNESS_PAIR_START_ID = 51;
const int NUM_DYNAMIC_TEXT_COLOR_PAIRS = 50;

const int STAGGER_NORMAL_INTERVAL_MS = 25;
const int STAGGER_ELLIPSIS_PAUSE_MS = 400;
const int STAGGER_PUNCTUATION_DELAY_MS = 300;
const int STAGGER_RAND_DELAY_MIN_MS = 25;
const int STAGGER_RAND_DELAY_MAX_MS = 50;

// Window UI Colors & Pairs (from our UIManager)
const short WINDOW_BORDER_COLOR_ID = 22;
const short WINDOW_BORDER_PAIR_ID = 23;
const short WINDOW_FADE_COLOR_ID = 20;  // Can be same as FADE_IO_COLOR_ID
const short WINDOW_FADE_PAIR_ID = 21;

// Text Style Colors & Pairs (from our UIManager text formatting)
const short NORMAL_TEXT_COLOR_ID = 24;
const short NORMAL_TEXT_PAIR_ID = 25;
const short BOLD_TEXT_COLOR_ID = 26;
const short BOLD_TEXT_PAIR_ID = 27;
const short ITALIC_TEXT_COLOR_ID = 28;
const short ITALIC_TEXT_PAIR_ID = 29;
const short BOLD_ITALIC_TEXT_COLOR_ID = 30;
const short BOLD_ITALIC_TEXT_PAIR_ID = 31;

// Status Bar
const short STATUS_BAR_PAIR_ID = 32;

// --- Logging Configuration (from your FormatTest.cpp CONFIG namespace) ---
extern bool DEFAULT_DEBUG_LOGGING_ENABLED;  // Definition in AppConfig.cpp
extern bool DEFAULT_BOOTSTRAP_LOGGING_ENABLED;

// --- Game Data Files & Directory Names ---
const std::string GAME_DATA_FILENAME = "game.json";
const std::string PLAYER_JOURNAL_FILENAME = "PlayerJournal.json";
const std::string DEFAULT_LOG_FILENAME = "NeuralNoir_Log.txt";  // Used by PathUtils for main log
const std::string DATA_DIR_NAME = "Data";
const std::string LOGS_DIR_NAME = "Logs";

}  // namespace AppConfig