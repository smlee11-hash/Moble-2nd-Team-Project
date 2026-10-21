# Flask 웹의 조회 API

## 2026-10-21 품질 GET 후속

- `/api/dashboard/quality/summary`는 고정 `/api/v1/quality/summary`를 조회한다. 단일 회차·기간 전체 통계와 별개인 최근 품질 현황이다.
- `/api/dashboard/quality/alerts`는 status(active/all/OPEN/ACKNOWLEDGED/RESOLVED), limit(정수1~100)만 검증·인코딩해 고정 `/api/v1/quality/alerts`를 조회한다. 중복·추가 매개변수·임의URL은400이며 업스트림에 보내지 않는다.
- 두 응답의 DATABASE/UTC/필드·표본 null/숫자·상태·유형을 검증하고 허용 필드만 브라우저의 data에 담는다. QUALITY_DISABLED503은 기능 비활성, 404는 미적용,400은 조건 오류,409는 재조회 필요, 그 외 실패는 안전한 일반 오류로 구분한다.
- 브라우저는 이전 요청 종료 후5초 간격으로 갱신하고 실패 시 이전 값과 상세를 숨긴다. 마지막 성공 조회/응답 시각은 따로 남긴다. 모든 쓰기는405이며 웹 알림 확인·조치 입력·해제·평가 API는 없다.
- 전체 목록·실제 CSV·출처 필드 추가는 제안 단계다. 현재 구현에 미구현 목록 경로 호출을 추가하지 않았다. [최신 기능표](WORKSPACE_FUNCTIONS_2026-10-21.md).

## 2026-10-21 작업 조회 후속

Flask `GET /api/dashboard/work-orders/current`와 `GET /api/dashboard/work-orders/{id}`는 fefa284의 같은 접미 경로 `/api/v1/work-orders/...`만 호출한다. 응답은 `{data:{work_order:<검증된 7개 DTO 필드>,scope:"WORK_ORDER_READ",device_state_available:false}}`다. 현재 작업 없음404, 작업 중복409, 구버전의 코드 없는 일반404는 기능 대기501, 잘못된 DTO는502다. POST/PUT/PATCH/DELETE는 여전히405다.

회차 분석/기준 탭은 기존 `/api/dashboard/passages/...`를 사용한다. 서비스 진단은 기존 connection 응답을 사용한다. 품질 알림의 후속 연결은 위 절을 따르며 기간 전체 집계·이벤트·규칙 관리 계약은 임의 확정하지 않는다. [탭별 기능과 실제 연결 확인](WORKSPACE_FUNCTIONS_2026-10-21.md).

아래는 기존 회차 연결 계약이다.

2026-10-20. Flask는 MySQL에 직접 접속하지 않는 HTTP GET 클라이언트다. 기존 Flask 저장/통계 API는 기본 앱에서 제공하지 않는다.

검토 기준: feature/opencv 커밋 `a86aff1693563e3e6d9ff78ba2704a733d03a02e`의 Controllers·PassageResponse·MfcInspectionResponse·Program.cs. ASP.NET Core는 snake_case, 최상위 DTO 객체를 반환하며 Flask는 브라우저 응답에 `{ "data": ... }`를 사용한다. 실패는 `{ "error": { "code": ..., "message": ... } }`다.

| Flask 경로 | 연결하는 ASP.NET Core 경로·의미 |
| --- | --- |
| GET /api/health | Flask 자체 실행 확인. API/DB 연결을 확인하지 않음 |
| GET /api/ready | GET /api/v1/database/health. CONNECTED는 읽기 연결 확인이며 schema_verified/ready_for_inspections를 과장하지 않음 |
| GET /api/dashboard/connection | /api/v1/health 및 /api/v1/database/health를 각각 확인. 응답의 api.ok와 database.ok를 별도로 읽어야 함 |
| GET /api/dashboard/passages/latest | /api/v1/mfc/inspections/latest가 반환한 실제 ID로 /api/v1/passages/{ID} 조회 |
| GET /api/dashboard/passages/{ID} | /api/v1/mfc/inspections/{ID}와 /api/v1/passages/{ID} 조회 |
| GET /api/images/{resultID} | 고정 /api/v1/mfc/images/{resultID} 경유. JPEG/PNG/BMP만 제공 |

