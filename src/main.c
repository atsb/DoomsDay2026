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
 * Main loop, character creation, stats, movement transitions, and victory.
 */

#ifdef DOOM_DATADIR
#ifndef _WIN32
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200112L
#endif
#include <sys/stat.h>
#else
#include <direct.h>
#endif
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "doom.h"

Player doom_player;
DoomOptions doom_opts;
Cell doom_maze[DOOM_MAP_ROWS][DOOM_MAP_COLS];
Bem doom_bems[DOOM_MAX_BEMS];
Thing doom_things[DOOM_MAX_THINGS];
const char *cur_font = doom_font_ascii;
int doom_queen_alive = 1;
int doom_captured_before = 0;
int doom_alert_active = 0;

char doom_help_file[DOOM_MAX_PATH] = "DOOM.HLP";
char doom_scb_file[DOOM_MAX_PATH] = "DOOM.SCB";
char doom_log_file[DOOM_MAX_PATH] = "DOOM.LOG";
char doom_dat_file[DOOM_MAX_PATH] = "DOOM.DAT";
char doom_opt_file[DOOM_MAX_PATH] = "DOOM.OPT";

#ifdef DOOM_DATADIR
static int
file_exists (const char *path)
{
  FILE *fp = fopen (path, "r");
  if (fp != NULL)
    {
      fclose (fp);
      return 1;
    }
  return 0;
}

static void
make_dir_one (const char *path)
{
#ifdef _WIN32
  (void)_mkdir (path);
#else
  (void)mkdir (path, 0755);
#endif
}

static void
ensure_dir (const char *dir)
{
  char buf[DOOM_MAX_PATH];
  size_t len;
  size_t i;

  if (dir == NULL || dir[0] == '\0')
    {
      return;
    }
  strncpy (buf, dir, sizeof (buf) - 1);
  buf[sizeof (buf) - 1] = '\0';
  len = strlen (buf);
  for (i = 1; i < len; i++)
    {
      if (buf[i] == '/' || buf[i] == '\\')
        {
          char saved = buf[i];
          buf[i] = '\0';
          if (i > 2 || buf[1] != ':')
            {
              make_dir_one (buf);
            }
          buf[i] = saved;
        }
    }
  make_dir_one (buf);
}

static void
join_path (char *out, size_t out_sz, const char *dir, const char *file)
{
#ifdef _WIN32
  const char sep = '\\';
#else
  const char sep = '/';
#endif
  size_t dlen;
  size_t flen;

  dlen = strlen (dir);
  flen = strlen (file);
  if (dlen + 1 + flen + 1 > out_sz)
    {
      strncpy (out, file, out_sz - 1);
      out[out_sz - 1] = '\0';
      return;
    }
  memcpy (out, dir, dlen);
  if (dlen > 0 && dir[dlen - 1] != '/' && dir[dlen - 1] != '\\')
    {
      out[dlen++] = sep;
    }
  memcpy (out + dlen, file, flen + 1);
}
#endif

static void
init_paths (void)
{
  const char *env_help = getenv ("DOOMHELP");

#ifdef DOOM_DATADIR
  char sys_help[DOOM_MAX_PATH];
  char sys_opt[DOOM_MAX_PATH];

  join_path (sys_help, sizeof (sys_help), DOOM_DATADIR, "DOOM.HLP");
  join_path (sys_opt, sizeof (sys_opt), DOOM_DATADIR, "DOOM.OPT");

  /* Portable mode: if local data/config exists in CWD, use CWD. */
  if (file_exists ("DOOM.HLP") || file_exists ("DOOM.OPT"))
    {
      strcpy (doom_help_file, "DOOM.HLP");
      strcpy (doom_opt_file, "DOOM.OPT");
      strcpy (doom_scb_file, "DOOM.SCB");
      strcpy (doom_log_file, "DOOM.LOG");
      strcpy (doom_dat_file, "DOOM.DAT");
    }
  else
    {
      char data_dir[DOOM_MAX_PATH];
      char cfg_dir[DOOM_MAX_PATH];
      char candidate[DOOM_MAX_PATH];

      data_dir[0] = '\0';
      cfg_dir[0] = '\0';

#ifdef _WIN32
      {
        const char *appdata = getenv ("APPDATA");
        if (appdata != NULL && appdata[0] != '\0')
          {
            join_path (data_dir, sizeof (data_dir), appdata, "dd26");
            strcpy (cfg_dir, data_dir);
          }
      }
#elif defined(__APPLE__)
      {
        const char *home = getenv ("HOME");
        if (home != NULL && home[0] != '\0')
          {
            join_path (data_dir, sizeof (data_dir), home,
                       "Library/Application Support/dd26");
            strcpy (cfg_dir, data_dir);
          }
      }
#else
      {
        const char *xdg_data = getenv ("XDG_DATA_HOME");
        const char *xdg_cfg = getenv ("XDG_CONFIG_HOME");
        const char *home = getenv ("HOME");

        if (xdg_data != NULL && xdg_data[0] != '\0')
          {
            join_path (data_dir, sizeof (data_dir), xdg_data, "dd26");
          }
        else if (home != NULL && home[0] != '\0')
          {
            join_path (data_dir, sizeof (data_dir), home, ".local/share/dd26");
          }

        if (xdg_cfg != NULL && xdg_cfg[0] != '\0')
          {
            join_path (cfg_dir, sizeof (cfg_dir), xdg_cfg, "dd26");
          }
        else if (home != NULL && home[0] != '\0')
          {
            join_path (cfg_dir, sizeof (cfg_dir), home, ".config/dd26");
          }
      }
#endif

      if (data_dir[0] != '\0')
        {
          ensure_dir (data_dir);
          join_path (doom_dat_file, sizeof (doom_dat_file), data_dir,
                     "DOOM.DAT");
          join_path (doom_log_file, sizeof (doom_log_file), data_dir,
                     "DOOM.LOG");
          join_path (doom_scb_file, sizeof (doom_scb_file), data_dir,
                     "DOOM.SCB");
        }

      if (cfg_dir[0] != '\0')
        {
          join_path (candidate, sizeof (candidate), cfg_dir, "DOOM.OPT");
          if (file_exists (candidate))
            {
              strcpy (doom_opt_file, candidate);
            }
          else if (file_exists (sys_opt))
            {
              strcpy (doom_opt_file, sys_opt);
            }
        }
      else if (file_exists (sys_opt))
        {
          strcpy (doom_opt_file, sys_opt);
        }

      if (data_dir[0] != '\0')
        {
          join_path (candidate, sizeof (candidate), data_dir, "DOOM.HLP");
          if (file_exists (candidate))
            {
              strcpy (doom_help_file, candidate);
            }
          else if (file_exists (sys_help))
            {
              strcpy (doom_help_file, sys_help);
            }
        }
      else if (file_exists (sys_help))
        {
          strcpy (doom_help_file, sys_help);
        }
    }
#endif

  if (env_help != NULL && env_help[0] != '\0')
    {
      strncpy (doom_help_file, env_help, sizeof (doom_help_file) - 1);
      doom_help_file[sizeof (doom_help_file) - 1] = '\0';
    }
}

static int
roll_3d6 (void)
{
  return rnd (6) + rnd (6) + rnd (6);
}

