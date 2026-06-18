namespace MultiSensorUpper.Models;

public sealed class ProtocolError
{
    public int Code { get; init; }

    public required string Text { get; init; }

    public string Description => Code switch
    {
        1 => "未知命令",
        2 => "参数错误",
        3 => "帧格式错误",
        4 => "设备忙",
        5 => "功能未就绪",
        6 => "内部错误",
        _ => "未知错误"
    };
}