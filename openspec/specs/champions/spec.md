# champions Specification

## Purpose
TBD - created by archiving change m3-champions-superuniques. Update Purpose after archive.

## Requirements

### Requirement: Champion power follows the player's level band
Champions and Superuniques SHALL take their level offset, health and damage multipliers, monster-affix count and minion count
from the `arpg_monster_band` row for the player's level, and SHALL never be below the player's level.

#### Scenario: Fresh character meets a Champion
- WHEN a level 5 character is near a newly spawned Champion
- THEN the Champion is level 5 with 2.0x health, 1.15x damage, exactly 1 soft monster affix and 1 minion

#### Scenario: Endgame Champion
- WHEN a level 90 character is near a newly spawned Champion
- THEN the Champion is level 90 (capped) with 3.0x health, 1.5x damage and exactly 2 monster affixes

### Requirement: Monster affixes unlock by level and never one-shot
Monster affixes SHALL only appear from their unlock level (soft 1, Enchanted 15, Arcane Caster 25), with at most one Enchanted
affix per Champion, and affix damage SHALL be a share of the player's max health, always less than the player's max health.

#### Scenario: No explosion below 15
- WHEN a Champion spawns for a level 12 character
- THEN its affix is one of Extra Strong, Extra Fast or Stoneskin

#### Scenario: Death explosion is a share of health
- WHEN a Fire Enchanted Champion dies next to a level 40 character with 100,000 max health
- THEN the explosion deals 25,000 damage

### Requirement: Kills restore health and power
A Champion kill SHALL restore `orb_pct` (20%) of the killer's max health and max power, a Superunique kill 40%.

#### Scenario: Health orb
- WHEN a character at 30% health kills a Champion
- THEN the character is at 50% health right after the kill

### Requirement: Champion and Superunique drops follow a level table
Every Champion or Superunique kill SHALL drop one item per real player in reach whose quality is drawn from that kind's
table at the player's level: green / blue / Unique percentages set at levels (default Superunique 1:90/9/1, 50:80/15/5,
90:70/20/10; Champion 1:95/5/0, 50:90/9/1, 90:80/15/5) and interpolated linearly between them (fractional rates). A Unique
SHALL come as a base of its slot that becomes the Unique on pickup (a Superunique's own Unique, else a random one). There
SHALL be no bad-luck counter for these kills.

#### Scenario: Interpolated rates
- WHEN the player is level 70
- THEN a Superunique drops green 75%, blue 17.5%, Unique 7.5% (unit test droptable_interpolates_fractional_rates)

#### Scenario: Forced outcomes
- WHEN the table is set to a single point "1:0/100/0" (or "1:0/0/100") and a Champion / Superunique is killed
- THEN the corpse holds one blue (or a Unique base) and the kill event says drop=blue (drop=unique) (GM tests 30, 31)

#### Scenario: No counter
- WHEN a Superunique is killed without a Unique
- THEN no per-character miss counter changes (the kill event has no misses=)
