# m40-shield-guard design
- Two core hooks (`ArpgHooks.h`): `BlockChance` (Unit::GetUnitBlockChance before the "no block while casting" rule, and
  Player::UpdateBlockPercentage for the character sheet) and `CritTaken` (end of Unit::GetUnitCriticalChance).
- `Character/ShieldGuard.cpp`: who has it, the two hooks, the magic reduction (UnitScript, spell hits and periodic ticks).
- The off-hand must hold a shield: the core's own check accepts any off-hand item once a class can block.
- Stunned characters still cannot block. The core's level penalty (1.5% per level of the monster above you) stays.
- The character sheet follows shield, spec and config changes within a second (compared once a second).
- "Monster" = a creature no player owns or controls. Pets, bots and players are not affected.
- Average melee: (1 - 0.25 x 0.30) / 1.05 = 0.88.
