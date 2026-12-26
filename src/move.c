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
 * Player movement, running, searching, and trap/door discovery.
 */

#include <stdio.h>
#include "doom.h"

void
disable_run (void)
{
  doom_player.running = 0;
  doom_player.run_dx = 0;
  doom_player.run_dy = 0;
}

int
reveal_cell (int y, int x)
{
  Cell *c;

  if (x < 0 || x >= DOOM_MAP_COLS || y < 0 || y >= DOOM_MAP_ROWS)
    {
      return 0;
    }
  c = &doom_maze[y][x];
  c->visibility |= CELL_SEEN;

  if ((signed char)c->feature < 0)
    {
      if (c->terrain != GLYPH_TRAP1)
        {
          c->terrain = GLYPH_TRAP1;
          display_cell (x, y);
          doom_player.bonus_score += 50L;
        }
      return 1;
    }
  if (c->feature > 0)
    {
      if (c->terrain != GLYPH_TRAP2)
        {
          c->terrain = GLYPH_TRAP2;
          display_cell (x, y);
          doom_player.bonus_score += 50L;
        }
      return 1;
    }
  if (c->hazard > 0)
    {
      if (c->terrain != GLYPH_TRAP3)
        {
          c->terrain = (c->hazard == 11) ? GLYPH_TRAP4 : GLYPH_TRAP3;
          display_cell (x, y);
          doom_player.bonus_score += 50L;
        }
      return 1;
    }
  if ((c->flags & 0x01U) != 0U)
    {
      if (c->terrain == GLYPH_WALL)
        {
          c->terrain = GLYPH_DOOR_CLOSED;
          display_cell (x, y);
          doom_player.bonus_score += 100L;
        }
      return 1;
    }
  if ((c->flags & 0x02U) != 0U)
    {
      return 1;
    }
  return 0;
}

void
search_cell (int y, int x)
{
  int threshold = (doom_player.intel + doom_player.wis) >> 2;
  if (rnd (20) <= threshold)
    {
      reveal_cell (y, x);
    }
}

void
action_search (void)
{
  int y;
  int x;
  int y1 = doom_player.y - 1;
  int y2 = doom_player.y + 1;
  int x1 = doom_player.x - 1;
  int x2 = doom_player.x + 1;

  if (doom_player.blind != 0)
    {
      return;
    }
  if (y1 < 0)
    {
      y1 = 0;
    }
  if (y2 >= DOOM_MAP_ROWS)
    {
      y2 = DOOM_MAP_ROWS - 1;
    }
  if (x1 < 0)
    {
      x1 = 0;
    }
  if (x2 >= DOOM_MAP_COLS)
    {
      x2 = DOOM_MAP_COLS - 1;
    }

  for (x = x1; x <= x2; x++)
    {
      for (y = y1; y <= y2; y++)
        {
          search_cell (y, x);
        }
    }
  doom_player.turns++;
  bems_act ();
}

void
player_move (int dx, int dy)
{
  int nx = doom_player.x + dx;
  int ny = doom_player.y + dy;
  Cell *c;

  if (nx < 0 || nx >= DOOM_MAP_COLS || ny < 0 || ny >= DOOM_MAP_ROWS)
    {
      displaym ("You walked into a wall");
      disable_run ();
      return;
    }

  c = &doom_maze[ny][nx];
  if (c->terrain == GLYPH_WALL)
    {
      displaym ("You walked into a wall");
      disable_run ();
      return;
    }
  if (c->terrain == GLYPH_DOOR_CLOSED)
    {
      displaym ("It's closed ...");
      disable_run ();
      return;
    }

  if (c->bem_idx >= 0 && doom_bems[c->bem_idx].alive)
    {
      int wtype = (doom_player.wielded_idx >= 0)
                      ? doom_things[doom_player.wielded_idx].def_idx
                      : 0;
      int dmg = rnd (4) + doom_player.wc;

      disable_run ();
      hit_bem (wtype, ny, nx, dmg, 1);
      elapse_time ();
      bems_act ();
      return;
    }

  {
    int old_x = doom_player.x;
    int old_y = doom_player.y;
    doom_player.x = nx;
    doom_player.y = ny;
    if (doom_player.highlight_turns > 0)
      {
        doom_player.highlight_turns = 0;
      }
    update_position (old_x, old_y);
    if (c->thing_idx >= 0 && doom_things[c->thing_idx].used)
      {
        if (!doom_opts.ignore_objects)
          {
            if (doom_opts.auto_take && !doom_things[c->thing_idx].is_container)
              {
                action_pickup ();
              }
            else
              {
                char buf[80];
                sprintf (
                    buf, "You find a %s",
                    doom_thing_defs[doom_things[c->thing_idx].def_idx].name);
                displaym (buf);
              }
            disable_run ();
          }
      }
    if (c->terrain == GLYPH_STAIRS_UP || c->terrain == GLYPH_STAIRS_DOWN
        || c->terrain == GLYPH_DOOR_OPEN || c->terrain == GLYPH_PIT
        || c->terrain == GLYPH_HAZARD)
      {
        disable_run ();
      }
    special_floor ();
    check_fall ();
    if (doom_opts.auto_search && !doom_player.blind)
      {
        int sx;
        int sy;
        for (sy = -1; sy <= 1; sy++)
          {
            for (sx = -1; sx <= 1; sx++)
              {
                search_cell (doom_player.x + sx, doom_player.y + sy);
              }
          }
      }
    elapse_time ();
    bems_act ();
  }
}

/* Continuous running in (dx, dy) matching MOVE::check_run */
void
player_run (int dx, int dy)
{
  int steps = 0;
  int prev_hp = doom_player.hp;

  doom_player.running = 1;
  doom_player.run_dx = dx;
  doom_player.run_dy = dy;

  while (doom_player.running && doom_player.alive && steps < 40)
    {
      int nx = doom_player.x + dx;
      int ny = doom_player.y + dy;
      if (nx < 0 || nx >= DOOM_MAP_COLS || ny < 0 || ny >= DOOM_MAP_ROWS)
        {
          disable_run ();
          break;
        }
      if (doom_maze[ny][nx].terrain == GLYPH_WALL
          || doom_maze[ny][nx].terrain == GLYPH_DOOR_CLOSED
          || doom_maze[ny][nx].bem_idx >= 0)
        {
          disable_run ();
          break;
        }
      player_move (dx, dy);
      if (doom_player.hp < prev_hp)
        {
          disable_run ();
          break;
        }
      steps++;
    }
  disable_run ();
}
