using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using CUE4Parse;
using CUE4Parse.Compression;
using CUE4Parse.Encryption.Aes;
using CUE4Parse.FileProvider;
using CUE4Parse.MappingsProvider;
using CUE4Parse.UE4.Assets.Exports;
using CUE4Parse.UE4.Assets.Exports.Material;
using CUE4Parse.UE4.Assets.Exports.Paper2D;
using CUE4Parse.UE4.Assets.Exports.Sound;
using CUE4Parse.UE4.Assets.Exports.StaticMesh;
using CUE4Parse.UE4.Assets.Exports.Texture;
using CUE4Parse.UE4.Objects.Core.Misc;
using CUE4Parse.UE4.Versions;
using CUE4Parse_Conversion;
using CUE4Parse_Conversion.Options;
using CUE4Parse_Conversion.Sounds;
using Newtonsoft.Json;
using Serilog;

namespace BacchusExporter;

internal sealed class LocalJsonMappingsProvider : JsonTypeMappingsProvider
{
    public LocalJsonMappingsProvider(string structsJsonPath, string enumsJsonPath)
    {
        AddStructs(File.ReadAllText(structsJsonPath));
        AddEnums(File.ReadAllText(enumsJsonPath));
    }

    public override void Load(string path, StringComparer? comparer = null) { }
    public override void Load(byte[] bytes, StringComparer? comparer = null) { }
    public override void Reload() { }
}

