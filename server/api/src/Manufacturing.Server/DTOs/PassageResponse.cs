namespace Manufacturing.Server.DTOs;

// DB 담당자의 기존 passage PK로 조회한다. 시험 API의 문자열 ID와 구분한다.
public sealed class PassageResponse
{
    public int PassageId { get; init; }
    public int WorkOrderId { get; init; }
    public string ComponentType { get; init; } = "";
    public string? FinalJudgment { get; init; }
    public DateTimeOffset CreatedAt { get; init; }
    public List<InspectionResultResponse> Results { get; } = [];
}

public sealed class InspectionResultResponse
{
    public int ResultId { get; init; }
    public string Position { get; init; } = "";
    public string InspectionItem { get; init; } = "";
    public string Judgment { get; init; } = "";
    public string CriteriaVersion { get; init; } = "";
    public string? ImagePath { get; init; }
    public DateTimeOffset InspectedAt { get; init; }
    public List<DefectResponse> Defects { get; } = [];
}

public sealed class DefectResponse
{
    public int DefectId { get; init; }
    public string DefectType { get; init; } = "";
    public string? Location { get; init; }
    public int? PinNumber { get; init; }
}
