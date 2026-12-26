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
 * Player actions, inventory, equipment, containers, and gadgets.
 */

#include <stdio.h>
#include <string.h>
#include "doom.h"

static void
recalc_weight (void)
{
  int i;
  int wt = 0;
  for (i = 0; i < doom_player.inv_count; i++)
    {
      Thing *t = &doom_things[doom_player.inv[i]];
      wt += t->weight;
    }
  doom_player.wt = wt;
}

static int
prompt_inv_item (const char *prompt)
{
  int ch;
  int idx;

  if (doom_player.inv_count == 0)
    {
      displaym ("You don't have any items!");
      return -1;
    }
  displaym (prompt);
  ch = get_key ();
  if (ch >= 'a' && ch < 'a' + doom_player.inv_count)
    {
      idx = ch - 'a';
      return idx;
    }
  return -1;
}

void
action_pickup (void)
{
  Cell *c = &doom_maze[doom_player.y][doom_player.x];
  Thing *t;
  char buf[80];

  if (c->thing_idx < 0 || !doom_things[c->thing_idx].used)
    {
      displaym ("There is nothing here to pick up.");
      return;
    }
  t = &doom_things[c->thing_idx];
  if (!can_take_item (t->weight))
    {
      displaym ("That's too heavy for you to carry!");
      return;
    }
  t->in_inv = 1;
  doom_player.inv[doom_player.inv_count++] = c->thing_idx;
  c->thing_idx = -1;
  recalc_weight ();
  sprintf (buf, "(item %c.)", 'a' + doom_player.inv_count - 1);
  displaym (buf);
  display_stats ();
}

void
action_inventory (void)
{
  int i;
  char buf[128];

  if (doom_player.inv_count == 0)
    {
      displaym ("You don't have any items!");
      return;
    }
  create_help_window ();
  begin_batch_display ();
  display_help_text ("Inventory:");
  for (i = 0; i < doom_player.inv_count; i++)
    {
      int slot = doom_player.inv[i];
      Thing *t = &doom_things[slot];
      char desc[64];
      const char *tag = "";
      if (slot == doom_player.wielded_idx)
        {
          tag = " (wielded)";
        }
      else if (slot == doom_player.secondary_idx)
        {
          tag = " (ready)";
        }
      else if (slot == doom_player.armor_idx || slot == doom_player.suit_idx)
        {
          tag = " (worn)";
        }
      item_description (t, desc, (int)sizeof (desc));
      sprintf (buf, "  %c) %s (wt %d)%s", 'a' + i, desc, t->weight, tag);
      display_help_text (buf);
    }
  end_batch_display ();
  choice ("(Press SPACE to resume game...)", ' ', 0x1b);
  delete_help_window ();
}

void
action_drop (void)
{
  int idx;
  int slot;
  Cell *c;
  int i;
  char buf[80];

  idx = prompt_inv_item ("Drop which item (a-z)?");
  if (idx < 0)
    {
      return;
    }
  c = &doom_maze[doom_player.y][doom_player.x];
  if (c->thing_idx >= 0)
    {
      displaym ("There is already something here.");
      return;
    }
  slot = doom_player.inv[idx];
  if (slot == doom_player.wielded_idx)
    {
      doom_player.wielded_idx = -1;
      doom_player.wc = 0;
    }
  if (slot == doom_player.armor_idx)
    {
      doom_player.armor_idx = -1;
      doom_player.ac = 0;
    }
  doom_things[slot].in_inv = 0;
  doom_things[slot].equipped = 0;
  doom_things[slot].x = doom_player.x;
  doom_things[slot].y = doom_player.y;
  c->thing_idx = slot;

  for (i = idx; i < doom_player.inv_count - 1; i++)
    {
      doom_player.inv[i] = doom_player.inv[i + 1];
    }
  doom_player.inv_count--;
  recalc_weight ();
  sprintf (buf, "You drop the %s.",
           doom_thing_defs[doom_things[slot].def_idx].name);
  displaym (buf);
  display_stats ();
}

void
action_wield (void)
{
  int idx;
  int slot;
  Thing *t;
  char buf[80];

  idx = prompt_inv_item ("Wield which item (a-z)?");
  if (idx < 0)
    {
      return;
    }
  slot = doom_player.inv[idx];
  t = &doom_things[slot];
  doom_player.wielded_idx = slot;
  doom_player.wc = t->wc;
  sprintf (buf, "You wield the %s (WC %d).", doom_thing_defs[t->def_idx].name,
           doom_player.wc);
  displaym (buf);
  display_stats ();
}

void
action_wear (void)
{
  int idx;
  int slot;
  Thing *t;
  char buf[80];

  idx = prompt_inv_item ("Wear which item (a-z)?");
  if (idx < 0)
    {
      return;
    }
  slot = doom_player.inv[idx];
  t = &doom_things[slot];
  doom_player.armor_idx = slot;
  doom_player.ac = t->ac;
  sprintf (buf, "You wear the %s (AC %d).", doom_thing_defs[t->def_idx].name,
           doom_player.ac);
  displaym (buf);
  display_stats ();
}

void
action_exchange_weapons (void)
{
  int tmp;
  char buf[80];

  if (doom_player.wielded_idx < 0 && doom_player.secondary_idx < 0)
    {
      displaym ("You twiddle your thumbs for a moment");
      return;
    }
  if (doom_player.webbed != 0)
    {
      blurb ("You can't do that while covered with webbing!");
      return;
    }
  tmp = doom_player.secondary_idx;
  doom_player.secondary_idx = doom_player.wielded_idx;
  doom_player.wielded_idx = tmp;
  doom_player.wc = 0;

  if (doom_player.wielded_idx >= 0)
    {
      Thing *w = &doom_things[doom_player.wielded_idx];
      doom_player.wc = w->wc;
      sprintf (buf, "Wielding %s", doom_thing_defs[w->def_idx].name);
      displaym (buf);
    }
  else
    {
      displaym ("Not wielding anything now");
    }
  display_stats ();
}

static int
projectile_glyph (int dx, int dy, int wtype)
{
  if (wtype == 6 || wtype == 7)
    {
      if (dx == 0)
        {
          return '|';
        }
      if (dy == 0)
        {
          return '-';
        }
      return (dx * dy > 0) ? '\\' : '/';
    }
  return '*';
}

