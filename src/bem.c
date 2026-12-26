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
 * Monster spawning, combat resolution, AI, and special abilities.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "doom.h"

static long
read_s32 (const unsigned char *p)
{
  unsigned long u = (unsigned long)p[0] | ((unsigned long)p[1] << 8)
                    | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
  return (long)u;
}

int
new_bem_type (int level)
{
  int lvl = level;
  int idx;

  if (lvl > 3 && rund (50) == 0)
    {
      return 0x11;
    }
  if (lvl < 0)
    {
      lvl = 0;
    }
  if (lvl < 5)
    {
      idx = rund ((int)doom_bem_level_counts[lvl]);
      return (int)doom_bem_spawn_table[idx];
    }
  if (lvl > 15 && doom_mission < 2)
    {
      int lo = (int)doom_bem_level_counts[14];
      int hi = (int)doom_bem_level_counts[15];
      idx = lo + rnd (hi - lo) - 1;
      return (int)doom_bem_spawn_table[idx];
    }
  if (lvl < 26)
    {
      int lo_tier = lvl - (lvl / 5) - 1;
      int lo = (int)doom_bem_level_counts[lo_tier];
      int hi = (int)doom_bem_level_counts[lvl];
      idx = lo + rnd (hi - lo) - 1;
      return (int)doom_bem_spawn_table[idx];
    }
  return 0x37;
}

/* BEM creation from doom_bem_templates[bem_type]
 * and doom_bem_glyphs[bem_type]. */
int
create_bem (int level, int bem_type, int x, int y)
{
  int slot = -1;
  int i;
  const unsigned char *tpl;
  Bem *b;
  int hp_base;

  (void)level;
  if (bem_type < 0 || bem_type >= doom_bem_count)
    {
      bem_type = 0;
    }
  for (i = 0; i < DOOM_MAX_BEMS; i++)
    {
      if (!doom_bems[i].alive)
        {
          slot = i;
          break;
        }
    }
  if (slot < 0)
    {
      return -1;
    }

  tpl = doom_bem_templates[bem_type];
  b = &doom_bems[slot];
  memset (b, 0, sizeof (*b));
  b->def_idx = bem_type;
  b->glyph = doom_bem_glyphs[bem_type];
  b->x = x;
  b->y = y;
  b->exp_val = read_s32 (&tpl[4]);
  b->speed = (int)tpl[8];
  b->ac = (int)tpl[9];
  b->damage = (int)tpl[10];
  b->intel = (int)tpl[13];
  if (b->damage <= 0)
    {
      b->damage = 1;
    }
  hp_base = (int)tpl[14];
  if (hp_base <= 0)
    {
      hp_base = 2;
    }
  if (bem_type == 0x49)
    {
      b->max_hp = 250 + rnd (100);
      b->damage = 18;
    }
  else
    {
      b->max_hp = hp_base + rnd (hp_base);
    }
  b->hp = b->max_hp;
  b->flags = tpl[19];
  b->alive = 1;

  if (x >= 0 && x < DOOM_MAP_COLS && y >= 0 && y < DOOM_MAP_ROWS)
    {
      doom_maze[y][x].bem_idx = slot;
    }
  return slot;
}

void
jaunt_bem (int idx)
{
  Bem *b;
  int tries;
  if (idx < 0 || idx >= DOOM_MAX_BEMS || !doom_bems[idx].alive)
    {
      return;
    }
  b = &doom_bems[idx];
  for (tries = 0; tries < 80; tries++)
    {
      int nx = 1 + rund (DOOM_MAP_COLS - 2);
      int ny = 1 + rund (DOOM_MAP_ROWS - 2);
      if (doom_maze[ny][nx].terrain == GLYPH_FLOOR
          && doom_maze[ny][nx].bem_idx < 0
          && !(nx == doom_player.x && ny == doom_player.y))
        {
          int ox = b->x;
          int oy = b->y;
          doom_maze[oy][ox].bem_idx = -1;
          b->x = nx;
          b->y = ny;
          doom_maze[ny][nx].bem_idx = idx;
          display_cell (ox, oy);
          display_cell (nx, ny);
          return;
        }
    }
}

