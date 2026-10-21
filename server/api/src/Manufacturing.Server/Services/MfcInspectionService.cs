// DB 코드·채널 결과를 MFC 표시 규약으로 변환하고 별도의 시험 결과를 만든다.
// 실제 검출·장비 제어는 하지 않는다. DB 자료와 DEMO 자료의 출처를 응답에 표시한다.
using Manufacturing.Server.DTOs;

namespace Manufacturing.Server.Services;

public sealed class MfcInspectionService
{
    // DB 조회 결과를 변환한다. 채널 누락·중복과 최종 판정 충돌도 확인해 표시용 상태에 반영한다.
    public MfcInspectionResponse FromDatabase(PassageResponse passage)
    {
        bool module = passage.ComponentType == "RASPBERRY_PI_CAMERA_MODULE";
        var cameras = new[]
        {
            "TOP",
            "LEFT",
            "RIGHT"
        }.Select(role =>
        {
            var results = passage.Results.Where(r => r.Position == role).ToArray();
            if (results.Length == 0)
                return new MfcCameraResponse(role, module && role != "TOP" ? "NOT_REQUIRED" : "PENDING", [], [], null, null, null);
            // 중복 항목은 임의 선택하지 않는다. 현재 계약은 카메라별 결과 1건이다.
            if (results.Length != 1)
                return new MfcCameraResponse(role, "HOLD", [], [], null, null, "같은 카메라의 결과가 여러 건입니다. 항목 통합 규칙을 확인해 주세요.");
            var r = results[0];
            var status = Judgment(r.Judgment) ?? "HOLD";
            return new MfcCameraResponse(role, status, r.Defects.Where(d => d.PinNumber.HasValue).Select(d => d.PinNumber!.Value).Distinct().Order().ToArray(), r.Defects.Select(d => d.DefectType switch
            {
                "PIN_MISSING" => "MCP_PIN_MISSING",
                "LABEL_MISSING" => "MCP_LABEL_MISSING",
                "LENS_MISSING" => "CAM_LENS_MISSING",
                _ => d.DefectType
            }).Distinct().Order().ToArray(), string.IsNullOrWhiteSpace(r.ImagePath) ? null : $"/api/v1/mfc/images/{r.ResultId}", r.InspectedAt, status == "HOLD" ? "판정 보류 또는 미지원 판정입니다." : null);
        }).ToArray();
        bool pending = cameras.Any(c => c.Status == "PENDING");
        // 저장된 최종 판정이 있어도 필요한 채널이 빠졌으면 완료로 표시하지 않는다.
        string? final = pending ? null : Judgment(passage.FinalJudgment);
        if (!pending && final is not null)
        {
            string aggregate = cameras.Any(c => c.Status == "HOLD") ? "HOLD" : cameras.Any(c => c.Status == "DEFECT") ? "DEFECT" : "PASS";
            // DB 최종 판정과 상세가 충돌하면 양품으로 표시하지 않고 확인 대상으로 남긴다.
            if (aggregate != final)
                final = "HOLD";
        }

        return new(
            "DATABASE",
            $"passage:{passage.PassageId}",
            passage.PassageId,
            module ? "CAMERA_MODULE" : passage.ComponentType,
            pending || final is null ? "PENDING" : "COMPLETED",
            final,
            cameras
        );
    }

    private static string? Judgment(string? value) => value switch
    {
        "OK" => "PASS",
        "NG" => "DEFECT",
        "UNDECIDABLE" => "HOLD",
        _ => null
    };
    // MFC 화면 연결 시험용 고정 자료다. 실제 DB에 결과를 저장하거나 장비를 실행하지 않는다.
    public MfcInspectionResponse Demo(string scenario)
    {
        var cameras = new[]
        {
            "TOP",
            "LEFT",
            "RIGHT"
        }.Select(role =>
        {
            string status = scenario switch
            {
                "pending" when role != "TOP" => "PENDING",
                "error" when role == "LEFT" => "ERROR",
                "hold" when role == "LEFT" => "HOLD",
                "defect" when role == "LEFT" => "DEFECT",
                "module" when role != "TOP" => "NOT_REQUIRED",
                _ => "PASS"
            };
            return new MfcCameraResponse(
                role,
                status,
                status == "DEFECT" ? [3, 6] : [],
                status == "DEFECT" ? ["MCP_PIN_MISSING"] : [],
                status is "PENDING" or "NOT_REQUIRED" or "ERROR" ? null : $"/api/v1/mfc/demo/images/{role}",
                status is "PENDING" or "NOT_REQUIRED" or "ERROR" ? null : DateTimeOffset.Parse("2026-10-19T00:00:00Z"),
                status is "ERROR" or "HOLD" ? "화면 확인용 시험 상태입니다." : null
            );
        }).ToArray();
        return new(
            "DEMO",
            $"demo:{scenario}",
            null,
            scenario == "module" ? "CAMERA_MODULE" : "MCP3008",
            scenario == "error" ? "FAULT" : scenario == "pending" ? "PENDING" : "COMPLETED",
            scenario is "error" or "pending" ? null : scenario == "defect" ? "DEFECT" : scenario == "hold" ? "HOLD" : "PASS",
            cameras
        );
    }

    // 보유 사진을 화면에 표시하는 시험이다. 추론/DB 결과로 취급하지 않는다.
    public MfcInspectionResponse PhotoPreview(IReadOnlyDictionary<string, string> photoUrls)
    {
        var cameras = new[]
        {
            "TOP",
            "LEFT",
            "RIGHT"
        }.Select(role =>
        {
            bool available = photoUrls.TryGetValue(role, out var url);
            return new MfcCameraResponse(role, available ? "HOLD" : "PENDING", [], [], available ? url : null, null, available ? "보유 사진 표시 시험 · 자동 검사 미실행" : "해당 채널 시험 사진 미준비");
        }).ToArray();
        bool incomplete = cameras.Any(camera => camera.Status == "PENDING");
        return new("DEMO", "demo:photo-preview", null, "MCP3008", incomplete ? "PENDING" : "COMPLETED", incomplete ? null : "HOLD", cameras);
    }

    // 실제 검사 사진이 아닌 전송·화면 배치 확인용 BMP. 채널마다 색상과 막대 수가 다르다.
    public byte[] DemoImage(string role)
    {
        using var stream = new MemoryStream();
        using var writer = new BinaryWriter(stream);
        const int width = 320, height = 180, size = width * height * 3;
        writer.Write((ushort)0x4D42);
        writer.Write(54 + size);
        writer.Write(0);
        writer.Write(54);
        writer.Write(40);
        writer.Write(width);
        writer.Write(height);
        writer.Write((ushort)1);
        writer.Write((ushort)24);
        writer.Write(0);
        writer.Write(size);
        writer.Write(0);
        writer.Write(0);
        writer.Write(0);
        writer.Write(0);
        int count = role == "TOP" ? 1 : role == "LEFT" ? 2 : 3;
        for (int y = 0; y < height; y++)
            for (int x = 0; x < width; x++)
            {
                bool bar = y > 40 && y < 140 && x > 30 && x < 30 + count * 70 && (x - 30) % 70 < 45;
                writer.Write((byte)(bar && role == "RIGHT" ? 240 : 35));
                writer.Write((byte)(bar && role == "LEFT" ? 240 : 35));
                writer.Write((byte)(bar && role == "TOP" ? 240 : 35));
            }

        return stream.ToArray();
    }
}
