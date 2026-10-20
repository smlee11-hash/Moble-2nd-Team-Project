using Manufacturing.Server.Data;
using Manufacturing.Server.Services;
using Microsoft.AspNetCore.Mvc;

namespace Manufacturing.Server.Controllers;

[ApiController]
[Route("api/v1/database")]
public sealed class DatabaseController(InspectionQueryService service) : ControllerBase
{
    [HttpGet("health")]
    public async Task<IActionResult> GetHealth(CancellationToken cancellationToken)
    {
        try
        {
            await service.CheckConnectionAsync(cancellationToken);
            return Ok(new
            {
                engine = "mysql", status = "CONNECTED",
                message = "MySQL 연결과 SELECT 1을 확인했습니다. 검사 저장 기능은 아직 준비 전입니다.",
                schema_verified = false, ready_for_inspections = false
            });
        }
        catch (DatabaseAccessException error)
        {
            return StatusCode(503, new { code = "DATABASE_UNAVAILABLE", status = error.Status, message = error.Message });
        }
    }
}
