/*
 * This file is part of DoomsDay 2026.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

/*
 * DoomsDay 2000 (DOOM v1.0c)
 * Core types, constants, and module interfaces.
 */

#ifndef DOOM_H
#define DOOM_H

/* Screen & map dimensions verified from DOOM.LOG and MAZE::create_templates */
#define DOOM_SCREEN_ROWS 24
#define DOOM_SCREEN_COLS 80
#define DOOM_SIDEBAR_COLS 13
#define DOOM_MAP_COLS 67
#define DOOM_MAP_ROWS 19
#define DOOM_MSG_ROWS 5

#define DOOM_RAND_TABLE_SZ 100
#define DOOM_MAX_INV 52
#define DOOM_MAX_BEMS 64
#define DOOM_MAX_THINGS 128
#define DOOM_MAX_NAME 30
#define DOOM_MAX_LEVEL 100
#define DOOM_NUM_PILLS 50
#define DOOM_NUM_PILL_EFF 39

/* Font glyph indices */
#define GLYPH_FLOOR 0       /* ' ' */
#define GLYPH_HAZARD 1      /* '~' */
#define GLYPH_WALL 2        /* '#' */
#define GLYPH_DOOR_CLOSED 3 /* 'D' */
#define GLYPH_DOOR_OPEN 4   /* 'O' */
#define GLYPH_PIT 5         /* '0' */
#define GLYPH_STAIRS_UP 6   /* '<' */
#define GLYPH_STAIRS_DOWN 7 /* '>' */
#define GLYPH_TRAP1 8       /* '^' */
#define GLYPH_TRAP2 9       /* '^' */
#define GLYPH_TRAP3 10      /* '^' */
#define GLYPH_SPECIAL 11    /* 'o' */
#define GLYPH_TRAP4 12      /* '^' */
#define GLYPH_UNEXPLORED 13 /* '.' */
#define GLYPH_PLAYER 14     /* '@' */

/* Death cause codes */
#define CAUSE_UNNATURAL 0
#define CAUSE_TRAP 1
#define CAUSE_BEM_MELEE 2
#define CAUSE_FALL 3
#define CAUSE_BEM_SHOT 4
#define CAUSE_STUPIDITY 5
#define CAUSE_POISON 6
#define CAUSE_RADIATION 7
#define CAUSE_EXPLOSION 8
#define CAUSE_TORTURE 9
#define CAUSE_DROWNED 10
#define CAUSE_ACCIDENT 11
#define CAUSE_ELECTROCUTED 12
#define CAUSE_SUFFOCATED 13
#define CAUSE_SUICIDE 14

/* Cell visibility / state flags */
#define CELL_SEEN 0x01U
#define CELL_LIT 0x02U
#define CELL_SECRET 0x04U

/* Options (matching DOOM.OPT) */
typedef struct DoomOptions
{
  char default_name[DOOM_MAX_NAME];
  int introduction;
  int brief;
  int no_bell;
  int scoreboard;
  int blink_cursor;
  int bold_cursor;
  int reverse_cursor;
  int bold_bems;
  int bold_objects;
  int reverse_objects;
  int bold_installations;
  int reverse_installations;
  int highlight_location;
  int show_unexplored;
  int log_messages;
  int female;
  int auto_take;
  int ignore_objects;
  int hardware_cursor;
  int statistics;
  int auto_search;
} DoomOptions;

/* BEM string/attack entry. */
typedef struct BemStringDef
{
  const char *name;
  const char *attack_verb;
  unsigned char flags;
} BemStringDef;

/* THING template entry. */
typedef struct ThingDef
{
  const char *name;
  unsigned char raw[29];
} ThingDef;

/* Live item instance */
#define DOOM_MAX_CONTENTS 8

typedef struct Thing
{
  int def_idx;
  int subtype;
  int max_hp;
  int ac;
  int wc;
  int power;
  int count;
  int value;
  int weight;
  int size;
  int range;
  int charges;
  unsigned char flags1;
  unsigned char flags2;
  int x;
  int y;
  int equipped;
  int in_inv;
  int is_container;
  int is_open;
  int contents[DOOM_MAX_CONTENTS];
  int content_count;
  char custom_name[24];
  int used;
} Thing;

/* Live monster (BEM) instance */
typedef struct Bem
{
  int def_idx;
  char glyph;
  int x;
  int y;
  int hp;
  int max_hp;
  int damage;
  int ac;
  int speed;
  int intel;
  long exp_val;
  unsigned char flags;
  unsigned char flags2;
  int confused_until;
  int wandering_until;
  int scared_until;
  int alert;
  int alive;
} Bem;

/* Map cell */
typedef struct Cell
{
  unsigned char terrain;
  short hp;
  unsigned char feature;
  unsigned char hazard;
  unsigned char visibility;
  unsigned char flags;
  int bem_idx;   /* -1 if none */
  int thing_idx; /* -1 if none */
} Cell;

