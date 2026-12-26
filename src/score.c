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
 * Scoreboard persistence and sorting (DOOM.SCB).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "doom.h"

#define MAX_SCB_ENTRIES 64

typedef struct ScbEntry
{
  long score;
  char line1[192];
  char line2[192];
} ScbEntry;

void
scoreboard (void)
{
  time_t now;
  struct tm *tm_ptr;
  static const char *const wdays[7]
      = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
  static const char *const months[12]
      = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
          "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
  char tbuf[64];
  long total_score;
  ScbEntry entries[MAX_SCB_ENTRIES];
  int count = 0;
  int i;
  int j;
  FILE *fp;

  if (!doom_opts.scoreboard)
    {
      return;
    }

  time (&now);
  tm_ptr = localtime (&now);
  if (tm_ptr != NULL)
    {
      int yr = tm_ptr->tm_year % 100;
      if (doom_player.chkpts == 0)
        {
          sprintf (tbuf, "%s %d-%s-%d %02d:%02d:%02d", wdays[tm_ptr->tm_wday],
                   tm_ptr->tm_mday, months[tm_ptr->tm_mon], yr, tm_ptr->tm_hour,
                   tm_ptr->tm_min, tm_ptr->tm_sec);
        }
      else if (doom_player.chkpts == 1)
        {
          sprintf (tbuf, "[%d chkpt] %s %d-%s-%d %02d:%02d:%02d",
                   doom_player.chkpts, wdays[tm_ptr->tm_wday], tm_ptr->tm_mday,
                   months[tm_ptr->tm_mon], yr, tm_ptr->tm_hour, tm_ptr->tm_min,
                   tm_ptr->tm_sec);
        }
      else
        {
          sprintf (tbuf, "[%d chkpts] %s %d-%s-%d %02d:%02d:%02d",
                   doom_player.chkpts, wdays[tm_ptr->tm_wday], tm_ptr->tm_mday,
                   months[tm_ptr->tm_mon], yr, tm_ptr->tm_hour, tm_ptr->tm_min,
                   tm_ptr->tm_sec);
        }
    }
  else
    {
      strcpy (tbuf, "Unknown");
    }

  total_score
      = doom_player.eps + doom_player.bonus_score + doom_player.item_score;

  /* Read existing entries if present */
  fp = fopen (doom_scb_file, "r");
  if (fp != NULL)
    {
      char buf[160];
      if (fgets (buf, (int)sizeof (buf), fp) != NULL)
        {
          /* skip header line if present */
          if (strncmp (buf, "SCORE", 5) != 0)
            {
              rewind (fp);
            }
        }
      while (count < MAX_SCB_ENTRIES - 1
             && fgets (entries[count].line1, (int)sizeof (entries[count].line1),
                       fp)
                    != NULL)
        {
          size_t len = strlen (entries[count].line1);
          while (len > 0
                 && (entries[count].line1[len - 1] == '\n'
                     || entries[count].line1[len - 1] == '\r'))
            {
              entries[count].line1[--len] = '\0';
            }
          if (len == 0)
            {
              continue;
            }
          entries[count].score = atol (entries[count].line1);
          if (fgets (entries[count].line2, (int)sizeof (entries[count].line2),
                     fp)
              != NULL)
            {
              len = strlen (entries[count].line2);
              while (len > 0
                     && (entries[count].line2[len - 1] == '\n'
                         || entries[count].line2[len - 1] == '\r'))
                {
                  entries[count].line2[--len] = '\0';
                }
            }
          else
            {
              entries[count].line2[0] = '\0';
            }
          count++;
        }
      fclose (fp);
    }

  /* Append new entry */
  entries[count].score = total_score;
  sprintf (entries[count].line1, "%-12ld %-4d %s, %s, %s", total_score,
           doom_player.lev, doom_player.name, doom_player.username, tbuf);
  sprintf (entries[count].line2, "                  %s",
           doom_player.cause_of_death[0] ? doom_player.cause_of_death : "quit");
  count++;

  /* Sort descending by score */
  for (i = 0; i < count - 1; i++)
    {
      for (j = i + 1; j < count; j++)
        {
          if (entries[j].score > entries[i].score)
            {
              ScbEntry tmp = entries[i];
              entries[i] = entries[j];
              entries[j] = tmp;
            }
        }
    }

  fp = fopen (doom_scb_file, "w");
  if (fp != NULL)
    {
      fprintf (fp, "SCORE      LEVEL  NAME, DESCRIPTION\n");
      for (i = 0; i < count; i++)
        {
          fprintf (fp, "%s\n", entries[i].line1);
          if (entries[i].line2[0] != '\0')
            {
              fprintf (fp, "%s\n", entries[i].line2);
            }
        }
      fclose (fp);
    }
}