/* Ranged firing with directional trail, wall/door impact, and laser ricochet */
void
action_fire (void)
{
  Thing *w;
  int ch;
  int dx = 0;
  int dy = 0;
  int x;
  int y;
  int step;
  int max_range;
  int glyph;
  int bounces = 0;

  if (doom_player.wielded_idx < 0)
    {
      displaym ("You aren't wielding a weapon!");
      return;
    }
  w = &doom_things[doom_player.wielded_idx];
  if (w->range <= 0 && w->def_idx != 88)
    {
      displaym ("You can't fire that!");
      return;
    }
  if (w->charges <= 0)
    {
      displaym ("Click! It's out of charges.");
      return;
    }

  displaym ("Fire in which direction (hjklyubn / arrows / 1-9)?");
  ch = get_key ();
  switch (ch)
    {
    case 'h':
    case '4':
    case DOOM_KEY_LEFT:
      dx = -1;
      dy = 0;
      break;
    case 'l':
    case '6':
    case DOOM_KEY_RIGHT:
      dx = 1;
      dy = 0;
      break;
    case 'k':
    case '8':
    case DOOM_KEY_UP:
      dx = 0;
      dy = -1;
      break;
    case 'j':
    case '2':
    case DOOM_KEY_DOWN:
      dx = 0;
      dy = 1;
      break;
    case 'y':
    case '7':
    case DOOM_KEY_NW:
      dx = -1;
      dy = -1;
      break;
    case 'u':
    case '9':
    case DOOM_KEY_NE:
      dx = 1;
      dy = -1;
      break;
    case 'b':
    case '1':
    case DOOM_KEY_SW:
      dx = -1;
      dy = 1;
      break;
    case 'n':
    case '3':
    case DOOM_KEY_SE:
      dx = 1;
      dy = 1;
      break;
    default:
      return;
    }

  w->charges--;
  max_range = (w->range > 0) ? w->range : 10;
  x = doom_player.x;
  y = doom_player.y;
  for (step = 0; step < max_range; step++)
    {
      Cell *c;
      x += dx;
      y += dy;
      if (x < 0 || x >= DOOM_MAP_COLS || y < 0 || y >= DOOM_MAP_ROWS)
        {
          break;
        }
      c = &doom_maze[y][x];
      if (c->terrain == GLYPH_WALL || c->terrain == GLYPH_DOOR_CLOSED)
        {
          if ((w->def_idx == 6 || w->def_idx == 7) && bounces < 2
              && rund (3) == 0)
            {
              /* Laser ricochet */
              dx = -dx;
              dy = -dy;
              bounces++;
              displaym ("The laser beam ricochets!");
              continue;
            }
          if (w->def_idx == 4 || w->def_idx == 5 || w->def_idx == 16)
            {
              int impact = (w->def_idx == 16) ? 100 : 25;
              if (c->terrain == GLYPH_WALL)
                {
                  damage_wall (y, x, impact);
                }
              else
                {
                  damage_door (y, x, impact);
                }
            }
          else
            {
              displaym ("The shot strikes the wall.");
            }
          break;
        }
      /* Brief trail render */
      glyph = projectile_glyph (dx, dy, w->def_idx);
      tty_cursor (DOOM_SIDEBAR_COLS + x, y);
      displaywc (glyph);
      display_cell (x, y);

      if (c->bem_idx >= 0 && doom_bems[c->bem_idx].alive)
        {
          int dmg = (w->power > 0 ? rnd (w->power) : rnd (6)) + w->wc;
          int shot_type = (w->def_idx == 88) ? 87 : w->def_idx;
          hit_bem (shot_type, y, x, dmg, 0);
          break;
        }
    }
  elapse_time ();
  bems_act ();
}

/* Shared 8-way direction selector matching ACTIONS::select_direction */
static int
select_direction (const char *prompt, int *dx, int *dy)
{
  int ch;
  displaym (prompt);
  ch = get_key ();
  *dx = 0;
  *dy = 0;
  switch (ch)
    {
    case 'h':
    case '4':
    case DOOM_KEY_LEFT:
      *dx = -1;
      *dy = 0;
      return 1;
    case 'l':
    case '6':
    case DOOM_KEY_RIGHT:
      *dx = 1;
      *dy = 0;
      return 1;
    case 'k':
    case '8':
    case DOOM_KEY_UP:
      *dx = 0;
      *dy = -1;
      return 1;
    case 'j':
    case '2':
    case DOOM_KEY_DOWN:
      *dx = 0;
      *dy = 1;
      return 1;
    case 'y':
    case '7':
    case DOOM_KEY_NW:
      *dx = -1;
      *dy = -1;
      return 1;
    case 'u':
    case '9':
    case DOOM_KEY_NE:
      *dx = 1;
      *dy = -1;
      return 1;
    case 'b':
    case '1':
    case DOOM_KEY_SW:
      *dx = -1;
      *dy = 1;
      return 1;
    case 'n':
    case '3':
    case DOOM_KEY_SE:
      *dx = 1;
      *dy = 1;
      return 1;
    default:
      return 0;
    }
}

/* ACTIONS::inspect_something using doom_terrain_long[13] */
void
action_inspect (void)
{
  int dx;
  int dy;
  int nx;
  int ny;
  Cell *c;
  char buf[128];

  if (doom_player.blind)
    {
      displaym ("You can't see anything!");
      return;
    }
  if (!select_direction ("Inspect in which direction (hjklyubn)?", &dx, &dy))
    {
      return;
    }
  nx = doom_player.x + dx;
  ny = doom_player.y + dy;
  if (nx < 0 || nx >= DOOM_MAP_COLS || ny < 0 || ny >= DOOM_MAP_ROWS)
    {
      displaym ("You see solid rock.");
      return;
    }
  c = &doom_maze[ny][nx];
  if (c->bem_idx >= 0 && doom_bems[c->bem_idx].alive)
    {
      Bem *b = &doom_bems[c->bem_idx];
      sprintf (buf, "You see a %s (HP %d/%d).",
               doom_bem_strings[b->def_idx].name, b->hp, b->max_hp);
      displaym (buf);
    }
  else if (c->thing_idx >= 0 && doom_things[c->thing_idx].used)
    {
      char desc[64];
      item_description (&doom_things[c->thing_idx], desc, (int)sizeof (desc));
      sprintf (buf, "You see %s.", desc);
      displaym (buf);
    }
  else if (c->terrain < 13)
    {
      sprintf (buf, "You see %s.", doom_terrain_long[c->terrain]);
      displaym (buf);
    }
  else
    {
      displaym ("You see nothing unusual.");
    }
}

/* ACTIONS::look_around */
void
action_look (void)
{
  Cell *c = &doom_maze[doom_player.y][doom_player.x];
  char buf[128];

  if (doom_player.blind)
    {
      displaym ("You can't see anything!");
      return;
    }
  if (c->thing_idx >= 0 && doom_things[c->thing_idx].used)
    {
      char desc[64];
      item_description (&doom_things[c->thing_idx], desc, (int)sizeof (desc));
      sprintf (buf, "At your feet: %s.", desc);
      displaym (buf);
    }
  else if (c->terrain < 13)
    {
      sprintf (buf, "You are standing on %s.", doom_terrain_short[c->terrain]);
      displaym (buf);
    }
}

