// Procedural Combat Scars - Care: the optional add-on's plugin (0.9.34)
// Copyright (C) 2026 nozarashi001
// SPDX-License-Identifier: GPL-3.0-or-later
//
// An ESL with bandages, balms and scissors of their own, described, and their recipes. The DLL does all the work: it knows them by their
// ids (ProceduralCombatScars_Care.ini) and gives the French texts (Care.cpp, Translate). Models and sounds: the game's own.
// 0.9.60: brown bandages, for the skins a white one glares on. Their cloth is ours (models\make_brown.py), on the game's own model.
// The ids are kept in saves: a new object goes at the end, never between two others.
// Usage: dotnet run -c Release (from this folder). Master: Skyrim.esm only.
using Mutagen.Bethesda;
using Mutagen.Bethesda.Plugins;
using Mutagen.Bethesda.Skyrim;

const string PluginName = "ProceduralCombatScars - Care.esp";
var sky = ModKey.FromFileName("Skyrim.esm");
FormKey S(uint id) => new(sky, id);

var care = Directory.GetCurrentDirectory() is var cwd && File.Exists(Path.Combine(cwd, "Program.cs")) ? Path.GetFullPath(Path.Combine(cwd, "..")) : throw new Exception("run it from care\\gen");
var mod = new SkyrimMod(ModKey.FromFileName(PluginName), SkyrimRelease.SkyrimSE);
mod.ModHeader.Flags |= SkyrimModHeader.HeaderFlag.Small;
mod.ModHeader.Author = "nozarashi001";
mod.ModHeader.Description = "Procedural Combat Scars - Care: bandages, healing balms and scissors. Optional; needs Procedural Combat Scars.";

MagicEffect Effect(uint id, string edid, string name, string text)
{
    var e = mod.MagicEffects.AddNew(edid);
    if (e.FormKey.ID != id) throw new Exception($"{edid} must be 0x{id:X}");
    e.Name = name;
    e.Description = text;
    e.Archetype = new MagicEffectArchetype { Type = MagicEffectArchetype.TypeEnum.Script };  // it does nothing by itself: the DLL treats the wound
    e.CastType = CastType.FireAndForget;
    e.TargetType = TargetType.Self;
    e.Flags = MagicEffect.Flag.NoDuration | MagicEffect.Flag.NoMagnitude | MagicEffect.Flag.NoArea;
    return e;
}
var cloth = Effect(0x800, "PCSC_EffBandage", "Bandage", "Put on an open wound or a scab: it heals twice as fast, and an open wound hurts less.");
var honeyed = Effect(0x801, "PCSC_EffBandageHoney", "Honey Bandage", "Put on an open wound or a scab: it heals three times as fast, and an open wound hurts less.");
var balm = Effect(0x802, "PCSC_EffBalm", "Healing Balm", "Put on a scab or a scar, never on an open wound: the mark fades. Once every half day.");
var strong = Effect(0x803, "PCSC_EffBalmStrong", "Strong Healing Balm", "Put on a scab or a scar, never on an open wound: the mark fades a lot. Once every half day.");

Ingestible Medicine(uint id, string edid, string name, MagicEffect effect, string model, float weight, uint value, uint use, uint up, uint down)
{
    var a = mod.Ingestibles.AddNew(edid);
    if (a.FormKey.ID != id) throw new Exception($"{edid} must be 0x{id:X}");
    a.Name = name;
    a.Model = new Model { File = model };
    a.Weight = weight;
    a.Value = value;
    a.Flags = Ingestible.Flag.NoAutoCalc | Ingestible.Flag.Medicine;
    a.Keywords = [S(0x8CDEC).ToLink<IKeywordGetter>()];  // VendorItemPotion
    a.ConsumeSound.SetTo(S(use));
    a.PickUpSound.SetTo(S(up));
    a.PutDownSound.SetTo(S(down));
    a.Effects.Add(new Effect { BaseEffect = effect.ToNullableLink<IMagicEffectGetter>(), Data = new EffectData { Magnitude = 0, Area = 0, Duration = 0 } });
    return a;
}
const string Linen = "Clutter\\Ruins\\RuinsLinenWrap01.nif", Pot = "Clutter\\HoneyPot01.nif";
const uint ClothUp = 0x3E879, ClothDown = 0x3E909, PotUp = 0x3EDBD, PotDown = 0x3EDC0, Drink = 0xB6435;
var bandage = Medicine(0x804, "PCSC_Bandage", "Bandage", cloth, Linen, 0.1f, 4, ClothUp, ClothUp, ClothDown);
var honeyBandage = Medicine(0x805, "PCSC_BandageHoney", "Honey Bandage", honeyed, Linen, 0.1f, 15, ClothUp, ClothUp, ClothDown);
var healingBalm = Medicine(0x806, "PCSC_Balm", "Healing Balm", balm, Pot, 0.2f, 20, Drink, PotUp, PotDown);
var strongBalm = Medicine(0x807, "PCSC_BalmStrong", "Strong Healing Balm", strong, Pot, 0.2f, 60, Drink, PotUp, PotDown);

var scissors = mod.MiscItems.AddNew("PCSC_Scissors");
if (scissors.FormKey.ID != 0x808) throw new Exception("the scissors must be 0x808");
scissors.Name = "Bandage Scissors";
scissors.Model = new Model { File = "Clutter\\Ruins\\RuinsScissor01.nif" };
scissors.Value = 5;
scissors.Weight = 0.5f;
scissors.Keywords = [S(0x914EE).ToLink<IKeywordGetter>()];  // VendorItemTool

