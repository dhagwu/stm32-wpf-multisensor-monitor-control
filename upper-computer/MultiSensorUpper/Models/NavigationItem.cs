namespace MultiSensorUpper.Models;

public sealed class NavigationItem
{
    public required AppPage Page { get; init; }

    public required string Title { get; init; }

    public string? Description { get; init; }
}