using Manufacturing.Server.Services;
using Microsoft.AspNetCore.Mvc;

namespace Manufacturing.Server.Controllers;

[ApiController]
[Route("api/v1/passages")]
[ResponseCache(NoStore = true, Location = ResponseCacheLocation.None)]
public sealed class PassageHistoryController(PassageHistoryService service) : ControllerBase
{
    [HttpGet]
    public async Task<IActionResult> List(CancellationToken ct)
    {
        try { return Ok(await service.ListAsync(PassageHistoryFilter.Parse(Request.Query, false), false, ct)); }
        catch (HistoryException error) { return Failure(error); }
    }
    [HttpGet("export.csv")]
    public async Task<IActionResult> Export(CancellationToken ct)
    {
        try
        {
            var filter = PassageHistoryFilter.Parse(Request.Query, true);
            var result = await service.ListAsync(filter, true, ct);
            return File(PassageHistoryService.Csv(result), "text/csv; charset=utf-8",
                $"inspection_history_{result.FromDate}_{filter.Source}.csv");
        }
        catch (HistoryException error) { return Failure(error); }
    }
    private ObjectResult Failure(HistoryException error) => StatusCode(error.HttpStatus,
        new { code = error.Code, saved = false, message = error.Message });
}