static void
apply_opt_line (char *line)
{
  char *p = line;
  size_t len;

  while (*p == ' ' || *p == '\t')
    {
      p++;
    }
  len = strlen (p);
  while (len > 0
         && (p[len - 1] == '\n' || p[len - 1] == '\r' || p[len - 1] == ' '
             || p[len - 1] == '\t'))
    {
      p[--len] = '\0';
    }
  if (len == 0 || p[0] == '#')
    {
      return;
    }

  if (strncmp (p, "name:", 5) == 0)
    {
      const char *nm = p + 5;
      while (*nm == ' ')
        {
          nm++;
        }
      strncpy (doom_opts.default_name, nm, DOOM_MAX_NAME - 1);
      doom_opts.default_name[DOOM_MAX_NAME - 1] = '\0';
      return;
    }

  if (strcmp (p, "introduction") == 0)
    {
      doom_opts.introduction = 1;
    }
  else if (strcmp (p, "!introduction") == 0
           || strcmp (p, "no-introduction") == 0)
    {
      doom_opts.introduction = 0;
    }
  else if (strcmp (p, "brief") == 0)
    {
      doom_opts.brief = 1;
      doom_opts.introduction = 0;
    }
  else if (strcmp (p, "verbose") == 0 || strcmp (p, "!brief") == 0)
    {
      doom_opts.brief = 0;
    }
  else if (strcmp (p, "no-bell") == 0)
    {
      doom_opts.no_bell = 1;
    }
  else if (strcmp (p, "!no-bell") == 0 || strcmp (p, "bell") == 0)
    {
      doom_opts.no_bell = 0;
    }
  else if (strcmp (p, "scoreboard") == 0)
    {
      doom_opts.scoreboard = 1;
    }
  else if (strcmp (p, "!scoreboard") == 0)
    {
      doom_opts.scoreboard = 0;
    }
  else if (strcmp (p, "blink-cursor") == 0)
    {
      doom_opts.blink_cursor = 1;
    }
  else if (strcmp (p, "!blink-cursor") == 0)
    {
      doom_opts.blink_cursor = 0;
    }
  else if (strcmp (p, "bold-cursor") == 0)
    {
      doom_opts.bold_cursor = 1;
    }
  else if (strcmp (p, "!bold-cursor") == 0)
    {
      doom_opts.bold_cursor = 0;
    }
  else if (strcmp (p, "reverse-cursor") == 0)
    {
      doom_opts.reverse_cursor = 1;
    }
  else if (strcmp (p, "!reverse-cursor") == 0)
    {
      doom_opts.reverse_cursor = 0;
    }
  else if (strcmp (p, "bold-bems") == 0)
    {
      doom_opts.bold_bems = 1;
    }
  else if (strcmp (p, "!bold-bems") == 0)
    {
      doom_opts.bold_bems = 0;
    }
  else if (strcmp (p, "bold-objects") == 0)
    {
      doom_opts.bold_objects = 1;
    }
  else if (strcmp (p, "!bold-objects") == 0)
    {
      doom_opts.bold_objects = 0;
    }
  else if (strcmp (p, "reverse-objects") == 0)
    {
      doom_opts.reverse_objects = 1;
    }
  else if (strcmp (p, "!reverse-objects") == 0)
    {
      doom_opts.reverse_objects = 0;
    }
  else if (strcmp (p, "bold-installations") == 0)
    {
      doom_opts.bold_installations = 1;
    }
  else if (strcmp (p, "!bold-installations") == 0)
    {
      doom_opts.bold_installations = 0;
    }
  else if (strcmp (p, "reverse-installations") == 0)
    {
      doom_opts.reverse_installations = 1;
    }
  else if (strcmp (p, "!reverse-installations") == 0)
    {
      doom_opts.reverse_installations = 0;
    }
  else if (strcmp (p, "highlight-location") == 0)
    {
      doom_opts.highlight_location = 1;
    }
  else if (strcmp (p, "!highlight-location") == 0)
    {
      doom_opts.highlight_location = 0;
    }
  else if (strcmp (p, "show-unexplored") == 0)
    {
      doom_opts.show_unexplored = 1;
    }
  else if (strcmp (p, "!show-unexplored") == 0)
    {
      doom_opts.show_unexplored = 0;
    }
  else if (strcmp (p, "log-messages") == 0)
    {
      doom_opts.log_messages = 1;
    }
  else if (strcmp (p, "!log-messages") == 0)
    {
      doom_opts.log_messages = 0;
    }
  else if (strcmp (p, "male") == 0)
    {
      doom_opts.female = 0;
    }
  else if (strcmp (p, "female") == 0)
    {
      doom_opts.female = 1;
    }
  else if (strcmp (p, "auto-take") == 0)
    {
      doom_opts.auto_take = 1;
    }
  else if (strcmp (p, "!auto-take") == 0)
    {
      doom_opts.auto_take = 0;
    }
  else if (strcmp (p, "statistics") == 0)
    {
      doom_opts.statistics = 1;
    }
  else if (strcmp (p, "!statistics") == 0)
    {
      doom_opts.statistics = 0;
    }
}

void
readopts (void)
{
  FILE *fp;
  char buf[256];

  memset (&doom_opts, 0, sizeof (doom_opts));
  doom_opts.introduction = 1;
  doom_opts.scoreboard = 1;
  doom_opts.bold_cursor = 1;
  doom_opts.bold_objects = 1;
  doom_opts.highlight_location = 1;
  doom_opts.show_unexplored = 1;
  doom_opts.log_messages = 1;

  fp = fopen (doom_opt_file, "r");
  if (fp == NULL)
    {
      return;
    }
  while (fgets (buf, (int)sizeof (buf), fp) != NULL)
    {
      apply_opt_line (buf);
    }
  fclose (fp);
}

