# API 명세 — 초안 v0.3

기본 주소: `http://127.0.0.1:5000`. 생성 요청은 `Content-Type: application/json` 사용.
브라우저에서 `/api/ready/`처럼 주소 끝에 `/`를 붙여도 동일하게 응답합니다.
9개 업무 테이블과 웹 화면에서 사용하는 현재 API를 설명합니다. 팀원 협의 후 변경할 수 있습니다.
현재 DB에 준비된 검사·분류·환경·설비·알림 값은 모두 가상 데이터입니다.
인증은 아직 구현하지 않았고 현재 서버는 내 PC에서만 접근하도록 설정했습니다.

## 공통 응답

생성 성공은 201, 조회와 동일 요청 재전송은 200입니다.

```json
{"data": {"id": 1}, "replayed": false}
```

실제 `data`에는 각 자원의 필드가 함께 반환됩니다. 목록 응답:

```json
{"data": [], "pagination": {"page": 1, "per_page": 20, "total": 0, "pages": 0}}
```

오류 예:

```json
{"error": {"code": "REQUEST_ID_CONFLICT", "message": "동일 request_id에 다른 내용이 전달되었습니다."}}
```

| 상태 | 의미 |
|---|---|
| 200 | 조회 또는 동일 요청 재전송 |
| 201 | 새 기록 생성 |
| 400 | 필수 필드 누락·잘못된 값·알 수 없는 필드·손상된 JSON |
| 404 | 회차·검사 결과 등 대상 없음 |
| 409 | 요청 ID 충돌·완료 회차에 추가 검사·검사 없는 회차 완료 등 |
| 413 | 요청 본문 1MiB 초과 |
| 415 | JSON Content-Type 아님 |
| 503 | DB 연결·스키마 문제 |

`request_id`는 필수이며 영문·숫자·`_ . : -`, 최대 64자입니다.
생성 API별로 유일해야 하며 송신 프로그램별 접두사를 권장합니다.
같은 사건의 재전송은 같은 ID·내용, 새로운 검사/회차는 새 ID를 사용합니다.
입력 JSON의 키 순서는 무관하지만 불량 배열의 순서는 유지해야 합니다.

## 엔드포인트

| Method | 경로 | 기능 |
|---|---|---|
| GET | /api/health | API 프로세스 상태 |
| GET | /api/ready | DB 연결과 업무 테이블 확인 |
| GET | /api/catalog | 소자·불량 유형·점검 안내 초안 |
| POST, GET | /api/work-orders | 작업 생성·목록 |
| POST, GET | /api/passages | 검사 회차 생성·목록 |
| GET | /api/passages/{id} | 회차 상태·최종 판정 조회 |
| POST, GET | /api/inspections | 검사 결과 생성·목록 |
| GET | /api/inspections/{id} | 복수 불량을 포함한 검사 결과 |
| POST | /api/passages/{id}/finalization | 외부 최종 판정 기록 |
| GET | /api/statistics | 전체·소자별 통계 |
| GET | /api/statistics/components | 위와 같은 응답의 조회 별칭 |
| PATCH | /api/work-orders/{id} | 작업 완료·취소 |
| POST, GET | /api/sort-results | 분류 시도·배출 확인 기록과 목록 |
| POST, GET | /api/equipment-events | 설비 이벤트·온습도·모터·센서 상태 |
| POST, GET | /api/alert-rules | 불량률 알림 규칙 등록·목록 |
| PATCH | /api/alert-rules/{id} | 규칙 활성 여부 변경 |
| POST | /api/alert-rules/{id}/evaluate | 규칙 수동 평가 |
| GET | /api/alerts | 발생 알림 목록 |
| POST, GET | /api/alerts/{id}/actions | 관리자 확인·메모·조치 완료 이력 |

### 작업 생성

```json
{"request_id": "order-001", "name": "MCP3008 가상 검사", "recipe_version": "draft-v1"}
```

`request_id`, `name`(1~100자) 필수. `recipe_version`(1~64자)과 `started_at` 선택.
선택 문자열은 null 허용. `started_at` 미입력 시 서버의 UTC 현재 시각 사용.

### 회차 생성

```json
{"request_id": "passage-001", "work_order_id": 1, "component_type": "MCP3008"}
```

세 필드 모두 필수. `work_order_id`는 존재하는 작업 ID.
소자 코드는 `MCP3008`, `RASPBERRY_PI_CAMERA_MODULE`.
생성 직후 `status=IN_PROGRESS`, `final_judgment=null`입니다.

### 검사 결과 생성

