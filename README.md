# Bigger Quest Journal

An SKSE plugin for Skyrim SE / AE that raises how many objectives the quest journal keeps.

## The problem

Skyrim keeps at most **3000** entries in the player's journal list (the game setting `iMaxQuestObjectives`). When a new
objective appears and the list is longer than that, the game removes the oldest quest's entries, so old quests disappear
from the Journal. Characters played for years run into this.

The setting cannot be changed in Skyrim.ini: unlike every setting around it, its name has no `:Section` part, so no ini
line reaches it. This plugin finds it by name in the game's INI setting collection and sets it.

Checked in SkyrimSE.exe 1.6.1170: PlayerCharacter function 40510 (RVA 0x737cd0) adds the entry, then compares the list's
count with the setting (value at RVA 0x20140f8, Address Library id 381548) and drops the front quest's entries.

## Settings

- F1 menu (SKSE Menu Framework): **Bigger Quest Journal > Settings**, a slider from 3000 to 100000, and how many entries
  are in use now. The choice is saved in `Documents\My Games\Skyrim Special Edition\SKSE\BiggerQuestJournal\BiggerQuestJournal.ini`.
- Default: `Data\SKSE\Plugins\BiggerQuestJournal.ini`, `iMaxQuestObjectives=20000` (3000 to 1000000).
- Log: `Documents\My Games\Skyrim Special Edition\SKSE\BiggerQuestJournal.log`

## Quests that already left the journal

Their own saved data still has their objectives. ReSaver Plus (117 or newer) puts them back: Save check >
"Put back ... lost journal entries". Entries of earlier runs of repeating (radiant) quests cannot come back: the save no
longer has them.

## Requirements

SKSE, Address Library for SKSE Plugins. SKSE Menu Framework for the F1 menu (optional; the ini works without it).

## Building

CMake + MSVC with CommonLibSSE-NG (`C:/dllmaker/CommonLibSSE-NG` or the `CommonLibSSEPath_NG` environment variable).

By tonycubed2. SKSE Menu Framework header: see `src/SKSEMenuFramework_LICENSE.txt`.
