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
 * Interactive facilities, warrens, and floor traps.
 */

#include <stdio.h>
#include "doom.h"

#define ITEM_CREDITS 0x1a

static int
find_credits_inv_idx (void)
{
  int i;
  for (i = 0; i < doom_player.inv_count; i++)
    {
      if (doom_things[doom_player.inv[i]].def_idx == ITEM_CREDITS)
        {
          return i;
        }
    }
  return -1;
}

int
player_credits (void)
{
  int idx = find_credits_inv_idx ();
  if (idx < 0)
    {
      return 0;
    }
  return doom_things[doom_player.inv[idx]].count;
}

int
spend_credits (int amount)
{
  int idx = find_credits_inv_idx ();
  int i;
  Thing *t;

  if (amount <= 0)
    {
      return 1;
    }
  if (idx < 0)
    {
      return 0;
    }
  t = &doom_things[doom_player.inv[idx]];
  if (t->count < amount)
    {
      return 0;
    }
  t->count -= amount;
  if (t->count == 0)
    {
      t->used = 0;
      t->in_inv = 0;
      for (i = idx; i < doom_player.inv_count - 1; i++)
        {
          doom_player.inv[i] = doom_player.inv[i + 1];
        }
      doom_player.inv_count--;
    }
  return 1;
}

void
add_credits (int amount)
{
  int idx;
  if (amount <= 0)
    {
      return;
    }
  idx = find_credits_inv_idx ();
  if (idx >= 0)
    {
      doom_things[doom_player.inv[idx]].count += amount;
      return;
    }
  if (doom_player.inv_count < DOOM_MAX_INV)
    {
      int slot = create_object (1, ITEM_CREDITS);
      if (slot >= 0)
        {
          doom_things[slot].in_inv = 1;
          doom_things[slot].count = amount;
          doom_things[slot].weight = 0;
          doom_player.inv[doom_player.inv_count++] = slot;
        }
    }
}

void
place_fountain (Thing *fountain_obj)
{
  int ans;

  displaym ("You have found a water fountain");
  ans = choice ("Take a drink (d), or ignore it (i)? ", 'd', 'i');
  if (ans != 'd')
    {
      return;
    }

  if (fountain_obj == NULL || fountain_obj->power <= 0)
    {
      displaym ("It seems to be out of water");
      return;
    }

  if (rnd (10) > fountain_obj->max_hp)
    {
      if (rund (2) != 0)
        {
          displaym ("The water dribbles out onto the floor");
        }
      else
        {
          displaym ("It seems to be out of water");
        }
      return;
    }

  switch (rund (3))
    {
    case 0:
      displaym ("Glug glug glug!");
      break;
    case 1:
      displaym ("Slurp!");
      break;
    default:
      displaym ("Tastes clean and refreshing ...");
      break;
    }

  if (doom_player.dizzy > 0)
    {
      displaym ("You no longer feel dizzy");
      doom_player.dizzy = 0;
    }
  if (doom_player.confused > 0)
    {
      displaym ("You no longer feel confused");
      doom_player.confused = 0;
    }
  if (doom_player.vulnerable)
    {
      doom_player.vulnerable = 0;
      displaym ("You no longer feel vulnerable");
      display_stats ();
    }
  fountain_obj->power--;
}