/* ACTIONS::throw_item */
void
action_throw (void)
{
  int idx;
  int slot;
  int dx;
  int dy;
  int x;
  int y;
  int last_x;
  int last_y;
  int step;
  int i;
  Thing *t;

  if (doom_player.webbed != 0)
    {
      blurb ("You can't do that while covered with webbing!");
      return;
    }
  idx = prompt_inv_item ("Throw which item (a-z)?");
  if (idx < 0)
    {
      return;
    }
  if (!select_direction ("Throw in which direction (hjklyubn)?", &dx, &dy))
    {
      return;
    }

  slot = doom_player.inv[idx];
  t = &doom_things[slot];
  if (slot == doom_player.wielded_idx)
    {
      doom_player.wielded_idx = -1;
      doom_player.wc = 0;
    }
  if (slot == doom_player.secondary_idx)
    {
      doom_player.secondary_idx = -1;
    }
  if (slot == doom_player.armor_idx)
    {
      doom_player.armor_idx = -1;
      doom_player.ac = 0;
    }
  t->in_inv = 0;
  t->equipped = 0;
  for (i = idx; i < doom_player.inv_count - 1; i++)
    {
      doom_player.inv[i] = doom_player.inv[i + 1];
    }
  doom_player.inv_count--;
  recalc_weight ();

  x = doom_player.x;
  y = doom_player.y;
  last_x = x;
  last_y = y;
  for (step = 0; step < 8; step++)
    {
      Cell *c;
      x += dx;
      y += dy;
      if (x < 0 || x >= DOOM_MAP_COLS || y < 0 || y >= DOOM_MAP_ROWS)
        {
          break;
        }
      c = &doom_maze[y][x];
      if (c->terrain == GLYPH_WALL || c->terrain == GLYPH_DOOR_CLOSED)
        {
          break;
        }
      last_x = x;
      last_y = y;
      if (c->bem_idx >= 0 && doom_bems[c->bem_idx].alive)
        {
          int dmg = rnd (4) + (t->wc > 0 ? t->wc : 1);
          hit_bem (t->def_idx, y, x, dmg, 0);
          break;
        }
    }

  if (doom_maze[last_y][last_x].thing_idx < 0)
    {
      t->x = last_x;
      t->y = last_y;
      doom_maze[last_y][last_x].thing_idx = slot;
      display_cell (last_x, last_y);
    }
  else
    {
      t->used = 0;
    }
  display_stats ();
  elapse_time ();
  bems_act ();
}

/* ACTIONS::disable_trap */
void
action_disable_trap (void)
{
  int dx;
  int dy;
  int nx;
  int ny;
  Cell *c;

  if (!select_direction ("Disable trap in which direction (hjklyubn)?", &dx,
                         &dy))
    {
      return;
    }
  nx = doom_player.x + dx;
  ny = doom_player.y + dy;
  if (nx < 0 || nx >= DOOM_MAP_COLS || ny < 0 || ny >= DOOM_MAP_ROWS)
    {
      return;
    }
  c = &doom_maze[ny][nx];
  if (c->terrain < GLYPH_TRAP1 || c->terrain > GLYPH_TRAP4)
    {
      displaym ("There is no trap there.");
      return;
    }
  if (rnd (20) <= ((doom_player.dex + doom_player.intel) >> 1))
    {
      c->terrain = GLYPH_FLOOR;
      c->feature = 0;
      c->hazard = 0;
      do_bonus (100);
      display_cell (nx, ny);
      displaym ("You successfully disable the trap!");
    }
  else
    {
      displaym ("Oops! You set off the trap!");
      do_damage_cause (rnd (6) + doom_player.region, CAUSE_TRAP, NULL);
    }
  elapse_time ();
  bems_act ();
}

/* ACTIONS::jump */
void
action_jump (void)
{
  int dx;
  int dy;
  int mid_x;
  int mid_y;
  int nx;
  int ny;
  int ox;
  int oy;

  if (doom_player.webbed != 0)
    {
      blurb ("You can't do that while covered with webbing!");
      return;
    }
  if (!select_direction ("Jump in which direction (hjklyubn)?", &dx, &dy))
    {
      return;
    }
  mid_x = doom_player.x + dx;
  mid_y = doom_player.y + dy;
  nx = doom_player.x + dx * 2;
  ny = doom_player.y + dy * 2;
  if (nx < 0 || nx >= DOOM_MAP_COLS || ny < 0 || ny >= DOOM_MAP_ROWS)
    {
      displaym ("You can't jump there.");
      return;
    }
  if (doom_maze[mid_y][mid_x].terrain == GLYPH_WALL
      || doom_maze[mid_y][mid_x].terrain == GLYPH_DOOR_CLOSED
      || doom_maze[ny][nx].terrain == GLYPH_WALL
      || doom_maze[ny][nx].terrain == GLYPH_DOOR_CLOSED
      || doom_maze[ny][nx].bem_idx >= 0)
    {
      displaym ("Your jump is blocked!");
      return;
    }
  ox = doom_player.x;
  oy = doom_player.y;
  doom_player.x = nx;
  doom_player.y = ny;
  update_position (ox, oy);
  special_floor ();
  check_fall ();
  elapse_time ();
  bems_act ();
}

/* ACTIONS::shove */
void
action_shove (void)
{
  int dx;
  int dy;
  int nx;
  int ny;
  int px;
  int py;
  Cell *c;
  Cell *dest;

  if (!select_direction ("Shove in which direction (hjklyubn)?", &dx, &dy))
    {
      return;
    }
  nx = doom_player.x + dx;
  ny = doom_player.y + dy;
  px = nx + dx;
  py = ny + dy;
  if (nx < 0 || nx >= DOOM_MAP_COLS || ny < 0 || ny >= DOOM_MAP_ROWS || px < 0
      || px >= DOOM_MAP_COLS || py < 0 || py >= DOOM_MAP_ROWS)
    {
      return;
    }
  c = &doom_maze[ny][nx];
  if (c->bem_idx < 0 || !doom_bems[c->bem_idx].alive)
    {
      displaym ("There is nothing there to shove.");
      return;
    }
  dest = &doom_maze[py][px];
  if (dest->terrain == GLYPH_WALL || dest->terrain == GLYPH_DOOR_CLOSED
      || dest->bem_idx >= 0)
    {
      displaym ("It won't budge!");
      return;
    }
  if (rnd (20) <= doom_player.str)
    {
      int bidx = c->bem_idx;
      c->bem_idx = -1;
      dest->bem_idx = bidx;
      doom_bems[bidx].x = px;
      doom_bems[bidx].y = py;
      display_cell (nx, ny);
      display_cell (px, py);
      displaym ("You shove it back!");
    }
  else
    {
      displaym ("It resists your shove.");
    }
  elapse_time ();
  bems_act ();
}

/* ACTIONS::remove_item */
void
action_remove (void)
{
  if (doom_player.armor_idx >= 0)
    {
      doom_things[doom_player.armor_idx].equipped = 0;
      doom_player.armor_idx = -1;
      doom_player.ac = 0;
      displaym ("You remove your armor.");
      display_stats ();
    }
  else if (doom_player.suit_idx >= 0)
    {
      doom_things[doom_player.suit_idx].equipped = 0;
      doom_player.suit_idx = -1;
      displaym ("You take off your suit.");
      display_stats ();
    }
  else
    {
      displaym ("You aren't wearing anything to remove.");
    }
}

