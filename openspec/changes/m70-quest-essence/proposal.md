# m70-quest-essence
Why (owner 2026-12-29): "quest rewards in terms of items are rather dung ... perhaps we can award salvaged essence on quest completion
including repeatable quests. This way players can grab the gear they want down the line. 10 per quest seems good?" Then: "agreed with
your suggestion, build it and back-grant for the chars as suggested".

Scope
- 10 Salvaged Essence for every quest a real player hands in (`Arpg.Quest.Essence`); full bags: by mail.
- Dailies, weeklies and monthlies always pay. Other repeatables (187 in the world, some ask for one vendor item or nothing) pay once
  a day each, until the daily reset (`Arpg.Quest.EssenceRepeatDaily`).
- Back pay once per character at its next login: 10 x quests on its done list (`Arpg.Quest.EssenceBackPay`; Ranira 319 = 3,190).
- Lead-in quests the server credits by itself pay nothing from now on (the back pay cannot tell them apart and counts them).
Not in scope: essence prices, bots.
