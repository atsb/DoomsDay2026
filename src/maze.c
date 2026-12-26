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
 * Region storage, procedural maze generation, and floor plan builder.
 */

#include <stdlib.h>
#include <string.h>
#include "doom.h"

RegionState *doom_regions = NULL;

void
init_world (void)
{
  if (doom_regions == NULL)
    {
      doom_regions
          = (RegionState *)calloc (DOOM_REGION_PLANS, sizeof (RegionState));
    }
  else
    {
      memset (doom_regions, 0, DOOM_REGION_PLANS * sizeof (RegionState));
    }
}

void
save_current_region (void)
{
  int idx = doom_player.region - 1;
  int i;
  RegionState *rs;

  if (doom_regions == NULL || idx < 0 || idx >= DOOM_REGION_PLANS)
    {
      return;
    }
  rs = &doom_regions[idx];
  rs->built = 1;
  rs->last_visit_turn = doom_player.turns;
  memcpy (rs->cells, doom_maze, sizeof (doom_maze));
  memcpy (rs->bems, doom_bems, sizeof (doom_bems));
  memset (rs->floor_things, 0, sizeof (rs->floor_things));
  for (i = 0; i < DOOM_MAX_THINGS; i++)
    {
      if (doom_things[i].used && !doom_things[i].in_inv)
        {
          rs->floor_things[i] = doom_things[i];
        }
    }
}

void
load_region (int region)
{
  int idx = region - 1;
  int i;
  RegionState *rs;

  if (doom_regions == NULL)
    {
      init_world ();
    }
  if (idx < 0 || idx >= DOOM_REGION_PLANS)
    {
      return;
    }
  if (doom_opts.highlight_location && doom_player.turns > 0)
    {
      doom_player.highlight_turns = 1;
    }
  rs = &doom_regions[idx];
  if (!rs->built)
    {
      generate_region (region);
      rs->built = 1;
      rs->difficulty = region;
      save_current_region ();
      return;
    }

  doom_player.region = region;
  memcpy (doom_maze, rs->cells, sizeof (doom_maze));
  memcpy (doom_bems, rs->bems, sizeof (doom_bems));
  for (i = 0; i < DOOM_MAX_THINGS; i++)
    {
      if (!doom_things[i].in_inv)
        {
          doom_things[i].used = 0;
        }
    }
  for (i = 0; i < DOOM_MAX_THINGS; i++)
    {
      if (rs->floor_things[i].used)
        {
          int slot = i;
          if (doom_things[slot].used)
            {
              int j;
              slot = -1;
              for (j = 0; j < DOOM_MAX_THINGS; j++)
                {
                  if (!doom_things[j].used)
                    {
                      slot = j;
                      break;
                    }
                }
            }
          if (slot >= 0)
            {
              doom_things[slot] = rs->floor_things[i];
              if (doom_things[slot].y >= 0
                  && doom_things[slot].y < DOOM_MAP_ROWS
                  && doom_things[slot].x >= 0
                  && doom_things[slot].x < DOOM_MAP_COLS)
                {
                  doom_maze[doom_things[slot].y][doom_things[slot].x].thing_idx
                      = slot;
                }
            }
        }
    }
}

void
make_pit (int y, int x)
{
  if (x < 0 || x >= DOOM_MAP_COLS || y < 0 || y >= DOOM_MAP_ROWS)
    {
      return;
    }
  doom_maze[y][x].terrain = GLYPH_PIT;
  doom_maze[y][x].visibility |= CELL_SEEN;
  display_cell (x, y);
}

void
reveal_map (void)
{
  int x;
  int y;
  for (y = 0; y < DOOM_MAP_ROWS; y++)
    {
      for (x = 0; x < DOOM_MAP_COLS; x++)
        {
          doom_maze[y][x].visibility |= CELL_SEEN;
        }
    }
  display_maze ();
}

