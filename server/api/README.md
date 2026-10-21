# ASP.NET Core API

업데이트: **2026-10-21 / 우지훈**

## 구현과 처리 흐름

검사 PC의 YOLO·OpenCV가 만든 판정과 검출 이미지를 받는다. 서버는 영상 추론을 수행하지 않는다.

- 저장: InspectionSubmissionsController → InspectionSubmissionService(규약 검증) → InspectionSubmissionSaveService(저장 조율) → InspectionImageStorageService(PNG 보관)·InspectionSubmissionRepository(SQL) → 커밋·응답.
- 조회: PassagesController/MfcController → InspectionQueryService → InspectionRepository. MFC 표시용 변환은 MfcInspectionService가 담당한다.
- 작업: WorkOrdersController → WorkOrderService → WorkOrderRepository. 작업 API는 MCU 운전 시작·정지 명령이 아니다.
- [Program.cs](src/Manufacturing.Server/Program.cs)는 설정·처리 객체·JSON/오류 응답을 등록한다. [DTOs](src/Manufacturing.Server/DTOs)는 계약, [Data](src/Manufacturing.Server/Data)는 DB 연결·쓰기 잠금·트랜잭션이다. C#33파일에 한국어 설명 주석을 추가했다.

## 실행·설정

.NET SDK는 [global.json](global.json), 대상 프레임워크는 net8.0이다. PC에서는 Visual Studio의 [솔루션](Manufacturing.Server.sln)이나 실행.cmd를 사용한다. .cmd는 Windows용이며 Pi에서는 Linux ARM64용 배포 후 터미널에서 `dotnet Manufacturing.Server.dll`로 수동 실행하고 Ctrl+C로 종료한다. 서비스 등록·자동 시작은 사용하지 않는다.

- 실행.cmd: localhost5000.
- 실행_MFC연결시험.cmd: LAN5000·명시적 DEMO 활성화.
- 실행_Flask연결시험.cmd: LAN5000·DEMO/사진 시험 비활성화. 실제 DB 공동 시험에 사용 가능하다.
- 같은5000포트의 API 실행 파일을 동시에 켜지 않는다. 위 파일들은 같은 서버의 실행 설정을 바꾸는 도구다.

[appsettings.Local.example.json](src/Manufacturing.Server/appsettings.Local.example.json)을 같은 폴더의 appsettings.Local.json으로 복사하고 실제 비밀번호를 로컬에서 입력한다. 예시의 REPLACE_WITH_LOCAL_DB_PASSWORD는 실제 비밀번호가 아니다. Local 설정 변경 후 서버를 재시작한다.

| 설정 | PC 시험 | Pi 이전 후 |
| --- | --- | --- |
| DB 주소·포트 | 기존 SSH 터널127.0.0.1:13306 | 같은Pi MySQL127.0.0.1:3306 |
| DB·계정 | component_inspection / inspection_api | 동일DB·계정, 별도 로컬 비밀번호 |
| InspectionImages:RootPath | API PC의 전용 보관 폴더·OS 쓰기 권한 | Pi 보관 폴더·OS 쓰기 권한, 이미지도 함께 이전 |
| InspectionStorage:Enabled | 기본false. 저장 시험 준비 후true | 준비된 운영 설정에서true |

DB 담당자 준비 완료 보고(10/21): inspection_api 생성, work_orders·검사3테이블·알림3테이블 권한 적용, Pi 컨테이너 내부 TCP 로그인·회차1 조회 성공. 사용자가 우리PC의 새 계정 연결 시험 통과를 확인했다. 실제Pi 저장·재전송·이미지와 공동 시험은 별도다. DB 계정 Host=%와 MySQL LAN 공개는 다른 설정이다. MySQL3306을 LAN에 새로 열 필요가 없다.

현재 SQL 권한은 work_orders SELECT/INSERT/UPDATE와 passages·inspection_results·defect_details SELECT/INSERT다. 계정·DDL·DELETE는 실행하지 않는다. 알림3테이블 권한은 후속용이며 알림 기능·규칙 적재는 아직 없다.

## 주요 API

