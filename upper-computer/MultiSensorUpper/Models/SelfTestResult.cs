namespace MultiSensorUpper.Models;

public sealed class SelfTestResult
{
    public bool LedOk { get; init; }

    public bool BuzzerOk { get; init; }

    public bool AdcOk { get; init; }

    public bool Ds18b20Ok { get; init; }

    public bool Mpu6050Ok { get; init; }

    public bool UartOk { get; init; }

    public int ResultMask { get; init; }

    public bool IsPassed => ResultMask == 0
                            && LedOk
                            && BuzzerOk
                            && AdcOk
                            && Ds18b20Ok
                            && Mpu6050Ok
                            && UartOk;
}