void
port_queen (void)
{
  int i;
  for (i = 0; i < DOOM_MAX_BEMS; i++)
    {
      if (doom_bems[i].alive && doom_bems[i].def_idx == 0x49)
        {
          displaym ("The Queen Zytt shimmers and vanishes!");
          jaunt_bem (i);
          return;
        }
    }
}

void
kill_bem (int y, int x)
{
  Cell *c;
  if (x < 0 || x >= DOOM_MAP_COLS || y < 0 || y >= DOOM_MAP_ROWS)
    {
      return;
    }
  c = &doom_maze[y][x];
  if (c->bem_idx >= 0)
    {
      int def = doom_bems[c->bem_idx].def_idx;
      doom_bems[c->bem_idx].alive = 0;
      c->bem_idx = -1;
      if (def == 0x49)
        {
          doom_queen_alive = 0;
        }
      /* Drop credits if BEM carried loot */
      if (def >= 0 && def < doom_bem_count && doom_bem_strings[def].flags > 0U
          && c->thing_idx < 0)
        {
          int slot = create_object (doom_player.region, 0x1a);
          if (slot >= 0)
            {
              doom_things[slot].count = rnd ((int)doom_bem_strings[def].flags);
              doom_things[slot].weight = 0;
              doom_things[slot].x = x;
              doom_things[slot].y = y;
              c->thing_idx = slot;
            }
        }
      display_cell (x, y);
    }
}

/* .
 * Returns 1 if hit landed, 0 if missed or deflected. */