void
gen_char (void)
{
  int low_bonus;
  int w_idx;
  int a_idx;
  int p_idx;

  memset (&doom_player, 0, sizeof (doom_player));
  memset (doom_things, 0, sizeof (doom_things));
  create_pills ();
  strncpy (doom_player.name, "PLAYER", DOOM_MAX_NAME - 1);
  strncpy (doom_player.username, "USER", sizeof (doom_player.username) - 1);
  doom_player.lev = 1;
  doom_player.region = 1;
  doom_player.alive = 1;
  doom_player.wielded_idx = -1;
  doom_player.secondary_idx = -1;
  doom_player.armor_idx = -1;
  doom_player.suit_idx = -1;
  doom_player.heal_counter = 50;
  doom_player.ambient_counter = 5000;

  /* 7 stat rolls */
  doom_player.str = doom_player.max_str = roll_3d6 ();
  doom_player.dex = doom_player.max_dex = roll_3d6 ();
  doom_player.con = doom_player.max_con = roll_3d6 ();
  doom_player.intel = doom_player.max_int = roll_3d6 ();
  doom_player.wis = doom_player.max_wis = roll_3d6 ();
  doom_player.chr = doom_player.max_chr = roll_3d6 ();
  doom_player.spd = roll_3d6 ();

  /* Exact 5-way low-stat bonus dispatch */
  low_bonus = rund (5);
  if (low_bonus == 0)
    {
      if (doom_player.str < 12)
        {
          doom_player.str = doom_player.max_str = 12 + rund (7);
        }
    }
  else if (low_bonus == 1)
    {
      if (doom_player.dex < 12)
        {
          doom_player.dex = doom_player.max_dex = 12 + rund (7);
        }
    }
  else if (low_bonus == 2)
    {
      if (doom_player.con < 12)
        {
          doom_player.con = doom_player.max_con = 12 + rund (7);
        }
    }
  else if (low_bonus == 3)
    {
      if (doom_player.spd < 12)
        {
          doom_player.spd = 12 + rund (7);
        }
    }
  else if (low_bonus == 4)
    {
      if (doom_player.wis < 12)
        {
          doom_player.wis = doom_player.max_wis = 12 + rund (7);
        }
      if (doom_player.intel < 12)
        {
          doom_player.intel = doom_player.max_int = 12 + rund (7);
        }
      if (doom_player.chr < 12)
        {
          doom_player.chr = doom_player.max_chr = 12 + rund (7);
        }
    }

  /* Exact HP formula: ((con - 10) / 2) + 10, min 1 */
  doom_player.max_hp = ((doom_player.con - 10) / 2) + 10;
  if (doom_player.max_hp <= 0)
    {
      doom_player.max_hp = 1;
    }
  doom_player.hp = doom_player.max_hp;
  doom_player.eps = 0L;

  /* Exact starting items: (1,1), (1,6), (1,0x25) */
  w_idx = create_object (1, 1);
  if (w_idx >= 0)
    {
      doom_things[w_idx].in_inv = 1;
      doom_things[w_idx].equipped = 1;
      doom_player.wielded_idx = w_idx;
      doom_player.inv[doom_player.inv_count++] = w_idx;
      doom_player.wc = doom_things[w_idx].wc;
    }
  a_idx = create_object (1, 6);
  if (a_idx >= 0)
    {
      doom_things[a_idx].in_inv = 1;
      doom_things[a_idx].charges = rnd (5);
      doom_things[a_idx].max_hp -= 1;
      doom_player.secondary_idx = a_idx;
      doom_player.inv[doom_player.inv_count++] = a_idx;
    }
  p_idx = create_object (1, 0x25);
  if (p_idx >= 0)
    {
      doom_things[p_idx].in_inv = 1;
      doom_things[p_idx].count = 1;
      doom_things[p_idx].power = 1;
      doom_things[p_idx].weight = (int)doom_item_templates[0x25][12];
      doom_player.inv[doom_player.inv_count++] = p_idx;
    }

  doom_player.ac = 0;
  doom_player.wt = 0;
  if (w_idx >= 0)
    {
      doom_player.wt += doom_things[w_idx].weight;
    }
  if (a_idx >= 0)
    {
      doom_player.wt += doom_things[a_idx].weight;
    }
  if (p_idx >= 0)
    {
      doom_player.wt += doom_things[p_idx].weight;
    }
}

void
display_stats (void)
{
  char buf[32];

  begin_batch_display ();
  draw_sidebar_line (0, doom_player.name);
  if (doom_player.irradiated)
    {
      draw_sidebar_line (1, "irradiated");
    }
  else if (doom_player.confused)
    {
      draw_sidebar_line (1, "confused");
    }
  else if (doom_player.poisoned)
    {
      draw_sidebar_line (1, "poisoned");
    }
  else if (doom_player.blind)
    {
      draw_sidebar_line (1, "blind");
    }
  else
    {
      draw_sidebar_line (1, "");
    }

  sprintf (buf, "LEV: %d", doom_player.lev);
  draw_sidebar_line (2, buf);

  if (doom_player.hp == doom_player.max_hp)
    {
      sprintf (buf, "HP:  %d", doom_player.hp);
    }
  else
    {
      sprintf (buf, "HP:  %d/%d", doom_player.hp, doom_player.max_hp);
    }
  draw_sidebar_line (3, buf);

  sprintf (buf, "AC:  %d", doom_player.ac);
  draw_sidebar_line (4, buf);
  sprintf (buf, "WC:  %d", doom_player.wc);
  draw_sidebar_line (5, buf);
  sprintf (buf, "WT:  %d", doom_player.wt);
  draw_sidebar_line (6, buf);
  sprintf (buf, "STR: %d", doom_player.str);
  draw_sidebar_line (7, buf);
  sprintf (buf, "DEX: %d", doom_player.dex);
  draw_sidebar_line (8, buf);
  sprintf (buf, "SPD: %d", doom_player.spd);
  draw_sidebar_line (9, buf);
  sprintf (buf, "CON: %d", doom_player.con);
  draw_sidebar_line (10, buf);
  sprintf (buf, "INT: %d", doom_player.intel);
  draw_sidebar_line (11, buf);
  sprintf (buf, "WIS: %d", doom_player.wis);
  draw_sidebar_line (12, buf);
  sprintf (buf, "CHR: %d", doom_player.chr);
  draw_sidebar_line (13, buf);
  sprintf (buf, "EPS: %ld", doom_player.eps);
  draw_sidebar_line (14, buf);
  draw_sidebar_line (15, "");
  sprintf (buf, "Region: %d", doom_player.region);
  draw_sidebar_line (16, buf);
  draw_sidebar_line (17, "DOOM v1.0c");
  if (doom_player.resting)
    {
      draw_sidebar_line (18, "Resting...");
    }
  else if (doom_opts.auto_search)
    {
      draw_sidebar_line (18, "Auto-Search");
    }
  else
    {
      draw_sidebar_line (18, "");
    }
  end_batch_display ();
}

void
display_empty_cell (int x, int y)
{
  tty_cursor (DOOM_SIDEBAR_COLS + x, y);
  if (doom_player.blind != 0 || !doom_opts.show_unexplored)
    {
      displaywc (' ');
    }
  else
    {
      displaywc ((unsigned char)cur_font[GLYPH_UNEXPLORED]);
    }
}

void
display_cell (int x, int y)
{
  Cell *c;
  int ch;

  if (x < 0 || x >= DOOM_MAP_COLS || y < 0 || y >= DOOM_MAP_ROWS)
    {
      return;
    }
  c = &doom_maze[y][x];
  if (!(c->visibility & CELL_SEEN))
    {
      display_empty_cell (x, y);
      return;
    }

  tty_cursor (DOOM_SIDEBAR_COLS + x, y);
  if (x == doom_player.x && y == doom_player.y)
    {
      if (doom_opts.bold_cursor)
        {
          tty_set_bold ();
        }
      if (doom_opts.reverse_cursor
          || (doom_opts.highlight_location && doom_player.highlight_turns > 0))
        {
          tty_set_reverse ();
        }
      if (doom_opts.blink_cursor
          || (doom_opts.highlight_location && doom_player.highlight_turns > 0))
        {
          tty_set_blink ();
        }
      ch = (unsigned char)cur_font[GLYPH_PLAYER];
      displaywc (ch);
      tty_reset_rendition ();
      return;
    }
  else if (c->bem_idx >= 0 && doom_bems[c->bem_idx].alive)
    {
      if (doom_opts.bold_bems)
        {
          tty_set_bold ();
        }
      ch = (unsigned char)doom_bems[c->bem_idx].glyph;
      displaywc (ch);
      tty_reset_rendition ();
      return;
    }
  else if (c->thing_idx >= 0 && doom_things[c->thing_idx].used)
    {
      int tid = doom_things[c->thing_idx].def_idx;
      if (doom_opts.bold_objects)
        {
          tty_set_bold ();
        }
      if (doom_opts.reverse_objects)
        {
          tty_set_reverse ();
        }
      ch = (unsigned char)
          doom_thing_glyphs[(tid >= 0 && tid < doom_thing_count) ? tid : 0];
      displaywc (ch);
      tty_reset_rendition ();
      return;
    }
  else if (c->feature != 0 || c->terrain == GLYPH_SPECIAL)
    {
      if (doom_opts.bold_installations)
        {
          tty_set_bold ();
        }
      if (doom_opts.reverse_installations)
        {
          tty_set_reverse ();
        }
      ch = (unsigned char)cur_font[c->terrain];
      displaywc (ch);
      tty_reset_rendition ();
      return;
    }
  else
    {
      ch = (unsigned char)cur_font[c->terrain];
    }
  displaywc (ch);
}

