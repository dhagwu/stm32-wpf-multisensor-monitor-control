using MultiSensorUpper.Models;

namespace MultiSensorUpper.Services;

public interface IFinalCheckService
{
    Task<IReadOnlyList<DiagnosticItem>> RunFinalCheckAsync(
        bool runSelfTest,
        CancellationToken cancellationToken = default);
}