int
hit_bem (int weapon_type, int y, int x, int dmg, int is_melee)
{
  Cell *c;
  Bem *b;
  int was_friendly;
  int eff_dex;
  int to_hit;
  char buf[96];

  if (x < 0 || x >= DOOM_MAP_COLS || y < 0 || y >= DOOM_MAP_ROWS)
    {
      return 0;
    }
  c = &doom_maze[y][x];
  if (c->bem_idx < 0 || !doom_bems[c->bem_idx].alive)
    {
      return 0;
    }
  b = &doom_bems[c->bem_idx];
  was_friendly = (b->flags2 & 0x01U) != 0U;

  if (was_friendly)
    {
      if (doom_player.running)
        {
          sprintf (buf, "The friendly %s nuzzles up against you ...",
                   doom_bem_strings[b->def_idx].name);
          displaym (buf);
          return 0;
        }
      if (rund (5) != 0)
        {
          sprintf (buf, "You shamelessly brutalize the friendly %s ...",
                   doom_bem_strings[b->def_idx].name);
          displaym (buf);
          displaym ("... but it forgives you");
          return 1;
        }
      b->flags2 &= 0xfeU;
    }

  /* Exact to-hit formula */
  eff_dex = doom_player.dizzy ? (doom_player.dex >> 1) : doom_player.dex;
  to_hit = b->speed + doom_player.lev + eff_dex - 12;
  if (is_melee && weapon_type >= 0 && weapon_type < doom_thing_count)
    {
      if (doom_item_templates[weapon_type][16] == 0)
        {
          int w_wc = (int)(signed char)doom_item_templates[weapon_type][5];
          to_hit += (w_wc >> 2);
        }
    }
  if (rnd (20) >= to_hit && rnd (71) >= 5)
    {
      displaym ("You missed");
      if (was_friendly)
        {
          b->flags2 |= 0x01U;
        }
      return 0;
    }

  /* Special BEM 0x43 pops immediately */
  if (b->def_idx == 0x43)
    {
      displaym ("Pop!");
      kill_bem (y, x);
      return 1;
    }

  /* Paint pellet hit */
  if (weapon_type == 87)
    {
      displaym ("Splat!");
      if (b->def_idx == 0x3d)
        {
          switch (rund (4))
            {
            case 0:
              displaym ("\"Arrgh!!!   You got me!\"");
              break;
            case 1:
              displaym ("\"Nuts!\"");
              break;
            case 2:
              displaym ("\"Sigh ...\"");
              break;
            default:
              displaym ("\"I'll get you next time!\"");
              break;
            }
          do_bonus (100);
          do_eps (b->exp_val);
          kill_bem (y, x);
          return 1;
        }
      if (b->def_idx == 0x1f)
        {
          displaym ("... you hear scrubbing sounds");
          return 1;
        }
    }

  /* Hit message */
  if (doom_player.blind)
    {
      displaym ("You hit something");
    }
  else
    {
      sprintf (buf, "You hit the %s", doom_bem_strings[b->def_idx].name);
      displaym (buf);
    }

  if (was_friendly)
    {
      if (doom_player.blind)
        {
          displaym ("... it no longer seems to be friendly");
        }
      else
        {
          sprintf (buf, "... the %s no longer seems to be friendly",
                   doom_bem_strings[b->def_idx].name);
          displaym (buf);
        }
    }

  b->hp -= dmg;
  if (b->hp <= 0)
    {
      if (b->def_idx == 0x17)
        {
          displaym ("It explodes!");
          do_eps (b->exp_val);
          kill_bem (y, x);
          do_explosion (y, x, 2, 15);
          return 1;
        }
      displaym ("... it died!");
      if (b->def_idx == 0x3d)
        {
          do_bonus (-100);
        }
      if (was_friendly)
        {
          do_bonus (-300);
        }
      else
        {
          do_eps (b->exp_val);
        }
      kill_bem (y, x);
      return 1;
    }

  /* Queen Zytt teleports when wounded; special BEM 0x11 jaunts */
  if (b->def_idx == 0x49 && (b->hp < 100 || (dmg > 49 && rund (5) == 0)))
    {
      port_queen ();
      return 1;
    }
  if (b->def_idx == 0x11 && rund (2) != 0)
    {
      displaym ("Pop!");
      jaunt_bem (c->bem_idx);
      return 1;
    }

  /* 1-in-50 chance to scare non-fearless BEM */
  if ((b->flags2 & 0x02U) == 0U && rund (50) == 0)
    {
      b->scared_until = doom_player.turns + rnd (100);
    }
  return 1;
}

static int
bem_can_step (int x, int y)
{
  Cell *nc;
  if (x < 0 || x >= DOOM_MAP_COLS || y < 0 || y >= DOOM_MAP_ROWS)
    {
      return 0;
    }
  if (x == doom_player.x && y == doom_player.y)
    {
      return 0;
    }
  nc = &doom_maze[y][x];
  if (nc->terrain == GLYPH_WALL || nc->terrain == GLYPH_DOOR_CLOSED
      || nc->terrain == GLYPH_SPECIAL)
    {
      return 0;
    }
  if (nc->bem_idx >= 0)
    {
      return 0;
    }
  return 1;
}

static void
bem_step_to (int idx, int nx, int ny)
{
  Bem *b = &doom_bems[idx];
  int ox = b->x;
  int oy = b->y;
  doom_maze[oy][ox].bem_idx = -1;
  b->x = nx;
  b->y = ny;
  doom_maze[ny][nx].bem_idx = idx;
  display_cell (ox, oy);
  display_cell (nx, ny);
}

static int
bem_has_los (int x1, int y1, int x2, int y2)
{
  int dx = x2 - x1;
  int dy = y2 - y1;
  int sx;
  int sy;
  int x = x1;
  int y = y1;

  if (dx != 0 && dy != 0 && abs (dx) != abs (dy))
    {
      return 0;
    }
  sx = (dx > 0) ? 1 : (dx < 0 ? -1 : 0);
  sy = (dy > 0) ? 1 : (dy < 0 ? -1 : 0);
  for (;;)
    {
      x += sx;
      y += sy;
      if (x == x2 && y == y2)
        {
          return 1;
        }
      if (x < 0 || x >= DOOM_MAP_COLS || y < 0 || y >= DOOM_MAP_ROWS)
        {
          return 0;
        }
      if (doom_maze[y][x].terrain == GLYPH_WALL
          || doom_maze[y][x].terrain == GLYPH_DOOR_CLOSED)
        {
          return 0;
        }
    }
}

