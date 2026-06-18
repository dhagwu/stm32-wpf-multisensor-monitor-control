namespace MultiSensorUpper.Protocol;

public static class ProtocolCommandBuilder
{
    public static string Ping()
    {
        return "PING";
    }

    public static string Get(string target)
    {
        return $"GET,{target}";
    }

    public static string Set(string name, int value)
    {
        return $"SET,{name},{value}";
    }

    public static string Mode(int mode)
    {
        return $"MODE,{mode}";
    }

    public static string Do(params string[] args)
    {
        return $"DO,{string.Join(',', args)}";
    }

    public static string Act(string action)
    {
        return $"ACT,{action}";
    }

    public static string BuildFrame(string payload)
    {
        string normalizedPayload = NormalizePayload(payload);

        return $"${normalizedPayload}$";
    }

    public static string NormalizePayload(string text)
    {
        string payload = text.Trim();

        if (payload.StartsWith('$') && payload.EndsWith('$') && payload.Length >= 2)
        {
            payload = payload[1..^1].Trim();
        }

        if (string.IsNullOrWhiteSpace(payload))
        {
            throw new ArgumentException("协议 payload 不能为空。", nameof(text));
        }

        if (payload.Contains('$'))
        {
            throw new ArgumentException("payload 内部不能包含 $。", nameof(text));
        }

        return payload;
    }
}