| 방식·경로 | 역할 |
| --- | --- |
| GET /api/v1/health | API 실행 상태. DB 연결·쓰기 검증과 별개 |
| GET /api/v1/database/health | DB 로그인·SELECT1. 전체 스키마/쓰기 준비 완료를 뜻하지 않음 |
| POST /api/v1/work-orders/start | 작업 생성+시작 |
| GET /api/v1/work-orders/current | 현재 RUNNING 작업 |
| GET /api/v1/work-orders/{id} | 특정 작업 |
| POST /api/v1/work-orders/{id}/finish | 작업 종료, 본문 없음 |
| POST /api/v1/inspection-bundles/identity | UUID 발급만 수행, DB 회차 생성 아님 |
| POST /api/v1/inspection-bundles/validate | 통합 JSON 관계 검증만 수행, saved=false |
| POST /api/v1/inspection-submissions/validate | multipart JSON·PNG 검증만 수행, saved=false·database_checked=false |
| POST /api/v1/inspection-submissions | 검증 후 실제 검사 저장·동일 재전송 처리 |
| GET /api/v1/passages/{id} | DB 코드 기준 제품 회차·채널·불량 상세 |
| GET /api/v1/mfc/inspections/latest 또는 /{id} | MFC 규약으로 변환한 실제 DB 회차 |
| GET /api/v1/mfc/images/{resultId} | DB 채널 결과에 연결된 이미지 |

기존 /api/v1/inspections/validate는 초기 측면 형식 검증용이며 실제 저장 경로가 아니다. DEMO는 설정으로 켠 시험 결과이며 실제 DB 기록과 구분한다.

### 작업 번호와 검사 번호

작업 시작 요청 예시는 [work_orders.http](examples/work_orders.http)에 있다. name과 소문자32자리 UUID request_id를 보내면 DB 자동 생성 work_order_id가 반환된다. 같은 시작ID·같은 내용은 기존 작업을 반환하고 종료된 작업을 재시작하지 않는다. 다른 내용은409, 다른 RUNNING작업 중 새 시작도409다. 현재 작업 없음404·다중 활성409이며 번호를 임의 선택하지 않는다. 종료 반복은 최초 종료 시각을 유지한다.

생산 작업 하나에 제품 검사 회차가 여러 개 속한다. 제품 하나의 inspection_id와 전송 request_id는 PC가 유지하는 별도 UUID이고 passage_id는 저장 후 DB가 생성한 제품 회차 번호다. MCP제품 한 개는 회차1개·채널 결과3개이며 누락 핀은 각 채널 아래 불량 상세로 기록한다. 카메라 모듈은 TOP만 검사하고 좌우는 NOT_REQUIRED다.

### 실제 검사 업로드

Content-Type은 multipart/form-data다. metadata 텍스트 필드1개에 JSON을 넣고 top_image·left_image·right_image 필드에 검출 PNG를 보낸다. 검사 비대상 채널은 파일을 생략한다.

```json
{
  "contract_version": "inspection-upload-v1",
  "work_order_id": 1,
  "top_model_version": "실제-모델-버전",
  "bundle": {
    "schema_version": 2,
    "inspection_id": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
    "request_id": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
    "component_type": "MCP3008",
    "process_context": null,
    "cameras": [
      {"position":"TOP","status":"PASS","criteria_version":"top-v1","inspected_at":"2026-10-21T13:00:00+09:00","image_path":null,"reason":null,"defects":[]},
      {"position":"LEFT","status":"DEFECT","criteria_version":"side-v1","inspected_at":"2026-10-21T13:00:01+09:00","image_path":null,"reason":null,"defects":[{"defect_type":"MCP_PIN_MISSING","pin_number":3},{"defect_type":"MCP_PIN_MISSING","pin_number":6}]},
      {"position":"RIGHT","status":"PASS","criteria_version":"side-v1","inspected_at":"2026-10-21T13:00:01+09:00","image_path":null,"reason":null,"defects":[]}
    ]
  }
}
```

위 작업 번호는 실제 시작 응답으로 바꾼다. UUID는 새 제품마다 생성하고 재전송에서는 원래 값을 유지한다.