static void
bem_melee_player (Bem *b)
{
  char buf[96];
  int dmg = rnd (b->damage);
  const char *name = doom_bem_strings[b->def_idx].name;
  const char *verb = doom_bem_strings[b->def_idx].attack_verb;

  if (doom_player.ac > 0)
    {
      int absorb = rund (doom_player.ac + 1);
      dmg -= absorb;
      if (dmg < 1)
        {
          dmg = 1;
        }
    }

  sprintf (buf, "The %s %s you!", name, verb ? verb : "hit");
  displaym (buf);
  do_damage_cause (dmg, CAUSE_BEM_MELEE, name);
  if (!doom_player.alive)
    {
      return;
    }

  /* Special BEM attack effects */
  if (b->def_idx == 2)
    { /* giant spider */
      if (rund (4) == 0)
        {
          doom_player.webbed += rnd (6) + 2;
          displaym ("The giant spider covers you with webbing!");
        }
      if (rund (4) == 0)
        {
          doom_player.poisoned += rnd (8) + 4;
          displaym ("You feel poisoned!");
        }
    }
  else if (b->def_idx == 7)
    { /* viper */
      if (rund (3) == 0)
        {
          doom_player.poisoned += rnd (10) + 5;
          displaym ("You feel poisoned!");
        }
    }
  else if (b->def_idx == 16)
    { /* Pulsor */
      if (rund (3) == 0)
        {
          doom_player.irradiated += rnd (10) + 5;
          displaym ("Your skin feels flushed with warmth!");
        }
    }
  else if (b->def_idx == 14)
    { /* disgusting thing / icky lump */
      if (rund (4) == 0)
        {
          displaym ("The slime corrodes your gear!");
          if (doom_player.ac > 0)
            {
              doom_player.ac--;
              display_stats ();
            }
        }
    }
  else if (b->def_idx == 24)
    { /* munchkin */
      if (rnd (20) <= doom_player.chr && doom_player.inv_count > 0)
        {
          displaym ("It tickles you!");
          if (rund (3) == 0 && doom_player.inv_count > 1)
            {
              int drop_i = rund (doom_player.inv_count);
              int slot = doom_player.inv[drop_i];
              if (slot != doom_player.wielded_idx
                  && slot != doom_player.armor_idx)
                {
                  int k;
                  doom_things[slot].in_inv = 0;
                  doom_things[slot].used = 0;
                  for (k = drop_i; k < doom_player.inv_count - 1; k++)
                    {
                      doom_player.inv[k] = doom_player.inv[k + 1];
                    }
                  doom_player.inv_count--;
                  displaym ("Hey! It stole something from your pack!");
                  display_stats ();
                }
            }
        }
    }
}

