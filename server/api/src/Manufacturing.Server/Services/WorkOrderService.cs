// 생산 작업 쓰기 활성 여부와 공통 DB 오류를 처리하고 실제 SQL은 Repository에 맡긴다.
// 작업 상태 관리이며 MCU의 운전 시작·정지 기능과는 별개다.
using Manufacturing.Server.Data;
using Manufacturing.Server.DTOs;
using Manufacturing.Server.Repositories;
using MySqlConnector;

namespace Manufacturing.Server.Services;

public sealed class WorkOrderService(WorkOrderRepository repository, IConfiguration configuration, ILogger<WorkOrderService> logger)
{
    public Task<WorkOrderResponse?> GetAsync(int id, CancellationToken ct) => ExecuteAsync(() => repository.GetAsync(id, ct));
    public Task<WorkOrderResponse?> GetCurrentAsync(CancellationToken ct) => ExecuteAsync(() => repository.GetCurrentAsync(ct));
    public Task<WorkOrderMutationResponse> StartAsync(WorkOrderStartRequest request, CancellationToken ct)
    {
        CheckWrite();
        return ExecuteAsync(() => repository.StartAsync(request, ct));
    }

    public Task<WorkOrderMutationResponse> FinishAsync(int id, CancellationToken ct)
    {
        CheckWrite();
        return ExecuteAsync(() => repository.FinishAsync(id, ct));
    }

    private void CheckWrite()
    {
        if (!configuration.GetValue<bool>("InspectionStorage:Enabled"))
            throw new WorkOrderException(503, "STORAGE_DISABLED", "작업·검사 저장 기능이 비활성화되어 있습니다.");
    }

    private async Task<T> ExecuteAsync<T>(Func<Task<T>> action)
    {
        try
        {
            return await action();
        }
        catch (MySqlException error)
        {
            logger.LogWarning("작업 관리 MySQL 요청 실패. 오류 번호: {Number}", error.Number);
            throw new WorkOrderException(503, "WORK_ORDER_DATABASE_UNAVAILABLE", "DB 연결·작업 관리 권한·테이블을 확인해 주세요.");
        }
        catch (DatabaseAccessException error)
        {
            throw new WorkOrderException(503, error.Status, error.Message);
        }
        catch (SubmissionSaveException error)
        {
            throw new WorkOrderException(error.HttpStatus, error.Code, error.Message);
        }
        catch (Exception error) when (error is ArgumentException or FormatException or OverflowException)
        {
            throw new WorkOrderException(503, "WORK_ORDER_CONFIGURATION_INVALID", "작업 관리 DB 설정을 확인해 주세요.");
        }
    }
}
