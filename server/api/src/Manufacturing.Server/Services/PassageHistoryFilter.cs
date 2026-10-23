using System.Globalization;
using Microsoft.AspNetCore.Http;

namespace Manufacturing.Server.Services;

public sealed record PassageHistoryFilter(DateOnly From, DateOnly To, string? Component,
    string? Judgment, string? Execution, int? PassageId, string Source, int Page, int PageSize, int? Snapshot)
{
    private static readonly TimeSpan KoreaOffset = TimeSpan.FromHours(9);
    public DateTime StartUtc => new DateTimeOffset(From.ToDateTime(TimeOnly.MinValue), KoreaOffset).UtcDateTime;
    public DateTime EndUtc => new DateTimeOffset(To.AddDays(1).ToDateTime(TimeOnly.MinValue), KoreaOffset).UtcDateTime;

    public static PassageHistoryFilter Parse(IQueryCollection query, bool csv)
    {
        string[] allowed = csv ? ["date", "source"] : ["from_date", "to_date", "component_type", "final_judgment",
            "execution_status", "passage_id", "source", "page", "page_size", "snapshot_max_passage_id"];
        foreach (var pair in query)
            if (!allowed.Contains(pair.Key, StringComparer.Ordinal) || pair.Value.Count != 1 || string.IsNullOrWhiteSpace(pair.Value[0]))
                throw Invalid("미지원·중복·빈 검색 조건입니다.");
        string? Value(string key) => query.TryGetValue(key, out var value) ? value[0] : null;
        DateOnly Date(string value)
        {
            if (!DateOnly.TryParseExact(value, "yyyy-MM-dd", CultureInfo.InvariantCulture, DateTimeStyles.None, out var day) ||
                day < new DateOnly(1000, 1, 2) || day > new DateOnly(9998, 12, 31))
                throw Invalid("날짜는 유효한 YYYY-MM-DD 형식으로 입력해 주세요.");
            return day;
        }
        int? Number(string key, int minimum, int maximum)
        {
            var value = Value(key);
            if (value is null) return null;
            if (!int.TryParse(value, NumberStyles.None, CultureInfo.InvariantCulture, out int result) || result < minimum || result > maximum)
                throw Invalid($"{key} 범위를 확인해 주세요.");
            return result;
        }
        string? Enum(string key, string[] values)
        {
            var value = Value(key);
            if (value is not null && !values.Contains(value, StringComparer.Ordinal)) throw Invalid($"{key} 값을 확인해 주세요.");
            return value;
        }
        DateOnly from, to;
        if (csv) from = to = Date(Value("date") ?? throw Invalid("CSV를 내보낼 한국 날짜를 지정해 주세요."));
        else if (Value("from_date") is null && Value("to_date") is null)
            from = to = DateOnly.FromDateTime(DateTimeOffset.UtcNow.ToOffset(KoreaOffset).DateTime);
        else
        {
            from = Date(Value("from_date") ?? throw Invalid("시작일과 종료일을 함께 입력해 주세요."));
            to = Date(Value("to_date") ?? throw Invalid("시작일과 종료일을 함께 입력해 주세요."));
        }
        if (from > to) throw Invalid("시작일은 종료일보다 늦을 수 없습니다.");
        return new(from, to, Enum("component_type", ["MCP3008", "CAMERA_MODULE"]),
            Enum("final_judgment", ["PASS", "DEFECT", "HOLD"]), Enum("execution_status", ["COMPLETED", "PENDING"]),
            Number("passage_id", 1, int.MaxValue), Enum("source", ["VISION_PC", "SIMULATOR", "all"]) ?? "VISION_PC",
            Number("page", 1, int.MaxValue) ?? 1, Number("page_size", 1, 100) ?? 10,
            Number("snapshot_max_passage_id", 0, int.MaxValue));
    }
    private static HistoryException Invalid(string message) => new(400, "INVALID_HISTORY_FILTER", message);
}

public sealed class HistoryException(int httpStatus, string code, string message) : Exception(message)
{
    public int HttpStatus { get; } = httpStatus;
    public string Code { get; } = code;
}