/* Player state */
typedef struct Player
{
  char name[DOOM_MAX_NAME];
  char username[32];
  int lev;
  int hp;
  int max_hp;
  int ac;
  int wc;
  int wt;
  int str;
  int max_str;
  int dex;
  int max_dex;
  int spd;
  int con;
  int max_con;
  int intel;
  int max_int;
  int wis;
  int max_wis;
  int chr;
  int max_chr;
  long eps;
  long bonus_score;
  long item_score;
  long bank_credits;
  int region;
  int x;
  int y;
  int turns;
  int chkpts;
  int blind;
  int dizzy;
  int confused;
  int asleep;
  int paralyzed;
  int hasted;
  int slowed;
  int clumsy;
  int enhanced_vision;
  int enhanced_hearing;
  int beacon;
  int levitating;
  int poisoned;
  int irradiated;
  int webbed;
  int vulnerable;
  int heal_counter;
  int ambient_counter;
  int running;
  int resting;
  int highlight_turns;
  int run_dx;
  int run_dy;
  int wielded_idx;
  int secondary_idx;
  int armor_idx;
  int suit_idx;
  int inv[DOOM_MAX_INV];
  int inv_count;
  int alive;
  int won;
  char cause_of_death[96];
} Player;

/* Blueprint plan */
#define DOOM_REGION_PLANS 40
#define DOOM_SPECIAL_PLANS 6

typedef struct DoomPlan
{
  unsigned char id;
  unsigned char flags;
  unsigned char param1;
  unsigned char param2;
  const char *rows[DOOM_MAP_ROWS];
} DoomPlan;

/* Persistent per-region world state */
typedef struct RegionState
{
  int built;
  int visited;
  int difficulty;
  long last_visit_turn;
  int up_x;
  int up_y;
  int down_x;
  int down_y;
  Cell cells[DOOM_MAP_ROWS][DOOM_MAP_COLS];
  Bem bems[DOOM_MAX_BEMS];
  Thing floor_things[DOOM_MAX_THINGS];
} RegionState;

/* Global state */
extern Player doom_player;
extern DoomOptions doom_opts;
extern Cell doom_maze[DOOM_MAP_ROWS][DOOM_MAP_COLS];
extern Bem doom_bems[DOOM_MAX_BEMS];
extern Thing doom_things[DOOM_MAX_THINGS];
extern RegionState *doom_regions;
extern const char doom_font_ascii[24];
extern const char *cur_font;
#define DOOM_MAX_PATH 512

extern char doom_help_file[DOOM_MAX_PATH];
extern char doom_scb_file[DOOM_MAX_PATH];
extern char doom_log_file[DOOM_MAX_PATH];
extern char doom_dat_file[DOOM_MAX_PATH];
extern char doom_opt_file[DOOM_MAX_PATH];
extern int doom_mission;
extern int doom_queen_alive;
extern int doom_captured_before;
extern int doom_alert_active;

/* DATA tables (src/data.c, src/help_data.c, src/plans.c) */
extern const DoomPlan doom_region_plans[DOOM_REGION_PLANS];
extern const DoomPlan doom_special_plans[DOOM_SPECIAL_PLANS];
extern const char doom_bem_glyphs[102];
extern const char doom_thing_glyphs[139];
extern const long doom_level_eps[101];
extern const int doom_bem_count;
extern const BemStringDef doom_bem_strings[];
extern const int doom_thing_count;
extern const ThingDef doom_thing_defs[];
extern const unsigned char doom_item_templates[138][24];
extern const unsigned char doom_bem_templates[101][24];
extern const int doom_obj_level_counts[26];
extern const unsigned char doom_obj_spawn_table[717];
extern const unsigned char doom_bem_level_counts[26];
extern const unsigned char doom_bem_spawn_table[78];
extern const char *const doom_greetings[];
extern const char *const doom_second_greeting[];
extern const char *const doom_terrain_long[13];
extern const char *const doom_terrain_short[13];
extern const char *const doom_pill_effects[39];
extern const char *const doom_pill_colors[50];
extern unsigned char doom_pill_effect_map[DOOM_NUM_PILLS];
extern unsigned char doom_pill_known[DOOM_NUM_PILLS];
extern unsigned char doom_item_known[138];

/* MATH module (src/math_util.c) - MATH */
extern unsigned int doom_init_seed;
extern int doom_last_rand;
void randi (void);
int rand2 (void);
int rund (int n);
int rnd (int n);

/* Portable special key codes returned by get_key() */
#define DOOM_KEY_UP 0x1001
#define DOOM_KEY_DOWN 0x1002
#define DOOM_KEY_LEFT 0x1003
#define DOOM_KEY_RIGHT 0x1004
#define DOOM_KEY_NW 0x1005
#define DOOM_KEY_NE 0x1006
#define DOOM_KEY_SW 0x1007
#define DOOM_KEY_SE 0x1008
#define DOOM_KEY_STAY 0x1009

