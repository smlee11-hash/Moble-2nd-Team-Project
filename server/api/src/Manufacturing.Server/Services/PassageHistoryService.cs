using System.Globalization;
using System.Text;
using Manufacturing.Server.Data;
using Manufacturing.Server.DTOs;
using Manufacturing.Server.Repositories;
using MySqlConnector;

namespace Manufacturing.Server.Services;

public sealed class PassageHistoryService(PassageHistoryRepository repository, InspectionResultMapper views,
    ILogger<PassageHistoryService> logger)
{
    public async Task<PassageHistoryResponse> ListAsync(PassageHistoryFilter filter, bool export, CancellationToken ct)
    {
        try
        {
            var read = await repository.ReadAsync(filter, ct);
            var items = read.Passages.Select(row =>
            {
                var p = row.Passage;
                var view = views.FromDatabase(p);
                return new PassageHistoryItem(p.PassageId, p.WorkOrderId, view.InspectionId, row.ProductInspectionId,
                    row.Source, view.ComponentType, p.CreatedAt, view.ExecutionStatus, view.FinalJudgment, p.FinalJudgment,
                    p.Results.SelectMany(r => r.Defects).Select(d => d.DefectType switch
                    { "PIN_MISSING" => "MCP_PIN_MISSING", "LABEL_MISSING" => "MCP_LABEL_MISSING", "LENS_MISSING" => "CAM_LENS_MISSING", _ => d.DefectType })
                        .Distinct().Order(StringComparer.Ordinal).ToArray(),
                    p.Results.SelectMany(r => r.Defects).Where(d => d.PinNumber.HasValue).Select(d => d.PinNumber!.Value).Distinct().Order().ToArray(),
                    view.Cameras.Select(c => new HistoryImage(c.CameraRole, c.ImageUrl)).ToArray());
            }).Where(p => (filter.Judgment is null || p.FinalJudgment == filter.Judgment) &&
                         (filter.Execution is null || p.ExecutionStatus == filter.Execution)).ToArray();
            long offset = (long)(filter.Page - 1) * filter.PageSize;
            var page = export ? items : items.Skip((int)Math.Min(offset, items.Length)).Take(filter.PageSize).ToArray();
            return new("DATABASE", DateTimeOffset.UtcNow, "PASSAGE_CREATED_AT_UTC", "Asia/Seoul",
                filter.From.ToString("yyyy-MM-dd", CultureInfo.InvariantCulture), filter.To.ToString("yyyy-MM-dd", CultureInfo.InvariantCulture),
                filter.Source, read.SnapshotMaxPassageId, filter.Page, filter.PageSize, items.Length,
                !export && offset + page.Length < items.Length, page);
        }
        catch (MySqlException error)
        {
            logger.LogWarning("검사 이력 MySQL 실패. 오류 번호: {Number}", error.Number);
            throw new HistoryException(503, "HISTORY_DATABASE_UNAVAILABLE", "DB 연결·조회 권한·검사 테이블을 확인해 주세요.");
        }
        catch (DatabaseAccessException error) { throw new HistoryException(503, error.Status, error.Message); }
        catch (Exception error) when (error is ArgumentException or FormatException or OverflowException)
        { throw new HistoryException(503, "HISTORY_CONFIGURATION_INVALID", "검사 이력 설정·자료를 확인해 주세요."); }
    }

    // 선택한 한국 날짜의 전체 제품을 한 파일로 내보낸다. 화면 페이지와 독립적이다.
    public static byte[] Csv(PassageHistoryResponse result)
    {
        var csv = new StringBuilder();
        csv.Append("회차번호,작업번호,제품UUID,품종,기록시각(KST),실행상태,표시판정,DB원문판정,불량코드,누락핀,출처\r\n");
        foreach (var p in result.Items)
        {
            string?[] cells = [p.PassageId.ToString(CultureInfo.InvariantCulture), p.WorkOrderId.ToString(CultureInfo.InvariantCulture),
                p.ProductInspectionId, p.ComponentType, p.CreatedAt.ToOffset(TimeSpan.FromHours(9)).ToString("yyyy-MM-dd HH:mm:ss.ffffff zzz", CultureInfo.InvariantCulture),
                p.ExecutionStatus, p.FinalJudgment, p.RawFinalJudgment, string.Join(";", p.DefectCodes), string.Join(";", p.MissingPinNumbers), p.Source];
            csv.Append(string.Join(",", cells.Select(Cell))).Append("\r\n");
        }
        return [.. Encoding.UTF8.GetPreamble(), .. Encoding.UTF8.GetBytes(csv.ToString())];
    }
    private static string Cell(string? value)
    {
        value ??= "";
        var probe = value.TrimStart();
        if (value.Any(c => c is '\t' or '\r' or '\n') || probe.Length > 0 && "=+-@".Contains(probe[0])) value = "'" + value;
        return "\"" + value.Replace("\"", "\"\"") + "\"";
    }
}