/* ACTIONS::activate_item */
void
action_activate (void)
{
  int idx;
  int slot;
  Thing *t;
  int i;

  idx = prompt_inv_item ("Activate which item (a-z)?");
  if (idx < 0)
    {
      return;
    }
  slot = doom_player.inv[idx];
  t = &doom_things[slot];
  if (t->def_idx == 11)
    { /* gravbelt */
      doom_player.levitating += 30;
      displaym ("Your gravbelt lifts you off the floor!");
    }
  else if (t->def_idx == 18)
    { /* flare */
      reveal_map ();
      displaym ("The flare illuminates the entire region!");
    }
  else if (t->def_idx == 16)
    { /* infrared goggles */
      doom_player.enhanced_vision += 50;
      displaym ("You activate the infrared goggles.");
    }
  else if (t->def_idx == 0x2d || t->def_idx == 0x2e)
    { /* jaunt belt / teleporter */
      int tries;
      for (tries = 0; tries < 80; tries++)
        {
          int nx = 1 + rund (DOOM_MAP_COLS - 2);
          int ny = 1 + rund (DOOM_MAP_ROWS - 2);
          if (doom_maze[ny][nx].terrain == GLYPH_FLOOR
              && doom_maze[ny][nx].bem_idx < 0)
            {
              int ox = doom_player.x;
              int oy = doom_player.y;
              doom_player.x = nx;
              doom_player.y = ny;
              update_position (ox, oy);
              displaym ("Pop! You jaunt to another location!");
              break;
            }
        }
    }
  else if (t->def_idx == 0x2f)
    { /* magnetometer */
      int y;
      int x;
      int found = 0;
      for (y = 0; y < DOOM_MAP_ROWS; y++)
        {
          for (x = 0; x < DOOM_MAP_COLS; x++)
            {
              if ((doom_maze[y][x].flags & 0x01U) != 0U
                  || doom_maze[y][x].feature != 0)
                {
                  reveal_cell (y, x);
                  found++;
                }
            }
        }
      displaym (found > 0 ? "The magnetometer pings sharply!"
                          : "The magnetometer stays quiet.");
    }
  else if (t->def_idx == 0x30)
    { /* radometer */
      displaym (doom_player.irradiated > 0
                    ? "The radometer clicks furiously!"
                    : "The radometer registers normal background levels.");
    }
  else if (t->def_idx == 0x31)
    { /* repulsor */
      for (i = 0; i < DOOM_MAX_BEMS; i++)
        {
          if (doom_bems[i].alive)
            {
              int dx = doom_bems[i].x - doom_player.x;
              int dy = doom_bems[i].y - doom_player.y;
              if (dx >= -2 && dx <= 2 && dy >= -2 && dy <= 2)
                {
                  jaunt_bem (i);
                }
            }
        }
      displaym ("A pulse of repulsive force radiates outward!");
    }
  else if (t->def_idx == 0x32)
    { /* screamer */
      for (i = 0; i < DOOM_MAX_BEMS; i++)
        {
          if (doom_bems[i].alive)
            {
              doom_bems[i].scared_until = doom_player.turns + rnd (25) + 10;
            }
        }
      displaym ("The screamer emits an ear-splitting shriek!");
    }
  else if (t->def_idx == 0x33)
    { /* scrambler */
      for (i = 0; i < DOOM_MAX_BEMS; i++)
        {
          if (doom_bems[i].alive)
            {
              doom_bems[i].confused_until = doom_player.turns + rnd (20) + 10;
            }
        }
      displaym ("The scrambler fills the air with static!");
    }
  else
    {
      displaym ("You fiddle with it, but nothing obvious happens.");
    }
  elapse_time ();
  bems_act ();
}

void
action_fix_item (void)
{
  int idx;
  Thing *t;
  int orig_hp;

  idx = prompt_inv_item ("Fix which item (a-z)?");
  if (idx < 0)
    {
      return;
    }
  t = &doom_things[doom_player.inv[idx]];
  orig_hp = (int)doom_item_templates[t->def_idx][2]
            | ((int)doom_item_templates[t->def_idx][3] << 8);
  if (t->max_hp >= orig_hp)
    {
      displaym ("That item doesn't need repair.");
      return;
    }
  if (rnd (20) <= ((doom_player.intel + doom_player.dex) >> 1))
    {
      t->max_hp = orig_hp;
      displaym ("You successfully repair the item!");
    }
  else
    {
      displaym ("Your repair attempt fails.");
    }
  elapse_time ();
  bems_act ();
}

void
action_bestow_name (void)
{
  int idx;
  Thing *t;

  idx = prompt_inv_item ("Name which item (a-z)?");
  if (idx < 0)
    {
      return;
    }
  t = &doom_things[doom_player.inv[idx]];
  strncpy (t->custom_name, "named", sizeof (t->custom_name) - 1);
  t->custom_name[sizeof (t->custom_name) - 1] = '\0';
  displaym ("Item tagged.");
}

void
action_examine_container (void)
{
  Cell *c = &doom_maze[doom_player.y][doom_player.x];
  Thing *box;
  int i;
  char buf[96];

  if (c->thing_idx < 0 || !doom_things[c->thing_idx].is_container)
    {
      displaym ("There is no container here.");
      return;
    }
  box = &doom_things[c->thing_idx];
  if (!box->is_open)
    {
      box->is_open = 1;
      displaym ("You open the container.");
    }
  if (box->content_count == 0)
    {
      displaym ("The container is empty.");
      return;
    }
  for (i = 0; i < box->content_count; i++)
    {
      int inner_slot = box->contents[i];
      if (inner_slot >= 0 && doom_things[inner_slot].used)
        {
          char desc[64];
          item_description (&doom_things[inner_slot], desc, (int)sizeof (desc));
          if (can_take_item (doom_things[inner_slot].weight))
            {
              doom_things[inner_slot].in_inv = 1;
              doom_player.inv[doom_player.inv_count++] = inner_slot;
              sprintf (buf, "You take %s from the container.", desc);
              displaym (buf);
            }
          else
            {
              sprintf (buf, "Inside: %s (too heavy to take).", desc);
              displaym (buf);
            }
        }
    }
  box->content_count = 0;
  recalc_weight ();
  display_stats ();
}

void
action_put_in_container (void)
{
  Cell *c = &doom_maze[doom_player.y][doom_player.x];
  Thing *box;
  int idx;
  int slot;
  int i;

  if (c->thing_idx < 0 || !doom_things[c->thing_idx].is_container)
    {
      displaym ("There is no container here.");
      return;
    }
  box = &doom_things[c->thing_idx];
  if (box->content_count >= DOOM_MAX_CONTENTS)
    {
      displaym ("The container is full.");
      return;
    }
  idx = prompt_inv_item ("Put which item in container (a-z)?");
  if (idx < 0)
    {
      return;
    }
  slot = doom_player.inv[idx];
  if (slot == doom_player.wielded_idx)
    {
      doom_player.wielded_idx = -1;
      doom_player.wc = 0;
    }
  if (slot == doom_player.armor_idx)
    {
      doom_player.armor_idx = -1;
      doom_player.ac = 0;
    }
  doom_things[slot].in_inv = 0;
  box->contents[box->content_count++] = slot;
  for (i = idx; i < doom_player.inv_count - 1; i++)
    {
      doom_player.inv[i] = doom_player.inv[i + 1];
    }
  doom_player.inv_count--;
  recalc_weight ();
  displaym ("Placed inside the container.");
  display_stats ();
}

