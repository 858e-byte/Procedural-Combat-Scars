Procedural Combat Scars 0.9.52 - test build for Grudgeborn (with the API)
=========================================================================

This build is Procedural Combat Scars 0.9.52 plus the API for other SKSE plugins, which Grudgeborn uses. The API is not in
the main file. Install it in place of Procedural Combat Scars (not next to it).

Needs: SKSE, Address Library, Community Shaders (or Bottled / Open / Rogue Shaders), Core Impact Framework.
First install: clear the shader cache once in the Community Shaders menu and let it compile everything. Coming from the
0.9.25, 0.9.42 or 0.9.49 test build: nothing to clear.

Since the 0.9.42 test build
---------------------------
The API is unchanged (version 1, same CombatScarsAPI.h): nothing to rebuild on your side.
 - far fewer hitches in big fights; the small one at each bandage or balm should be gone too (not tried in game yet);
 - wounded enemies move slower and hit weaker, and one nearly dead may give up or run away for three days of the game.
   An actor kept with Keep() never gives up nor runs away because of this mod: how a nemesis ends is up to your mod. He is still
   slowed and weakened by his wounds; the player can turn this off in the mod's menu;
 - enemies speak when they are wounded (text; voices are a separate add-on);
 - an option, off by default: only bosses, dragons and much stronger enemies wound the player;
 - the settings changed in the menu are saved by themselves, in a file of their own (ProceduralCombatScars_User.ini) that an
   update leaves as it is;
 - up to 256 marks on the player, if chosen (96 by default);
 - the menu's labels and buttons are no longer cut;
 - a disease caught elsewhere no longer stops a wound from getting infected.

Since the 0.9.25 test build
---------------------------
All the mod's own work since then is in: remarks, infections and dirt, faster healing for vampires and werewolves, slings
and splints, veterans with old scars, and more. For the API, two things to know:
 - some bandits, guards and soldiers now bear old scars from the start: listeners are not told of those;
 - the pace of healing of a kept actor (a vampire's, for example) is saved with him, even one made in game.
This version has not been tried in game with the API yet: that is what this test is for.

The API
-------
CombatScarsAPI.h, next to this file, is the header to include (MIT licensed, that file only). How to use it is at its
top. In short, once the game's data is loaded:

    auto* scars = CombatScarsAPI::Request();   // nullptr: Combat Scars not installed, or too old
    scars->Keep(actor, true);                  // his scars stay with him, in the save
    scars->AddWound(actor, CombatScarsAPI::Kind::kCut, CombatScarsAPI::Place::kEye, 2.0f, true);
    scars->CountMarks(actor, &onHead);
    scars->AddListener(OnMark);                // told of every new mark

Call it from the game's main thread (an SKSE task, a Papyrus native, an event sink).

What to check
-------------
The log is Documents\My Games\Skyrim Special Edition\SKSE\ProceduralCombatScars.log

 1. Request: Request() returns non-null. Log: "api: asked for by another plugin (version 1)".
    GetVersion() returns 0x000934 (0.9.52).
 2. Keep: Keep(actor, true) on a nemesis. Log: "api: <formID> kept". IsKept() then returns true.
 3. AddWound on a loaded actor: the wound shows on his skin. Log: "api: a wound on <formID> (...): made".
    Try a few kinds and places (kEye, kFace, kArm...). With a helmet or armour over the place, it returns false
    ("no bare skin there"): try another place.
 4. AddWound on an actor not loaded: returns true. Log: "... waits for him to be loaded"; the wound appears
    when he is next loaded.
 5. Save, quit to desktop, reload: the kept actor keeps his scars, waiting wounds still come.
    Log at save and load: "save: N kept by other plugins, M with wounds waiting".
 6. CountMarks: matches what is on him; o_onHead counts the head's.
 7. Listener: called once for each new mark, from a blow in a fight (fromAPI false) and from AddWound (fromAPI true).
 8. Settings: with scars turned off for people in the mod's menu, AddWound returns false and nothing is made.
 9. Without Grudgeborn: a save made with this build loads with the main file 0.9.52 (the API's data is skipped).
10. Nearly dead: a kept actor low on health keeps fighting; the log never says "yields" or "runs" for him.

Please send the log and a few screenshots if something does not work.

Source
------
The source of this test build (GPL-3.0-or-later; version 0.9.52, plus the API) is on
https://github.com/858e-byte/Procedural-Combat-Scars , branch release/0.9.25-grudgeborn