void
display_maze (void)
{
  int x;
  int y;

  begin_batch_display ();
  for (y = 0; y < DOOM_MAP_ROWS; y++)
    {
      for (x = 0; x < DOOM_MAP_COLS; x++)
        {
          display_cell (x, y);
        }
    }
  end_batch_display ();
}

void
update_position (int old_x, int old_y)
{
  int radius = (doom_player.enhanced_vision > 0) ? 8 : 4;
  if (!doom_player.blind)
    {
      illuminate_area (doom_player.y, doom_player.x, radius);
    }
  display_cell (old_x, old_y);
  display_cell (doom_player.x, doom_player.y);
}

void
version_info (void)
{
  char buf[160];
  long total
      = doom_player.eps + doom_player.bonus_score + doom_player.item_score;

  displaym ("DOOM V1.0-00C (DoomsDay 2000)");
  sprintf (buf, "Score: %ld (EPS: %ld, Bonus: %ld, Items: %ld)", total,
           doom_player.eps, doom_player.bonus_score, doom_player.item_score);
  displaym (buf);
}

void
do_bonus (int amt)
{
  doom_player.bonus_score += (long)amt;
}

void
do_damage_cause (int amt, int cause, const char *attacker_desc)
{
  char loc_buf[64];
  char death_buf[128];
  int reg0;

  if (!doom_player.alive)
    {
      return;
    }

  doom_player.hp -= amt;
  if (doom_player.hp > 0)
    {
      display_stats ();
      if (doom_player.heal_counter <= 0)
        {
          doom_player.heal_counter = 50;
        }
      return;
    }

  doom_player.hp = 0;
  doom_player.alive = 0;
  display_stats ();
  displaym ("You died ...");

  reg0 = doom_player.region - 1;
  if (reg0 < 26)
    {
      sprintf (loc_buf, " on Region %d", reg0 + 1);
    }
  else if (reg0 < 28)
    {
      sprintf (loc_buf, " in Detention Complex %d", reg0 - 25);
    }
  else
    {
      sprintf (loc_buf, " in Warren %d", reg0 - 27);
    }

  switch (cause)
    {
    case CAUSE_UNNATURAL:
      strcpy (death_buf, "a strange and unnatural death");
      break;
    case CAUSE_TRAP:
      strcpy (death_buf, "killed by a trap");
      break;
    case CAUSE_BEM_MELEE:
      sprintf (death_buf, "killed by a %s",
               attacker_desc ? attacker_desc : "monster");
      break;
    case CAUSE_FALL:
      strcpy (death_buf, "died in a fall");
      break;
    case CAUSE_BEM_SHOT:
      sprintf (death_buf, "shot by a %s",
               attacker_desc ? attacker_desc : "monster");
      break;
    case CAUSE_STUPIDITY:
      strcpy (death_buf, "killed by stupidity");
      break;
    case CAUSE_POISON:
      strcpy (death_buf, "poisoned");
      break;
    case CAUSE_RADIATION:
      strcpy (death_buf, "died from radiation exposure");
      break;
    case CAUSE_EXPLOSION:
      strcpy (death_buf, "killed in an explosion");
      break;
    case CAUSE_TORTURE:
      loc_buf[0] = '\0';
      strcpy (death_buf, "tortured to death");
      break;
    case CAUSE_DROWNED:
      strcpy (death_buf, "drowned");
      break;
    case CAUSE_ACCIDENT:
      switch (rund (3))
        {
        case 0:
          strcpy (death_buf, "died by accident");
          break;
        case 1:
          strcpy (death_buf, "killed by a quirk of fate");
          break;
        default:
          strcpy (death_buf, "scragged by bad dice");
          break;
        }
      break;
    case CAUSE_ELECTROCUTED:
      strcpy (death_buf, "electrocuted");
      break;
    case CAUSE_SUFFOCATED:
      strcpy (death_buf, "suffocated");
      break;
    case CAUSE_SUICIDE:
      strcpy (death_buf, "committed suicide");
      break;
    default:
      strcpy (death_buf, "died for inexplicable reasons");
      break;
    }

  strncpy (doom_player.cause_of_death, death_buf,
           sizeof (doom_player.cause_of_death) - 1);
  doom_player.cause_of_death[sizeof (doom_player.cause_of_death) - 1] = '\0';
  if (loc_buf[0] != '\0'
      && strlen (doom_player.cause_of_death) + strlen (loc_buf)
             < sizeof (doom_player.cause_of_death))
    {
      strcat (doom_player.cause_of_death, loc_buf);
    }
}

void
do_damage (int amt, const char *source)
{
  do_damage_cause (amt, CAUSE_BEM_MELEE, source);
}

void
do_eps (long amt)
{
  int old_lev = doom_player.lev;
  char buf[64];

  doom_player.eps += amt;
  if (old_lev >= DOOM_MAX_LEVEL)
    {
      display_stats ();
      return;
    }
  while (doom_player.lev < DOOM_MAX_LEVEL
         && doom_player.eps >= doom_level_eps[doom_player.lev])
    {
      int gain;
      doom_player.lev++;
      gain = rnd (5) + rnd (5) + ((doom_player.con - 10) / 2);
      if (gain <= 0)
        {
          gain = 1;
        }
      doom_player.hp += gain;
      doom_player.max_hp += gain;
    }
  if (doom_player.lev != old_lev)
    {
      sprintf (buf, "Welcome to level %d!", doom_player.lev);
      displaym (buf);
    }
  display_stats ();
}

void
drop_level (void)
{
  int loss;

  doom_player.lev--;
  if (doom_player.lev <= 0)
    {
      do_damage (doom_player.hp, "level drain");
      return;
    }
  doom_player.eps = doom_level_eps[doom_player.lev - 1];
  loss = rnd (10) + ((doom_player.con - 10) / 2);
  if (loss > 0)
    {
      doom_player.max_hp -= loss;
      if (doom_player.max_hp <= 0)
        {
          doom_player.max_hp = 1;
        }
    }
  if (doom_player.hp > doom_player.max_hp)
    {
      doom_player.hp = doom_player.max_hp;
    }
  display_stats ();
}

void
drop_eps (long amt)
{
  long target = doom_player.eps - amt;
  if (doom_player.lev > 0 && target < doom_level_eps[doom_player.lev - 1])
    {
      drop_level ();
    }
  if (doom_player.eps > target)
    {
      doom_player.eps = target;
    }
  display_stats ();
}