void
action_break_container (void)
{
  Cell *c = &doom_maze[doom_player.y][doom_player.x];
  Thing *box;
  if (c->thing_idx < 0 || !doom_things[c->thing_idx].is_container)
    {
      displaym ("There is no container here to break.");
      return;
    }
  box = &doom_things[c->thing_idx];
  box->is_open = 1;
  displaym ("You smash the container open!");
  action_examine_container ();
  box->used = 0;
  c->thing_idx = -1;
  display_cell (doom_player.x, doom_player.y);
}

void
action_attack (void)
{
  int dx;
  int dy;
  int nx;
  int ny;
  int wtype;
  int dmg;
  Cell *c;
  Thing *w;

  if (!select_direction ("Attack (direction or CANCEL) ", &dx, &dy))
    {
      return;
    }
  nx = doom_player.x + dx;
  ny = doom_player.y + dy;
  if (nx < 0 || nx >= DOOM_MAP_COLS || ny < 0 || ny >= DOOM_MAP_ROWS)
    {
      displaym ("The wall appears to be impervious to your attack");
      return;
    }
  w = (doom_player.wielded_idx >= 0) ? &doom_things[doom_player.wielded_idx]
                                     : NULL;
  wtype = (w != NULL) ? w->def_idx : 0;
  dmg = rnd (4) + doom_player.wc;
  c = &doom_maze[ny][nx];

  if (c->bem_idx >= 0 && doom_bems[c->bem_idx].alive)
    {
      hit_bem (wtype, ny, nx, dmg, 1);
      elapse_time ();
      bems_act ();
      return;
    }

  if (dx == 0 && dy == 0)
    {
      if (c->terrain == GLYPH_PIT)
        {
          displaym ("The large hole in the floor is unimpressed");
        }
      else if (c->terrain == GLYPH_HAZARD)
        {
          displaym ("Splash!");
          displaym ("The fluid wastes churn around a bit ...");
        }
      else if (w == NULL)
        {
          displaym ("You bruise your hand");
          do_damage_cause (1, CAUSE_STUPIDITY, NULL);
        }
      else if (dmg >= 12)
        {
          displaym ("You damage the floor");
        }
      else
        {
          displaym ("The floor appears to be impervious to your attack");
        }
      elapse_time ();
      bems_act ();
      return;
    }

  if (c->terrain == GLYPH_WALL)
    {
      if (w == NULL)
        {
          displaym ("You bruise your hand");
          do_damage_cause (1, CAUSE_STUPIDITY, NULL);
        }
      else
        {
          damage_wall (ny, nx, dmg);
          if (w->max_hp > 0 && rnd (20) == 1)
            {
              w->max_hp -= rnd (3);
              if (w->max_hp <= 0)
                {
                  displaym ("Your weapon shattered on impact!");
                  w->used = 0;
                  doom_player.wielded_idx = -1;
                  doom_player.wc = 0;
                }
              else
                {
                  displaym ("You damaged your weapon!");
                }
            }
        }
    }
  else if (c->terrain == GLYPH_DOOR_CLOSED || c->terrain == GLYPH_DOOR_OPEN)
    {
      if (w == NULL)
        {
          displaym ("You bruise your hand");
          do_damage_cause (1, CAUSE_STUPIDITY, NULL);
        }
      else
        {
          damage_door (ny, nx, dmg);
        }
    }
  else if (c->thing_idx >= 0 && doom_things[c->thing_idx].used)
    {
      Thing *obj = &doom_things[c->thing_idx];
      char desc[64];
      char buf[96];

      item_description (obj, desc, (int)sizeof (desc));
      obj->max_hp -= dmg;
      if (obj->max_hp <= 0)
        {
          sprintf (buf, "The %s crumbles away!", desc);
          displaym (buf);
          obj->used = 0;
          c->thing_idx = -1;
          display_cell (nx, ny);
        }
      else
        {
          sprintf (buf, "You damage the %s", desc);
          displaym (buf);
        }
    }
  else if (c->terrain == GLYPH_PIT)
    {
      displaym ("The hole is not impressed ...");
    }
  else
    {
      displaym ("Splat!");
    }

  elapse_time ();
  bems_act ();
}

void
action_deactivate (void)
{
  int idx;
  Thing *t;

  if (doom_player.inv_count == 0)
    {
      blurb ("You don't have any items!");
      return;
    }
  idx = prompt_inv_item ("Deactivate (a-z)?");
  if (idx < 0)
    {
      return;
    }
  t = &doom_things[doom_player.inv[idx]];

  if (doom_player.confused > 0 && rund (3) == 0)
    {
      displaym ("You fumble with it for awhile with no discernable results");
      elapse_time ();
      bems_act ();
      return;
    }

  if (t->def_idx == 17)
    { /* gravbelt */
      if (doom_player.levitating <= 0)
        {
          displaym ("It isn't currently active");
          return;
        }
      doom_player.levitating = 0;
      displaym ("You settle back to the floor");
      special_floor ();
      check_fall ();
      display_stats ();
    }
  else if (t->def_idx == 16)
    { /* infrared goggles */
      if (doom_player.enhanced_vision <= 0)
        {
          displaym ("It isn't currently active");
          return;
        }
      doom_player.enhanced_vision = 0;
      displaym ("It stops humming");
      display_stats ();
    }
  else if (t->def_idx == 0x2d || t->def_idx == 0x2e || t->def_idx == 0x2f
           || t->def_idx == 0x30 || t->def_idx == 0x31 || t->def_idx == 0x32
           || t->def_idx == 0x33)
    {
      displaym ("It isn't currently active");
    }
  else
    {
      displaym ("Not sure how you'd do that ...");
    }
  elapse_time ();
  bems_act ();
}

