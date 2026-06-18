namespace MultiSensorUpper.Services;

public interface IReportService
{
    string GenerateMarkdownReport();

    void SaveMarkdownReport(string filePath);

    void ExportSerialLog(string filePath);
}