void
boost_level (void)
{
  if (doom_player.lev < DOOM_MAX_LEVEL)
    {
      do_eps (doom_level_eps[doom_player.lev] - doom_player.eps);
    }
}

void
elapse_time (void)
{
  doom_player.turns++;

  /* HP regeneration */
  if (doom_player.hp < doom_player.max_hp)
    {
      doom_player.heal_counter--;
      if (doom_player.heal_counter <= 0)
        {
          doom_player.hp++;
          display_stats ();
          if (doom_player.hp < doom_player.max_hp)
            {
              doom_player.heal_counter = 50;
            }
        }
    }

  /* Status timers */
  if (doom_player.blind > 0)
    {
      doom_player.blind--;
      if (doom_player.blind <= 0)
        {
          displaym ("Your eyesight returns");
          display_maze ();
          update_position (doom_player.x, doom_player.y);
        }
    }
  if (doom_player.dizzy > 0)
    {
      doom_player.dizzy--;
      if (doom_player.dizzy <= 0)
        {
          displaym ("You no longer feel dizzy");
        }
    }
  if (doom_player.confused > 0)
    {
      doom_player.confused--;
      if (doom_player.confused <= 0)
        {
          displaym ("You no longer feel confused");
        }
    }
  if (doom_player.asleep > 0)
    {
      doom_player.asleep--;
      if (doom_player.asleep <= 0)
        {
          displaym ("You wake up");
        }
    }
  if (doom_player.paralyzed > 0)
    {
      doom_player.paralyzed--;
      if (doom_player.paralyzed <= 0)
        {
          displaym ("You can move again");
        }
    }
  if (doom_player.hasted > 0)
    {
      doom_player.hasted--;
      if (doom_player.hasted <= 0)
        {
          displaym ("You feel yourself slowing down");
        }
    }
  if (doom_player.slowed > 0)
    {
      doom_player.slowed--;
      if (doom_player.slowed <= 0)
        {
          displaym ("You feel yourself speeding up again");
        }
    }
  if (doom_player.clumsy > 0)
    {
      doom_player.clumsy--;
      if (doom_player.clumsy <= 0)
        {
          displaym ("You no longer feel clumsy");
        }
    }
  if (doom_player.enhanced_vision > 0)
    {
      doom_player.enhanced_vision--;
      if (doom_player.enhanced_vision <= 0 && doom_player.blind == 0)
        {
          displaym ("Your vision returns to normal");
        }
    }
  if (doom_player.enhanced_hearing > 0)
    {
      doom_player.enhanced_hearing--;
      if (doom_player.enhanced_hearing <= 0)
        {
          displaym ("Your hearing returns to normal");
        }
    }
  if (doom_player.beacon > 0)
    {
      doom_player.beacon--;
      if (doom_player.beacon <= 0)
        {
          displaym ("You no longer feel like the center of attention");
        }
    }
  if (doom_player.webbed > 0)
    {
      doom_player.webbed--;
      if (doom_player.webbed <= 0)
        {
          displaym ("You no longer feel constrained as the spider webbing "
                    "flakes away ...");
        }
    }
  if (doom_player.levitating > 0)
    {
      doom_player.levitating--;
      if (doom_player.levitating == 0)
        {
          displaym ("You gently float back to the floor");
          special_floor ();
        }
    }
  if (doom_player.poisoned > 0)
    {
      doom_player.poisoned--;
      if (doom_player.poisoned <= 0)
        {
          displaym ("You no longer feel poisoned");
        }
      else
        {
          do_damage_cause (1, CAUSE_POISON, NULL);
        }
    }
  if (doom_player.irradiated > 0)
    {
      doom_player.irradiated--;
      if (doom_player.irradiated <= 0)
        {
          displaym ("Your skin no longer feels flushed with warmth");
        }
      else
        {
          do_damage_cause (1, CAUSE_RADIATION, NULL);
        }
    }

  /* Drain energy on active gear */
  expend_energy ();

  /* Ambient event timer */
  doom_player.ambient_counter--;
  if (doom_player.ambient_counter <= 0)
    {
      doom_player.ambient_counter = 5000;
      switch (rund (6))
        {
        case 0:
          displaym ("The ground suddenly trembles beneath your feet ...");
          break;
        case 1:
          displaym ("You have a nasty feeling about this place ...");
          break;
        case 2:
          displaym ("You briefly hear the hum of powerful machinery in the "
                    "distance ...");
          break;
        case 3:
          displaym ("Sounds of metal on stone can be heard below ... or "
                    "perhaps above ...");
          break;
        case 4:
          if (rund (3) != 0)
            {
              displaym ("You sense something ominous almost happened ...");
            }
          break;
        default:
          break;
        }
    }
}

void
go_up (void)
{
  int old_reg = doom_player.region;
  int new_reg;
  RegionState *rs;
  int dx;
  int dy;

  if (old_reg <= 1)
    {
      check_win ();
      return;
    }
  save_current_region ();
  new_reg = old_reg - 1;
  load_region (new_reg);
  rs = &doom_regions[new_reg - 1];
  dx = rs->down_x;
  dy = rs->down_y;

  if (doom_maze[dy][dx].bem_idx >= 0
      && doom_bems[doom_maze[dy][dx].bem_idx].alive)
    {
      displaym ("Something is blocking the stairway up above ...");
      load_region (old_reg);
      return;
    }
  if (doom_maze[dy][dx].terrain != GLYPH_STAIRS_DOWN)
    {
      displaym ("The stairway collapses beneath you!");
      load_region (old_reg);
      doom_maze[doom_player.y][doom_player.x].terrain = GLYPH_FLOOR;
      do_damage_cause (rnd (old_reg + 3), CAUSE_FALL, NULL);
      return;
    }
  if (!rs->visited)
    {
      rs->visited = 1;
      do_bonus (500);
    }
  doom_player.x = dx;
  doom_player.y = dy;
  if (doom_opts.highlight_location)
    {
      doom_player.highlight_turns = 1;
    }
  display_stats ();
  display_maze ();
  update_position (dx, dy);
}

void
go_down (void)
{
  int old_reg = doom_player.region;
  int new_reg;
  RegionState *rs;
  int ux;
  int uy;

  if (old_reg >= DOOM_REGION_PLANS)
    {
      displaym ("You cannot go any deeper.");
      return;
    }
  save_current_region ();
  new_reg = old_reg + 1;
  load_region (new_reg);
  rs = &doom_regions[new_reg - 1];
  ux = rs->up_x;
  uy = rs->up_y;

  if (doom_maze[uy][ux].bem_idx >= 0
      && doom_bems[doom_maze[uy][ux].bem_idx].alive)
    {
      displaym ("Something is blocking the stairway down below ...");
      load_region (old_reg);
      return;
    }
  if (doom_maze[uy][ux].terrain != GLYPH_STAIRS_UP)
    {
      displaym ("The stairway collapses beneath you!");
      load_region (old_reg);
      doom_maze[doom_player.y][doom_player.x].terrain = GLYPH_FLOOR;
      do_damage_cause (rnd (old_reg + 3), CAUSE_FALL, NULL);
      return;
    }
  if (!rs->visited)
    {
      rs->visited = 1;
      do_bonus (500);
    }
  doom_player.x = ux;
  doom_player.y = uy;
  if (doom_opts.highlight_location)
    {
      doom_player.highlight_turns = 1;
    }
  display_stats ();
  display_maze ();
  update_position (ux, uy);
}

