// Procedural Combat Scars - Voices: the optional add-on's plugin, made from ..\lines.tsv (0.9.27)
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// ESLs (680 lines each) with only the remarks people make about the player's wounds: a quest that holds them (0x800), one topic a line, and the list of
// those topics in the order of lines.tsv (0x801), which the DLL reads. The DLL chooses who speaks and what, and makes them say it
// (ObjectReference.Say): the game then plays the voice of their voice type, moves their lips and shows its own subtitle. Without the
// add-on, the DLL shows the same words in text. Also writes ..\..\src\RemarkLines.h, so the DLL and the plugin never disagree.
// Usage: dotnet run -c Release (from this folder). Master: Skyrim.esm only.
using Mutagen.Bethesda;
using Mutagen.Bethesda.Plugins;
using Mutagen.Bethesda.Skyrim;
using Mutagen.Bethesda.Plugins.Records;

string PluginOf(int part) => part == 0 ? "ProceduralCombatScars - Voices.esp" : $"ProceduralCombatScars - Voices {part + 1}.esp";
const string P = "PCSV_";
string[] kinds = { "fresh", "burn", "poison", "bandage", "face", "veteran", "reply",
    // 0.9.38
    "light", "deep", "leg", "arm", "body", "back", "head", "beast", "frost", "shock", "acid", "infected", "healing", "bruise", "again", "dragonborn",
    "guard", "soldier", "follower", "inn", "trade", "healer", "mock", "dislike", "kind", "friend", "spouse", "housecarl", "admire", "reply_mock",
    // 0.9.39: what struck
    "arrow", "blade", "axe", "blunt",
    // 0.9.42: in a fight
    "foe", "foe_hard", "ally", "ally_hard",
    // 0.9.44: an enemy the player has just wounded
    "hurt", "hurt_hard",
    // 0.9.45: an enemy who gives up, or runs; a follower wounded (mate_you: by the player); about one wound (RemarkAbout.h: said word for word)
    "yield", "flee", "mate", "mate_hard", "mate_you", "about" };
// 0.9.39: what a line may ask (its 4th column), as bits
string[] needs = { "bleeds", "leg", "arm", "head", "blade", "axe", "arrow", "hammer", "fist", "hooves", "steel", "bite", "claws", "scars", "smith", "apothecary", "goods", "home", "inside", "outside", "town", "snow", "nord",
    // 0.9.42: in a fight: 4 open wounds or more, less than a third of the health left
    "many", "weak",
    // 0.9.44: the spell that made it
    "fire", "frost", "shock" };
uint Bits(string[] r, bool not) => r.Length < 4 ? 0u : r[3].Split(' ', StringSplitOptions.RemoveEmptyEntries).Where(w => w.StartsWith('!') == not).Aggregate(0u, (b, w) =>
    Array.IndexOf(needs, w.TrimStart('!')) is var i && i >= 0 ? b | 1u << i : throw new Exception($"lines.tsv: unknown condition {w}"));
// --header: only RemarkLines.h, the plugins left as they are (their voices are being made, or only a condition has changed)
var headerOnly = args.Contains("--header");
const int PerPlugin = 680;  // three records a line: an ESL holds 2046
string Cap(string k) => string.Concat(k.Split('_').Select(w => char.ToUpper(w[0]) + w[1..]));

var here = AppContext.BaseDirectory;
var voices = Path.GetFullPath(Path.Combine(here, "..", "..", "..", ".."));  // bin\Release\net10.0 -> voices
if (!File.Exists(Path.Combine(voices, "lines.tsv")))
    voices = Directory.GetCurrentDirectory() is var cwd && File.Exists(Path.Combine(cwd, "..", "lines.tsv")) ? Path.GetFullPath(Path.Combine(cwd, "..")) : throw new Exception("lines.tsv not found");

var rows = File.ReadAllLines(Path.Combine(voices, "lines.tsv"))
    .Where(l => l.Length > 0 && !l.StartsWith('#'))
    .Select(l => l.Split('\t'))
    .ToList();
foreach (var r in rows)
{
    if (r.Length is not (3 or 4)) throw new Exception($"lines.tsv: three or four columns a row: {string.Join(" | ", r)}");
    if (!kinds.Contains(r[0])) throw new Exception($"lines.tsv: unknown kind {r[0]}");
    if (r[1].Length > 110) throw new Exception($"lines.tsv: too long: {r[1]}");
}