회차 응답은 `{data:{passage:<DB원문DTO>,display:<MFC표시DTO>,scope:"SINGLE_PASSAGE",inspection_source_available:false,discharge_confirmation_available:false}}`다. 원문의 final_judgment OK/NG/UNDECIDABLE과 표시의 PASS/DEFECT/HOLD를 따로 유지한다. PENDING/NOT_REQUIRED/ERROR·복수 검사에 대한 API HOLD를 정상으로 채우지 않는다. 임의 카메라 행 선택/검사 결과 합치기를 하지 않는다. 두 HTTP 조회가 하나의 DB 스냅샷이라는 보장은 없다.

카메라의 image_url은 `/api/v1/mfc/images/양의정수`만 허용하고 같은 위치 원본 결과 ID와 맞는지 확인해 image_proxy_url=/api/images/{ID}로 표시한다. DB의 image_path를 URL이나 로컬 파일 접근 경로로 사용하지 않는다. 외부 URL·임의 경로·API 리다이렉트를 따라가지 않는다. JSON은2MiB, 이미지는10MiB, 요청당 제한 시간은 기본5초다.

| 오류 | 의미 |
| --- | --- |
| 400 INVALID_ID | 유효하지 않은 정수 ID. 업스트림 조회 안 함 |
| 404 NO_INSPECTIONS / PASSAGE_NOT_FOUND | 빈 DB 또는 없는 회차. demo/이전 결과로 대체 안 함 |
| 404 IMAGE_NOT_AVAILABLE | 이미지 파일 미준비 |
| 503 API_UNAVAILABLE | API 접속 실패 |
| 503 DATABASE_UNAVAILABLE | API의 DB 연결·권한·구조 오류 |
| 504 API_TIMEOUT | 응답 시간 초과 |
| 502 API_BAD_RESPONSE | 잘못된 JSON/DTO·다른 회차·DEMO 출처·위험 이미지 경로·지원하지 않는 응답 |
| 501 API_CAPABILITY_PENDING | 전체 snapshot/통계·설비·알림 등 현재 API 미제공 |
| 405 | Flask에 POST/PUT/PATCH/DELETE 요청. 전달/DB 저장하지 않음 |

연결 상태 API의 HTTP200은 상태 확인 요청 자체가 처리됐다는 뜻이다. DB 실패 시에도 `api.ok=true,database.ok=false`일 수 있으며 UI는 두 상태를 따로 표시한다. /api/ready의200은 읽기 연결만 확인하며 검사 저장/필수 검사·스키마·이미지/배출 완료를 보장하지 않는다. 원본 예외·비밀번호·SQL은 브라우저에 전달하지 않는다.
# 이력·상세 UI 후속 경로 — 2026-10-20

- `GET /inspections`: 실제 목록 API 준비 안내와 번호별 상세 진입. 목록을 만들기 위해 ID를 순차 조회하지 않는다.
- `GET /inspections/<id>`: 기존 `/api/dashboard/passages/<id>`를 이용하는 실제 상세 페이지.
- `GET /inspections?passage_id=<id>`: 이전 북마크 호환용 상세 페이지 리다이렉트. 잘못된 번호는400.
- `GET /preview/inspections`, `GET /preview/inspections/<id>`, `GET /preview/data`: `UI_PREVIEW_ENABLED=true`일 때만 활성화, 기본404. 예시 응답의 `source=UI_PREVIEW`, `persisted=false`. 실제 API/DB 호출 없음.

목록 검색은 가상 화면 안에서만 실행한다. 미래의 ASP.NET Core 목록 API 경로·필터/정렬·페이지 응답은 아직 합의하지 않았으며 이번 변경에서 추가하지 않았다.


## 개발 미리보기 CSV — 2026-10-21

GET /preview/inspections.csv?date=YYYY-MM-DD는 UI_PREVIEW_ENABLED=true일 때만 동작한다.
선택한 한국 날짜의 메모리 예시 전체를 UTF-8 BOM CSV attachment로 제공하며 API/DB를 호출하지 않는다.
날짜는 현재 예시 표의 회차 created_at 기준이다. page/검색 필터를 받지 않으며 중복·잘못된 날짜/추가 인자는400, 빈 날짜와 비활성은404다.
CSV의 파일명/출처에 UI_PREVIEW를 표시한다. 실제 /api/dashboard/export.csv의501 상태는 그대로다.
이 개발 경로를 ASP.NET Core의 새 목록/저장 계약으로 해석하지 않는다.