```json
{
  "request_id": "opencv-001",
  "passage_id": 1,
  "position": "LEFT",
  "inspection_item": "PIN_CHECK",
  "judgment": "NG",
  "criteria_version": "draft-v1",
  "source": "SIMULATOR",
  "inspected_at": "2026-10-16T10:00:00+09:00",
  "confidence": 0.95,
  "measurements": {"unit": "pixel"},
  "image_path": "images/sample-001.jpg",
  "defects": [
    {"defect_type": "PIN_MISSING", "pin_number": 3},
    {"defect_type": "PIN_MISSING", "pin_number": 5, "measurements": {"angle_deg": 14.2}}
  ]
}
```

| 필드 | 필수 | 형식·검증 |
|---|---|---|
| request_id | O | 공통 요청 ID 규칙 |
| passage_id | O | 존재하는 미완료 회차의 양의 정수 ID |
| position | O | TOP / LEFT / RIGHT |
| inspection_item | O | 1~64자, 항목 코드 목록은 미정 |
| judgment | O | OK / NG / UNDECIDABLE |
| criteria_version | O | 1~64자 |
| source | O | 1~64자, 검사 알고리즘을 서버에서 확정하지 않음 |
| inspected_at | O | 시간대가 포함된 ISO 8601 시각 |
| confidence | X | null 또는 0~1의 유한한 숫자 |
| measurements | X | null 또는 JSON 객체 |
| image_path | X | null 또는 1~1024자 경로, 서버에서 경로 접근 안 함 |
| defects | X | 최대 512개 배열, 생략 시 빈 배열, null은 불가 |

소자 종류는 회차에서 확인하므로 검사 요청에 중복 입력하지 않습니다.
불량 상세 필드는 `defect_type` 필수, `location`(최대100자), `pin_number`(1~512), `measurements` 선택입니다.
불량 유형은 회차 소자에 허용된 코드만 사용합니다. 목록은 `/api/catalog`로 조회합니다.
핀 범위 512는 저장 형식의 상한이며 실제 모델별 핀 개수를 의미하지 않습니다.
측정 JSON은 중첩 10단계 이하, NaN·Infinity 불가, 정수는 signed BIGINT 범위입니다.
불량 상세는 NG 결과에만 허용합니다. 상세 분류가 아직 없으면 NG에 빈 배열도 허용합니다.
검사 한 건과 모든 불량 상세는 함께 성공하거나 함께 실패합니다.

성공 `data`는 요청 내용에 `id`, `received_at`, 각 상세의 `id`를 추가합니다.
선택값 생략 시 null 또는 빈 배열로 정규화하며 출력 시각은 UTC의 `Z` 형식입니다.

### 최종 판정 기록

```json
{"request_id": "final-001", "final_judgment": "NG", "policy_version": "demo-manual-v1", "source": "SIMULATOR"}
```

네 필드 모두 필수, 문자열 최대 64자. 판정은 OK / NG / UNDECIDABLE.
검사 결과가 1개 이상 있어야 합니다. 서버가 검사들을 조합해 최종 판정하지 않습니다.
입력된 판정·정책 버전·출처·서버 기록 시각을 보존합니다.
현재 완료 이후 수정/추가 검사는 거부하며 동일 요청 재전송만 허용합니다.
실제 소자별 필수 검사를 모두 받았는지는 아직 검증하지 않으므로 팀 합의가 필요합니다.

### 목록 조회와 시간 필터

- 일반 API 목록: `page`(기본1), `per_page`(기본20, 최대100). 기본 검사 API는 최근 ID 순
- 작업 목록: `from`, `to`는 작업 생성 시각
- 회차 목록: `component_type`, `work_order_id`, `final_judgment`, `from`, `to`는 회차 생성 시각
- 검사 목록: `passage_id`, `judgment`, `from`, `to`는 실제 검사 시각
- 시간 구간은 **from 포함, to 미포함**. 시간대가 필수이며 from < to.
- 쿼리의 `+09:00`에서 `+`는 URL 인코딩(`%2B`)해야 함. Postman Params 사용 또는 UTC `Z` 사용 권장.

예: `GET /api/inspections?passage_id=1&per_page=20`

### 통계

`GET /api/statistics?component_type=MCP3008&undecidable_policy=exclude`

선택 필터: `component_type`, `work_order_id`, `from`, `to`(회차 생성 시각).

| 정책 | 분모 | 불량률 |
|---|---|---|
| 생략 | null | null. 건수만 제공 |
| exclude | OK + NG | NG / 분모 × 100 |
| include | OK + NG + UNDECIDABLE | NG / 분모 × 100 |

검사 진행 중인 회차는 항상 분모에서 제외. 분모 0일 때 비율은 null.
`data.overall`과 `data.components`에 total_count, in_progress_count, finalized_count,
ok_count, ng_count, undecidable_count, denominator, defect_rate_percent를 반환합니다.
정책과 시간 기준은 `data.policy`에 함께 반환합니다.
이는 **회차 기준의 전체 불량률**입니다. 아래 알림 규칙의 불량 유형 발생률과는 구분합니다.