internal static class Program
{
    private static async Task<int> Main(string[] args)
    {
        if (args.Length < 2)
        {
            Console.Error.WriteLine("Usage: BacchusExporter <paks_or_content_dir> <out_dir> [oodle_so_path] [structs_json] [enums_json]");
            return 2;
        }

        string inputDir = args[0];
        string outDir = args[1];
        string? oodlePath = args.Length >= 3 ? args[2] : null;
        string? structsJson = args.Length >= 4 ? args[3] : null;
        string? enumsJson = args.Length >= 5 ? args[4] : null;
        bool jsonOnly = args.Length >= 6 && args[5] == "--extra";

        Directory.CreateDirectory(outDir);
        string jsonRoot = Path.Combine(outDir, "json");
        string meshRoot = Path.Combine(outDir, "gltf");
        string texRoot = Path.Combine(outDir, "textures");
        string audioRoot = Path.Combine(outDir, "audio_raw");

        Log.Logger = new LoggerConfiguration().MinimumLevel.Warning().WriteTo.Console().CreateLogger();
        Globals.FatalObjectSerializationErrors = false;

        Console.WriteLine($"[init] Initializing Oodle ({oodlePath ?? "auto"})...");
        await OodleHelper.InitializeAsync(oodlePath);

        Console.WriteLine($"[init] Scanning {inputDir} ...");
        var versions = new VersionContainer(EGame.GAME_UE5_8);
        using var provider = new DefaultFileProvider(inputDir, SearchOption.AllDirectories, versions, StringComparer.OrdinalIgnoreCase);
        if (!string.IsNullOrEmpty(structsJson) && !string.IsNullOrEmpty(enumsJson))
        {
            Console.WriteLine($"[init] Loading reflection mappings: {structsJson}");
            provider.MappingsContainer = new LocalJsonMappingsProvider(structsJson, enumsJson);
        }
        provider.Initialize();
        provider.SubmitKey(new FGuid(), new FAesKey("0x" + new string('0', 64)));
        provider.LoadVirtualPaths();

        var packages = provider.Files.Values
            .Where(f => (f.Extension.Equals("uasset", StringComparison.OrdinalIgnoreCase) ||
                         f.Extension.Equals("umap", StringComparison.OrdinalIgnoreCase)) &&
                        (f.Path.Contains("Bacchus/", StringComparison.OrdinalIgnoreCase) ||
                         f.Path.Contains("_Fab/MagicPotion/Meshes/SM_Bottle6", StringComparison.OrdinalIgnoreCase)))
            .OrderBy(f => f.Path, StringComparer.OrdinalIgnoreCase)
            .ToList();

        Console.WriteLine($"[scan] Found {packages.Count} Bacchus packages.");

        var meshSession = new ExportSession { MaxDegreeOfParallelism = Math.Max(1, Environment.ProcessorCount / 2) };
        var texSession = new ExportSession { MaxDegreeOfParallelism = Math.Max(1, Environment.ProcessorCount / 2) };

        int jsonOk = 0, audioOk = 0, meshQueued = 0, texQueued = 0, errors = 0;

        foreach (var file in packages)
        {
            string pkgPath = file.PathWithoutExtension;
            string relPath = pkgPath;
            int idx = pkgPath.IndexOf("Bacchus/", StringComparison.OrdinalIgnoreCase);
            if (idx >= 0) relPath = pkgPath.Substring(idx);

            bool isFabMesh = pkgPath.Contains("_Fab/", StringComparison.OrdinalIgnoreCase);
            if (isFabMesh)
            {
                int fidx = pkgPath.IndexOf("_Fab/", StringComparison.OrdinalIgnoreCase);
                relPath = pkgPath.Substring(fidx);
            }

            bool wantJson = relPath.StartsWith("Bacchus/Maps/", StringComparison.OrdinalIgnoreCase) ||
                            relPath.StartsWith("Bacchus/Gameplay/", StringComparison.OrdinalIgnoreCase) ||
                            relPath.StartsWith("Bacchus/EventScript/", StringComparison.OrdinalIgnoreCase) ||
                            relPath.StartsWith("Bacchus/Art/Character/Fam/Animation/", StringComparison.OrdinalIgnoreCase) ||
                            relPath.StartsWith("Bacchus/Art/Character/Ghost/Animation/", StringComparison.OrdinalIgnoreCase) ||
                            relPath.StartsWith("Bacchus/Art/Shared/", StringComparison.OrdinalIgnoreCase) ||
                            relPath.Contains("/MI_", StringComparison.OrdinalIgnoreCase) ||
                            relPath.Contains("/M_", StringComparison.OrdinalIgnoreCase) ||
                            relPath.Contains("/Material/", StringComparison.OrdinalIgnoreCase) ||
                            relPath.StartsWith("Bacchus/Text/", StringComparison.OrdinalIgnoreCase);

            try
            {
                var pkg = provider.LoadPackage(file);
                var exports = pkg.GetExports().ToArray();

                if (wantJson)
                {
                    string jPath = Path.Combine(jsonRoot, relPath + ".json");
                    Directory.CreateDirectory(Path.GetDirectoryName(jPath)!);
                    string jsonText = JsonConvert.SerializeObject(exports, Formatting.Indented);
                    File.WriteAllText(jPath, jsonText);
                    jsonOk++;
                }

                foreach (var export in exports)
                {
                    switch (export)
                    {
                        case UStaticMesh sm when !jsonOnly || isFabMesh:
                            meshSession.Add(sm);
                            meshQueued++;
                            break;
                        case UPaperSprite ps when !jsonOnly:
                            texSession.Add(ps);
                            texQueued++;
                            break;
                        case UTexture2D tex when !jsonOnly:
                            texSession.Add(tex);
                            texQueued++;
                            break;
                        case USoundWave sw when !jsonOnly:
                            sw.Decode(true, out var fmt, out var data);
                            if (data is { Length: > 0 } && !string.IsNullOrEmpty(fmt))
                            {
                                string aPath = Path.Combine(audioRoot, relPath + "." + fmt.ToLowerInvariant());
                                Directory.CreateDirectory(Path.GetDirectoryName(aPath)!);
                                File.WriteAllBytes(aPath, data);
                                audioOk++;
                            }
                            break;
                    }
                }
            }
            catch (Exception ex)
            {
                errors++;
                if (errors <= 30)
                    Console.Error.WriteLine($"[warn] {relPath}: {ex.GetType().Name}: {ex.Message}");
            }
        }

        Console.WriteLine($"[export] JSON={jsonOk}, Audio={audioOk}, MeshesQueued={meshQueued}, TexturesQueued={texQueued}, LoadErrors={errors}");

        var meshOptions = new ExportOptions(
            meshFormat: EMeshFormat.Gltf2,
            textureFormat: ETextureFormat.Png,
            exportMaterials: true,
            texturePlatform: ETexturePlatform.DesktopMobile);

        Console.WriteLine("[export] Running Mesh glTF2 export session...");
        var meshResults = await meshSession.RunAsync(meshRoot, meshOptions);
        int meshSucc = meshResults.Count(r => r.Success);
        int meshFail = meshResults.Count(r => !r.Success);
        Console.WriteLine($"[export] Mesh session done: ok={meshSucc}, fail={meshFail}");
        foreach (var fail in meshResults.Where(r => !r.Success).Take(15))
            Console.Error.WriteLine($"[mesh-fail] {fail.Error}");

        var texOptions = new ExportOptions(
            meshFormat: EMeshFormat.Gltf2,
            textureFormat: ETextureFormat.Png,
            exportMaterials: false,
            texturePlatform: ETexturePlatform.DesktopMobile);

        Console.WriteLine("[export] Running Texture/Sprite PNG export session...");
        var texResults = await texSession.RunAsync(texRoot, texOptions);
        int texSucc = texResults.Count(r => r.Success);
        int texFail = texResults.Count(r => !r.Success);
        Console.WriteLine($"[export] Texture session done: ok={texSucc}, fail={texFail}");
        foreach (var fail in texResults.Where(r => !r.Success).Take(15))
            Console.Error.WriteLine($"[tex-fail] {fail.Error}");

        Console.WriteLine("[done] All exports finished.");
        return 0;
    }
}
