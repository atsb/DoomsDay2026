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
 * Introduction screens and display font table.
 */

#include "doom.h"

const char doom_font_ascii[24] = " ~#DO0<>^^^o^.@++++--||";

const char *const doom_greetings[] = {
  "                                DoomsDay 2000",
  "",
  "It came in the Spring of the year of our Lord 2000 AD, the doom that "
  "mankind",
  "had justly feared for so long.  Upon the once great nations of the earth "
  "rained",
  "chemical, biological, and nuclear terror so devastating in its effect, that "
  "it",
  "laid waste to every strategic, industrial, and cultural center existing on "
  "the",
  "face of the globe.  Two billion people died in the holocaust.  One billion "
  "more",
  "died soon after from disease, starvation, and hopeless terror.",
  "",
  "And then came the invader.  And it was not Man.  Although the war had "
  "mankind's",
  "baser nature (avarice, paranoia, suspicion, fear, and the hunger for power) "
  "as",
  "its seedling, it had been nurtured by intruders from a far distant galaxy "
  "until",
  "the time proved ripe for conquest.  A conquest against which no force could",
  "stand, for militant forces no longer existed in the aftermath of this",
  "terrible war.  By June the last vestige of human resistance was "
  "obliterated.",
  "",
  "But yet there was hope!  For small groups of individuals banded together "
  "during",
  "the successive months to carry on the struggle, to reclaim the proud but "
  "war",
  "torn world that had once been theirs.  Many such bands were routed out and",
  "slaughtered by the aliens.  Others flourished, silently, as they rebuilt a",
  "technological foundation for a counter offensive ...",
  "\f",
  "           Your mission, whether or not you decide to accept it ...",
  "",
  "",
  "You are a member of Operation Thunderbolt.  Your mission is to recover what "
  "is",
  "believed to be a working prototype of a revolutionary leap in offensive "
  "weapons",
  "technology: an anti-matter bomb.  Partially documented in a recently "
  "recovered",
  "ultra-top-secret Joint Chiefs of Staff report, its light-weight tactical "
  "design",
  "was evidently being seriously considered as a means of defeating the "
  "invaders,",
  "irrespective of the toll in human life, just three days before the Cheyenne",
  "Mountain stronghold was destroyed by aliens.",
  "",
  "The L.A.M.B. (as it was known by insiders) is thought to be secreted in the",
  "underground research labs of MegaTech International, beneath the southern "
  "tip of",
  "the Appalachian mountains near the Tennessee/Georgia border.  Find it and "
  "return",
  "to Nova Base Alpha as quickly as possible - a QuickLift will zone you in as "
  "you",
  "exit the MegaTech facility.  Our fabrication units will be standing by.",
  "",
  "You MUST succeed in this mission.  The aliens have begun a comprehensive",
  "campaign to exterminate our remaining rebel bases.  But under no, repeat NO",
  "circumstances are you to permit yourself, or any of your squad, to be "
  "captured",
  "for interrogation.  Each of you will be given a small black pill.",
  "\f",
  "          Unfortunately, you encounter an enemy patrol en route ...",
  "",
  "",
  "... and only YOU survived.  Retreating with your life, and little else, you",
  "barely manage to locate the shattered remains of the research lab.  After",
  "several days of harried investigation, with interludes of hunting for food "
  "and",
  "avoiding alien predators that hunted YOU as food, you finally dig your way "
  "into",
  "the basement complex ... and discover that it is inhabited!",
  "",
  "All manner of strangely mutated creatures live within the sheltering ruin,",
  "creatures distorted by the gene-wrenching effects of the war, and creatures",
  "brought to Earth by the alien invaders.",
  "",
  "And as you begin your perilous journey downward, you begin to see signs of",
  "recent exploration by sentient creatures, and begin to suspect that here,",
  "too, the aliens have come - the aliens with their ubiquitous metal "
  "servants.",
  "",
  "Then you find the message.  Scrawled with grime and blood across a section "
  "of",
  "flooring by an unsteady hand are words that tell you all too clearly that "
  "the",
  "invader is here:",
  "",
  "                         Beware of the Zytts!",
  "\f"
};

const char *const doom_second_greeting[] = {
  "                                DoomsDay 2000",
  "",
  "                             Your Second Mission",
  "",
  "",
  "Rebel commando units recently intercepted dispatches enroute to the alien's",
  "European Headquarters.  Analysis of the data-cubes yielded information both",
  "astoundingly fortuitous, yet spine-tinglingly ominous:  a BroodMother has",
  "taken lair in the depths of the MegaTech complex!",
  "",
  "Your assignment is simple - Search and Destroy.  The \"Queen\" Zytt must "
  "NOT",
  "be given a chance to hatch her brood or North America will be inundated by",
  "aliens, possibly negating any chance of a successful counter-offensive this",
  "decade.   Once again, the future of humankind is in your hands.",
  "",
  "You will be re-equiped and supplied with a squad of androids; they are, of",
  "course, expendable.  The QuickLift will return you to the drop zone as soon",
  "as your preparations are completed.",
  "",
  "Good Luck, all our prayers go with you ...",
  "\f"
};
