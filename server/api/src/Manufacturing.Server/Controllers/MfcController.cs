// MFC용 검사 결과와 이미지 조회 창구다. 실제 DB 조회와 설정으로 켜는 DEMO 조회를 구분한다.
// HTTP 연결 성공은 카메라·MCU 연결 성공을 뜻하지 않는다.
using Manufacturing.Server.Data;
using Manufacturing.Server.Services;
using Microsoft.AspNetCore.Mvc;

namespace Manufacturing.Server.Controllers;

[ApiController]
[Route("api/v1/mfc")]
[ResponseCache(NoStore = true, Location = ResponseCacheLocation.None)]
public sealed class MfcController(InspectionQueryService queries, MfcInspectionService views, InspectionImageService images, IConfiguration configuration) : ControllerBase
{
    [HttpGet("inspections/latest")]
    public async Task<IActionResult> Latest(CancellationToken cancellationToken)
    {
        try
        {
            var id = await queries.GetLatestPassageIdAsync(cancellationToken);
            if (id is null)
                return NotFound(new { code = "NO_INSPECTIONS", message = "저장된 검사 회차가 없습니다." });
            return await Get(id.Value, cancellationToken);
        }
        catch (DatabaseAccessException error)
        {
            return DatabaseError(error);
        }
    }

    [HttpGet("inspections/{passageId:int}")]
    public async Task<IActionResult> Get(int passageId, CancellationToken cancellationToken)
    {
        if (passageId <= 0)
            return BadRequest(new { code = "INVALID_PASSAGE_ID", message = "회차 번호는 양수여야 합니다." });
        try
        {
            var passage = await queries.GetPassageAsync(passageId, cancellationToken);
            return passage is null ? NotFound(new { code = "PASSAGE_NOT_FOUND", message = "해당 회차가 없습니다." }) : Ok(views.FromDatabase(passage));
        }
        catch (DatabaseAccessException error)
        {
            return DatabaseError(error);
        }
    }

    [HttpGet("images/{resultId:int}")]
    public async Task<IActionResult> Image(int resultId, CancellationToken cancellationToken)
    {
        if (resultId <= 0)
            return BadRequest(new { code = "INVALID_RESULT_ID", message = "결과 번호는 양수여야 합니다." });
        try
        {
            var path = images.Resolve(await queries.GetImagePathAsync(resultId, cancellationToken));
            return path is null ? NotFound(new { code = "IMAGE_NOT_AVAILABLE", message = "서버에 제공 가능한 이미지가 없습니다." }) : PhysicalFile(path, InspectionImageService.ContentType(path)!);
        }
        catch (DatabaseAccessException error)
        {
            return DatabaseError(error);
        }
    }

    [HttpGet("demo/inspections/{scenario}")]
    public IActionResult Demo(string scenario)
    {
        if (!configuration.GetValue<bool>("MfcDemo:Enabled"))
            return NotFound();
        if (scenario is not ("pass" or "defect" or "hold" or "pending" or "error" or "module"))
            return BadRequest(new { code = "INVALID_SCENARIO", message = "pass/defect/hold/pending/error/module 중 선택해 주세요." });
        // 기존 MFC의 '시험 · 품질 보류' 선택으로 사진 표시 시험을 열 수 있다.
        if (scenario == "hold" && configuration.GetValue<bool>("MfcDemo:PhotoPreviewEnabled"))
        {
            var urls = new Dictionary<string, string>();
            foreach (var role in new[]
            {
                "TOP",
                "LEFT",
                "RIGHT"
            }

            )
                if (images.ResolveDemoPhoto(role) is not null)
                    urls[role] = $"/api/v1/mfc/demo/photos/{role}";
            return Ok(views.PhotoPreview(urls));
        }

        return Ok(views.Demo(scenario));
    }

    [HttpGet("demo/images/{role}")]
    public IActionResult DemoImage(string role)
    {
        if (!configuration.GetValue<bool>("MfcDemo:Enabled"))
            return NotFound();
        return role is "TOP" or "LEFT" or "RIGHT" ? File(views.DemoImage(role), "image/bmp") : NotFound();
    }

    [HttpGet("demo/photos/{role}")]
    public IActionResult DemoPhoto(string role)
    {
        if (!configuration.GetValue<bool>("MfcDemo:Enabled") || !configuration.GetValue<bool>("MfcDemo:PhotoPreviewEnabled"))
            return NotFound();
        var path = images.ResolveDemoPhoto(role);
        return path is null ? NotFound(new { code = "DEMO_PHOTO_NOT_AVAILABLE", message = "시험 사진이 준비되지 않았습니다." }) : PhysicalFile(path, InspectionImageService.ContentType(path)!);
    }

    private ObjectResult DatabaseError(DatabaseAccessException error) => StatusCode(503, new { code = "DATABASE_UNAVAILABLE", status = error.Status, message = error.Message });
}
