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
 * Greeting screens, help file viewer, and command keymap.
 */

#include <stdio.h>
#include <string.h>
#include "doom.h"

void
greetings (void)
{
  int idx;
  int page;

  create_help_window ();
  idx = 0;
  for (page = 1; page <= 3; page++)
    {
      begin_batch_display ();
      while (doom_greetings[idx][0] != '\f')
        {
          display_help_text (doom_greetings[idx]);
          idx++;
        }
      end_batch_display ();
      idx++;
      if (page < 3)
        {
          choice ("(Press SPACE for more)", ' ', 0x1b);
          reset_help_window ();
        }
      else
        {
          choice ("(Press SPACE to start the game...)", ' ', 0x1b);
        }
    }
  delete_help_window ();
}

void
second_greeting (void)
{
  int idx;

  create_help_window ();
  idx = 0;
  begin_batch_display ();
  while (doom_second_greeting[idx][0] != '\f')
    {
      display_help_text (doom_second_greeting[idx]);
      idx++;
    }
  end_batch_display ();
  choice ("(Press SPACE to start the game...)", ' ', 0x1b);
  delete_help_window ();
}

void
help (void)
{
  FILE *fp;
  char line[DOOM_SCREEN_COLS + 1];
  int len = 0;
  int rows = 0;
  int ch;
  int key;

  fp = fopen (doom_help_file, "r");
  if (fp == NULL)
    {
      oops ("(Problem opening the help file; be sure DOOMHELP points at the "
            "file location)");
      return;
    }

  create_help_window ();
  begin_batch_display ();
  while ((ch = fgetc (fp)) != EOF)
    {
      if (ch == '\r')
        {
          continue;
        }
      if (ch == '\f')
        {
          if (len > 0)
            {
              line[len] = '\0';
              display_help_text (line);
              len = 0;
            }
          end_batch_display ();
          key = choice ("(Press SPACE for more, CANCEL to resume game...)", ' ',
                        0x1b);
          if (key == 0x1b)
            {
              break;
            }
          reset_help_window ();
          begin_batch_display ();
          rows = 0;
          ch = fgetc (fp);
          if (ch != '\n' && ch != '\r' && ch != EOF)
            {
              ungetc (ch, fp);
            }
          continue;
        }
      if (ch == '\n')
        {
          line[len] = '\0';
          display_help_text (line);
          len = 0;
          rows++;
          if (rows >= DOOM_SCREEN_ROWS - 1)
            {
              end_batch_display ();
              key = choice ("(Press SPACE for more, CANCEL to resume game...)",
                            ' ', 0x1b);
              if (key == 0x1b)
                {
                  break;
                }
              reset_help_window ();
              begin_batch_display ();
              rows = 0;
            }
          continue;
        }
      line[len++] = (char)ch;
      if (len >= DOOM_SCREEN_COLS - 1)
        {
          int cut = len;
          int j;
          while (cut > 40 && line[cut - 1] != ' ')
            {
              cut--;
            }
          if (cut <= 40)
            {
              cut = len;
            }
          {
            char saved = line[cut];
            line[cut] = '\0';
            display_help_text (line);
            line[cut] = saved;
          }
          j = 0;
          while (cut < len && line[cut] == ' ')
            {
              cut++;
            }
          while (cut < len)
            {
              line[j++] = line[cut++];
            }
          len = j;
          rows++;
          if (rows >= DOOM_SCREEN_ROWS - 1)
            {
              end_batch_display ();
              key = choice ("(Press SPACE for more, CANCEL to resume game...)",
                            ' ', 0x1b);
              if (key == 0x1b)
                {
                  break;
                }
              reset_help_window ();
              begin_batch_display ();
              rows = 0;
            }
        }
    }

  if (ch == EOF && len > 0)
    {
      line[len] = '\0';
      display_help_text (line);
    }
  end_batch_display ();
  if (ch == EOF)
    {
      choice ("(Press SPACE to resume game...)", ' ', 0x1b);
    }
  if (fclose (fp) != 0)
    {
      oops ("(Problem closing the help file)");
    }
  delete_help_window ();
}

void
show_keymap (void)
{
  create_help_window ();
  begin_batch_display ();
  display_help_text ("              DoomsDay 2000 - Command Keymap");
  display_help_text ("");
  display_help_text ("  h j k l y u b n   Move (uppercase to run)");
  display_help_text ("  Arrows / Numpad   Move (1-9, Home/PgUp/End/PgDn)");
  display_help_text ("  SPACE / 5         Stay / wait one turn");
  display_help_text ("  <  /  >           Climb stairs up / down");
  display_help_text ("  a  /  f  /  t T   Attack / fire / throw or toss item");
  display_help_text ("  g  /  G  /  d     Pick up / get from box / drop item");
  display_help_text ("  I  /  *  /  E     Inventory / examine item");
  display_help_text ("  w  /  W  /  R     Wield weapon / wear armor / remove");
  display_help_text (
      "  x  /  r  /  C     Exchange weapons / reload / recharge");
  display_help_text ("  e  /  q  /  A  D  Eat / quaff / activate / deactivate");
  display_help_text ("  o  /  c  /  F     Open / close / fix adjacent item");
  display_help_text (
      "  s  /  S  /  i  ;  Search / auto-search / inspect / look");
  display_help_text (
      "  p  /  /  /  m     Pause until healed / health / msg log");
  display_help_text ("  U  /  z  /  O  X  Use facility / options / log / save");
  display_help_text ("  ?  /  v  /  Q     Help file / version / save & quit");
  display_help_text ("  TAB + c/C/d/e/j/l/n/p/s/b/t/?  Multi-stroke cmds");
  end_batch_display ();
  choice ("(Press SPACE to resume game...)", ' ', 0x1b);
  delete_help_window ();
}
