# Flask 전환과 API 담당자 후속 항목

## 2026-10-21 후속 상태

후속 탭에서는 fefa284에 이미 있는 `GET /api/v1/work-orders/current`, `GET /api/v1/work-orders/{id}`를 연결했다. 불량 분석·기준 버전은 기존 회차 DTO를 재사용하고, 설비 탭 진단은 기존 health 응답만 사용한다. [탭별 지원·대기 범위](docs/WORKSPACE_FUNCTIONS_2026-10-21.md). 새 서버 경로·제어·직접 DB 접근을 추가하지 않는다. 아래 표의 집계/알림/현재 장비 설정 미제공과 구분한다. 이번 후속 기능의 Pi 반영은 아직이다.

Flask UI·가상 CSV, API용 DB 계정 준비와 실제 Pi 점검은 [오늘 요약](docs/WORK_SUMMARY_2026-10-21.md)을 따른다.
공유 전 원격 조회에서 API 담당자의 [fefa284 저장·작업 관리 구현](https://github.com/smlee11-hash/Moble-2nd-Team-Project/commit/fefa284) 게시를 확인했다.
최신 저장 API가 없다고 판단하지 않으며, 아래 a86aff1·검증 전용 설명은 당시 Flask GET 연결의 기준 이력이다.
새 계정으로 실제 Pi 저장·재전송·이미지·Flask 대조는 별도 시험한다. 실제 전체 이력·CSV는 아직 Flask에 연결하지 않았다.
최신 UI의 Pi 적용은 [10/21 배포 결과](docs/PI_UI_DEPLOYMENT_2026-10-21.md)에서 확인했다. 실제 이력 CSV는 날짜별 목록 API를 API 담당자가 준비한 뒤 Flask의 실제 목록·내보내기에 연결한다. 이번 UI 배포는 해당 목록/저장 기능을 새로 구현한 작업이 아니다.

2026-10-20. 사용자 요청은 Flask도 ASP.NET Core API만 사용하고 DB 접근은 ASP.NET Core가 담당하는 구성으로의 전환이다. 기존9테이블·Pi 조회계정·시험회차1은 유지한다.

## 현재 실제 소스에 맞춘 연결

기준은 [feature/opencv 고정 API 소스](https://github.com/smlee11-hash/Moble-2nd-Team-Project/tree/a86aff1693563e3e6d9ff78ba2704a733d03a02e/server/api)다. 그 브랜치 소스를 Flask에 병합/수정하지 않고 응답 형식을 읽어 GET 클라이언트를 구현했다. 서버의 snake_case, 원문 passage_id/results/result_id, MFC data_source/cameras/missing_pin_numbers/image_url을 사용한다. DEMO 경로를 호출하거나 실패 대체값으로 쓰지 않는다.

| 기능 | 현재 Flask 지원 | API 담당자와 맞출 내용 |
| --- | --- | --- |
| 서버/DB 상태 | 별도 상태 표시 | CONNECTED는 SELECT1, schema_verified=false·ready_for_inspections=false 유지 |
| 최신/지정 회차 | 제공됨 | 실제 Pi 회차1과 MFC 표시를 같은 값으로 시험 |
| 원문/종합 판정 | 분리 표시 | 카메라별1건 규칙·복수 항목 HOLD·필수 검사 의미 유지 |
| 이미지 | API 이미지 GET 프록시 | 파일/루트/상대 경로 준비. 현재 회차1의 이미지NULL |
| 전체 이력·검색·페이지/CSV | API 미제공, 준비 중 | 기간/필터/페이지/총계·시간대·정렬 계약 필요 |
| 품질 통계·불량 분포 | API 미제공, 준비 중 | 전체 분모/판정불가·가상/실제 제외·핀 중복 집계 기준 합의 |
| 알림·조치·설비·검사 기준 | API 미제공, 준비 중 | 조회·저장 계약이 생긴 뒤 연결. 웹 직접DB로 유지하지 않음 |
| 검사 저장/명령 | 웹에서 제공 안 함 | 해당 API/장치 담당. DB 성공과 실제 장치 동작 분리 |
| 가상/실제 검사 출처·수거 확인 | 현재 DTO 미제공 | DATABASE와 실제 검출을 구분할 source/확인 근거 계약 협의 |

이 표는 후속 필요 기능 목록이며 새로운 API 경로나 DB/공통 형식을 일방적으로 확정한 것이 아니다. 읽기 페이지까지의 전환을 전체 기존 기능·실물 통합 완료라고 보지 않는다. 각 목록 기능을 단일 회차에서 만들어내거나 ID를 순차 스캔해 전체 이력을 추정하지 않는다.

## 배포 주소

후속 UI에서는 검사 이력을 목록 `/inspections`와 상세 `/inspections/<id>`로 분리했다. 목록 API가 없어 실제 목록은 준비 안내, 개발용 별도 `/preview/inspections`에서만 예시 검색을 제공한다. **후속 합의 항목**은 날짜/시간대·품종·판정/실행 상태 필터, 회차/검사 ID 관계, 정렬/페이지 방식과 총건수 의미, 불량 요약·출처·배출 확인 필드다. UI 필드 이름을 서버 계약으로 확정하지 않는다. 목록에 선택한 페이지의 요약이 필요하며 모든 상세를 반복 호출하는 방식은 피한다.

Pi OS에서 API5000·Flask5001·MySQL127.0.0.1:3306을 사용한다. Flask 설정은 API HTTP 주소뿐이다. API의 DB 연결 문자열은 API 담당자 로컬 설정에만 입력한다. 별도 컨테이너 배치는 localhost 의미가 달라 담당자와 네트워크를 맞춘다. Flask 포트 분리는 구현했지만 Pi 배포/열린 포트·실제 API 응답은 현장에서 확인해야 한다.

## 검증과 제한

HTTP 계약/오류·경로·크기·시간 제한·쓰기 거부와 DB 패키지 없는 웹 시작을 자동 시험한다. 담당 API의 소스 사본은 읽기 기준 커밋 그대로 별도 폴더에 빌드해 임시 MySQL8.2의 SELECT 전용 계정으로 연결하고 Flask까지 검증했다. 이 PC의 설치SDK9.0.315에서 net8.0을 빌드한 것으로 API 저장소 global.json의9.0.316 고정 재현이나 Pi ARM64 배포를 대신하지 않는다. 실제 Pi/MySQL8.4·MFC·카메라·이미지 실물 시험은 별도다.


## 2026-10-21 화면 CSV 준비 범위

목록 제목줄에서 최신 회차순 왼쪽에 CSV 버튼을 배치했다.
가상 미리보기의 Flask /preview/inspections.csv만 날짜별 메모리 예시를 내려준다.
실제 목록·CSV API는 위 미제공 상태를 유지하며, 전체 건수/페이지·한국 날짜와 사용할 시각·가상/실제 제외 기준을 담당자와 맞춘 뒤 연결한다.
Flask의 DB 직접 접근이나 회차 ID 순차 조회로 전체 이력을 만들지 않는다.