void
place_autodoc (void)
{
  int ans;
  char buf[80];

  displaym ("You have found an AutoDoc");
  ans = choice ("Go in (g), or ignore it (i)? ", 'g', 'i');
  if (ans != 'g')
    {
      return;
    }
  if (doom_player.blind)
    {
      displaym ("You stumble about and fail to find a way in ...");
      return;
    }

  create_help_window ();
  begin_batch_display ();
  display_help_text (" Citizen's Auto-Doctor ");
  display_help_text ("");
  sprintf (buf, "Credits on hand: %d", player_credits ());
  display_help_text (buf);
  display_help_text ("  w) Heal wounds        ( 1 credit )");
  display_help_text ("  h) Cure ailments      ( 5 credits)");
  display_help_text ("  s) Restore attributes (10 credits)");
  display_help_text ("  c) Complete overhaul  (15 credits)");
  display_help_text ("  i) Leave AutoDoc");
  end_batch_display ();

  displaym ("Your request (w,h,s,c): ");
  ans = get_key ();
  delete_help_window ();

  if (ans == 'w')
    {
      if (!spend_credits (1))
        {
          displaym ("Insufficient credits.");
          return;
        }
      doom_player.hp = doom_player.max_hp;
      displaym ("Your wounds are completely healed.");
    }
  else if (ans == 'h')
    {
      if (!spend_credits (5))
        {
          displaym ("Insufficient credits.");
          return;
        }
      doom_player.blind = 0;
      doom_player.dizzy = 0;
      doom_player.confused = 0;
      doom_player.poisoned = 0;
      doom_player.irradiated = 0;
      doom_player.clumsy = 0;
      displaym ("Your ailments have been cured.");
    }
  else if (ans == 's')
    {
      if (!spend_credits (10))
        {
          displaym ("Insufficient credits.");
          return;
        }
      doom_player.str = doom_player.max_str;
      doom_player.dex = doom_player.max_dex;
      doom_player.con = doom_player.max_con;
      doom_player.intel = doom_player.max_int;
      doom_player.wis = doom_player.max_wis;
      doom_player.chr = doom_player.max_chr;
      displaym ("Your attributes have been restored.");
    }
  else if (ans == 'c')
    {
      if (!spend_credits (15))
        {
          displaym ("Insufficient credits.");
          return;
        }
      doom_player.hp = doom_player.max_hp;
      doom_player.blind = 0;
      doom_player.dizzy = 0;
      doom_player.confused = 0;
      doom_player.poisoned = 0;
      doom_player.irradiated = 0;
      doom_player.clumsy = 0;
      doom_player.str = doom_player.max_str;
      doom_player.dex = doom_player.max_dex;
      doom_player.con = doom_player.max_con;
      doom_player.intel = doom_player.max_int;
      doom_player.wis = doom_player.max_wis;
      doom_player.chr = doom_player.max_chr;
      displaym ("Complete medical overhaul finished.");
    }
  display_stats ();
}

/* PLACES::bank */
void
place_bank (void)
{
  int ans;
  char buf[128];

  displaym ("You have found a First National Bank terminal");
  sprintf (buf,
           "Hand: %d, Account: %ld. Deposit (d), Withdraw (w), or Leave (l)?",
           player_credits (), doom_player.bank_credits);
  displaym (buf);
  ans = get_key ();
  if (ans == 'd')
    {
      int c = player_credits ();
      if (c > 0 && spend_credits (c))
        {
          doom_player.bank_credits += (long)c;
          displaym ("Credits deposited.");
        }
      else
        {
          displaym ("You have no credits to deposit.");
        }
    }
  else if (ans == 'w')
    {
      if (doom_player.bank_credits > 0L)
        {
          int amt = (doom_player.bank_credits > 100L)
                        ? 100
                        : (int)doom_player.bank_credits;
          doom_player.bank_credits -= (long)amt;
          add_credits (amt);
          displaym ("Credits withdrawn.");
        }
      else
        {
          displaym ("Your account is empty.");
        }
    }
}

/* PLACES::vendomatic */
void
place_vendomatic (void)
{
  int ans;
  int obj_type = -1;
  int cost = 0;

  displaym ("You have found a Vending Machine");
  displaym (
      "Buy: (1) Healing Pill [5cr], (2) Powercell [10cr], (3) Blaster [25cr]?");
  ans = get_key ();
  if (ans == '1')
    {
      obj_type = 0x25;
      cost = 5;
    }
  else if (ans == '2')
    {
      obj_type = 7;
      cost = 10;
    }
  else if (ans == '3')
    {
      obj_type = 4;
      cost = 25;
    }
  else
    {
      return;
    }

  if (!spend_credits (cost))
    {
      displaym ("Insufficient credits.");
      return;
    }
  if (doom_player.inv_count < DOOM_MAX_INV)
    {
      int slot = create_object (doom_player.region, obj_type);
      if (slot >= 0)
        {
          if (obj_type == 0x25)
            {
              doom_things[slot].power = 1; /* healing */
            }
          doom_things[slot].in_inv = 1;
          doom_player.inv[doom_player.inv_count++] = slot;
          doom_player.wt += doom_things[slot].weight;
          displaym ("Thank you for your patronage!");
          display_stats ();
        }
    }
}