void Recipe(string edid, FormKey made, ushort count, uint bench, params (FormKey what, int n)[] needs)
{
    var r = mod.ConstructibleObjects.AddNew(edid);
    r.CreatedObject.SetTo(made);
    r.CreatedObjectCount = count;
    r.WorkbenchKeyword.SetTo(S(bench));
    r.Items = [];
    foreach (var (what, n) in needs)
        r.Items.Add(new ContainerEntry { Item = new ContainerItem { Item = what.ToLink<IItemGetter>(), Count = n } });
}
const uint Cookpot = 0xA5CB3, Rack = 0x7866A, Forge = 0x88105;
Recipe("PCSC_RecipeBandageLinen", bandage.FormKey, 3, Rack, (S(0x34CD6), 1));                                             // a linen wrap
Recipe("PCSC_RecipeBandageStrips", bandage.FormKey, 1, Rack, (S(0x800E4), 2));                                            // leather strips
Recipe("PCSC_RecipeBandageHoney", honeyBandage.FormKey, 1, Cookpot, (bandage.FormKey, 1), (S(0x10394D), 1));              // honey
Recipe("PCSC_RecipeBalm", healingBalm.FormKey, 2, Cookpot, (S(0x10394D), 1), (S(0x77E1C), 2));                            // honey, blue mountain flowers
Recipe("PCSC_RecipeBalmStrong", strongBalm.FormKey, 1, Cookpot, (healingBalm.FormKey, 1), (S(0x3AD72), 1));               // troll fat
Recipe("PCSC_RecipeScissors", scissors.FormKey, 1, Forge, (S(0x5ACE4), 1));                                               // an iron ingot

// 0.9.60: brown, on the skin too (the DLL: "brown" in ProceduralCombatScars_Care.ini)
var brown = Medicine(0x80F, "PCSC_BandageBrown", "Brown Bandage", cloth, Linen, 0.1f, 5, ClothUp, ClothUp, ClothDown);
var brownHoney = Medicine(0x810, "PCSC_BandageBrownHoney", "Brown Honey Bandage", honeyed, Linen, 0.1f, 16, ClothUp, ClothUp, ClothDown);
TextureSet Dyed(uint id, string edid, string relief)
{
    var t = mod.TextureSets.AddNew(edid);
    if (t.FormKey.ID != id) throw new Exception($"{edid} must be 0x{id:X}");
    t.Diffuse = "PCS\\ClothBrown.dds";
    t.Flags = default(TextureSet.Flag);  // told, as the game's own do
    t.NormalOrGloss = relief;  // the game's own: the folds of that model
    return t;
}
var dyed = new[] { Dyed(0x811, "PCSC_ClothBrown1", "Clutter\\Ruins\\RuinsLinen01_n.dds"), Dyed(0x812, "PCSC_ClothBrown2", "Clutter\\Ruins\\RuinsLinen02_n.dds") };
foreach (var a in new[] { brown, brownHoney })
{
    a.Model.AlternateTextures = [];
    for (int i = 0; i < dyed.Length; ++i)  // the model's two shapes, in its own order
    {
        var t = new AlternateTexture { Name = $"LinenSheet08:{i}", Index = i };
        t.NewTexture.SetTo(dyed[i]);
        a.Model.AlternateTextures.Add(t);
    }
}
Recipe("PCSC_RecipeBandageBrown", brown.FormKey, 3, Cookpot, (bandage.FormKey, 3), (S(0x6F993), 1));                      // boiled with firewood: the bark dyes it
Recipe("PCSC_RecipeBandageBrownHoney", brownHoney.FormKey, 1, Cookpot, (brown.FormKey, 1), (S(0x10394D), 1));             // honey

var outDir = Path.Combine(care, "out");
Directory.CreateDirectory(outDir);
var file = Path.Combine(outDir, PluginName);
mod.BeginWrite.ToPath(file).WithNoLoadOrder().Write();

using var w = SkyrimMod.CreateFromBinaryOverlay(file, SkyrimRelease.SkyrimSE);  // read again: what the game will read
if (!w.ModHeader.Flags.HasFlag(SkyrimModHeader.HeaderFlag.Small) || w.EnumerateMajorRecords().Max(r => r.FormKey.ID) > 0xFFF) throw new Exception("not a light plugin");
Console.WriteLine($"{PluginName}: {w.EnumerateMajorRecords().Count()} records, masters: {string.Join(", ", w.ModHeader.MasterReferences.Select(m => m.Master.FileName))}");
foreach (var a in w.Ingestibles) Console.WriteLine($"  {a.FormKey.ID:X} {a.Name} | {a.Model?.File} | {w.MagicEffects.First(e => e.FormKey == a.Effects[0].BaseEffect.FormKey).Description}");
foreach (var a in w.Ingestibles.Where(a => a.Model?.AlternateTextures?.Count > 0)) Console.WriteLine($"  {a.FormKey.ID:X} cloth: {string.Join(", ", a.Model.AlternateTextures.Select(t => $"{t.Name} #{t.Index} -> {w.TextureSets.First(x => x.FormKey == t.NewTexture.FormKey).Diffuse}"))}");
foreach (var m in w.MiscItems) Console.WriteLine($"  {m.FormKey.ID:X} {m.Name} | {m.Model?.File}");
foreach (var r in w.ConstructibleObjects) Console.WriteLine($"  {r.EditorID}: {r.CreatedObject.FormKey} x{r.CreatedObjectCount} @ {r.WorkbenchKeyword.FormKey} from {string.Join(" + ", r.Items!.Select(i => $"{i.Item.Item.FormKey} x{i.Item.Count}"))}");
