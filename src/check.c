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
 * Save and restore game state (DOOM.DAT).
 */

#include <stdio.h>
#include <string.h>
#include "doom.h"

#define DOOM_SAVE_MAGIC "DOOM10C2"

int
save_game (void)
{
  FILE *fp;
  const char magic[9] = DOOM_SAVE_MAGIC;

  save_current_region ();
  doom_player.chkpts++;
  fp = fopen (doom_dat_file, "wb");
  if (fp == NULL)
    {
      oops ("(Problem opening save file)");
      return 0;
    }
  fwrite (magic, 1, 8, fp);
  fwrite (&doom_mission, sizeof (doom_mission), 1, fp);
  fwrite (&doom_queen_alive, sizeof (doom_queen_alive), 1, fp);
  fwrite (&doom_captured_before, sizeof (doom_captured_before), 1, fp);
  fwrite (&doom_alert_active, sizeof (doom_alert_active), 1, fp);
  fwrite (doom_pill_effect_map, 1, sizeof (doom_pill_effect_map), fp);
  fwrite (doom_pill_known, 1, sizeof (doom_pill_known), fp);
  fwrite (doom_item_known, 1, sizeof (doom_item_known), fp);
  fwrite (&doom_player, sizeof (doom_player), 1, fp);
  fwrite (doom_maze, sizeof (doom_maze), 1, fp);
  fwrite (doom_bems, sizeof (doom_bems), 1, fp);
  fwrite (doom_things, sizeof (doom_things), 1, fp);
  if (doom_regions != NULL)
    {
      int has_regions = 1;
      fwrite (&has_regions, sizeof (has_regions), 1, fp);
      fwrite (doom_regions, sizeof (RegionState), DOOM_REGION_PLANS, fp);
    }
  else
    {
      int has_regions = 0;
      fwrite (&has_regions, sizeof (has_regions), 1, fp);
    }
  fclose (fp);
  return 1;
}

int
load_game (void)
{
  FILE *fp;
  char magic[8];
  int has_regions = 0;

  fp = fopen (doom_dat_file, "rb");
  if (fp == NULL)
    {
      return 0;
    }
  if (fread (magic, 1, sizeof (magic), fp) != sizeof (magic)
      || memcmp (magic, DOOM_SAVE_MAGIC, 8) != 0)
    {
      fclose (fp);
      return 0;
    }
  if (fread (&doom_mission, sizeof (doom_mission), 1, fp) != 1
      || fread (&doom_queen_alive, sizeof (doom_queen_alive), 1, fp) != 1
      || fread (&doom_captured_before, sizeof (doom_captured_before), 1, fp)
             != 1
      || fread (&doom_alert_active, sizeof (doom_alert_active), 1, fp) != 1
      || fread (doom_pill_effect_map, 1, sizeof (doom_pill_effect_map), fp)
             != sizeof (doom_pill_effect_map)
      || fread (doom_pill_known, 1, sizeof (doom_pill_known), fp)
             != sizeof (doom_pill_known)
      || fread (doom_item_known, 1, sizeof (doom_item_known), fp)
             != sizeof (doom_item_known)
      || fread (&doom_player, sizeof (doom_player), 1, fp) != 1
      || fread (doom_maze, sizeof (doom_maze), 1, fp) != 1
      || fread (doom_bems, sizeof (doom_bems), 1, fp) != 1
      || fread (doom_things, sizeof (doom_things), 1, fp) != 1
      || fread (&has_regions, sizeof (has_regions), 1, fp) != 1)
    {
      fclose (fp);
      return 0;
    }
  init_world ();
  if (has_regions && doom_regions != NULL)
    {
      if (fread (doom_regions, sizeof (RegionState), DOOM_REGION_PLANS, fp)
          != DOOM_REGION_PLANS)
        {
          fclose (fp);
          return 0;
        }
    }
  fclose (fp);
  return 1;
}