void
action_examine_item (void)
{
  int idx;
  Thing *t;
  char desc[64];
  char buf[128];
  int orig_hp;

  if (doom_player.blind != 0)
    {
      blurb ("You can't see well enough to do that!");
      return;
    }
  if (doom_player.inv_count == 0)
    {
      blurb ("You don't have any items!");
      return;
    }
  idx = prompt_inv_item ("Examine (a-z)?");
  if (idx < 0)
    {
      return;
    }
  t = &doom_things[doom_player.inv[idx]];
  item_description (t, desc, (int)sizeof (desc));

  if (t->def_idx == 44)
    {
      sprintf (buf, "It's a MegaTech security badge numbered `%d'",
               (t->power > 0) ? t->power : 1);
      displaym (buf);
    }
  else if (t->def_idx == 45)
    {
      sprintf (buf, "It's a MegaTech keycard embossed with `%c'",
               (t->power >= 'A' && t->power <= 'Z') ? t->power : 'A');
      displaym (buf);
    }
  else if (t->def_idx == 8 || t->def_idx == 9 || t->def_idx == 10)
    {
      sprintf (buf, "It's %s", desc);
      displaym (buf);
      if (t->charges <= 0)
        {
          displaym ("It's empty");
        }
      else
        {
          sprintf (buf, "Loaded with %d gyrojet(s)", t->charges);
          displaym (buf);
        }
    }
  else if (t->def_idx == 88)
    {
      sprintf (buf, "It's %s", desc);
      displaym (buf);
      if (t->charges <= 0)
        {
          displaym ("It's empty");
        }
      else
        {
          sprintf (buf, "Loaded with %d pellet(s)", t->charges);
          displaym (buf);
        }
    }
  else if (t->def_idx == 4 || t->def_idx == 5 || t->def_idx == 6
           || t->def_idx == 7 || t->def_idx == 11 || t->def_idx == 12
           || t->def_idx == 14)
    {
      sprintf (buf, "It's %s", desc);
      displaym (buf);
      if (t->charges > 0)
        {
          sprintf (buf, "... %d charge(s) remaining", t->charges);
          displaym (buf);
        }
      else
        {
          displaym ("... no charges remaining");
        }
    }
  else if (t->def_idx == 27 || t->def_idx == 28 || t->def_idx == 29
           || t->def_idx == 30)
    {
      sprintf (buf, "It's %s", desc);
      displaym (buf);
      sprintf (buf, "A digital readout shows: %d", t->charges);
      displaym (buf);
    }
  else
    {
      sprintf (buf, "Nothing special, just %s", desc);
      displaym (buf);
      if (t->range > 0)
        {
          displaym ("Looks like it can be fired");
        }
      if (t->is_container)
        {
          displaym ("Looks like it can be opened");
        }
      if (t->ac > 0)
        {
          displaym ("Looks like it can be worn");
        }
      if (t->charges > 0)
        {
          sprintf (buf, "%d charge(s) remaining", t->charges);
          displaym (buf);
        }
    }

  orig_hp = (int)doom_item_templates[t->def_idx][2]
            | ((int)doom_item_templates[t->def_idx][3] << 8);
  if (orig_hp > 0 && t->max_hp < orig_hp)
    {
      int pct = (t->max_hp * 100) / orig_hp;
      if (pct >= 75)
        {
          displaym ("It looks mildly battered ...");
        }
      else if (pct >= 50)
        {
          displaym ("It looks somewhat battered ...");
        }
      else if (pct >= 25)
        {
          displaym ("It looks quite battered ...");
        }
      else
        {
          displaym ("It looks extremely battered ...");
        }
    }
  if (rund (10) == 0)
    {
      displaym ("\"Mfg by MegaTech Intl\"");
    }
}

void
action_pause_until_healed (void)
{
  int steps = 0;
  int i;

  if (doom_player.hp >= doom_player.max_hp)
    {
      blurb ("You are already fully healed!");
      return;
    }
  if (doom_player.confused > 0)
    {
      displaym ("You are way too confused to make such a rational decision "
                "...");
      return;
    }
  if (doom_maze[doom_player.y][doom_player.x].terrain == GLYPH_PIT
      || doom_maze[doom_player.y][doom_player.x].terrain == GLYPH_HAZARD)
    {
      displaym ("Nope, too dangerous here ...");
      return;
    }
  for (i = 0; i < DOOM_MAX_BEMS; i++)
    {
      if (doom_bems[i].alive)
        {
          int dx = doom_bems[i].x - doom_player.x;
          int dy = doom_bems[i].y - doom_player.y;
          if (dx >= -3 && dx <= 3 && dy >= -3 && dy <= 3)
            {
              displaym ("Nope, too dangerous here ...");
              return;
            }
        }
    }

  doom_player.resting = 1;
  display_stats ();
  while (doom_player.alive && doom_player.hp < doom_player.max_hp
         && steps < 400)
    {
      int prev_hp = doom_player.hp;
      int danger = 0;
      elapse_time ();
      bems_act ();
      if (doom_player.hp < prev_hp)
        {
          break;
        }
      for (i = 0; i < DOOM_MAX_BEMS; i++)
        {
          if (doom_bems[i].alive)
            {
              int dx = doom_bems[i].x - doom_player.x;
              int dy = doom_bems[i].y - doom_player.y;
              if (dx >= -2 && dx <= 2 && dy >= -2 && dy <= 2)
                {
                  danger = 1;
                  break;
                }
            }
        }
      if (danger)
        {
          break;
        }
      steps++;
    }
  doom_player.resting = 0;
  display_stats ();
}

void
action_empty_item (void)
{
  int idx;
  int dx;
  int dy;
  int nx;
  int ny;
  int i;
  Thing *box;

  if (doom_player.inv_count == 0)
    {
      blurb ("You don't seem to have any equipment!");
      return;
    }
  idx = prompt_inv_item ("Empty (a-z)?");
  if (idx < 0)
    {
      return;
    }
  box = &doom_things[doom_player.inv[idx]];
  if (!select_direction ("... toward (direction) ", &dx, &dy))
    {
      return;
    }
  if (!box->is_container)
    {
      displaym ("It doesn't seem to contain anything ...");
      return;
    }
  if (!box->is_open)
    {
      blurb ("You have to open it first!");
      return;
    }
  if (box->content_count <= 0)
    {
      displaym ("It doesn't seem to contain anything ...");
      return;
    }
  nx = doom_player.x + dx;
  ny = doom_player.y + dy;
  if (nx < 0 || nx >= DOOM_MAP_COLS || ny < 0 || ny >= DOOM_MAP_ROWS
      || doom_maze[ny][nx].terrain == GLYPH_WALL)
    {
      nx = doom_player.x;
      ny = doom_player.y;
    }
  for (i = 0; i < box->content_count; i++)
    {
      int item_slot = box->contents[i];
      if (item_slot >= 0 && doom_things[item_slot].used)
        {
          doom_things[item_slot].x = nx;
          doom_things[item_slot].y = ny;
          doom_things[item_slot].in_inv = 0;
          if (doom_maze[ny][nx].thing_idx < 0)
            {
              doom_maze[ny][nx].thing_idx = item_slot;
            }
        }
    }
  box->content_count = 0;
  display_cell (nx, ny);
  display_stats ();
  elapse_time ();
  bems_act ();
}

void
action_close_item (void)
{
  int idx;
  Thing *t;

  if (doom_player.inv_count == 0)
    {
      blurb ("You don't have anything!");
      return;
    }
  idx = prompt_inv_item ("Close item (container) (a-z)?");
  if (idx < 0)
    {
      return;
    }
  t = &doom_things[doom_player.inv[idx]];
  if (!t->is_container)
    {
      displaym ("You can't close that!");
      return;
    }
  if (!t->is_open)
    {
      displaym ("It's already closed!");
      return;
    }
  t->is_open = 0;
  displaym ("Click!");
  elapse_time ();
  bems_act ();
}

