# Flask 웹의 조회 API — 현재 구현 기준

2026-10-22. 브라우저는 Flask에 접속하고 Flask는 고정된 ASP.NET Core GET API만 호출한다. DB 접근·검사 저장·알림 확인/조치/해제는 API/MFC 담당이다. 웹은 POST/PUT/PATCH/DELETE를 405로 거부한다.

## 경로

화면 기본 주소 `/`와 `/inspections`는 검사 이력, `/overview`는 검사 현황이다. 첫 화면·메뉴 순서 변경이며 아래 서버 API 경로와 계약은 유지한다.

| Flask GET | ASP.NET Core GET | 의미 |
| --- | --- | --- |
| `/api/health` | 없음 | Flask 자체 실행 확인 |
| `/api/ready` | `/api/v1/database/health` | DB 읽기 연결 확인 |
| `/api/dashboard/connection` | `/api/v1/health`, `/api/v1/database/health` | API/DB 상태를 각각 확인 |
| `/api/dashboard/passages/latest` | `/api/v1/mfc/inspections/latest`, 반환 ID의 `/api/v1/passages/{id}` | 최신 회차 표시·원문 |
| `/api/dashboard/passages/{id}` | `/api/v1/mfc/inspections/{id}`, `/api/v1/passages/{id}` | 지정 회차 표시·원문 |
| `/api/images/{result_id}` | `/api/v1/mfc/images/{result_id}` | 검사 사진 고정 프록시 |
| `/api/dashboard/history` | `/api/v1/passages` | 이력 검색·페이지·상한 |
| `/api/dashboard/export.csv` | `/api/v1/passages/export.csv` | 선택일/출처 전체 CSV |
| `/api/dashboard/statistics` | `/api/v1/statistics/inspections` | 선택 기간 통계 |
| `/api/dashboard/work-orders/current` | `/api/v1/work-orders/current` | 진행 중 작업 DB 기록 |
| `/api/dashboard/work-orders/{id}` | `/api/v1/work-orders/{id}` | 지정 작업 DB 기록 |
| `/api/dashboard/quality/summary` | `/api/v1/quality/summary` | 최근 공정 품질 집계 |
| `/api/dashboard/quality/alerts` | `/api/v1/quality/alerts` | 상태·한도별 알림 목록 |

현재 실행 서버에서 위 연결을 확인했으나 GitHub API 브랜치/main에는 최신 이력·CSV·통계·품질/알림 경로가 아직 반영되지 않았다. API 담당자의 최신 코드 공유와 함께 통합한다. Flask가 해당 API를 새로 구현하거나 DB 조회로 대신하지 않는다.

## 데이터·판정·시각

API 원본은 UTF-8·snake_case·최상위 객체다. Flask가 브라우저 응답을 `{ "data": ... }`로 감싼다. 실패는 `{ "error": { "code": ..., "message": ... } }`이며 SQL·비밀번호·원본 예외는 노출하지 않는다.

- DB 원문 OK/NG/UNDECIDABLE과 표시 PASS/DEFECT/HOLD를 구분한다. PENDING/NOT_REQUIRED/ERROR를 정상으로 채우지 않는다.
- 단건은 표시 응답의 실제 passage_id로 원문을 조회하고 ID·채널/결과 형식을 검증한다. 두 GET이 하나의 DB 트랜잭션이라는 보장은 없다.
- `DATABASE`는 DB에서 읽었다는 뜻이다. 실제 검출 여부는 `source`로 구분하며 검사 완료와 실제 배출 완료는 별개다.
- API 시각은 UTC, 화면은 Asia/Seoul이다. 누락된 시각을 현재 시각으로 채우지 않는다.
- 이미지 URL은 `/api/v1/mfc/images/양의정수`만 허용한다. `image_path`·외부 URL·로컬 파일 경로를 열지 않는다. JPEG/PNG/BMP·최대10MiB, 브라우저에서 실제 파일 디코딩 실패도 구분한다.

## 이력·CSV·통계

이력은 from_date/to_date, component_type, final_judgment, execution_status, passage_id, source, page, page_size, snapshot_max_passage_id만 허용한다. 기본 source는 VISION_PC다. 서버 계약은 SIMULATOR/all도 유지한다. 화면의 시험 기록 선택 항목만 제거했고 실제 검출/전체 선택은 유지한다. 새 검색/새로고침은 상한을 새로 받고 페이지 이동은 같은 상한을 사용한다. 목록1행은 제품1회차다.

CSV는 `date=YYYY-MM-DD`와 source만 받는다. 서버가 만든 파일을 크기·MIME·UTF-8 형식 확인 후 전달하며 파일명은 Flask가 정한다. 현재 목록 검색 조건/페이지와 별개인 선택일 전체 범위다. Flask가 DB나 여러 목록 페이지를 수집해 CSV를 만들지 않는다.

기간 통계는 from_date/to_date, 선택 component_type, source만 받는다. 양 끝 포함31일·후보1만 제품 한도, `MANUAL` 갱신, 전체 제품 유효성 정책, 날짜/품종/출처와 수량 합계/일별 합계를 검증한다. 서버의 유형별 비율·반올림을 보존한다. 도넛은 정상/불량만 사용하고 보류는 수량으로 표시한다. 미완료 표시를 제거했어도 서버 pending_count 계약은 보존한다.

최근 품질은 기간 통계와 별개다. 최근60분·유효100개·주의3%/점검5%는 서버의 임시 감시 정책이다. 서버 비율/표본 상태·구간을 그대로 표시하고 웹이 평가·알림 생성·확인·해제를 요청하지 않는다. 알림은 status(active/all/OPEN/ACKNOWLEDGED/RESOLVED), limit1~100만 허용한다.

## 갱신·오류

웹은 진입/탭 이동과 명시 버튼으로 조회한다. 5초 자동 갱신을 사용하지 않는다. 통계 갱신 실패 시 이전 성공 수치를 구분해 표시하고, 최초 실패는 미수신으로 표시한다. 오류를 가상 자료·정상0건·0%로 바꾸지 않는다.

연결 상태 API의 HTTP200 자체가 API/DB 정상이라는 뜻은 아니다. 응답의 api.ok와 database.ok를 따로 확인한다. 읽기 연결 성공은 스키마·쓰기·사진 준비·물리 배출 완료를 보장하지 않는다.

| 상황 | 처리 |
| --- | --- |
| 잘못된/중복/허용하지 않은 조회 조건 | 400, 업스트림 요청 전에 차단 |
| 회차 없음·사진 미등록/파일 없음 | 404 또는 해당 없음 표시, 가상 대체 없음 |
| 잘못된 응답·다른 회차·지원하지 않는 이미지/용량 초과 | 502, 안전한 오류 안내 |
| 서버/DB 연결 불가·품질 감시 비활성·통계 한도 | 503, 사유 구분 |
| 요청 시간 초과 | 504, 수동 재조회 |
| 웹 쓰기 요청 | 405, 전달하지 않음 |

`/equipment`는 제거되어404다. 개발용 `/preview/*`는 기본 비활성이며 Pi에는 가상 데이터/내보내기 모듈을 배포하지 않아404를 유지한다. 과거 DB 도구는 기본 웹 팩토리에서 등록하지 않는다.
