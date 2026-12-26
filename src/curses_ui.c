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
 * Curses terminal interface, message window, and snapshot logging.
 */

#include <stdio.h>
#include <string.h>
#include <curses.h>
#include "doom.h"

#define DOOM_MSG_HISTORY 20

static int curses_active = 0;
static int colors_active = 0;
static chtype cur_attr = A_NORMAL;
static int batch_depth = 0;
static int help_row = 0;
static char msg_lines[DOOM_MSG_ROWS][DOOM_SCREEN_COLS + 1];
static char msg_history[DOOM_MSG_HISTORY][DOOM_SCREEN_COLS + 1];
static int msg_history_count = 0;
static char screen_buf[DOOM_SCREEN_ROWS][DOOM_SCREEN_COLS + 1];
static int cur_col = 0;
static int cur_row = 0;

static void
clear_screen_buf (void)
{
  int r;
  for (r = 0; r < DOOM_SCREEN_ROWS; r++)
    {
      memset (screen_buf[r], ' ', DOOM_SCREEN_COLS);
      screen_buf[r][DOOM_SCREEN_COLS] = '\0';
    }
}

void
tty_init (void)
{
  int i;
  initscr ();
  curses_active = 1;
  cur_attr = A_NORMAL;
  colors_active = 0;
  if (has_colors ())
    {
      start_color ();
      init_pair (1, COLOR_BLACK, COLOR_WHITE);
      colors_active = 1;
    }
  cbreak ();
  noecho ();
  keypad (stdscr, TRUE);
  curs_set (0);
  clear ();
  clear_screen_buf ();
  for (i = 0; i < DOOM_MSG_ROWS; i++)
    {
      msg_lines[i][0] = '\0';
    }
  refresh ();
}

void
tty_end (void)
{
  if (curses_active)
    {
      endwin ();
      curses_active = 0;
    }
}

void
tty_cursor (int col, int row)
{
  cur_col = col;
  cur_row = row;
  if (curses_active)
    {
      move (row, col);
    }
}

void
tty_set_cursor (int visible)
{
  if (curses_active)
    {
      curs_set (visible ? 1 : 0);
      refresh ();
    }
}

void
tty_sync_cursor (int col, int row)
{
  if (curses_active && doom_opts.hardware_cursor)
    {
      move (row, col);
      refresh ();
    }
}

void
tty_refresh (void)
{
  if (curses_active)
    {
      clearok (stdscr, TRUE);
      refresh ();
    }
}

void
ring_bell (void)
{
  if (curses_active && !doom_opts.no_bell)
    {
      beep ();
    }
}

void
tty_set_bold (void)
{
  cur_attr |= A_BOLD;
}

void
tty_set_reverse (void)
{
  cur_attr |= A_REVERSE;
}

void
tty_set_blink (void)
{
  cur_attr |= A_BLINK;
}

void
tty_reset_rendition (void)
{
  cur_attr = A_NORMAL;
}

void
displaywc (int ch)
{
  if (cur_row >= 0 && cur_row < DOOM_SCREEN_ROWS && cur_col >= 0
      && cur_col < DOOM_SCREEN_COLS)
    {
      screen_buf[cur_row][cur_col] = (char)ch;
      if (curses_active)
        {
          chtype out = (chtype)(ch & 0xff);
          if (colors_active && (cur_attr & A_REVERSE) != 0)
            {
              int pair_attr = COLOR_PAIR (1);
              out |= (cur_attr & A_BLINK) | (chtype)pair_attr;
            }
          else
            {
              out |= cur_attr;
            }
          attrset (A_NORMAL);
          mvaddch (cur_row, cur_col, out);
        }
      cur_col++;
    }
  if (curses_active && batch_depth == 0)
    {
      refresh ();
    }
}

