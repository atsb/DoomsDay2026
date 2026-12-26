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
 * Line-of-sight lighting, explosions, destructible terrain, and utilities.
 */

#include <stdio.h>
#include <stdlib.h>
#include "doom.h"

#define DOOM_WALL_HP 50
#define DOOM_DOOR_HP 30
#define DOOM_INDESTRUCT_HP 500

/* .
 * Returns 0 if same cell, else 1..8 clockwise from North:
 * 1=N, 2=NE, 3=E, 4=SE, 5=S, 6=SW, 7=W, 8=NW */
int
calculate_direction (int y1, int x1, int y2, int x2)
{
  if (y1 < y2)
    {
      if (x1 < x2)
        {
          return 4;
        }
      if (x1 > x2)
        {
          return 6;
        }
      return 5;
    }
  if (y1 > y2)
    {
      if (x1 < x2)
        {
          return 2;
        }
      if (x1 > x2)
        {
          return 8;
        }
      return 1;
    }
  if (x1 < x2)
    {
      return 3;
    }
  if (x1 > x2)
    {
      return 7;
    }
  return 0;
}

/* for blueprint characters. */
int
plan_char_hp (int region, char ch)
{
  if (region >= 26)
    {
      return DOOM_INDESTRUCT_HP;
    }
  switch (ch)
    {
    case '#':
      return DOOM_WALL_HP;
    case '%':
      return 3 * DOOM_WALL_HP;
    case '&':
      return DOOM_INDESTRUCT_HP;
    case 'D':
    case 'H':
    case 'O':
      return DOOM_DOOR_HP;
    case 'd':
    case 'h':
      return 3 * DOOM_DOOR_HP;
    default:
      return 0;
    }
}

/* . */
void
detonate_bomb (void)
{
  displaym ("The L.A.M.B. suddenly detonates with a titanic explosion that "
            "vaporizes");
  displaym (
      "the entire eastern half of the United States.  Needless to say ...");
  do_damage_cause (doom_player.hp, CAUSE_EXPLOSION, NULL);
}

/* MISC::light_blocked */
int
light_blocked (int y, int x)
{
  unsigned char t;
  if (x < 0 || x >= DOOM_MAP_COLS || y < 0 || y >= DOOM_MAP_ROWS)
    {
      return 1;
    }
  t = doom_maze[y][x].terrain;
  return (t == GLYPH_WALL || t == GLYPH_DOOR_CLOSED);
}

/* MISC::illuminate_area - raycast LOS lighting */
void
illuminate_area (int cy, int cx, int radius)
{
  int dy;
  int dx;

  for (dy = -radius; dy <= radius; dy++)
    {
      for (dx = -radius; dx <= radius; dx++)
        {
          int tx = cx + dx;
          int ty = cy + dy;
          int steps;
          int s;
          int blocked = 0;

          if (tx < 0 || tx >= DOOM_MAP_COLS || ty < 0 || ty >= DOOM_MAP_ROWS)
            {
              continue;
            }
          if (dx * dx + dy * dy > radius * radius + 1)
            {
              continue;
            }
          steps = abs (dx) > abs (dy) ? abs (dx) : abs (dy);
          for (s = 1; s < steps; s++)
            {
              int ix = cx + (dx * s) / steps;
              int iy = cy + (dy * s) / steps;
              if (light_blocked (iy, ix))
                {
                  blocked = 1;
                  break;
                }
            }
          if (!blocked)
            {
              doom_maze[ty][tx].visibility |= (CELL_SEEN | CELL_LIT);
              display_cell (tx, ty);
            }
        }
    }
}

/* MISC::damage_wall */
void
damage_wall (int y, int x, int dmg)
{
  Cell *c;
  if (x <= 0 || x >= DOOM_MAP_COLS - 1 || y <= 0 || y >= DOOM_MAP_ROWS - 1)
    {
      return;
    }
  c = &doom_maze[y][x];
  if (c->terrain != GLYPH_WALL || c->hp >= DOOM_INDESTRUCT_HP)
    {
      return;
    }
  c->hp = (short)(c->hp - dmg);
  if (c->hp <= 0)
    {
      c->hp = 0;
      c->terrain = GLYPH_FLOOR;
      display_cell (x, y);
      displaym ("The wall crumbles into rubble!");
    }
}

/* MISC::damage_door */
void
damage_door (int y, int x, int dmg)
{
  Cell *c;
  if (x <= 0 || x >= DOOM_MAP_COLS - 1 || y <= 0 || y >= DOOM_MAP_ROWS - 1)
    {
      return;
    }
  c = &doom_maze[y][x];
  if (c->terrain != GLYPH_DOOR_CLOSED && c->terrain != GLYPH_DOOR_OPEN)
    {
      return;
    }
  c->hp = (short)(c->hp - dmg);
  if (c->hp <= 0)
    {
      c->hp = 0;
      c->terrain = GLYPH_FLOOR;
      display_cell (x, y);
      displaym ("The door is blown apart!");
    }
}

/* MISC::do_explosion */
void
do_explosion (int cy, int cx, int radius, int power)
{
  int dy;
  int dx;

  displaym ("BOOM!");
  for (dy = -radius; dy <= radius; dy++)
    {
      for (dx = -radius; dx <= radius; dx++)
        {
          int nx = cx + dx;
          int ny = cy + dy;
          Cell *c;
          if (nx < 0 || nx >= DOOM_MAP_COLS || ny < 0 || ny >= DOOM_MAP_ROWS)
            {
              continue;
            }
          c = &doom_maze[ny][nx];
          if (c->terrain == GLYPH_WALL)
            {
              damage_wall (ny, nx, power);
            }
          else if (c->terrain == GLYPH_DOOR_CLOSED
                   || c->terrain == GLYPH_DOOR_OPEN)
            {
              damage_door (ny, nx, power);
            }
          if (c->bem_idx >= 0 && doom_bems[c->bem_idx].alive)
            {
              Bem *b = &doom_bems[c->bem_idx];
              b->hp -= power;
              if (b->hp <= 0)
                {
                  do_eps (b->exp_val);
                  kill_bem (ny, nx);
                }
            }
          if (nx == doom_player.x && ny == doom_player.y)
            {
              do_damage_cause (rnd (power) + 1, CAUSE_EXPLOSION, NULL);
            }
        }
    }
}

/* MISC::vacuum_suffocation */
void
vacuum_suffocation (void)
{
  if (doom_player.suit_idx >= 0
      && doom_things[doom_player.suit_idx].def_idx == 0x4c
      && doom_things[doom_player.suit_idx].charges > 0)
    {
      return;
    }
  displaym ("You gasp for air in the vacuum!");
  do_damage_cause (rnd (4) + 2, CAUSE_SUFFOCATED, NULL);
}