static void
build_from_plan_grid (int region, char grid[DOOM_MAP_ROWS][DOOM_MAP_COLS + 1])
{
  int x;
  int y;
  int placed_player = 0;
  int has_up = 0;
  int has_down = 0;

  for (y = 0; y < DOOM_MAP_ROWS; y++)
    {
      for (x = 0; x < DOOM_MAP_COLS; x++)
        {
          char ch = grid[y][x];
          Cell *c = &doom_maze[y][x];
          c->terrain = GLYPH_FLOOR;
          c->hp = (short)plan_char_hp (region, ch);
          c->feature = 0;
          c->hazard = 0;
          c->visibility = 0;
          c->flags = 0;
          c->bem_idx = -1;
          c->thing_idx = -1;

          switch (ch)
            {
            case '#':
            case '%':
            case '&':
              c->terrain = GLYPH_WALL;
              break;
            case 'H':
            case 'h':
              c->terrain = GLYPH_WALL;
              c->flags |= 0x01U;
              break;
            case 'D':
            case 'd':
              c->terrain = GLYPH_DOOR_CLOSED;
              break;
            case 'O':
              c->terrain = GLYPH_DOOR_OPEN;
              break;
            case '<':
              c->terrain = GLYPH_STAIRS_UP;
              has_up = 1;
              if (!placed_player)
                {
                  doom_player.x = x;
                  doom_player.y = y;
                  placed_player = 1;
                }
              break;
            case '>':
              c->terrain = GLYPH_STAIRS_DOWN;
              has_down = 1;
              break;
            case '0':
              c->terrain = GLYPH_PIT;
              break;
            case '~':
            case 'w':
              c->terrain = GLYPH_HAZARD;
              break;
            case 'o':
              c->terrain = GLYPH_SPECIAL;
              break;
            case '^':
            case '+':
              c->terrain = GLYPH_FLOOR;
              c->feature = 1;
              break;
            case '@':
              c->terrain = GLYPH_FLOOR;
              doom_player.x = x;
              doom_player.y = y;
              placed_player = 1;
              break;
            case '$':
              c->terrain = GLYPH_FLOOR;
              {
                int slot = create_object (region, 0x1a);
                if (slot >= 0)
                  {
                    doom_things[slot].count = rnd (15) + region * 2;
                    doom_things[slot].weight = 0;
                    doom_things[slot].x = x;
                    doom_things[slot].y = y;
                    c->thing_idx = slot;
                  }
              }
              break;
            case '.':
              c->terrain = GLYPH_FLOOR;
              {
                int def = new_object_type (region > 0 ? region - 1 : 0);
                int slot = create_object (region, def);
                if (slot >= 0)
                  {
                    doom_things[slot].x = x;
                    doom_things[slot].y = y;
                    c->thing_idx = slot;
                  }
              }
              break;
            case ';':
              c->terrain = GLYPH_FLOOR;
              {
                int slot = create_object (region, 24); /* small metal locker */
                if (slot >= 0)
                  {
                    int inner = create_object (
                        region, new_object_type (region > 0 ? region - 1 : 0));
                    doom_things[slot].is_container = 1;
                    doom_things[slot].is_open = 0;
                    if (inner >= 0)
                      {
                        doom_things[slot].contents[0] = inner;
                        doom_things[slot].content_count = 1;
                      }
                    doom_things[slot].x = x;
                    doom_things[slot].y = y;
                    c->thing_idx = slot;
                  }
              }
              break;
            case 'A':
              c->terrain = GLYPH_FLOOR;
              {
                int slot = create_object (region, 8); /* AutoDoc */
                if (slot >= 0)
                  {
                    doom_things[slot].x = x;
                    doom_things[slot].y = y;
                    c->thing_idx = slot;
                  }
              }
              break;
            case 'V':
              c->terrain = GLYPH_FLOOR;
              {
                int slot = create_object (region, 9); /* Vending Machine */
                if (slot >= 0)
                  {
                    doom_things[slot].x = x;
                    doom_things[slot].y = y;
                    c->thing_idx = slot;
                  }
              }
              break;
            case 'G':
              c->terrain = GLYPH_FLOOR;
              {
                int slot = create_object (region, 15); /* Generator */
                if (slot >= 0)
                  {
                    doom_things[slot].x = x;
                    doom_things[slot].y = y;
                    c->thing_idx = slot;
                  }
              }
              break;
            case 'B':
            case 'T':
            case 'L':
            case '=':
            case ':':
            case '*':
              c->terrain = GLYPH_FLOOR;
              c->flags |= 0x08U;
              c->hazard = (unsigned char)ch;
              break;
            case '-':
              c->terrain = GLYPH_FLOOR;
              create_bem (region, new_bem_type (region > 0 ? region - 1 : 0), x,
                          y);
              break;
            case 'Q':
              c->terrain = GLYPH_FLOOR;
              create_bem (region, 0x49, x, y);
              break;
            case 'Z':
              c->terrain = GLYPH_FLOOR;
              create_bem (region, 6, x, y);
              break;
            case 'R':
              c->terrain = GLYPH_FLOOR;
              create_bem (region, 9, x, y);
              break;
            default:
              c->terrain = GLYPH_FLOOR;
              if (!placed_player && ch == ' ')
                {
                  doom_player.x = x;
                  doom_player.y = y;
                  placed_player = 1;
                }
              break;
            }
        }
    }

  /* Ensure stairs exist if blueprint didn't explicitly place them */
  if (!has_up && placed_player)
    {
      doom_maze[doom_player.y][doom_player.x].terrain = GLYPH_STAIRS_UP;
      if (doom_regions != NULL && region >= 1 && region <= DOOM_REGION_PLANS)
        {
          doom_regions[region - 1].up_x = doom_player.x;
          doom_regions[region - 1].up_y = doom_player.y;
        }
    }
  else if (has_up && doom_regions != NULL && region >= 1
           && region <= DOOM_REGION_PLANS)
    {
      for (y = 0; y < DOOM_MAP_ROWS; y++)
        {
          for (x = 0; x < DOOM_MAP_COLS; x++)
            {
              if (doom_maze[y][x].terrain == GLYPH_STAIRS_UP)
                {
                  doom_regions[region - 1].up_x = x;
                  doom_regions[region - 1].up_y = y;
                }
            }
        }
    }
  if (!has_down)
    {
      for (y = DOOM_MAP_ROWS - 2; y >= 1 && !has_down; y--)
        {
          for (x = DOOM_MAP_COLS - 2; x >= 1 && !has_down; x--)
            {
              if (doom_maze[y][x].terrain == GLYPH_FLOOR
                  && !(x == doom_player.x && y == doom_player.y))
                {
                  doom_maze[y][x].terrain = GLYPH_STAIRS_DOWN;
                  if (doom_regions != NULL && region >= 1
                      && region <= DOOM_REGION_PLANS)
                    {
                      doom_regions[region - 1].down_x = x;
                      doom_regions[region - 1].down_y = y;
                    }
                  has_down = 1;
                }
            }
        }
    }
  else if (doom_regions != NULL && region >= 1 && region <= DOOM_REGION_PLANS)
    {
      for (y = 0; y < DOOM_MAP_ROWS; y++)
        {
          for (x = 0; x < DOOM_MAP_COLS; x++)
            {
              if (doom_maze[y][x].terrain == GLYPH_STAIRS_DOWN)
                {
                  doom_regions[region - 1].down_x = x;
                  doom_regions[region - 1].down_y = y;
                }
            }
        }
    }
}