void
fall_down (int levels)
{
  int target_reg = doom_player.region + levels;
  int dmg;

  if (target_reg > DOOM_REGION_PLANS)
    {
      target_reg = DOOM_REGION_PLANS;
    }
  displaym ("You fall down the pit!");
  save_current_region ();
  load_region (target_reg);
  doom_player.x = doom_regions[target_reg - 1].up_x;
  doom_player.y = doom_regions[target_reg - 1].up_y;
  dmg = rnd (levels * 6) + levels;
  do_damage_cause (dmg, CAUSE_FALL, NULL);
  if (doom_player.alive)
    {
      display_stats ();
      display_maze ();
      update_position (doom_player.x, doom_player.y);
    }
}

void
check_fall (void)
{
  int r;
  int eff_dex;
  int fell = 0;

  if (!doom_player.alive || doom_player.levitating != 0)
    {
      return;
    }
  if (doom_maze[doom_player.y][doom_player.x].terrain != GLYPH_PIT)
    {
      return;
    }
  r = rnd (20);
  eff_dex = doom_player.dizzy ? (doom_player.dex >> 1) : doom_player.dex;
  if (r > eff_dex)
    {
      fell = 1;
    }
  else if (doom_player.wt > ((doom_player.str * 30) >> 2)
           && r > ((doom_player.dex * 2) / 3))
    {
      fell = 1;
    }
  else if (doom_player.blind && r > (doom_player.dex / 3))
    {
      fell = 1;
    }
  else if (doom_player.confused && r > (doom_player.dex >> 1))
    {
      fell = 1;
    }
  else if (r == 20)
    {
      fell = 1;
    }
  if (fell)
    {
      fall_down (1);
    }
}

void
re_equipment (void)
{
  doom_player.hp = doom_player.max_hp;
  doom_player.str = doom_player.max_str;
  doom_player.dex = doom_player.max_dex;
  doom_player.con = doom_player.max_con;
  doom_player.intel = doom_player.max_int;
  doom_player.wis = doom_player.max_wis;
  doom_player.chr = doom_player.max_chr;
  doom_player.blind = 0;
  doom_player.dizzy = 0;
  doom_player.confused = 0;
  doom_player.asleep = 0;
  doom_player.paralyzed = 0;
  doom_player.hasted = 0;
  doom_player.slowed = 0;
  doom_player.clumsy = 0;
  doom_player.enhanced_vision = 0;
  doom_player.enhanced_hearing = 0;
  doom_player.beacon = 0;
  doom_player.levitating = 0;
  doom_player.poisoned = 0;
  doom_player.irradiated = 0;
  doom_player.webbed = 0;
  doom_player.turns += rnd (500);
}

static int
player_has_item_type (int item_type)
{
  int i;
  for (i = 0; i < doom_player.inv_count; i++)
    {
      if (doom_things[doom_player.inv[i]].def_idx == item_type)
        {
          return i;
        }
    }
  return -1;
}

void
check_win (void)
{
  int lamb_idx;
  int i;

  displaym ("As you exit the underground MegaTech facility a QuickLift "
            "suddenly appears");

  if (doom_mission == 1)
    {
      lamb_idx = player_has_item_type (0x34);
      if (lamb_idx < 0)
        {
          displaym ("... and zaps you safely back to Rebel headquarters.  Upon "
                    "arrival you are");
          displaym ("... escorted to General Claibourne's office, who shows "
                    "marked displeasure");
          displaym ("... at your failure to recover the L.A.M.B.  After a "
                    "cold, terse debriefing");
          displaym ("... he confines you to quarters and assigns the task to a "
                    "more capable agent.");
          strcpy (doom_player.cause_of_death, "wimped out");
          doom_player.alive = 0;
          scoreboard ();
          return;
        }
      /* Remove L.A.M.B. from inventory */
      doom_things[doom_player.inv[lamb_idx]].used = 0;
      doom_things[doom_player.inv[lamb_idx]].in_inv = 0;
      for (i = lamb_idx; i < doom_player.inv_count - 1; i++)
        {
          doom_player.inv[i] = doom_player.inv[i + 1];
        }
      doom_player.inv_count--;
    }
  else if (doom_mission == 2)
    {
      if (doom_queen_alive)
        {
          displaym ("... and zaps you safely back to Rebel headquarters.  Upon "
                    "arrival you are");
          displaym ("... escorted to General Claibourne's office, who shows "
                    "marked displeasure");
          displaym ("... at your failure to destroy the Queen Zytt.  After a "
                    "cold, terse debriefing");
          displaym ("... he confines you to quarters and assigns the task to a "
                    "more capable agent.");
          strcpy (doom_player.cause_of_death, "wimped out");
          doom_player.alive = 0;
          scoreboard ();
          return;
        }
    }

  displaym ("... and zaps you safely back to Rebel headquarters.  "
            "Congratulations and");
  displaym ("... assorted medals are heaped upon you as General Claibourne "
            "leads you off");

  if (!doom_queen_alive || doom_mission > 1)
    {
      displaym ("... to a grand celebration held in your honor that lasts for "
                "many days.");
      displaym ("... For now there is hope, hope that the tide of battle has "
                "finally turned");
      displaym ("... in favor of the Terran Freedom Forces.  But rumors of yet "
                "another mission");
      displaym ("... begin to filter through the grapevine during the passing "
                "weeks, a mission");
      displaym ("... perhaps even more dangerous than the last!");
      displaym ("To be continued ...");
      do_bonus (100000);
      do_eps (5000000L);
      strcpy (doom_player.cause_of_death, "completed Mission #2");
      doom_mission = 3;
      doom_player.won = 1;
      doom_player.alive = 0;
      scoreboard ();
      save_game ();
      return;
    }

  /* Mission 1 complete -> advance to Mission 2 */
  displaym ("... to a briefing room.  For it seems that one last mission lies "
            "before you,");
  displaym ("... a mission that is equally vital to the Cause, and one which "
            "must also");
  displaym ("... be completed before the Alien Menace can at last be defeated "
            "for all time.");
  doom_mission = 2;
  do_bonus (50000);
  do_eps (3000000L);
  re_equipment ();
  build_second_mission ();
  strcpy (doom_player.cause_of_death, "completed Mission #1");
  scoreboard ();
  doom_player.cause_of_death[0] = '\0';
}

void
do_capture (const char *captor_name)
{
  char buf[96];

  if (captor_name != NULL)
    {
      sprintf (buf, "You blackout as the %s nails you ...", captor_name);
      displaym (buf);
    }
  else
    {
      displaym ("You lose consciousness as your injuries overwhelm you ...");
    }

  if (!doom_captured_before)
    {
      doom_captured_before = 1;
      save_current_region ();
      load_region (27);
      build_prison_exit ();
      doom_player.x = doom_regions[26].up_x;
      doom_player.y = doom_regions[26].up_y;
      display_stats ();
      display_maze ();
      update_position (doom_player.x, doom_player.y);
      return;
    }

  displaym ("... and are dragged away for a particularly gruesome "
            "interrogation session");
  displaym ("... that lasts for several days.  In the end, you finally succumb "
            "to the");
  displaym ("... ghastly pain and horror of it all - and babble everything "
            "that you know.");
  displaym ("... Using this information the Zytts launch a brilliant "
            "counter-offensive");
  displaym ("... that deals a crippling blow to the ill-equipped Terran "
            "Freedom Forces.");
  displaym ("And the rebels begin to wonder ... is there indeed no hope for "
            "mankind?");
  displaym ("Needless to say ...");
  do_bonus (-1000000);
  do_damage_cause (doom_player.hp, CAUSE_TORTURE, NULL);
}