void
draw_sidebar_line (int row, const char *text)
{
  char buf[DOOM_SIDEBAR_COLS + 1];
  int len;
  int i;

  if (row < 0 || row >= DOOM_MAP_ROWS)
    {
      return;
    }
  memset (buf, ' ', DOOM_SIDEBAR_COLS);
  buf[DOOM_SIDEBAR_COLS] = '\0';
  len = (int)strlen (text);
  if (len > DOOM_SIDEBAR_COLS - 1)
    {
      len = DOOM_SIDEBAR_COLS - 1;
    }
  for (i = 0; i < len; i++)
    {
      buf[i] = text[i];
      screen_buf[row][i] = text[i];
    }
  for (i = len; i < DOOM_SIDEBAR_COLS; i++)
    {
      screen_buf[row][i] = ' ';
    }
  if (curses_active)
    {
      mvaddstr (row, 0, buf);
      if (batch_depth == 0)
        {
          refresh ();
        }
    }
}

static void
render_messages (void)
{
  int i;
  int r;
  for (i = 0; i < DOOM_MSG_ROWS; i++)
    {
      char line[DOOM_SCREEN_COLS + 1];
      int len = (int)strlen (msg_lines[i]);
      if (len > DOOM_SCREEN_COLS)
        {
          len = DOOM_SCREEN_COLS;
        }
      memset (line, ' ', DOOM_SCREEN_COLS);
      line[DOOM_SCREEN_COLS] = '\0';
      memcpy (line, msg_lines[i], (size_t)len);
      r = DOOM_MAP_ROWS + i;
      memcpy (screen_buf[r], line, DOOM_SCREEN_COLS);
      if (curses_active)
        {
          mvaddstr (r, 0, line);
        }
    }
  if (curses_active && batch_depth == 0)
    {
      refresh ();
    }
}

void
displaym (const char *msg)
{
  int i;
  for (i = 0; i < DOOM_MSG_ROWS - 1; i++)
    {
      strcpy (msg_lines[i], msg_lines[i + 1]);
    }
  strncpy (msg_lines[DOOM_MSG_ROWS - 1], msg, DOOM_SCREEN_COLS);
  msg_lines[DOOM_MSG_ROWS - 1][DOOM_SCREEN_COLS] = '\0';

  if (msg_history_count < DOOM_MSG_HISTORY)
    {
      strncpy (msg_history[msg_history_count], msg, DOOM_SCREEN_COLS);
      msg_history[msg_history_count][DOOM_SCREEN_COLS] = '\0';
      msg_history_count++;
    }
  else
    {
      for (i = 0; i < DOOM_MSG_HISTORY - 1; i++)
        {
          strcpy (msg_history[i], msg_history[i + 1]);
        }
      strncpy (msg_history[DOOM_MSG_HISTORY - 1], msg, DOOM_SCREEN_COLS);
      msg_history[DOOM_MSG_HISTORY - 1][DOOM_SCREEN_COLS] = '\0';
    }

  render_messages ();
}

void
display_message_log (void)
{
  int i;
  int count;
  int start;
  char line[DOOM_SCREEN_COLS + 1];

  if (!doom_opts.log_messages)
    {
      blurb ("You are not logging messages!");
      return;
    }
  if (msg_history_count == 0)
    {
      blurb ("The message buffer is empty!");
      return;
    }

  create_help_window ();
  begin_batch_display ();
  display_help_text ("+------------------------- Citizen's Message Log "
                     "--------------------------+");
  count = msg_history_count;
  start = (count > 19) ? (count - 19) : 0;
  for (i = start; i < count; i++)
    {
      sprintf (line, "| %-72.72s |", msg_history[i]);
      display_help_text (line);
    }
  display_help_text (
      "+-----------------------------------------------------------------------"
      "---+");
  end_batch_display ();
  choice ("(RETURN to continue...)", '\n', '\r');
  delete_help_window ();
}

void
blurb (const char *msg)
{
  displaym (msg);
}

void
oops (const char *msg)
{
  displaym (msg);
}

void
begin_batch_display (void)
{
  batch_depth++;
}

void
end_batch_display (void)
{
  if (batch_depth > 0)
    {
      batch_depth--;
    }
  if (curses_active && batch_depth == 0)
    {
      refresh ();
    }
}

void
create_help_window (void)
{
  clear ();
  help_row = 0;
}

void
display_help_text (const char *line)
{
  if (help_row < DOOM_SCREEN_ROWS - 1)
    {
      mvaddstr (help_row, 0, line);
      help_row++;
    }
}

