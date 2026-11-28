#ifndef CONFIG_H
#define CONFIG_H

// Facility dimensions
const int MAX_FLOORS = 5;
const int MAX_ROOMS = 4;
const int TOTAL_ROOMS = 20;

// Resource bounds and starting defaults
const int MIN_RESOURCE = 0;
const int MAX_RESOURCE = 100;
const int MAX_TIME = 100;
const int DEFAULT_ENERGY = 100;
const int DEFAULT_TIME = 50;
const int DEFAULT_SCORE = 0;
const int DEFAULT_START_FLOOR = 1;
const int DEFAULT_START_ROOM = 1;

// Array & buffer sizes
const int MAX_MAP_ROWS = 64;
const int MAX_MAP_COLS = 128;
const int MAX_INVENTORY = 16;
const int MAX_NAME_LEN = 48;
const int MAX_MSG_LEN = 256;
const int MAX_AUDIT = 256;

// Puzzle & emergency transit constants
const int CABINET_CODE = 427;
const int EMERGENCY_CARD_TRIPS = 3;

// Resource costs (Energy, Time)
const int COST_DOOR_STAIR_ENERGY = 2;
const int COST_DOOR_STAIR_TIME = 1;
const int COST_WINDOW_ENERGY = 3;
const int COST_WINDOW_TIME = 2;
const int COST_LIFT_ENERGY = 4;
const int COST_LIFT_TIME = 3;
const int COST_ACTION_ENERGY = 1;
const int COST_ACTION_TIME = 1;

// Resource restorations
const int RESTORE_ENERGY_PACK = 25;
const int RESTORE_TOOLKIT_ENERGY = 15;
const int RESTORE_OBS_TOKEN_TIME = 15;

// Scoring values (520 maximum)
const int PTS_MASTER_KEY = 10;
const int PTS_CLUE_DIGIT = 10;
const int PTS_CABINET_UNLOCK = 30;
const int PTS_TRAIN_KEY = 10;
const int PTS_PASSENGER_RESCUE = 100;
const int PTS_CAT_SECURED = 100;
const int PTS_FUSE_INSTALLED = 20;
const int PTS_LIFT_PASS = 20;
const int PTS_TRAIN_BOARDED = 100;
const int PTS_FULL_VICTORY_BONUS = 100;
const int MAX_TOTAL_SCORE = 520;

// Default relative file paths
const char DEFAULT_MAP_PATH[] = "./data/building.txt";
const char DEFAULT_INIT_PATH[] = "./data/initial-state.txt";
const char DEFAULT_SAVE_PATH[] = "./out/savegame.txt";
const char DEFAULT_SUMMARY_PATH[] = "./out/game_summary.txt";

// Connection types
const int CONN_NONE = 0;
const int CONN_DOOR = 1;
const int CONN_LOCKED_DOOR = 2;
const int CONN_WINDOW = 3;
const int CONN_WALL = 4;
const int CONN_STAIR = 5;
const int CONN_LIFT1 = 6;
const int CONN_LIFT2 = 7;

// Session outcomes
const int OUTCOME_IN_PROGRESS = 0;
const int OUTCOME_VICTORY_FULL = 1;
const int OUTCOME_VICTORY_PARTIAL = 2;
const int OUTCOME_DEFEAT_ENERGY = 3;
const int OUTCOME_DEFEAT_TIME = 4;
const int OUTCOME_QUIT = 5;

#endif