void
generate_region (int region)
{
  char grid[DOOM_MAP_ROWS][DOOM_MAP_COLS + 1];
  int x;
  int y;
  int i;
  int n_rooms;
  int item_count;

  doom_player.region = region;
  memset (doom_bems, 0, sizeof (doom_bems));
  for (i = 0; i < DOOM_MAX_THINGS; i++)
    {
      if (!doom_things[i].in_inv)
        {
          doom_things[i].used = 0;
        }
    }

  /* Check if this region uses a fixed blueprint (flag bit 0 set) */
  if (region >= 1 && region <= DOOM_REGION_PLANS
      && doom_region_plans[region - 1].rows[0] != NULL
      && (doom_region_plans[region - 1].flags & 0x01U) != 0U)
    {
      const DoomPlan *plan = &doom_region_plans[region - 1];
      for (y = 0; y < DOOM_MAP_ROWS; y++)
        {
          const char *row = plan->rows[y];
          memset (grid[y], '#', DOOM_MAP_COLS);
          grid[y][DOOM_MAP_COLS] = '\0';
          if (row != NULL)
            {
              for (x = 0; x < DOOM_MAP_COLS && row[x] != '\0' && row[x] != '\n';
                   x++)
                {
                  grid[y][x] = row[x];
                }
            }
        }
      build_from_plan_grid (region, grid);
      return;
    }

  /* procedural generator from MAZE::create_maze:
 * 1) Fill 19x67 with '#'
 * 2) Carve 3 + rnd(3) rooms with exact coordinate bounds
 * 3) Connect rooms with corridors so maze is navigable
 * 4) Attempt 24 door placements where walls pinch a 1-tile opening
 * 5) Place (32 + region) items ('.' or ';' 1-in-24)
 * 6) Place 24 BEMs ('-') */
  for (y = 0; y < DOOM_MAP_ROWS; y++)
    {
      memset (grid[y], '#', DOOM_MAP_COLS);
      grid[y][DOOM_MAP_COLS] = '\0';
    }

  n_rooms = 3 + rnd (3);
  {
    int prev_cx = -1;
    int prev_cy = -1;
    for (i = 0; i < n_rooms; i++)
      {
        int cy = 2 + rnd (11);
        int y1 = cy - rnd (2);
        int y2 = cy + rnd (2);
        int cx = 5 + rnd (44);
        int x1 = cx - rnd (4);
        int x2 = cx + rnd (12) + 3;

        if (y1 < 1)
          {
            y1 = 1;
          }
        if (y2 > DOOM_MAP_ROWS - 1)
          {
            y2 = DOOM_MAP_ROWS - 1;
          }
        if (x1 < 1)
          {
            x1 = 1;
          }
        if (x2 > DOOM_MAP_COLS - 1)
          {
            x2 = DOOM_MAP_COLS - 1;
          }

        for (x = x1; x < x2; x++)
          {
            for (y = y1; y < y2; y++)
              {
                grid[y][x] = ' ';
              }
          }
        if (prev_cx >= 0)
          {
            int tx = prev_cx;
            int ty = prev_cy;
            while (tx != cx)
              {
                grid[ty][tx] = ' ';
                tx += (cx > tx) ? 1 : -1;
              }
            while (ty != cy)
              {
                grid[ty][tx] = ' ';
                ty += (cy > ty) ? 1 : -1;
              }
          }
        prev_cx = cx;
        prev_cy = cy;
      }
  }

  /* 24 door placement attempts */
  for (i = 1; i <= 24; i++)
    {
      int dy = rnd (17);
      int dx = rnd (65);
      if (grid[dy][dx] == ' ')
        {
          if ((grid[dy - 1][dx] == '#' && grid[dy + 1][dx] == '#'
               && grid[dy][dx - 1] == ' ' && grid[dy][dx + 1] == ' ')
              || (grid[dy][dx - 1] == '#' && grid[dy][dx + 1] == '#'
                  && grid[dy - 1][dx] == ' ' && grid[dy + 1][dx] == ' '))
            {
              grid[dy][dx] = 'D';
            }
        }
    }

  /* Place (32 + region) items */
  item_count = 32 + region;
  for (i = 1; i <= item_count; i++)
    {
      int iy = rund (DOOM_MAP_ROWS);
      int ix = rund (DOOM_MAP_COLS);
      if (grid[iy][ix] == ' ')
        {
          grid[iy][ix] = (rund (24) == 0) ? ';' : '.';
        }
    }

  /* Place 24 BEMs */
  for (i = 1; i <= 24; i++)
    {
      int by = rund (DOOM_MAP_ROWS);
      int bx = rund (DOOM_MAP_COLS);
      if (grid[by][bx] == ' ')
        {
          grid[by][bx] = '-';
        }
    }

  /* Carve reinforced treasure vault on deeper regions */
  if (region >= 2 && rund (3) == 0)
    {
      int vy = 3 + rund (DOOM_MAP_ROWS - 8);
      int vx = 4 + rund (DOOM_MAP_COLS - 12);
      for (y = vy; y < vy + 4; y++)
        {
          for (x = vx; x < vx + 6; x++)
            {
              if (y == vy || y == vy + 3 || x == vx || x == vx + 5)
                {
                  grid[y][x] = '%';
                }
              else
                {
                  grid[y][x] = (x == vx + 2) ? '$' : '.';
                }
            }
        }
      grid[vy][vx + 2] = 'H';
    }

  build_from_plan_grid (region, grid);
}

void
build_second_mission (void)
{
  int i;
  if (doom_regions == NULL)
    {
      init_world ();
    }
  for (i = 0; i < DOOM_REGION_PLANS; i++)
    {
      doom_regions[i].built = 0;
      doom_regions[i].visited = 0;
    }
  doom_queen_alive = 1;
  load_region (1);
  doom_regions[0].visited = 1;
}

void
build_prison_exit (void)
{
  int x;
  int y;
  for (y = 1; y < DOOM_MAP_ROWS - 1; y++)
    {
      for (x = 1; x < DOOM_MAP_COLS - 1; x++)
        {
          if (doom_maze[y][x].terrain == GLYPH_FLOOR)
            {
              doom_maze[y][x].terrain = GLYPH_STAIRS_UP;
              return;
            }
        }
    }
}
