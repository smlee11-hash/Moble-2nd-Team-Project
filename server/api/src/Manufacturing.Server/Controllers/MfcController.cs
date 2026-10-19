using Manufacturing.Server.Data;
using Manufacturing.Server.Services;
using Microsoft.AspNetCore.Mvc;

namespace Manufacturing.Server.Controllers;

[ApiController]
[Route("api/v1/mfc")]
[ResponseCache(NoStore = true, Location = ResponseCacheLocation.None)]
public sealed class MfcController(InspectionQueryService queries, MfcInspectionService views,
    InspectionImageService images, IConfiguration configuration) : ControllerBase
{
    [HttpGet("inspections/latest")]
    public async Task<IActionResult> Latest(CancellationToken cancellationToken)
    {
        try {
            var id = await queries.GetLatestPassageIdAsync(cancellationToken);
            if (id is null) return NotFound(new { code = "NO_INSPECTIONS", message = "저장된 검사 회차가 없습니다." });
            return await Get(id.Value, cancellationToken);
        } catch (DatabaseAccessException error) { return DatabaseError(error); }
    }

    [HttpGet("inspections/{passageId:int}")]
    public async Task<IActionResult> Get(int passageId, CancellationToken cancellationToken)
    {
        if (passageId <= 0) return BadRequest(new { code = "INVALID_PASSAGE_ID", message = "회차 번호는 양수여야 합니다." });
        try {
            var passage = await queries.GetPassageAsync(passageId, cancellationToken);
            return passage is null ? NotFound(new { code = "PASSAGE_NOT_FOUND", message = "해당 회차가 없습니다." }) : Ok(views.FromDatabase(passage));
        } catch (DatabaseAccessException error) { return DatabaseError(error); }
    }

    [HttpGet("images/{resultId:int}")]
    public async Task<IActionResult> Image(int resultId, CancellationToken cancellationToken)
    {
        if (resultId <= 0) return BadRequest(new { code = "INVALID_RESULT_ID", message = "결과 번호는 양수여야 합니다." });
        try {
            var path = images.Resolve(await queries.GetImagePathAsync(resultId, cancellationToken));
            return path is null ? NotFound(new { code = "IMAGE_NOT_AVAILABLE", message = "서버에 제공 가능한 이미지가 없습니다." })
                : PhysicalFile(path, InspectionImageService.ContentType(path)!);
        } catch (DatabaseAccessException error) { return DatabaseError(error); }
    }

    [HttpGet("demo/inspections/{scenario}")]
    public IActionResult Demo(string scenario)
    {
        if (!configuration.GetValue<bool>("MfcDemo:Enabled")) return NotFound();
        if (scenario is not ("pass" or "defect" or "hold" or "pending" or "error" or "module"))
            return BadRequest(new { code = "INVALID_SCENARIO", message = "pass/defect/hold/pending/error/module 중 선택해 주세요." });
        return Ok(views.Demo(scenario));
    }

    [HttpGet("demo/images/{role}")]
    public IActionResult DemoImage(string role)
    {
        if (!configuration.GetValue<bool>("MfcDemo:Enabled")) return NotFound();
        return role is "TOP" or "LEFT" or "RIGHT" ? File(views.DemoImage(role), "image/bmp") : NotFound();
    }

    private ObjectResult DatabaseError(DatabaseAccessException error) =>
        StatusCode(503, new { code = "DATABASE_UNAVAILABLE", status = error.Status, message = error.Message });
}
