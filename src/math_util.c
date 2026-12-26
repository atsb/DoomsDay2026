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
 * Random number generator and shuffle table.
 */

#include <stdlib.h>
#include "doom.h"

unsigned int doom_init_seed = 0U;
int doom_last_rand = 0;

static unsigned long rand2_seed = 1UL; /* , initial value 0x1 */
static int rtable[DOOM_RAND_TABLE_SZ];

int
rand2 (void)
{
  rand2_seed = rand2_seed * 1103515245UL + 12345UL;
  return (int)((rand2_seed / 65536UL) % 32768UL);
}

void
randi (void)
{
  int i;

  srand (doom_init_seed);
  for (i = 0; i < DOOM_RAND_TABLE_SZ; i++)
    {
      rtable[i] = rand2 ();
    }
}

int
rund (int n)
{
  int idx;
  int val;

  if (n == 0)
    {
      blurb ("[ Random number generation error ]");
      doom_last_rand = 0;
      return 0;
    }
  idx = rand () % DOOM_RAND_TABLE_SZ;
  val = rtable[idx];
  rtable[idx] = rand2 ();
  doom_last_rand = val % n;
  return doom_last_rand;
}

int
rnd (int n)
{
  int idx;
  int val;

  if (n == 0)
    {
      blurb ("[ Random number generation error ]");
      doom_last_rand = 1;
      return 1;
    }
  idx = rand () % DOOM_RAND_TABLE_SZ;
  val = rtable[idx];
  rtable[idx] = rand2 ();
  doom_last_rand = (val % n) + 1;
  return doom_last_rand;
}