void
security_alert (void)
{
  doom_alert_active = 1;
  displaym ("SECURITY ALERT!  Alarms begin blaring throughout the region!");
}

/* MAIN::general_health */
void
general_health (void)
{
  char buf[96];
  int any = 0;

  create_help_window ();
  begin_batch_display ();
  display_help_text ("=== General Health & Status ===");
  sprintf (buf, "Name: %s  |  Level: %d  |  HP: %d/%d", doom_player.name,
           doom_player.lev, doom_player.hp, doom_player.max_hp);
  display_help_text (buf);
  sprintf (buf, "Carry Weight: %d / %d (STR %d)", doom_player.wt,
           doom_player.str * 10, doom_player.str);
  display_help_text (buf);
  sprintf (buf, "Mission #%d  |  Region %d  |  Turns: %d", doom_mission,
           doom_player.region, doom_player.turns);
  display_help_text (buf);
  display_help_text ("");
  if (doom_player.blind)
    {
      display_help_text ("  - You are blind.");
      any = 1;
    }
  if (doom_player.dizzy)
    {
      display_help_text ("  - You feel dizzy.");
      any = 1;
    }
  if (doom_player.confused)
    {
      display_help_text ("  - You feel confused.");
      any = 1;
    }
  if (doom_player.poisoned)
    {
      display_help_text ("  - You are poisoned!");
      any = 1;
    }
  if (doom_player.irradiated)
    {
      display_help_text ("  - You are irradiated!");
      any = 1;
    }
  if (doom_player.webbed)
    {
      display_help_text ("  - You are covered with spider webbing.");
      any = 1;
    }
  if (doom_player.levitating)
    {
      display_help_text ("  - You are levitating.");
      any = 1;
    }
  if (doom_player.hasted)
    {
      display_help_text ("  - You are hasted.");
      any = 1;
    }
  if (doom_player.slowed)
    {
      display_help_text ("  - You are slowed.");
      any = 1;
    }
  if (!any)
    {
      display_help_text ("  You feel in good health.");
    }
  end_batch_display ();
  choice ("(Press SPACE to resume game...)", ' ', 0x1b);
  delete_help_window ();
}

/* MAIN::toggle_option */
void
toggle_option (void)
{
  int ch;
  char buf[80];

  displaym ("Toggle: (a)uto-take (c)ursor (i)gnore (v)erbose (b)old (k)blink "
            "(r)everse (u)nexp?");
  ch = get_key ();
  switch (ch)
    {
    case 'a':
      doom_opts.auto_take = !doom_opts.auto_take;
      sprintf (buf, "auto-take: %s", doom_opts.auto_take ? "ON" : "OFF");
      displaym (buf);
      break;
    case 'c':
      doom_opts.hardware_cursor = !doom_opts.hardware_cursor;
      tty_set_cursor (doom_opts.hardware_cursor);
      sprintf (buf, "cursor: %s", doom_opts.hardware_cursor ? "ON" : "OFF");
      displaym (buf);
      break;
    case 'i':
      doom_opts.ignore_objects = !doom_opts.ignore_objects;
      sprintf (buf, "ignore-objects: %s",
               doom_opts.ignore_objects ? "ON" : "OFF");
      displaym (buf);
      break;
    case 'v':
      doom_opts.brief = !doom_opts.brief;
      sprintf (buf, "mode: %s", doom_opts.brief ? "brief" : "verbose");
      displaym (buf);
      break;
    case 'u':
      doom_opts.show_unexplored = !doom_opts.show_unexplored;
      sprintf (buf, "show-unexplored: %s",
               doom_opts.show_unexplored ? "ON" : "OFF");
      displaym (buf);
      display_maze ();
      break;
    case 'b':
      doom_opts.bold_cursor = !doom_opts.bold_cursor;
      sprintf (buf, "bold-cursor: %s", doom_opts.bold_cursor ? "ON" : "OFF");
      displaym (buf);
      display_cell (doom_player.x, doom_player.y);
      break;
    case 'k':
      doom_opts.blink_cursor = !doom_opts.blink_cursor;
      sprintf (buf, "blink-cursor: %s", doom_opts.blink_cursor ? "ON" : "OFF");
      displaym (buf);
      display_cell (doom_player.x, doom_player.y);
      break;
    case 'r':
      doom_opts.reverse_cursor = !doom_opts.reverse_cursor;
      sprintf (buf, "reverse-cursor: %s",
               doom_opts.reverse_cursor ? "ON" : "OFF");
      displaym (buf);
      display_cell (doom_player.x, doom_player.y);
      break;
    case 'm':
      doom_opts.bold_bems = !doom_opts.bold_bems;
      sprintf (buf, "bold-bems: %s", doom_opts.bold_bems ? "ON" : "OFF");
      displaym (buf);
      display_maze ();
      break;
    case 'o':
      doom_opts.bold_objects = !doom_opts.bold_objects;
      sprintf (buf, "bold-objects: %s", doom_opts.bold_objects ? "ON" : "OFF");
      displaym (buf);
      display_maze ();
      break;
    case 'h':
      doom_opts.highlight_location = !doom_opts.highlight_location;
      sprintf (buf, "highlight-location: %s",
               doom_opts.highlight_location ? "ON" : "OFF");
      displaym (buf);
      break;
    default:
      break;
    }
}

static void
show_statistics (void)
{
  char buf[160];
  long total
      = doom_player.eps + doom_player.bonus_score + doom_player.item_score;
  int visited = 0;
  int i;

  if (doom_regions != NULL)
    {
      for (i = 0; i < DOOM_REGION_PLANS; i++)
        {
          if (doom_regions[i].visited)
            {
              visited++;
            }
        }
    }
  create_help_window ();
  begin_batch_display ();
  display_help_text ("              DoomsDay 2026 - Session Statistics");
  display_help_text ("");
  sprintf (buf, "  Character : %s (Level %d)", doom_player.name,
           doom_player.lev);
  display_help_text (buf);
  sprintf (buf, "  Turns     : %d", doom_player.turns);
  display_help_text (buf);
  sprintf (buf, "  Region    : %d (Visited: %d)", doom_player.region, visited);
  display_help_text (buf);
  sprintf (buf, "  Score     : %ld (EPS: %ld, Bonus: %ld, Items: %ld)", total,
           doom_player.eps, doom_player.bonus_score, doom_player.item_score);
  display_help_text (buf);
  end_batch_display ();
  choice ("(Press SPACE to exit...)", ' ', 0x1b);
  delete_help_window ();
}