## 공정·분류·알림

### 작업 종료

`PATCH /api/work-orders/1`

```json
{"status": "COMPLETED", "ended_at": "2026-10-17T09:00:00Z"}
```

`status`는 COMPLETED 또는 CANCELLED, `ended_at`은 선택입니다. 진행 중 회차가 있으면
완료는 거부합니다. 종료한 작업에는 새 회차를 추가하거나 작업을 다시 시작할 수 없습니다.
같은 상태로 재전송할 수 있지만 종료 시각을 덮어쓸 수 없습니다.

### 분류 결과

`POST /api/sort-results`

```json
{"request_id":"sort-example-001","passage_id":1,"target_route":"REJECT","actual_route":"REJECT","discharge_confirmed":true,"source":"SIMULATOR"}
```

최종 판정된 회차에 기록합니다. 경로는 A/B/C/D/REJECT/HOLD/UNASSIGNED이며 소자별 A~D
배정은 미정입니다. `completed_at`은 선택, 배출 확인 시 `actual_route`가 필수입니다.
목표와 실제 경로가 다른 기록도 보존합니다. 회차마다 여러 시도를 저장할 수 있습니다.
목록은 `passage_id`, `from`, `to`(분류 완료 시각)로 조회합니다.

### 설비 이벤트와 상태 스냅샷

`POST /api/equipment-events`

```json
{
  "request_id":"telemetry-example-001", "device":"공정 모니터",
  "event_type":"TELEMETRY", "level":"INFO", "message":"[가상] 정상 동작 예시",
  "source":"SIMULATOR", "occurred_at":"2026-10-17T08:00:00Z",
  "process_stage":"검사 대기",
  "sensor_state":{"simulated":true,"temperature_c":26.4,"humidity_percent":48.2,"entry_sensor":true,"inspection_sensor":false,"discharge_sensor":true,"fault_active":false},
  "motor_state":{"main":{"state":"RUN","rpm":120,"current_a":0.42},"auxiliary":{"state":"RUN","rpm":90,"current_a":0.31}},
  "servo_state":{"b_angle":90,"c_angle":0}, "error_code":null
}
```

위 수치와 키 구성은 협의용 초안입니다. `level`은 INFO/WARNING/ERROR. `process_stage`,
상태 객체 3개, `error_code`는 선택입니다. TELEMETRY는 습도 0~100, RPM·전류 0 이상,
상태 RUN/STOP/FAULT/UNKNOWN, 센서 boolean 또는 null을 검증합니다.
목록은 `level`, `from`, `to`(발생 시각)로 조회합니다. 하드웨어 제어 명령은 전송하지 않습니다.

### 알림 규칙 등록과 수동 평가

`POST /api/alert-rules`

```json
{"request_id":"rule-example-001","code":"MCP-PIN-DEMO","name":"[가상] MCP3008 핀 누락","component_type":"MCP3008","defect_type":"PIN_MISSING","window_minutes":60,"minimum_count":10,"threshold_percent":15,"undecidable_policy":"exclude","enabled":true,"position":"LEFT"}
```

`code` 생략 시 request_id를 사용합니다. `enabled` 기본 true, `inspection_item`·`position`은
선택입니다. 임계 비율은 0~100, 집계 구간과 최소 표본 수는 양의 정수입니다.
`PATCH /api/alert-rules/1`에 `{"enabled":false}`를 보내 활성 여부만 변경합니다.
규칙 수치는 현재 수정 API가 없으므로 새 규칙을 등록하고 기존 규칙을 비활성화합니다.

`POST /api/alert-rules/1/evaluate`에 `{}`를 보내 현재 시점에서 수동 평가합니다.
백그라운드 자동 평가나 외부 알림 발송은 구현하지 않았습니다.

- 분모: 구간 내 해당 소자의 최종 판정 회차. 선택한 검사 항목·위치의 검사 기록이 있어야 합니다.
- 분자: 해당 조건에서 지정 불량이 발생한 **중복 없는 회차 수**. 한 회차의 핀 여러 개를 중복 집계하지 않습니다.
- exclude는 OK+NG, include는 OK+NG+UNDECIDABLE. 진행 중 회차는 제외합니다.
- 표본 수가 minimum_count 이상이고 비율이 threshold_percent를 **초과**할 때 생성합니다.
- 미조치 알림은 규칙당 하나입니다. 조치 완료 후 다시 평가하면 조건에 따라 재발생할 수 있습니다.
- 발생 당시 규칙·구간·분자·분모·비율을 alerts에 보존합니다.

평가 결과 status: DISABLED / INSUFFICIENT_DATA / BELOW_THRESHOLD / EXISTING_ALERT / CREATED.
새 알림 생성은 201, 나머지는 200입니다.