void
reset_help_window (void)
{
  clear ();
  help_row = 0;
}

void
delete_help_window (void)
{
  clear ();
  display_stats ();
  display_maze ();
  render_messages ();
  refresh ();
}

int
choice (const char *prompt, int key1, int key2)
{
  int ch;
  mvaddstr (DOOM_SCREEN_ROWS - 1, 0, prompt);
  clrtoeol ();
  refresh ();
  for (;;)
    {
      ch = getch ();
      if (ch == key1 || ch == key2 || ch == '\n' || ch == '\r')
        {
          return ch;
        }
    }
}

int
prompt_yes_no (const char *prompt)
{
  int ch;

  mvaddstr (DOOM_SCREEN_ROWS - 1, 0, prompt);
  clrtoeol ();
  refresh ();
  for (;;)
    {
      ch = getch ();
      if (ch == 'y' || ch == 'Y')
        {
          move (DOOM_SCREEN_ROWS - 1, 0);
          clrtoeol ();
          refresh ();
          return 1;
        }
      if (ch == 'n' || ch == 'N')
        {
          move (DOOM_SCREEN_ROWS - 1, 0);
          clrtoeol ();
          refresh ();
          return 0;
        }
    }
}

void
prompt_string (const char *prompt, char *out, int max_len)
{
  int plen = (int)strlen (prompt);
  int len = 0;
  int ch;

  mvaddstr (DOOM_SCREEN_ROWS - 1, 0, prompt);
  clrtoeol ();
  curs_set (1);
  refresh ();

  for (;;)
    {
      ch = getch ();
      if (ch == '\n' || ch == '\r')
        {
          break;
        }
      if (ch == '\b' || ch == 127 || ch == KEY_BACKSPACE)
        {
          if (len > 0)
            {
              len--;
              mvaddch (DOOM_SCREEN_ROWS - 1, plen + len, ' ');
              move (DOOM_SCREEN_ROWS - 1, plen + len);
              refresh ();
            }
          continue;
        }
      if (ch >= 32 && ch < 127 && len < max_len
          && plen + len < DOOM_SCREEN_COLS - 1)
        {
          out[len++] = (char)ch;
          mvaddch (DOOM_SCREEN_ROWS - 1, plen + len - 1, (chtype)ch);
          refresh ();
        }
    }

  out[len] = '\0';
  curs_set (doom_opts.hardware_cursor ? 1 : 0);
  move (DOOM_SCREEN_ROWS - 1, 0);
  clrtoeol ();
  refresh ();
}

int
get_key (void)
{
  int ch = getch ();

  switch (ch)
    {
    case KEY_UP:
      return DOOM_KEY_UP;
    case KEY_DOWN:
      return DOOM_KEY_DOWN;
    case KEY_LEFT:
      return DOOM_KEY_LEFT;
    case KEY_RIGHT:
      return DOOM_KEY_RIGHT;
    case KEY_HOME:
#ifdef KEY_A1
    case KEY_A1:
#endif
      return DOOM_KEY_NW;
    case KEY_PPAGE:
#ifdef KEY_A3
    case KEY_A3:
#endif
      return DOOM_KEY_NE;
    case KEY_END:
#ifdef KEY_C1
    case KEY_C1:
#endif
      return DOOM_KEY_SW;
    case KEY_NPAGE:
#ifdef KEY_C3
    case KEY_C3:
#endif
      return DOOM_KEY_SE;
#ifdef KEY_B2
    case KEY_B2:
      return DOOM_KEY_STAY;
#endif
    default:
      return ch;
    }
}

void
write_snapshot (void)
{
  FILE *fp;
  int r;

  displaym ("(writing snapshot...)");
  fp = fopen (doom_log_file, "a");
  if (fp == NULL)
    {
      return;
    }
  for (r = 0; r < DOOM_SCREEN_ROWS; r++)
    {
      fwrite (screen_buf[r], 1, DOOM_SCREEN_COLS, fp);
    }
  fputc ('\f', fp);
  fclose (fp);
}