int
main (int argc, char **argv)
{
  int ch;
  int quit = 0;
  int want_rename = 0;
  int argi;
  const char *env_user;

  doom_init_seed = (unsigned int)time (NULL);
  randi ();
  init_paths ();
  readopts ();

  for (argi = 1; argi < argc; argi++)
    {
      if (strcmp (argv[argi], "intro") == 0)
        {
          doom_opts.introduction = 1;
        }
      else if (strcmp (argv[argi], "nointro") == 0)
        {
          doom_opts.introduction = 0;
        }
      else if (strcmp (argv[argi], "rename") == 0)
        {
          want_rename = 1;
        }
    }

  tty_init ();

  if (!load_game ())
    {
      char nbuf[DOOM_MAX_NAME];
      env_user = getenv ("LOGNAME");
      if (env_user == NULL)
        {
          env_user = getenv ("USERNAME");
        }
      if (doom_opts.introduction)
        {
          greetings ();
        }
      init_world ();
      for (;;)
        {
          gen_char ();
          if (env_user != NULL && env_user[0] != '\0')
            {
              strncpy (doom_player.username, env_user,
                       sizeof (doom_player.username) - 1);
            }
          if (doom_opts.default_name[0] != '\0')
            {
              strncpy (doom_player.name, doom_opts.default_name,
                       DOOM_MAX_NAME - 1);
              doom_player.name[DOOM_MAX_NAME - 1] = '\0';
            }
          else if (env_user != NULL && env_user[0] != '\0')
            {
              strncpy (doom_player.name, env_user, DOOM_MAX_NAME - 1);
              doom_player.name[DOOM_MAX_NAME - 1] = '\0';
            }
          display_stats ();
          display_maze ();
          if (prompt_yes_no ("Accept this character (y/n)? "))
            {
              break;
            }
        }
      if (prompt_yes_no ("Change your character's name (y/n)? "))
        {
          nbuf[0] = '\0';
          prompt_string ("... new name (max 29 chars, only 12 displayed): ",
                         nbuf, DOOM_MAX_NAME - 1);
          if (nbuf[0] != '\0')
            {
              strncpy (doom_player.name, nbuf, DOOM_MAX_NAME - 1);
              doom_player.name[DOOM_MAX_NAME - 1] = '\0';
            }
        }
      load_region (1);
      doom_regions[0].visited = 1;
    }
  else if (want_rename)
    {
      char nbuf[DOOM_MAX_NAME];
      nbuf[0] = '\0';
      prompt_string ("... new name (max 29 chars, only 12 displayed): ", nbuf,
                     DOOM_MAX_NAME - 1);
      if (nbuf[0] != '\0')
        {
          strncpy (doom_player.name, nbuf, DOOM_MAX_NAME - 1);
          doom_player.name[DOOM_MAX_NAME - 1] = '\0';
        }
    }

  display_stats ();
  display_maze ();
  update_position (doom_player.x, doom_player.y);

  while (!quit && doom_player.alive)
    {
      tty_sync_cursor (DOOM_SIDEBAR_COLS + doom_player.x, doom_player.y);
      ch = get_key ();
      switch (ch)
        {
        case 0x12: /* Ctrl+R */
        case 0x17: /* Ctrl+W */
          tty_refresh ();
          break;
        case 'h':
        case '4':
        case DOOM_KEY_LEFT:
          player_move (-1, 0);
          break;
        case 'l':
        case '6':
        case DOOM_KEY_RIGHT:
          player_move (1, 0);
          break;
        case 'k':
        case '8':
        case DOOM_KEY_UP:
          player_move (0, -1);
          break;
        case 'j':
        case '2':
        case DOOM_KEY_DOWN:
          player_move (0, 1);
          break;
        case 'y':
        case '7':
        case DOOM_KEY_NW:
          player_move (-1, -1);
          break;
        case 'u':
        case '9':
        case DOOM_KEY_NE:
          player_move (1, -1);
          break;
        case 'b':
        case '1':
        case DOOM_KEY_SW:
          player_move (-1, 1);
          break;
        case 'n':
        case '3':
        case DOOM_KEY_SE:
          player_move (1, 1);
          break;
        case 'H':
          player_run (-1, 0);
          break;
        case 'L':
          player_run (1, 0);
          break;
        case 'K':
          player_run (0, -1);
          break;
        case 'J':
          player_run (0, 1);
          break;
        case 'Y':
          player_run (-1, -1);
          break;
        case 'B':
          player_run (-1, 1);
          break;
        case 'N':
          player_run (1, 1);
          break;
        case ' ':
        case '5':
        case DOOM_KEY_STAY:
          elapse_time ();
          bems_act ();
          break;
        case 'a':
          action_attack ();
          break;
        case 'A':
          action_activate ();
          break;
        case 'c':
          action_close_door ();
          break;
        case 'C':
        case 'r':
          action_reload ();
          break;
        case 'd':
          action_drop ();
          break;
        case 'D':
          action_deactivate ();
          break;
        case 'e':
        case 'q':
          action_eat_item ();
          break;
        case 'E':
          action_examine_item ();
          break;
        case 'f':
          action_fire ();
          break;
        case 'F':
          action_fix_item ();
          break;
        case 'g':
          action_pickup ();
          break;
        case 'G':
          action_examine_container ();
          break;
        case 'i':
          action_inspect ();
          break;
        case 'I':
        case '*':
          action_inventory ();
          break;
        case 'm':
          display_message_log ();
          break;
        case 'o':
          action_open_door ();
          break;
        case 'O':
          write_snapshot ();
          break;
        case 'p':
          action_pause_until_healed ();
          break;
        case 'R':
          action_remove ();
          break;
        case 's':
          action_search ();
          break;
        case 'S':
          doom_opts.auto_search = !doom_opts.auto_search;
          display_stats ();
          break;
        case 't':
        case 'T':
          action_throw ();
          break;
        case 'v':
          version_info ();
          break;
        case 'w':
          action_wield ();
          break;
        case 'W':
          action_wear ();
          break;
        case 'x':
          action_exchange_weapons ();
          break;
        case 'X':
          if (save_game ())
            {
              displaym ("Checkpoint saved.");
            }
          break;
        case 'z':
          toggle_option ();
          break;
        case '/':
          general_health ();
          break;
        case ';':
          action_look ();
          break;
        case 'U':
          action_use_place ();
          break;
        case '<':
          action_stairs_up ();
          break;
        case '>':
          action_stairs_down ();
          break;
        case '?':
          help ();
          break;
        case '\t':
          {
            int sub;
            sub = get_key ();
            switch (sub)
              {
              case 'c':
                action_close_item ();
                break;
              case 'C':
                action_recharge_object ();
                break;
              case 'd':
                action_disable_trap ();
                break;
              case 'e':
                action_empty_item ();
                break;
              case 'j':
                action_jump ();
                break;
              case 'l':
                action_look ();
                break;
              case 'n':
                action_bestow_name ();
                break;
              case 'p':
                action_put_in_container ();
                break;
              case 's':
                action_shove ();
                break;
              case 'b':
                action_break_container ();
                break;
              case 't':
                action_show_time ();
                break;
              case '?':
                show_keymap ();
                break;
              default:
                blurb ("(cancelled TAB prefix)");
                break;
              }
          }
          break;
        case 'Q':
          save_game ();
          quit = 1;
          break;
        default:
          break;
        }
    }

  if (!doom_player.alive)
    {
      scoreboard ();
      if (doom_opts.statistics)
        {
          show_statistics ();
        }
      else
        {
          choice ("(Press SPACE to exit...)", ' ', 0x1b);
        }
    }
  else if (doom_opts.statistics)
    {
      show_statistics ();
    }
  tty_end ();
  return 0;
}