### 알림 조치 이력

`POST /api/alerts/1/actions`

```json
{"request_id":"action-example-001","action_type":"ACKNOWLEDGE","actor":"화면 검증","note":"[가상] 알림 확인 예시"}
```

네 필드 모두 필수입니다. action_type은 ACKNOWLEDGE/NOTE/RESOLVE.
확인은 OPEN → ACKNOWLEDGED, 완료는 OPEN 또는 ACKNOWLEDGED → RESOLVED입니다.
완료 후에도 NOTE는 남길 수 있습니다. 사용자 로그인 기능이 없으므로 actor는 인증된 신원이 아닙니다.
`GET /api/alerts?status=OPEN`으로 조회하고 `/api/alerts/1/actions`로 이력을 조회합니다.

## 웹 화면 전용 API

웹 페이지에서 받은 세션 쿠키와 `<meta name="csrf-token">`의 값을 `X-CSRF-Token` 헤더로
함께 보내야 `/api/dashboard` 아래 POST를 사용할 수 있습니다. 없으면 403입니다.
외부 연동 실험은 위 일반 API를 사용하세요. 일반 API에도 아직 인증이 없으므로 서버는 로컬에서만 실행합니다.

| Method | 경로(`/api/dashboard` 뒤) | 내용 |
|---|---|---|
| GET | /snapshot | 통계·차트·검사 목록·알림·규칙·이벤트 |
| GET | /passages/{id} | 작업·위치별 검사·복수 불량·모든 분류 시도 |
| GET | /export.csv | 현재 목록 조건의 CSV, 최대 10,000건 |
| POST | /demo | `{}`. 고정 가상 샘플을 중복 없이 준비 |
| GET | /operations | 최신 상태·최대 30개 상태 이력·허용 범위 |
| POST | /monitoring/limits | 온습도 표시 기준 저장 |
| POST | /monitoring/scenario | 가상 상태 추가 |
| POST | /alerts/evaluate | `{}`. 활성 규칙 전체 수동 평가 |
| POST | /alerts/{id}/actions | 위와 같은 조치 이력 저장 |

snapshot과 CSV 쿼리: `range=today/7d/30d/all/custom`, `start`, `end`(YYYY-MM-DD),
`component`, `q`, `policy=exclude/include`, `judgment=OK/NG/UNDECIDABLE/IN_PROGRESS`.
목록 페이지는 `page`, `per_page`를 사용합니다. 날짜는 KST 기준 양 끝 날짜를 포함합니다.
**판정 필터는 검사 목록과 CSV에만 적용**하고 KPI·차트 분모는 기간·소자·검색 조건 전체를 사용합니다.
CSV는 UTF-8 BOM, 시각 KST, 수식으로 해석될 수 있는 셀은 텍스트 처리합니다.

허용 범위 요청 예시(실제 공정 권장 기준이 아닌 표시 테스트용 숫자):

```json
{"temperature_min":18,"temperature_max":32,"humidity_min":30,"humidity_max":65}
```

네 키 모두 필요하며 null은 미설정입니다. 로컬 `instance/monitoring_limits.json`에 저장하고
환경 비교 결과를 화면에 표시합니다. 환경 이상을 영속 알림으로 생성하는 정책은 아직 미정입니다.
시나리오는 `{"scenario":"normal"}`의 normal/temperature/humidity/motor/sensor 중 하나이며,
SIMULATOR 출처의 설비 상태를 추가합니다. 실제 장치를 움직이지 않습니다.
새로고침은 새 측정값을 만들지 않으며 `hardware_connected`는 현재 항상 false입니다.

## 독립 테스트

`start.cmd` 실행 후 `demo.cmd`를 실행하면 위 흐름을 실제 HTTP로 확인할 수 있습니다.
Postman을 사용한다면 `inspection.postman_collection.json`을 Import한 뒤 위에서 아래로 실행합니다.
팀원 전달 전에 코드·필수 항목·최종 판정 정책은 함께 확인해야 합니다.

## 현재 검사 범위 변경

검사 소자는 MCP3008과 카메라 모듈 두 종류입니다. MCP3008은 LABEL_MISSING/PIN_MISSING,
카메라 모듈은 LENS_MISSING만 허용합니다. 이전 소자·불량 코드의 신규 입력은 400으로 거부합니다.
상부 TOP은 소자 종류 분류(YOLO 연동 예정), LEFT/RIGHT는 누락 검사(OpenCV 연동 예정)입니다.
TOP 결과에는 불량 상세를 등록할 수 없습니다. 샘플의 TOP 항목은 COMPONENT_CLASSIFICATION,
좌우 항목은 MISSING_CHECK이며 source는 모두 SIMULATOR입니다. 실제 알고리즘을 실행하지 않습니다.