void
action_recharge_object (void)
{
  int dx;
  int dy;
  int nx;
  int ny;
  Cell *c;

  if (!select_direction ("Recharge (direction or CANCEL) ", &dx, &dy))
    {
      return;
    }
  nx = doom_player.x + dx;
  ny = doom_player.y + dy;
  if (nx < 0 || nx >= DOOM_MAP_COLS || ny < 0 || ny >= DOOM_MAP_ROWS)
    {
      displaym ("Nope!");
      return;
    }
  c = &doom_maze[ny][nx];
  if (c->bem_idx >= 0 && doom_bems[c->bem_idx].alive)
    {
      displaym ("It can't be recharged while animate");
      return;
    }
  if (c->thing_idx < 0 || !doom_things[c->thing_idx].used)
    {
      displaym ("Nothing there to recharge!");
      return;
    }
  {
    Thing *obj = &doom_things[c->thing_idx];
    int i;
    int cell_idx = -1;
    for (i = 0; i < doom_player.inv_count; i++)
      {
        Thing *p = &doom_things[doom_player.inv[i]];
        if ((p->def_idx == 27 || p->def_idx == 28) && p->charges > 0)
          {
            cell_idx = i;
            break;
          }
      }
    if (cell_idx < 0)
      {
        displaym ("You have no powercells with charge remaining.");
        return;
      }
    {
      Thing *p = &doom_things[doom_player.inv[cell_idx]];
      int add = (p->charges >= 20) ? 20 : p->charges;
      obj->charges += add;
      p->charges -= add;
      if (p->charges <= 0)
        {
          p->charges = 0;
          p->def_idx = (p->def_idx == 28) ? 30 : 29;
        }
      displaym ("Recharged.");
    }
  }
  elapse_time ();
  bems_act ();
}

void
action_show_time (void)
{
  char buf[128];
  sprintf (buf, "Turns elapsed: %d  |  Mission #%d  |  Credits: %d (Bank: %ld)",
           doom_player.turns, doom_mission, player_credits (),
           doom_player.bank_credits);
  displaym (buf);
}

/* pill/consumable handler matching ACTIONS::eat_item */
void
action_eat_item (void)
{
  int idx;
  int slot;
  Thing *t;
  int eff;
  int i;

  idx = prompt_inv_item ("Eat/quaff which item (a-z)?");
  if (idx < 0)
    {
      return;
    }
  slot = doom_player.inv[idx];
  t = &doom_things[slot];
  if (t->def_idx != 0x25)
    {
      displaym ("You can't eat that!");
      return;
    }

  make_known (t);
  eff = (t->power >= 0 && t->power < DOOM_NUM_PILLS)
            ? (int)doom_pill_effect_map[t->power]
            : 0;

  switch (eff)
    {
    case 0:
    case 33: /* healing */
      doom_player.hp += rnd (12) + 4;
      if (doom_player.hp > doom_player.max_hp)
        {
          doom_player.hp = doom_player.max_hp;
        }
      displaym ("You feel much better!");
      break;
    case 1: /* death */
      displaym ("That tasted lethal!");
      do_damage_cause (doom_player.hp, CAUSE_POISON, NULL);
      break;
    case 2: /* poison */
      doom_player.poisoned += rnd (20) + 10;
      displaym ("You feel sick!");
      break;
    case 3: /* enhance Strength */
      doom_player.str++;
      if (doom_player.str > doom_player.max_str)
        {
          doom_player.max_str = doom_player.str;
        }
      displaym ("You feel stronger!");
      break;
    case 4: /* deplete Strength */
      if (doom_player.str > 3)
        {
          doom_player.str--;
        }
      displaym ("You feel weaker!");
      break;
    case 5: /* invigoration */
      doom_player.con++;
      if (doom_player.con > doom_player.max_con)
        {
          doom_player.max_con = doom_player.con;
        }
      displaym ("You feel invigorated!");
      break;
    case 6: /* debilitation */
      if (doom_player.con > 3)
        {
          doom_player.con--;
        }
      displaym ("You feel debilitated!");
      break;
    case 7: /* manual dexterity */
      doom_player.dex++;
      if (doom_player.dex > doom_player.max_dex)
        {
          doom_player.max_dex = doom_player.dex;
        }
      displaym ("You feel more dexterous!");
      break;
    case 8: /* ineptitude */
      if (doom_player.dex > 3)
        {
          doom_player.dex--;
        }
      displaym ("You feel clumsy!");
      break;
    case 9: /* glamor */
      doom_player.chr++;
      if (doom_player.chr > doom_player.max_chr)
        {
          doom_player.max_chr = doom_player.chr;
        }
      displaym ("You feel more glamorous!");
      break;
    case 10: /* beastliness */
      if (doom_player.chr > 3)
        {
          doom_player.chr--;
        }
      displaym ("You feel beastly!");
      break;
    case 11: /* cleverness */
      doom_player.intel++;
      if (doom_player.intel > doom_player.max_int)
        {
          doom_player.max_int = doom_player.intel;
        }
      displaym ("You feel cleverer!");
      break;
    case 12: /* dimwittedness */
      if (doom_player.intel > 3)
        {
          doom_player.intel--;
        }
      displaym ("You feel dimwitted!");
      break;
    case 13: /* acumen */
      doom_player.wis++;
      if (doom_player.wis > doom_player.max_wis)
        {
          doom_player.max_wis = doom_player.wis;
        }
      displaym ("You feel wiser!");
      break;
    case 14: /* stupidity */
      if (doom_player.wis > 3)
        {
          doom_player.wis--;
        }
      displaym ("You feel stupid!");
      break;
    case 15: /* keen sightedness */
      doom_player.enhanced_vision += rnd (50) + 30;
      displaym ("Your vision sharpens!");
      break;
    case 16: /* blindness */
      doom_player.blind += rnd (30) + 15;
      displaym ("Everything goes dark!");
      break;
    case 17: /* speed */
      doom_player.hasted += rnd (30) + 20;
      displaym ("You feel yourself speeding up!");
      break;
    case 18: /* clumsiness */
      doom_player.clumsy += rnd (30) + 15;
      displaym ("You feel clumsy!");
      break;
    case 19: /* dizziness */
      doom_player.dizzy += rnd (30) + 15;
      displaym ("You feel dizzy!");
      break;
    case 20: /* cure blindness */
      doom_player.blind = 0;
      displaym ("Your eyesight returns");
      display_maze ();
      break;
    case 21: /* cure clumsiness */
      doom_player.clumsy = 0;
      displaym ("You no longer feel clumsy");
      break;
    case 22: /* cure dizziness */
      doom_player.dizzy = 0;
      displaym ("You no longer feel dizzy");
      break;
    case 23: /* neutralize poison */
      doom_player.poisoned = 0;
      displaym ("You no longer feel poisoned");
      break;
    case 24: /* good health */
      doom_player.poisoned = 0;
      doom_player.irradiated = 0;
      doom_player.hp = doom_player.max_hp;
      displaym ("You feel completely healthy!");
      break;
    case 25: /* improved hearing */
      doom_player.enhanced_hearing += rnd (50) + 30;
      displaym ("Your hearing sharpens!");
      break;
    case 26: /* perception */
      displaym ("You suddenly perceive the layout of this region!");
      reveal_map ();
      break;
    case 27: /* antagonism */
      doom_player.beacon += rnd (40) + 20;
      displaym ("You feel like the center of attention!");
      break;
    case 28: /* sleep */
      doom_player.asleep += rnd (10) + 5;
      displaym ("You fall asleep!");
      break;
    case 29: /* disorientation */
      doom_player.confused += rnd (30) + 15;
      displaym ("You feel confused!");
      break;
    case 30: /* cure confusion */
      doom_player.confused = 0;
      displaym ("You no longer feel confused");
      break;
    case 31: /* slowness */
      doom_player.slowed += rnd (30) + 15;
      displaym ("You feel yourself slowing down!");
      break;
    case 32: /* flying */
      doom_player.levitating += rnd (40) + 20;
      displaym ("You begin to float above the floor!");
      break;
    case 34: /* learning */
      boost_level ();
      break;
    case 35: /* regression */
      drop_level ();
      break;
    case 36: /* forgetfulness */
    case 37: /* memory loss */
      memset (doom_pill_known, 0, sizeof (doom_pill_known));
      displaym ("Wait... what were all these pills again?");
      break;
    default:
      displaym ("Nothing obvious happens.");
      break;
    }

  /* Consume 1 pill */
  if (t->count > 1)
    {
      int unit_wt = (t->count > 0) ? (t->weight / t->count) : 1;
      t->count--;
      t->weight -= unit_wt;
    }
  else
    {
      t->used = 0;
      t->in_inv = 0;
      for (i = idx; i < doom_player.inv_count - 1; i++)
        {
          doom_player.inv[i] = doom_player.inv[i + 1];
        }
      doom_player.inv_count--;
    }
  recalc_weight ();
  display_stats ();
  elapse_time ();
  bems_act ();
}

