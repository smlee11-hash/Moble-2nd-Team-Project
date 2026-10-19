namespace Manufacturing.Server.DTOs;

// 서버가 응답할 데이터 형식이다. 아직 검사 결과 DTO는 아니다.
public sealed class HealthResponse
{
    public string Service { get; init; } = "manufacturing-server";
    public string Status { get; init; } = "RUNNING";
    public string Message { get; init; } = "서버가 실행 중입니다. MySQL 연결은 아직 구현하지 않았습니다.";
    public DatabaseStatus Database { get; init; } = new();
    public bool ReadyForInspections { get; init; } = false;
}

public sealed class DatabaseStatus
{
    public string Engine { get; init; } = "mysql";
    public string Status { get; init; } = "NOT_CONFIGURED";
}