/* CURSES / TERM module (src/curses_ui.c) */
void tty_init (void);
void tty_end (void);
void tty_cursor (int col, int row);
void tty_set_cursor (int visible);
void tty_sync_cursor (int col, int row);
void tty_refresh (void);
void ring_bell (void);
void tty_set_bold (void);
void tty_set_reverse (void);
void tty_set_blink (void);
void tty_reset_rendition (void);
void displaywc (int ch);
void displaym (const char *msg);
void blurb (const char *msg);
void oops (const char *msg);
void begin_batch_display (void);
void end_batch_display (void);
void create_help_window (void);
void display_help_text (const char *line);
void reset_help_window (void);
void delete_help_window (void);
int choice (const char *prompt, int key1, int key2);
int prompt_yes_no (const char *prompt);
void prompt_string (const char *prompt, char *out, int max_len);
int get_key (void);
void draw_sidebar_line (int row, const char *text);
void write_snapshot (void);
void display_message_log (void);

/* HELP module (src/help.c) */
void greetings (void);
void second_greeting (void);
void help (void);
void show_keymap (void);

/* SCORE module (src/score.c) */
void scoreboard (void);

/* MAIN module (src/main.c) */
void readopts (void);
void gen_char (void);
void display_stats (void);
void display_empty_cell (int x, int y);
void display_cell (int x, int y);
void display_maze (void);
void update_position (int old_x, int old_y);
void version_info (void);
void do_damage (int amt, const char *source);
void do_damage_cause (int amt, int cause, const char *attacker_desc);
void do_bonus (int amt);
void do_eps (long amt);
void drop_eps (long amt);
void drop_level (void);
void boost_level (void);
void elapse_time (void);
void re_equipment (void);
void check_win (void);
void do_capture (const char *captor_name);
void security_alert (void);
void general_health (void);
void toggle_option (void);

/* THINGS / BEM creation, pills & spawning */
int new_object_type (int level);
int create_object (int level, int obj_type);
void create_pills (void);
void make_known (const Thing *t);
int can_take_item (int weight_to_add);
void item_description (const Thing *t, char *out, int out_sz);
void expend_energy (void);
int new_bem_type (int level);
int create_bem (int level, int bem_type, int x, int y);
int hit_bem (int weapon_type, int y, int x, int dmg, int is_melee);
void kill_bem (int y, int x);
void jaunt_bem (int idx);
void port_queen (void);

/* MAZE / MOVE / BEM / ACTIONS modules */
void init_world (void);
void save_current_region (void);
void load_region (int region);
void generate_region (int region);
void build_second_mission (void);
void build_prison_exit (void);
void make_pit (int y, int x);
void reveal_map (void);
void go_up (void);
void go_down (void);
void check_fall (void);
void fall_down (int levels);
void player_move (int dx, int dy);
void player_run (int dx, int dy);
void disable_run (void);
int reveal_cell (int y, int x);
void search_cell (int y, int x);
void bems_act (void);
void action_pickup (void);
void action_inventory (void);
void action_drop (void);
void action_wield (void);
void action_wear (void);
void action_exchange_weapons (void);
void action_fire (void);
void action_eat_item (void);
void action_reload (void);
void action_inspect (void);
void action_look (void);
void action_throw (void);
void action_disable_trap (void);
void action_jump (void);
void action_shove (void);
void action_remove (void);
void action_activate (void);
void action_deactivate (void);
void action_attack (void);
void action_examine_item (void);
void action_pause_until_healed (void);
void action_empty_item (void);
void action_close_item (void);
void action_recharge_object (void);
void action_show_time (void);
void action_fix_item (void);
void action_bestow_name (void);
void action_put_in_container (void);
void action_examine_container (void);
void action_break_container (void);
void action_stairs_up (void);
void action_stairs_down (void);
void action_open_door (void);
void action_close_door (void);
void action_search (void);

/* PLACES module (src/places.c) */
int player_credits (void);
int spend_credits (int amount);
void add_credits (int amount);
void place_fountain (Thing *fountain_obj);
void place_autodoc (void);
void place_bank (void);
void place_vendomatic (void);
void place_transmat (void);
void place_stargate (void);
void place_librarian (void);
void place_generator (void);
void place_outlet (void);
void place_center (void);
void enter_warren (void);
void leave_warren (void);
void zummm_trap (void);
void spring_trap (void);
void special_floor (void);
void action_use_place (void);

/* MISC module (src/misc.c) */
int calculate_direction (int y1, int x1, int y2, int x2);
int plan_char_hp (int region, char ch);
void detonate_bomb (void);
int light_blocked (int y, int x);
void illuminate_area (int cy, int cx, int radius);
void damage_wall (int y, int x, int dmg);
void damage_door (int y, int x, int dmg);
void do_explosion (int cy, int cx, int radius, int power);
void vacuum_suffocation (void);

/* CHECK module (src/check.c) */
int save_game (void);
int load_game (void);

#endif /* DOOM_H */