- metadata 최대32KiB, PNG 각5MiB 이하, 전체 요청16MiB 이하. 비인터레이스8bit RGB/RGBA PNG, 한 변 최대8192px·2000만 화소. 확장자뿐 아니라 PNG 구조·CRC·압축 내용을 검증한다.
- 필수 채널은 PASS/DEFECT/HOLD로 완료된 뒤 저장한다. PENDING/ERROR·미확정 품종은 최종 저장 대상이 아니다. HOLD는 사유가 필수이며 실행 오류와 구분한다.
- LEFT 핀1~8, RIGHT9~16. TOP 불량은 MCP_LABEL_MISSING 또는 CAM_LENS_MISSING, 측면은 MCP_PIN_MISSING이다. HOLD→DEFECT→PASS 우선순위로 제품 최종 판정을 모은다.
- API PASS/DEFECT/HOLD는 DB OK/NG/UNDECIDABLE로 변환한다. 시간대가 있는 ISO8601을 받아 UTC로 저장한다.

| 응답 | 의미·PC 처리 |
| --- | --- |
| 201 SAVED | 신규 저장 성공. saved=true, inspection_id·request_id·passage_id·final_judgment 반환 |
| 200 ALREADY_SAVED | 같은 UUID·같은 내용의 저장된 결과. 최초와 같은 passage_id를 반환하며 행을 늘리지 않음 |
| 400 INVALID_SUBMISSION | 규약·이미지 오류. 내용 확인 |
| 409 SUBMISSION_CONFLICT | 같은 검사/요청 ID에 다른 내용. 덮어쓰지 않고 원본과 ID 확인 |
| 422 WORK_ORDER_NOT_RUNNING | 신규 저장 대상 작업이 RUNNING이 아님. 원본을 보관하고 상태 확인 |
| 503 | 저장 비활성·DB/이미지/설정 장애·잠금 대기. 원본을 보관하고 원인 확인 후 같은 요청으로 재전송 |

이미지는 `<inspection_id>/<payload_hash>/<ROLE>.png`로 서버에 보관하고 DB에는 상대 경로를 기록한다. 같은 원본 재전송에서 이미지를 대조·재사용한다. 이미지 보관 후 SQL을 확정하고 중간 SQL 실패 시 전체 행을 롤백한다. DB 확정 여부가 불분명하면 이미지를 즉시 삭제하지 않고 재전송에 재사용한다. 장기 미참조 이미지 정리는 후속이다.

**재전송은 재촬영이 아니다.** UUID·검사 시각·판정·이미지까지 같은 자료를 다시 보낸다. 저장된 요청은 작업 종료 후에도 성공 결과를 다시 받을 수 있다. 미전송 신규 결과는 종료 후 저장할 수 없으므로 PC 보관 큐가 전송을 마친 뒤 작업을 종료한다. PC의 영속 보관·자동 재전송은 검사 프로그램 담당이 구현한다.

## 검증과 남은 작업

기존 로컬 검증: 독립 MySQL53건, 업로드/작업HTTP32건, 기존HTTP96건, 저장Service18건 통과. 이번 공유 경로에서도 Release 빌드 경고0·오류0과 HTTP32+96건을 재확인했다. 빌드는 캐시 패키지를 사용했고 온라인 취약성 조회는 수행하지 않았다. [검증 폴더](검증)에 해당 소스를 포함한다. 실제 Pi 쓰기·실촬영·MFC/Flask 공동 확인과 구분한다.

```powershell
dotnet build src/Manufacturing.Server/Manufacturing.Server.csproj --configuration Release
python 検証/submission_api_checks.py --regression
dotnet run --project 検証/submission_storage/SubmissionChecks.csproj --configuration Release
```

HTTP 시험은 전용5019·임시 작업 폴더를 사용하며 실제 DB에 쓰지 않는다. submission_mysql_checks.py는 Windows MySQL8.2 실행 파일이 필요하며 전용13317/API5020의 새 데이터 디렉터리를 사용한다. 기존 DB에 연결하지 않는다. 산출물은 build 아래에 모은다.

남은 작업: inspection_api로 실제Pi 저장·재전송 시험, 실촬영→저장→MFC/Flask 표시, Pi 이전·터미널 수동 실행, 불량률 집계·주의3%/점검5% 알림 API, 실행 오류 기록·미참조 이미지 정리. 품질 감시는 기본 비활성이며 집계 구간·최소 수량은 미확정이다. 담당자 코드에 계약 적용과 최종 공통 합의는 별도다.

Visual Studio 기본 프로필은 localhost 수신이다. 다른 PC/Pi Flask 연결 시험 시 실행 인수 `--urls http://0.0.0.0:5000 --AllowedHosts *`를 지정하고 실제 접속자는 서버PC의 LAN IP를 사용한다. 이 설정은 DB3306 공개와 별개다.
