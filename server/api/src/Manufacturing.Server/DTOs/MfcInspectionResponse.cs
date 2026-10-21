namespace Manufacturing.Server.DTOs;

public sealed record MfcInspectionResponse(
    string DataSource, string InspectionId, int? PassageId, string ComponentType,
    string ExecutionStatus, string? FinalJudgment, IReadOnlyList<MfcCameraResponse> Cameras);

public sealed record MfcCameraResponse(
    string CameraRole, string Status, int[] MissingPinNumbers, string[] DefectCodes,
    string? ImageUrl, DateTimeOffset? InspectedAt, string? Reason);