static void
move_single_bem (int idx)
{
  Bem *b = &doom_bems[idx];
  int dx;
  int dy;
  int dist;
  int sx;
  int sy;

  /* player speed/haste skip formula */
  if (doom_player.running || doom_player.hasted > 0)
    {
      int skip = 12 - (doom_player.spd >> 1);
      if (doom_player.hasted > 0)
        {
          skip -= doom_player.running ? 7 : 5;
        }
      if (skip > 2)
        {
          if (rund (skip) == 0)
            {
              return;
            }
        }
      else
        {
          int d = abs (skip - 4);
          if (d > 0 && rund (d) != 0)
            {
              return;
            }
        }
    }

  /* Expire timers */
  if (b->confused_until > 0 && b->confused_until <= doom_player.turns)
    {
      b->confused_until = 0;
    }
  if (b->wandering_until > 0 && b->wandering_until <= doom_player.turns)
    {
      b->wandering_until = 0;
    }
  if (b->scared_until > 0 && b->scared_until <= doom_player.turns)
    {
      b->scared_until = 0;
    }

  /* Confused or wandering: random 8-way step */
  if (b->confused_until > 0 || b->wandering_until > 0
      || (b->flags2 & 0x01U) != 0U || rund (30) == 0)
    {
      int nx = b->x + rund (3) - 1;
      int ny = b->y + rund (3) - 1;
      if (bem_can_step (nx, ny))
        {
          bem_step_to (idx, nx, ny);
        }
      return;
    }

  dx = doom_player.x - b->x;
  dy = doom_player.y - b->y;
  dist = abs (dx) + abs (dy);

  /* Scared: flee away from player */
  if (b->scared_until > 0)
    {
      sx = (dx > 0) ? -1 : (dx < 0 ? 1 : 0);
      sy = (dy > 0) ? -1 : (dy < 0 ? 1 : 0);
      if (bem_can_step (b->x + sx, b->y + sy))
        {
          bem_step_to (idx, b->x + sx, b->y + sy);
        }
      else if (sx != 0 && bem_can_step (b->x + sx, b->y))
        {
          bem_step_to (idx, b->x + sx, b->y);
        }
      else if (sy != 0 && bem_can_step (b->x, b->y + sy))
        {
          bem_step_to (idx, b->x, b->y + sy);
        }
      return;
    }

  /* Adjacent: melee attack or special dialogue */
  if (abs (dx) <= 1 && abs (dy) <= 1)
    {
      if ((b->def_idx == 9 || b->def_idx == 10) && rund (6) == 0)
        {
          if (doom_alert_active)
            {
              displaym ("\"Sir, we have a Security Alert, have you seen any "
                        "unauthorized personnel?\"");
            }
          else
            {
              displaym ("\"Thank you for properly displaying your badge ...\"");
            }
        }
      else if (b->def_idx == 0x1f && rund (4) == 0)
        {
          displaym ("\"Excuse me Sir, have you seen any waste products?\"");
          return;
        }
      else if (b->def_idx == 6 && rund (8) == 0)
        {
          displaym ("\"Tayk mee tue yur leeder?!\"");
        }
      bem_melee_player (b);
      return;
    }

  /* Ranged attack for Mech (9), Android (10), Dreadnought (15) */
  if ((b->def_idx == 9 || b->def_idx == 10 || b->def_idx == 15) && dist <= 8
      && bem_has_los (b->x, b->y, doom_player.x, doom_player.y)
      && rund (3) == 0)
    {
      char buf[96];
      const char *name = doom_bem_strings[b->def_idx].name;
      int dmg = rnd (b->damage) + 1;
      sprintf (buf, "The %s shoots at you!", name);
      displaym (buf);
      do_damage_cause (dmg, CAUSE_BEM_SHOT, name);
      return;
    }

  /* Pursue player if within detection range (or player has beacon active) */
  if (dist <= (doom_player.beacon > 0 ? 25 : 12))
    {
      sx = (dx > 0) ? 1 : (dx < 0 ? -1 : 0);
      sy = (dy > 0) ? 1 : (dy < 0 ? -1 : 0);
      if (bem_can_step (b->x + sx, b->y + sy))
        {
          bem_step_to (idx, b->x + sx, b->y + sy);
        }
      else if (b->intel > 8)
        {
          /* Smart BEM: try axis fallbacks around obstacles */
          if (sx != 0 && bem_can_step (b->x + sx, b->y))
            {
              bem_step_to (idx, b->x + sx, b->y);
            }
          else if (sy != 0 && bem_can_step (b->x, b->y + sy))
            {
              bem_step_to (idx, b->x, b->y + sy);
            }
        }
    }
}

void
bems_act (void)
{
  int i;
  for (i = 0; i < DOOM_MAX_BEMS; i++)
    {
      if (!doom_bems[i].alive || !doom_player.alive)
        {
          continue;
        }
      move_single_bem (i);
    }
}