/* Per-caliber weapon reloading (powercells, gyrojet rounds, paint pellets) */
void
action_reload (void)
{
  Thing *w;
  int ammo_idx = -1;
  int is_gyro = 0;
  int is_airgun = 0;
  int is_energy = 0;
  int i;

  if (doom_player.inv_count == 0 || doom_player.wielded_idx < 0)
    {
      blurb ("You aren't wielding a weapon!");
      return;
    }
  if (doom_player.webbed != 0)
    {
      blurb ("You can't do that while covered with webbing!");
      return;
    }
  w = &doom_things[doom_player.wielded_idx];
  if (w->def_idx == 8 || w->def_idx == 9 || w->def_idx == 10)
    {
      is_gyro = 1;
    }
  else if (w->def_idx == 88)
    {
      is_airgun = 1;
    }
  else if (w->def_idx == 4 || w->def_idx == 5 || w->def_idx == 6
           || w->def_idx == 7 || w->def_idx == 11 || w->def_idx == 12
           || w->def_idx == 14 || w->def_idx == 16)
    {
      is_energy = 1;
    }
  else
    {
      displaym ("That weapon doesn't need reloading.");
      return;
    }

  for (i = 0; i < doom_player.inv_count; i++)
    {
      Thing *c = &doom_things[doom_player.inv[i]];
      if (is_gyro && c->def_idx == 31 && c->count > 0)
        {
          ammo_idx = i;
          break;
        }
      if (is_airgun && c->def_idx == 87 && c->count > 0)
        {
          ammo_idx = i;
          break;
        }
      if (is_energy && (c->def_idx == 27 || c->def_idx == 28) && c->charges > 0)
        {
          ammo_idx = i;
          break;
        }
    }

  if (ammo_idx < 0)
    {
      if (is_gyro)
        {
          displaym ("You have no gyrojet rounds to load.");
        }
      else if (is_airgun)
        {
          displaym ("You have no paint pellets to load.");
        }
      else
        {
          displaym ("You have no powercells with charge remaining.");
        }
      return;
    }

  {
    Thing *ammo = &doom_things[doom_player.inv[ammo_idx]];
    if (is_gyro || is_airgun)
      {
        int add = (ammo->count >= 10) ? 10 : ammo->count;
        w->charges += add;
        ammo->count -= add;
        if (ammo->count <= 0)
          {
            ammo->used = 0;
            ammo->in_inv = 0;
            for (i = ammo_idx; i < doom_player.inv_count - 1; i++)
              {
                doom_player.inv[i] = doom_player.inv[i + 1];
              }
            doom_player.inv_count--;
          }
        recalc_weight ();
        displaym (is_gyro ? "Gyrojet magazine loaded."
                          : "Air gun loaded with paint pellets.");
      }
    else
      {
        int add = (ammo->charges >= 20) ? 20 : ammo->charges;
        w->charges += add;
        ammo->charges -= add;
        if (ammo->charges <= 0)
          {
            ammo->charges = 0;
            ammo->def_idx = (ammo->def_idx == 28) ? 30 : 29;
          }
        displaym ("Weapon recharged.");
      }
  }
  display_stats ();
  elapse_time ();
  bems_act ();
}

void
action_stairs_up (void)
{
  if (doom_maze[doom_player.y][doom_player.x].terrain != GLYPH_STAIRS_UP)
    {
      displaym ("There are no stairs going up here.");
      return;
    }
  go_up ();
}

void
action_stairs_down (void)
{
  if (doom_maze[doom_player.y][doom_player.x].terrain != GLYPH_STAIRS_DOWN)
    {
      displaym ("There are no stairs going down here.");
      return;
    }
  go_down ();
}

void
action_open_door (void)
{
  int dx;
  int dy;
  if (doom_maze[doom_player.y][doom_player.x].thing_idx >= 0
      && doom_things[doom_maze[doom_player.y][doom_player.x].thing_idx]
             .is_container)
    {
      action_examine_container ();
      return;
    }
  for (dy = -1; dy <= 1; dy++)
    {
      for (dx = -1; dx <= 1; dx++)
        {
          int nx = doom_player.x + dx;
          int ny = doom_player.y + dy;
          if (nx >= 0 && nx < DOOM_MAP_COLS && ny >= 0 && ny < DOOM_MAP_ROWS)
            {
              if (doom_maze[ny][nx].terrain == GLYPH_DOOR_CLOSED)
                {
                  doom_maze[ny][nx].terrain = GLYPH_DOOR_OPEN;
                  display_cell (nx, ny);
                  displaym ("You open the door.");
                  return;
                }
            }
        }
    }
  displaym ("There is no closed door nearby.");
}

void
action_close_door (void)
{
  int dx;
  int dy;
  for (dy = -1; dy <= 1; dy++)
    {
      for (dx = -1; dx <= 1; dx++)
        {
          int nx = doom_player.x + dx;
          int ny = doom_player.y + dy;
          if (nx >= 0 && nx < DOOM_MAP_COLS && ny >= 0 && ny < DOOM_MAP_ROWS)
            {
              if (doom_maze[ny][nx].terrain == GLYPH_DOOR_OPEN)
                {
                  doom_maze[ny][nx].terrain = GLYPH_DOOR_CLOSED;
                  display_cell (nx, ny);
                  displaym ("You close the door.");
                  return;
                }
            }
        }
    }
  displaym ("There is no open door nearby.");
}
