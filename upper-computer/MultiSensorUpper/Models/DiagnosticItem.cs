namespace MultiSensorUpper.Models;

public sealed class DiagnosticItem
{
    public required string Name { get; init; }

    public required DiagnosticSeverity Severity { get; init; }

    public required string Result { get; init; }

    public string? Suggestion { get; init; }

    public string SeverityText => Severity switch
    {
        DiagnosticSeverity.Info => "信息",
        DiagnosticSeverity.Pass => "通过",
        DiagnosticSeverity.Warning => "警告",
        DiagnosticSeverity.Fail => "失败",
        _ => Severity.ToString()
    };
}