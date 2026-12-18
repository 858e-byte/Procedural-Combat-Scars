// Procedural Combat Scars - Voices: the optional add-on's plugin, made from ..\lines.tsv (0.9.27)
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// An ESL with only the remarks people make about the player's wounds: a quest that holds them (0x800), one topic a line, and the list of
// those topics in the order of lines.tsv (0x801), which the DLL reads. The DLL chooses who speaks and what, and makes them say it
// (ObjectReference.Say): the game then plays the voice of their voice type, moves their lips and shows its own subtitle. Without the
// add-on, the DLL shows the same words in text. Also writes ..\..\src\RemarkLines.h, so the DLL and the plugin never disagree.
// Usage: dotnet run -c Release (from this folder). Master: Skyrim.esm only.
using Mutagen.Bethesda;
using Mutagen.Bethesda.Plugins;
using Mutagen.Bethesda.Skyrim;
using Mutagen.Bethesda.Plugins.Records;

const string PluginName = "ProceduralCombatScars - Voices.esp";
const string P = "PCSV_";
string[] kinds = { "fresh", "burn", "poison", "bandage", "face", "veteran", "reply" };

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
    if (r.Length != 3) throw new Exception($"lines.tsv: three columns a row: {string.Join(" | ", r)}");
    if (!kinds.Contains(r[0])) throw new Exception($"lines.tsv: unknown kind {r[0]}");
    if (r[1].Length > 110) throw new Exception($"lines.tsv: too long: {r[1]}");
}

var mod = new SkyrimMod(ModKey.FromFileName(PluginName), SkyrimRelease.SkyrimSE);
mod.ModHeader.Flags |= SkyrimModHeader.HeaderFlag.Small;
mod.ModHeader.Author = "nozarashi001";
mod.ModHeader.Description = "Procedural Combat Scars - Voices: the voiced remarks people make about your wounds. Optional; needs Procedural Combat Scars.";
var quest = mod.Quests.AddNew(P + "Remarks");
if (quest.FormKey.ID != 0x800) throw new Exception("the quest must be 0x800");
quest.Name = "";
quest.Flags = Quest.Flag.StartGameEnabled;
quest.Priority = 50;
var list = mod.FormLists.AddNew(P + "Lines");
if (list.FormKey.ID != 0x801) throw new Exception("the list of lines must be 0x801 (the DLL reads it)");

var count = new Dictionary<string, int>();
foreach (var r in rows)
{
    count[r[0]] = count.GetValueOrDefault(r[0]) + 1;
    var name = P + char.ToUpper(r[0][0]) + r[0][1..] + count[r[0]];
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
    info.Responses.Add(new DialogResponse { Text = r[1], ResponseNumber = 1, Emotion = r[0] == "fresh" || r[0] == "poison" ? Emotion.Fear : Emotion.Neutral });
    info.Flags = new DialogResponseFlags { Flags = 0 };
    info.FavorLevel = FavorLevel.None;
    info.Conditions.Add(new ConditionFloat { Data = new IsInDialogueWithPlayerConditionData(), ComparisonValue = 0, CompareOperator = CompareOperator.EqualTo });
    t.Responses.Add(info);
    list.Items.Add(t.FormKey);
}
if (mod.EnumerateMajorRecords().Max(r => r.FormKey.ID) > 0xFFF) throw new Exception("too many records for an ESL plugin");

var outDir = Path.Combine(voices, "out", "ProceduralCombatScars - Voices");
if (Directory.Exists(outDir)) Directory.Delete(outDir, true);
Directory.CreateDirectory(outDir);
mod.BeginWrite.ToPath(Path.Combine(outDir, PluginName)).WithNoLoadOrder().Write();
var written = SkyrimMod.CreateFromBinaryOverlay(Path.Combine(outDir, PluginName), SkyrimRelease.SkyrimSE);
uint masters = (uint)written.ModHeader.MasterReferences.Count;
Directory.CreateDirectory(Path.Combine(outDir, "SEQ"));
File.WriteAllBytes(Path.Combine(outDir, "SEQ", Path.ChangeExtension(PluginName, ".seq")), BitConverter.GetBytes((masters << 24) | quest.FormKey.ID));

// the DLL's side: the same lines, in the same order
string Esc(string s) => s.Replace("\\", "\\\\").Replace("\"", "\\\"");
var h = new System.Text.StringBuilder();
h.Append("// Procedural Combat Scars - the remarks' lines. Written by plugin\\voices\\gen\\Program.cs from plugin\\voices\\lines.tsv: do not edit by hand.\n");
h.Append("// Row i is the voice add-on's topic i (its list 0x801).\n#pragma once\n\nnamespace PCS::Remarks\n{\n");
h.Append("\tenum Kind : int\n\t{\n" + string.Join("", kinds.Select(k => $"\t\tk{char.ToUpper(k[0])}{k[1..]},\n")) + "\t\tkKinds\n\t};\n");
h.Append("\tstruct LineRow\n\t{\n\t\tKind        kind;\n\t\tconst char* en;\n\t\tconst char* fr;\n\t};\n");
h.Append("\tinline constexpr LineRow kLines[]{\n");
foreach (var r in rows)
    h.Append($"\t\t{{ k{char.ToUpper(r[0][0])}{r[0][1..]}, \"{Esc(r[1])}\", \"{Esc(r[2])}\" }},\n");
h.Append("\t};\n\tinline constexpr char kVoicePlugin[] = \"" + PluginName + "\";\n\tinline constexpr unsigned kVoiceList = 0x801;\n}\n");
var header = Path.GetFullPath(Path.Combine(voices, "..", "src", "RemarkLines.h"));
File.WriteAllText(header, h.ToString(), new System.Text.UTF8Encoding(false));

Console.WriteLine($"{PluginName}: {mod.EnumerateMajorRecords().Count()} records (last 0x{mod.EnumerateMajorRecords().Max(r => r.FormKey.ID):X}), {rows.Count} lines, masters: {string.Join(", ", written.ModHeader.MasterReferences.Select(m => m.Master.FileName))}");
Console.WriteLine($"wrote {header}");
