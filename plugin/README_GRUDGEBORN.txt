Procedural Combat Scars 0.9.25 - test build for Grudgeborn (with the API)
=========================================================================

This build is the Nexus release 0.9.25 plus the API for other SKSE plugins. The API is not in the build published on
Nexus: it is made for this test only. Install it in place of Procedural Combat Scars (not next to it).

Needs: SKSE, Address Library, Community Shaders (or Bottled / Open / Rogue Shaders), Core Impact Framework.
After installing, clear the shader cache once in the Community Shaders menu and let it compile everything.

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
    GetVersion() returns 0x000919 (0.9.25).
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
 9. Without Grudgeborn: a save made with this build loads with the Nexus 0.9.25 (the API's data is skipped).

Please send the log and a few screenshots if something does not work.

Source
------
The source of this test build (GPL-3.0-or-later; the same as the Nexus release, plus the API) is on
https://github.com/858e-byte/Test-build . The mod as published on Nexus: https://github.com/858e-byte/Procedural-Combat-Scars
