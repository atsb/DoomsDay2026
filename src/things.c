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
 * Item generation, identification, pills, and energy management.
 */

#include <stdio.h>
#include <string.h>
#include "doom.h"

int doom_mission = 1;
unsigned char doom_pill_effect_map[DOOM_NUM_PILLS];
unsigned char doom_pill_known[DOOM_NUM_PILLS];
unsigned char doom_item_known[138];

void
create_pills (void)
{
  unsigned char used[DOOM_NUM_PILLS];
  int i;
  int eff;

  memset (used, 0, sizeof (used));
  memset (doom_pill_known, 0, sizeof (doom_pill_known));
  memset (doom_pill_effect_map, 0, sizeof (doom_pill_effect_map));
  memset (doom_item_known, 0, sizeof (doom_item_known));

  /* Slot 1 is always effect 0 (starting healing/food pill) */
  doom_pill_effect_map[1] = 0;
  used[1] = 1;

  for (eff = 1; eff <= 38; eff++)
    {
      int slot = rund (DOOM_NUM_PILLS);
      while (used[slot])
        {
          slot++;
          if (slot >= DOOM_NUM_PILLS)
            {
              slot = 0;
            }
        }
      doom_pill_effect_map[slot] = (unsigned char)eff;
      used[slot] = 1;
    }

  for (i = 0; i < DOOM_NUM_PILLS; i++)
    {
      if (!used[i])
        {
          int r = rnd (38);
          if (r == 0x21)
            {
              r = 0x22;
            }
          doom_pill_effect_map[i] = (unsigned char)r;
        }
    }
}

void
make_known (const Thing *t)
{
  if (t == NULL)
    {
      return;
    }
  if (t->def_idx == 0x25)
    {
      int p = t->power;
      if (p >= 0 && p < DOOM_NUM_PILLS && !doom_pill_known[p])
        {
          doom_pill_known[p] = 1;
          do_bonus (50);
        }
    }
  else if (t->def_idx >= 0 && t->def_idx < 138)
    {
      if (!doom_item_known[t->def_idx])
        {
          doom_item_known[t->def_idx] = 1;
          do_bonus (150);
        }
    }
}

int
can_take_item (int weight_to_add)
{
  if (doom_player.inv_count >= DOOM_MAX_INV)
    {
      return 0;
    }
  if (doom_player.wt + weight_to_add > doom_player.str * 10)
    {
      return 0;
    }
  return 1;
}

void
item_description (const Thing *t, char *out, int out_sz)
{
  if (t == NULL || out_sz <= 0)
    {
      return;
    }
  if (t->def_idx == 0x25)
    {
      int p = t->power;
      if (p >= 0 && p < DOOM_NUM_PILLS)
        {
          if (doom_pill_known[p])
            {
              int eff = (int)doom_pill_effect_map[p];
              if (eff == 0)
                {
                  sprintf (out, "a %spill of healing", doom_pill_colors[p]);
                }
              else if (eff >= 1 && eff <= DOOM_NUM_PILL_EFF)
                {
                  sprintf (out, "a %spill of %s", doom_pill_colors[p],
                           doom_pill_effects[eff - 1]);
                }
              else
                {
                  sprintf (out, "a %spill", doom_pill_colors[p]);
                }
            }
          else
            {
              sprintf (out, "a %spill", doom_pill_colors[p]);
            }
          return;
        }
    }
  if (t->def_idx >= 0 && t->def_idx < doom_thing_count)
    {
      if (t->charges > 0)
        {
          sprintf (out, "%s [%d]", doom_thing_defs[t->def_idx].name,
                   t->charges);
        }
      else
        {
          sprintf (out, "%s", doom_thing_defs[t->def_idx].name);
        }
    }
  else
    {
      sprintf (out, "unknown object");
    }
}

/* Drain charges on active worn powered gear */
void
expend_energy (void)
{
  if (doom_player.suit_idx >= 0)
    {
      Thing *s = &doom_things[doom_player.suit_idx];
      if (s->charges > 0)
        {
          s->charges--;
          if (s->charges == 0)
            {
              displaym ("Your powered gear runs out of energy!");
            }
        }
    }
}