/* PLACES::transmat */
void
place_transmat (void)
{
  int ch;
  int target;

  displaym ("Good day, Citizen. Enter destination region (1-9) or CANCEL:");
  ch = get_key ();
  if (ch >= '1' && ch <= '9')
    {
      target = ch - '0';
      save_current_region ();
      load_region (target);
      doom_player.x = doom_regions[target - 1].up_x;
      doom_player.y = doom_regions[target - 1].up_y;
      display_stats ();
      display_maze ();
      update_position (doom_player.x, doom_player.y);
      displaym ("TransMat transport complete.");
    }
}

void
place_stargate (void)
{
  int ans;

  if (doom_player.intel > 17 || doom_item_known[0x4f])
    {
      displaym ("You have found a StarGate");
      doom_item_known[0x4f] = 1;
    }
  else
    {
      displaym ("You have found a very large unknown device");
    }

  ans = choice ("Use it (u), or ignore it (i)? ", 'u', 'i');
  if (ans != 'u')
    {
      return;
    }
  if (doom_player.blind)
    {
      displaym (
          "You fumble with it for a moment, but nothing seems to happen ...");
      return;
    }
  if (doom_mission < 2)
    {
      displaym ("Nothing seems to happen");
      return;
    }

  doom_item_known[0x4f] = 1;
  displaym (
      "Scintillating veils of light suddenly appear and englobe you as ...");
  displaym (
      "... a great throbbing sound begins to resonate from the StarGate ...");

  if (doom_player.suit_idx < 0
      || doom_things[doom_player.suit_idx].def_idx != 0x4c
      || doom_things[doom_player.suit_idx].charges <= 0)
    {
      displaym ("... but before much else can happen you succumb to oxygen "
                "starvation ...");
      do_damage_cause (doom_player.hp, CAUSE_SUFFOCATED, NULL);
      return;
    }

  if (doom_mission < 3)
    {
      displaym ("... but after a few moments the sounds and lights die down "
                "again ...");
    }
  else
    {
      displaym ("... and after a few moments there is a sudden crackle of "
                "energy ...");
      displaym ("... but nothing else of interest happens");
    }
}

void
zummm_trap (void)
{
  int diff = doom_player.region;
  int dmg;

  displaym ("Zummmmmmmmm!");
  dmg = (diff + 1) * rnd (10);
  if (diff < 15 && dmg > 100)
    {
      dmg = 100;
    }
  else if (diff < 21 && dmg > 150)
    {
      dmg = 150;
    }
  if (dmg > doom_player.max_hp)
    {
      dmg = doom_player.max_hp - 1;
    }
  if (dmg < 1)
    {
      dmg = 1;
    }
  do_damage_cause (dmg, CAUSE_TRAP, NULL);
}

/* PLACES::spring_trap */
void
spring_trap (void)
{
  Cell *c = &doom_maze[doom_player.y][doom_player.x];
  int t = rund (7);

  c->feature = 0;
  c->terrain = GLYPH_TRAP1;
  display_cell (doom_player.x, doom_player.y);

  switch (t)
    {
    case 0:
      zummm_trap ();
      break;
    case 1:
      displaym ("A dart shoots out from the wall!");
      do_damage_cause (rnd (6) + doom_player.region, CAUSE_TRAP, NULL);
      break;
    case 2:
      c->terrain = GLYPH_TRAP3;
      display_cell (doom_player.x, doom_player.y);
      displaym ("An OmniFlow Lattice releases a cloud of poisonous gas!");
      doom_player.poisoned += rnd (15) + 5;
      break;
    case 3:
      displaym ("The floor gives way beneath you!");
      make_pit (doom_player.y, doom_player.x);
      check_fall ();
      break;
    case 4:
      c->terrain = GLYPH_TRAP2;
      display_cell (doom_player.x, doom_player.y);
      doom_player.levitating += rnd (15) + 5;
      displaym ("A MegaTech Floater Pad lifts you off the floor!");
      break;
    case 5:
      c->terrain = GLYPH_TRAP4;
      display_cell (doom_player.x, doom_player.y);
      displaym ("You step on a MegaTech Jaunt Plate!");
      {
        int tries;
        for (tries = 0; tries < 60; tries++)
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
                break;
              }
          }
      }
      break;
    default:
      displaym ("You tripped a silent security sensor!");
      security_alert ();
      break;
    }
}

