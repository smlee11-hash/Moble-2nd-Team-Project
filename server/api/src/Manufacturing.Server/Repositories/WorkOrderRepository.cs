// 생산 작업의 조회·생성·종료 SQL과 요청 중복 확인을 담당한다.
// 별도 준비 상태가 없어 생성과 시작을 한 번에 처리하며, 동시에 진행하는 작업은 한 개로 제한한다.
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using Manufacturing.Server.Data;
using Manufacturing.Server.DTOs;
using Manufacturing.Server.Services;
using MySqlConnector;

namespace Manufacturing.Server.Repositories;

public sealed class WorkOrderRepository(InspectionDatabase database)
{
    private const string Columns = "id,name,recipe_version,status,started_at,ended_at,created_at";
    public async Task<WorkOrderResponse?> GetAsync(int id, CancellationToken ct)
    {
        await using var connection = await database.OpenAsync(ct);
        await using var command = Command(connection, null, $"SELECT {Columns} FROM work_orders WHERE id=@id", ("@id", id));
        await using var reader = await command.ExecuteReaderAsync(ct);
        return await reader.ReadAsync(ct) ? Read(reader) : null;
    }

    public async Task<WorkOrderResponse?> GetCurrentAsync(CancellationToken ct)
    {
        await using var connection = await database.OpenAsync(ct);
        var rows = await RunningAsync(connection, null, ct);
        if (rows.Count > 1)
            throw new WorkOrderException(409, "MULTIPLE_RUNNING_WORK_ORDERS", "진행 중 작업이 여러 개입니다. 작업 번호를 임의 선택하지 말고 담당자에게 확인해 주세요.");
        return rows.SingleOrDefault();
    }

    public async Task<WorkOrderMutationResponse> StartAsync(WorkOrderStartRequest request, CancellationToken ct)
    {
        string name = request.Name!.Trim();
        string? recipe = string.IsNullOrWhiteSpace(request.RecipeVersion) ? null : request.RecipeVersion.Trim();
        string hash = Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(JsonSerializer.Serialize(new { name, recipe })))).ToLowerInvariant();
        await using var unit = await InspectionWriteTransaction.OpenAsync(database, ct);
        // 먼저 시작 요청 ID를 확인한다. 종료된 작업의 같은 시작 요청을 다시 보내도 새 작업을 만들지 않는다.
        await using (var find = Command(
            unit.Connection,
            unit.Transaction,
            $"SELECT {Columns},payload_hash FROM work_orders WHERE request_id=@request",
            ("@request", request.RequestId)
        ))
        {
            await using var reader = await find.ExecuteReaderAsync(ct);
            if (await reader.ReadAsync(ct))
            {
                if (reader.GetString(7) != hash)
                    throw new WorkOrderException(409, "WORK_ORDER_REQUEST_CONFLICT", "같은 작업 시작 요청 ID에 다른 내용이 있습니다.");
                return new("ALREADY_STARTED", true, Read(reader));
            }
        }

        if ((await RunningAsync(unit.Connection, unit.Transaction, ct)).Count > 0)
            throw new WorkOrderException(409, "WORK_ORDER_ALREADY_RUNNING", "이미 진행 중인 작업이 있습니다. 현재 작업을 확인해 주세요.");
        DateTime now = DateTime.UtcNow;
        now = now.AddTicks(-(now.Ticks % 10)); // DATETIME(6)와 응답 시각 정밀도를 맞춘다.
        await using var insert = Command(unit.Connection, unit.Transaction, """
            INSERT INTO work_orders (name,recipe_version,started_at,created_at,request_id,payload_hash,status)
            VALUES (@name,@recipe,@now,@now,@request,@hash,'RUNNING')
            """, ("@name", name), ("@recipe", recipe), ("@now", now), ("@request", request.RequestId), ("@hash", hash));
        await insert.ExecuteNonQueryAsync(ct);
        int id = checked((int)insert.LastInsertedId);
        await unit.CommitAsync(ct);
        return new("STARTED", true, new(id, name, recipe, "RUNNING", Utc(now), null, Utc(now)));
    }

    public async Task<WorkOrderMutationResponse> FinishAsync(int id, CancellationToken ct)
    {
        await using var unit = await InspectionWriteTransaction.OpenAsync(database, ct);
        WorkOrderResponse current;
        await using (var find = Command(unit.Connection, unit.Transaction, $"SELECT {Columns} FROM work_orders WHERE id=@id FOR UPDATE", ("@id", id)))
        {
            await using var reader = await find.ExecuteReaderAsync(ct);
            if (!await reader.ReadAsync(ct))
                throw new WorkOrderException(404, "WORK_ORDER_NOT_FOUND", "작업 번호가 없습니다.");
            current = Read(reader);
        }

        // 종료 재요청은 최초 종료 시각을 유지하고 성공 응답을 돌려준다.
        if (current.Status == "COMPLETED")
            return new("ALREADY_FINISHED", true, current);
        if (current.Status != "RUNNING")
            throw new WorkOrderException(409, "WORK_ORDER_STATE_CONFLICT", "진행 중 작업만 종료할 수 있습니다.");
        DateTime now = DateTime.UtcNow;
        now = now.AddTicks(-(now.Ticks % 10)); // DATETIME(6)와 응답 시각 정밀도를 맞춘다.
        if (now < current.StartedAt.UtcDateTime)
            throw new WorkOrderException(409, "WORK_ORDER_TIME_CONFLICT", "서버 시각이 작업 시작 시각보다 빠릅니다. 시각 설정을 확인해 주세요.");
        await using var update = Command(unit.Connection, unit.Transaction, "UPDATE work_orders SET status='COMPLETED',ended_at=@now WHERE id=@id", ("@now", now), ("@id", id));
        await update.ExecuteNonQueryAsync(ct);
        await unit.CommitAsync(ct);
        return new("FINISHED", true, current with { Status = "COMPLETED", EndedAt = Utc(now) });
    }

    private static async Task<List<WorkOrderResponse>> RunningAsync(MySqlConnection connection, MySqlTransaction? transaction, CancellationToken ct)
    {
        await using var cmd = Command(connection, transaction, $"SELECT {Columns} FROM work_orders WHERE status='RUNNING' ORDER BY id LIMIT 2");
        await using var reader = await cmd.ExecuteReaderAsync(ct);
        var rows = new List<WorkOrderResponse>();
        while (await reader.ReadAsync(ct))
            rows.Add(Read(reader));
        return rows;
    }

    // 요청 값은 SQL 문자열에 붙이지 않고 매개변수로 전달한다.
    private static MySqlCommand Command(MySqlConnection connection, MySqlTransaction? transaction, string sql, params (string Key, object? Value)[] values)
    {
        var command = new MySqlCommand(sql, connection, transaction);
        foreach (var (key, value) in values)
            command.Parameters.AddWithValue(key, value ?? DBNull.Value);
        return command;
    }

    private static WorkOrderResponse Read(MySqlDataReader reader) => new(
        reader.GetInt32(0),
        reader.GetString(1),
        reader.IsDBNull(2) ? null : reader.GetString(2),
        reader.GetString(3),
        Utc(reader.GetDateTime(4)),
        reader.IsDBNull(5) ? null : Utc(reader.GetDateTime(5)),
        Utc(reader.GetDateTime(6))
    );
    private static DateTimeOffset Utc(DateTime value) => new(DateTime.SpecifyKind(value, DateTimeKind.Utc));
}