Emotion EmotionOf(string k) => k switch
{
    "fresh" or "poison" or "beast" or "ally" or "ally_hard" or "hurt_hard" or "yield" or "flee" or "mate_hard" => Emotion.Fear,
    "deep" or "infected" or "acid" => Emotion.Disgust,
    "mock" or "admire" => Emotion.Happy,
    "dislike" or "foe" or "foe_hard" or "hurt" or "mate_you" => Emotion.Anger,
    "kind" or "friend" or "spouse" => Emotion.Sad,
    _ => Emotion.Neutral
};
// the folder is kept: the voices already made are in it
var outDir = Path.Combine(voices, "out", "ProceduralCombatScars - Voices");
var count = new Dictionary<string, int>();
var parts = (rows.Count + PerPlugin - 1) / PerPlugin;
for (int part = 0; part < (headerOnly ? 0 : parts); ++part)
{
    var pluginName = PluginOf(part);
    var suffix = part == 0 ? "" : $"{part + 1}";
    var mod = new SkyrimMod(ModKey.FromFileName(pluginName), SkyrimRelease.SkyrimSE);
    mod.ModHeader.Flags |= SkyrimModHeader.HeaderFlag.Small;
    mod.ModHeader.Author = "nozarashi001";
    mod.ModHeader.Description = "Procedural Combat Scars - Voices: the voiced remarks people make about your wounds. Optional; needs Procedural Combat Scars.";
    var quest = mod.Quests.AddNew(P + "Remarks" + suffix);
    if (quest.FormKey.ID != 0x800) throw new Exception("the quest must be 0x800");
    quest.Name = "";
    quest.Flags = Quest.Flag.StartGameEnabled;
    quest.Priority = 50;
    var list = mod.FormLists.AddNew(P + "Lines" + suffix);
    if (list.FormKey.ID != 0x801) throw new Exception("the list of lines must be 0x801 (the DLL reads it)");

    foreach (var r in rows.Skip(part * PerPlugin).Take(PerPlugin))
    {
        count[r[0]] = count.GetValueOrDefault(r[0]) + 1;
        var name = P + Cap(r[0]) + count[r[0]];
        var b = mod.DialogBranches.AddNew(name + "Branch");
        b.Quest.SetTo(quest);
        b.Flags = DialogBranch.Flag.TopLevel;
        b.Category = DialogBranch.CategoryType.Player;
        var t = mod.DialogTopics.AddNew(name);
        t.Quest.SetTo(quest);
        t.Name = "";
        t.Branch.SetTo(b);
        t.Category = DialogTopic.CategoryEnum.Topic;
        t.Subtype = DialogTopic.SubtypeEnum.Custom;
        t.SubtypeName = new RecordType("CUST");  // SNAM: Mutagen leaves it empty and the game crashes at load (Household Talks)
        t.Priority = 50;
        b.StartingTopic.SetTo(t);
        var info = new DialogResponses(mod.GetNextFormKey(), SkyrimRelease.SkyrimSE);
        info.Responses.Add(new DialogResponse { Text = r[1], ResponseNumber = 1, Emotion = EmotionOf(r[0]) });
        info.Flags = new DialogResponseFlags { Flags = 0 };
        info.FavorLevel = FavorLevel.None;
        info.Conditions.Add(new ConditionFloat { Data = new IsInDialogueWithPlayerConditionData(), ComparisonValue = 0, CompareOperator = CompareOperator.EqualTo });
        t.Responses.Add(info);
        list.Items.Add(t.FormKey);
    }
    if (mod.EnumerateMajorRecords().Max(r => r.FormKey.ID) > 0xFFF) throw new Exception("too many records for an ESL plugin");

    Directory.CreateDirectory(outDir);
    mod.BeginWrite.ToPath(Path.Combine(outDir, pluginName)).WithNoLoadOrder().Write();
    var written = SkyrimMod.CreateFromBinaryOverlay(Path.Combine(outDir, pluginName), SkyrimRelease.SkyrimSE);
    uint masters = (uint)written.ModHeader.MasterReferences.Count;
    Directory.CreateDirectory(Path.Combine(outDir, "SEQ"));
    File.WriteAllBytes(Path.Combine(outDir, "SEQ", Path.ChangeExtension(pluginName, ".seq")), BitConverter.GetBytes((masters << 24) | quest.FormKey.ID));

    Console.WriteLine($"{pluginName}: {mod.EnumerateMajorRecords().Count()} records (last 0x{mod.EnumerateMajorRecords().Max(r => r.FormKey.ID):X}), masters: {string.Join(", ", written.ModHeader.MasterReferences.Select(m => m.Master.FileName))}");
}

// the DLL's side: the same lines, in the same order
string Esc(string s) => s.Replace("\\", "\\\\").Replace("\"", "\\\"");
var h = new System.Text.StringBuilder();
h.Append("// Procedural Combat Scars - the remarks' lines. Written by plugin\\voices\\gen\\Program.cs from plugin\\voices\\lines.tsv: do not edit by hand.\n");
h.Append("// Row i is the voice add-on's topic i (its list 0x801).\n#pragma once\n\nnamespace PCS::Remarks\n{\n");
h.Append("\tenum Kind : int\n\t{\n" + string.Join("", kinds.Select(k => $"\t\tk{Cap(k)},\n")) + "\t\tkKinds\n\t};\n");
h.Append("\tenum Need : unsigned\n\t{\n" + string.Join("", needs.Select((n, i) => $"\t\tkAsks{Cap(n)} = 1u << {i},\n")) + "\t};\n");
h.Append("\tstruct LineRow\n\t{\n\t\tKind        kind;\n\t\tconst char* en;\n\t\tconst char* fr;\n\t\tunsigned    yes = 0, no = 0;  // Need: all of these, none of those\n\t};\n");
h.Append("\tinline constexpr LineRow kLines[]{\n");
foreach (var r in rows)
    h.Append($"\t\t{{ k{Cap(r[0])}, \"{Esc(r[1])}\", \"{Esc(r[2])}\"{(r.Length > 3 ? ", " + Bits(r, false) + "u, " + Bits(r, true) + "u" : "")} }},\n");
h.Append("\t};\n\tinline constexpr const char* kVoicePlugins[]{ " + string.Join(", ", Enumerable.Range(0, parts).Select(p => $"\"{PluginOf(p)}\"")) + " };\n\tinline constexpr int      kPerPlugin = " + PerPlugin + ";\n\tinline constexpr unsigned kVoiceList = 0x801;\n}\n");
var header = Path.GetFullPath(Path.Combine(voices, "..", "src", "RemarkLines.h"));
File.WriteAllText(header, h.ToString(), new System.Text.UTF8Encoding(false));

Console.WriteLine($"{rows.Count} lines, {parts} plugin(s)");
Console.WriteLine($"wrote {header}");