void
special_floor (void)
{
  Cell *c = &doom_maze[doom_player.y][doom_player.x];
  if (c->terrain == GLYPH_HAZARD)
    {
      displaym ("You step into a hazardous pool!");
      do_damage_cause (rnd (3), CAUSE_TRAP, NULL);
    }
  else if (c->feature != 0)
    {
      spring_trap ();
    }
}

void
place_librarian (void)
{
  int i;
  int identified = 0;

  displaym ("You have found a MegaTech Information Librarian");
  if (!spend_credits (10))
    {
      displaym ("Identification service requires 10 credits.");
      return;
    }
  for (i = 0; i < doom_player.inv_count; i++)
    {
      make_known (&doom_things[doom_player.inv[i]]);
      identified++;
    }
  displaym (identified > 0
                ? "All items in your pack have been cataloged and identified."
                : "You have nothing to identify.");
}

void
place_generator (void)
{
  int i;
  displaym ("You have found a small power generator");
  for (i = 0; i < doom_player.inv_count; i++)
    {
      Thing *t = &doom_things[doom_player.inv[i]];
      if (t->range > 0 || t->def_idx == 7 || t->def_idx == 0x27
          || t->def_idx == 0x4c)
        {
          t->charges += 25;
        }
    }
  displaym ("Your energy equipment hums as it recharges.");
}

void
place_outlet (void)
{
  int i;
  displaym ("You plug your gear into the wall power outlet.");
  if (rund (10) == 0)
    {
      displaym ("BZZZT! A power surge shocks you!");
      do_damage_cause (rnd (10) + 2, CAUSE_ELECTROCUTED, NULL);
      return;
    }
  for (i = 0; i < doom_player.inv_count; i++)
    {
      Thing *t = &doom_things[doom_player.inv[i]];
      if (t->def_idx == 7 || t->def_idx == 0x27)
        {
          t->charges += 50;
        }
    }
  displaym ("Powercells recharged.");
}

void
place_center (void)
{
  displaym ("You access the MegaTech Security & Operations Center.");
  doom_alert_active = 0;
  reveal_map ();
  displaym ("Security alert cleared and region map downloaded.");
}

void
enter_warren (void)
{
  int target = 29 + rund (6);
  if (target > DOOM_REGION_PLANS)
    {
      target = DOOM_REGION_PLANS;
    }
  displaym ("You crawl through the hole into a dark Warren ...");
  save_current_region ();
  load_region (target);
  doom_player.x = doom_regions[target - 1].up_x;
  doom_player.y = doom_regions[target - 1].up_y;
  display_stats ();
  display_maze ();
  update_position (doom_player.x, doom_player.y);
}

void
leave_warren (void)
{
  displaym ("You crawl back out of the Warren.");
  save_current_region ();
  load_region (1);
  doom_player.x = doom_regions[0].up_x;
  doom_player.y = doom_regions[0].up_y;
  display_stats ();
  display_maze ();
  update_position (doom_player.x, doom_player.y);
}

void
action_use_place (void)
{
  Cell *c = &doom_maze[doom_player.y][doom_player.x];
  if (c->terrain == GLYPH_SPECIAL)
    {
      if (doom_player.region >= 29)
        {
          leave_warren ();
        }
      else
        {
          enter_warren ();
        }
      return;
    }
  if ((c->flags & 0x08U) != 0U)
    {
      switch ((char)c->hazard)
        {
        case 'B':
          place_bank ();
          return;
        case 'T':
          place_transmat ();
          return;
        case 'L':
          place_librarian ();
          return;
        case '=':
          place_stargate ();
          return;
        case ':':
          place_outlet ();
          return;
        case '*':
          place_center ();
          return;
        default:
          break;
        }
    }
  if (c->thing_idx >= 0 && doom_things[c->thing_idx].used)
    {
      Thing *t = &doom_things[c->thing_idx];
      if (t->is_container)
        {
          action_examine_container ();
          return;
        }
      if (t->def_idx == 8)
        {
          place_autodoc ();
          return;
        }
      if (t->def_idx == 9)
        {
          place_vendomatic ();
          return;
        }
      if (t->def_idx == 15)
        {
          place_generator ();
          return;
        }
      if (t->def_idx == 0x4f)
        {
          place_stargate ();
          return;
        }
      if (t->def_idx == 0x3b)
        {
          place_fountain (t);
          return;
        }
    }
  displaym ("There is no usable facility here.");
}
