using System.IO;
using System.Text.Json;
using System.Text.RegularExpressions;

namespace ParisLauncher.Performance;

public static class BoostPowerPlan
{
    private sealed record Plan(Guid Original, Guid Custom, bool HighPerformance, bool AllCores, bool Applied = false);
    private static string FilePath => Path.Combine(BoostPreferences.DirectoryPath, "boost-power-plan.json");
    public sealed record Transaction(string Apply, string Rollback, bool DeleteBackup);
    public static async Task<Transaction> Prepare(bool highPerformance, bool allCores)
    {
        Plan? old = File.Exists(FilePath) ? JsonSerializer.Deserialize<Plan>(File.ReadAllText(FilePath)) : null;
        if (old is { Applied: true } && old.HighPerformance == highPerformance && old.AllCores == allCores) return new("", "", false);
        if (old is { Applied: true } && (highPerformance || allCores)) throw new IOException("Restaura primero el plan anterior para cambiar las opciones de energía.");
        if (!highPerformance && !allCores) return old is null ? new("", "", false) : new(Restore(old), "", true);
        string active = await WindowsCommand.ReadPowerShell("& ($env:SystemRoot+'\\System32\\powercfg.exe') /getactivescheme");
        var match = Regex.Match(active, @"[a-fA-F0-9]{8}-(?:[a-fA-F0-9]{4}-){3}[a-fA-F0-9]{12}");
        if (!match.Success) throw new IOException("No se pudo leer el plan de energÃ­a.");
        var plan = new Plan(old?.Original ?? Guid.Parse(match.Value), Guid.NewGuid(), highPerformance, allCores);
        Directory.CreateDirectory(BoostPreferences.DirectoryPath);
        File.WriteAllText(FilePath, JsonSerializer.Serialize(plan));
        string source = highPerformance ? "8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c" : plan.Original.ToString();
        var script = new List<string>();
        if (old is not null) script.Add(Restore(old));
        script.Add(Command($"/duplicatescheme {source} {plan.Custom}"));
        script.Add(Command($"/changename {plan.Custom} 'PARIS PROJECT PC Boost'"));
        if (allCores) script.Add(Command($"/setacvalueindex {plan.Custom} SUB_PROCESSOR CPMINCORES 100"));
        script.Add(Command($"/setactive {plan.Custom}"));
        return new(string.Join(";", script), Restore(plan), false);
    }
    public static void Completed(Transaction transaction)
    {
        if (!File.Exists(FilePath)) return;
        if (transaction.DeleteBackup) File.Delete(FilePath);
        else if (transaction.Apply.Length > 0 && JsonSerializer.Deserialize<Plan>(File.ReadAllText(FilePath)) is { } plan) File.WriteAllText(FilePath, JsonSerializer.Serialize(plan with { Applied = true }));
    }
    private static string Restore(Plan plan) =>
        $"$active=& ($env:SystemRoot+'\\System32\\powercfg.exe') /getactivescheme;if($active -match '{plan.Custom}'){{{Command($"/setactive {plan.Original}")}}}; & ($env:SystemRoot+'\\System32\\powercfg.exe') /delete {plan.Custom}";
    private static string Command(string arguments) => "& ($env:SystemRoot+'\\System32\\powercfg.exe') " + arguments + ";if($LASTEXITCODE -ne 0){throw 'powercfg'}";
}
