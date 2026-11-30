# Tasks: m13-superunique-mechanics (owner 2026-11-30 22:25; commit after each green step)

## 1. Spike (done, owner-reviewed live)
- [x] 1.1 `.arpg test marker` (area-trigger scale patch, explosion helpers), Core/GroundShapes 11 shapes + FillCircle, unit tests

## 2. Core rules (unit tests)
- [x] 2.1 Hit circles 5% smaller (HitCircles), damage = 90% current health (companion 50%), stun cap 2 s
- [x] 2.2 Per-Superunique picks: 2 shapes (one interruptible, one not), 2 targeted skills from the pool (by id, stable)

## 3. Server
- [x] 3.1 Hook `ArpgHooks::CastTime` in Spell::prepare (carrier spells cast `Arpg.Mechanic.CastMs`)
- [x] 3.2 Monsters/Mechanics: start (face + cast carrier at the player, markers), interrupt detection (carrier SpellScript
      AfterCast), end (explosion mix + hit inside 95% circles), cooldown, events; SQL spell_script_names
- [x] 3.3 Skill pool table (targeted skills + level-60 stuns <= 2 s), 2 per Superunique + the stun from 60
- [x] 3.4 `.arpg superunique mechanic <char> <shape> [interruptible]` (tests / owner), `.arpg test marker` kept

## 4. ArpgUI
- [x] 4.1 Mechanics.lua: countdown, banner, sounds (ARPGM lines)

## 5. Tests and docs
- [x] 5.1 GM test 73-mechanics (hit inside, miss outside, interrupt cancels, non-interruptible fires, companion half)
- [x] 5.2 SPEC, CODEMAP, OWNER-CHECKS, PROGRESS; full run; commit; archive