static int
read_s16 (const unsigned char *p)
{
  int v = (int)p[0] | ((int)p[1] << 8);
  if (v & 0x8000)
    {
      v -= 0x10000;
    }
  return v;
}

static int
read_s8 (unsigned char b)
{
  return (b & 0x80U) ? ((int)b - 256) : (int)b;
}

int
new_object_type (int level)
{
  int lvl;
  int idx;

  if (rund (50) == 0)
    {
      if (rund (5) == 0)
        {
          lvl = level + rnd (3);
        }
      else
        {
          lvl = level + 1;
        }
    }
  else
    {
      lvl = level;
    }

  if (lvl > 15 && doom_mission <= 1 && rund (50) != 0)
    {
      lvl = 15;
    }

  if (lvl < 0)
    {
      lvl = 0;
    }

  if (lvl < 5)
    {
      idx = rund (doom_obj_level_counts[lvl]);
      return (int)doom_obj_spawn_table[idx];
    }
  if (lvl < 26)
    {
      int lo_tier = lvl - (lvl / 5) - 1;
      int lo = doom_obj_level_counts[lo_tier];
      int hi = doom_obj_level_counts[lvl];
      idx = lo + rnd (hi - lo) - 1;
      return (int)doom_obj_spawn_table[idx];
    }
  idx = rund (doom_obj_level_counts[25]);
  return (int)doom_obj_spawn_table[idx];
}

/* .
 * Allocates a Thing slot from doom_things[], copies exact 24-byte template
 * from doom_item_templates[obj_type], rolls stack count & armor variance. */
int
create_object (int level, int obj_type)
{
  int slot = -1;
  int i;
  const unsigned char *tpl;
  Thing *t;

  (void)level;
  if (obj_type < 0 || obj_type >= doom_thing_count)
    {
      obj_type = 0;
    }
  for (i = 0; i < DOOM_MAX_THINGS; i++)
    {
      if (!doom_things[i].used)
        {
          slot = i;
          break;
        }
    }
  if (slot < 0)
    {
      return -1;
    }

  tpl = doom_item_templates[obj_type];
  t = &doom_things[slot];
  memset (t, 0, sizeof (*t));
  t->def_idx = (int)tpl[0];
  t->subtype = (int)tpl[1];
  t->max_hp = read_s16 (&tpl[2]);
  t->ac = read_s8 (tpl[4]);
  t->wc = read_s8 (tpl[5]);
  t->power = read_s16 (&tpl[6]);
  t->count = read_s16 (&tpl[8]);
  t->value = read_s16 (&tpl[10]);
  t->weight = read_s16 (&tpl[12]);
  t->size = read_s16 (&tpl[14]);
  t->range = read_s16 (&tpl[16]);
  t->charges = read_s16 (&tpl[18]);
  t->flags1 = tpl[20];
  t->flags2 = tpl[21];
  t->used = 1;

  /* Roll stack count and scale weight */
  if (t->count > 0)
    {
      t->count = rnd (t->count);
      t->weight = t->weight * t->count;
    }

  /* Armor/wearable variance */
  if ((t->flags1 & 0x04U) != 0U && t->ac != 0)
    {
      if ((t->flags1 & 0x40U) == 0U && t->def_idx != 0x47)
        {
          if (rund (20) == 0)
            {
              t->weight += rnd (10);
            }
          else if (rund (20) == 0)
            {
              t->weight -= rnd (10);
              if (t->weight <= 0)
                {
                  t->weight = 1;
                }
            }
        }
      if (rund (20) == 0)
        {
          if (rund (10) != 0)
            {
              t->ac += 1;
            }
          else
            {
              t->ac += rnd (3);
            }
        }
      else if (rund (20) == 0)
        {
          if (rund (10) != 0)
            {
              t->ac -= 1;
            }
          else
            {
              t->ac -= rnd (3);
            }
          if (t->ac < 0)
            {
              t->ac = 0;
            }
        }
    }

  /* Special item initialization */
  if (t->def_idx == 0x25)
    {
      /* Pill: random effect 0..49 */
      t->power = rund (50);
    }
  else if (t->def_idx == 0x27)
    {
      /* Energy cell / battery: rnd(200) charges */
      t->charges = rnd (200);
    }
  else if (t->def_idx == 0x3f)
    {
      t->power = rnd (5);
    }

  return slot;
}
