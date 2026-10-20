# MySQL 구조와 소량 가상 데이터 — 김승환 / feature/flask

기존 개인 구현에서 선별한 **MySQL 초안**입니다. 현재 팀 공통 문서의 DB 선택·wire format 미정 상태를 팀 전체 확정으로 변경하지 않습니다. [호환성 검토](../flask_app/TEAM_COMPATIBILITY.md)에서 코드·상태·ID 차이를 확인한 뒤 실제 검사 프로그램과 연결해야 합니다.

**2026-10-20 사용자 확인:** Pi의 Docker MySQL8.4.11·127.0.0.1:3306·component_inspection에 기존 SQL로9테이블·105컬럼을 생성했습니다. SELECT 전용 inspection_test와 가상 MCP3008 회차1(TOP OK·LEFT 핀3/6 누락NG·RIGHT OK·최종NG), 총7행을 TCP 조회로 확인한 사용자 실행 결과가 있습니다. 아래 공유 JSON20행을 Pi에 적재한 것은 아닙니다. 초기화·샘플 로더를 기존 데이터에 반복 적용하지 않습니다.

Flask의 기본 웹은 ASP.NET Core API만 호출하도록 전환했습니다. DB 접근은 API가 담당하고 Flask 설정에는 API HTTP 주소만 둡니다. 스키마·검사 저장 계약이나 테이블 자체는 이번 웹 전환에서 변경하지 않았습니다.

## 포함 파일

| 파일 | 내용 |
| --- | --- |
| `schema.sql` | 업무 테이블 9개·105컬럼의 신규 생성 SQL. 데이터·비밀번호 없음 |
| `DB_설명서.md` | 컬럼·관계·제약조건·현재 코드 규칙 |
| `ERD.mmd` | 테이블 연결 관계도 |
| `seed_test_data.json` | 새로 만든 임의 시험 데이터 20행. 실제 검사값이나 기존 DB 덤프가 아님 |

## 테이블 — 총 9개

`work_orders`, `passages`, `inspection_results`, `defect_details`, `sort_results`, `equipment_events`, `alert_rules`, `alerts`, `alert_actions`

관리용 테이블은 추가하지 않습니다. 향후 구조 변경은 팀이 검토한 SQL과 저장소의 변경 기록으로 관리합니다.

## SQL 적용

`schema.sql`은 **빈 DB 신규 생성용**입니다. 기존 데이터가 있는 PC DB에 다시 실행하지 않습니다. SQL에는 `CREATE DATABASE IF NOT EXISTS component_inspection`과 `USE component_inspection`이 들어 있습니다. 테이블은 덮어쓰지 않으므로 이미 있으면 생성 오류가 납니다.

PC 격리 MySQL8.2에서 검증했고 Pi의 실제 MySQL8.4.11에서도 구조 가져오기 성공을 사용자 출력으로 확인했습니다. API 전체 기능·Pi 웹 배포/실물 통합을 검증한 것은 아닙니다. MariaDB나 구버전 MySQL로 임의 변경하지 않습니다.

Workbench에서는 먼저 MySQL 서버에 연결한 뒤 파일을 열고, 빈 시험 DB인지 확인한 후 전체 실행합니다. 실행 후 Tables를 새로고침해 9개인지 확인합니다.

명령행에서는 이 폴더에서 관리자 계정 이름을 바꿔 실행합니다.

```bash
mysql -u YOUR_ADMIN_USER -p < schema.sql
```

API용 DB 계정·비밀번호는 API 담당자의 로컬 접속 설정에만 입력합니다. Flask의 `.env`에는 DB 자격 증명을 넣을 필요가 없습니다. 실제 비밀번호를 SQL이나 저장소에 넣지 않습니다.

## 작은 가상 데이터 적재

이 작업은 웹 시작과 분리된 **DB 관리자용 도구**입니다. 별도 관리자 환경에 `server/flask_app/requirements-database-tools.txt`를 설치하고 해당 도구에만 DB_HOST/DB_PORT/DB_NAME/DB_USER/DB_PASSWORD 환경변수를 설정한 뒤 `server/flask_app/`에서 명시적으로 실행합니다. API 조회 계정에는 INSERT 권한이 없으며 웹에서 이 도구를 실행하지 않습니다.

```bash
python scripts/load_test_data.py
```

이 도구는 9개 테이블이 존재하고 모두 비어 있을 때만 실행합니다. 기존 레코드가 있으면 중단하며, 중간 저장이 실패하면 추가한 행 전체를 롤백합니다. 기존 기록을 삭제·수정하거나 테이블을 추가하지 않습니다.

| 데이터 | 행 수 |
| --- | ---: |
| 작업 | 1 |
| 회차 | 3 |
| 개별 검사 | 7 |
| 불량 상세 | 2 |
| 분류 | 3 |
| 설비 이벤트 | 1 |
| 경고 규칙 | 1 |
| 경고 예시 | 1 |
| 경고 메모 | 1 |
| **합계** | **20** |

제품 결과는 OK 1·NG 1·UNDECIDABLE 1입니다. 판정불가를 제외한 전체 불량률은 50%입니다. 핀 누락 상세는 2개지만 불량 제품은 1개입니다.

경고·분류함·온습도·모터 값도 모두 임의 예시입니다. 경고는 실제 규칙 평가로 생성된 기록이 아니며, 예시 규칙은 비활성 상태입니다. MCP 2개에는 TOP/LEFT/RIGHT를, 카메라 모듈에는 TOP만 넣었습니다. 카메라 모듈의 측면 미검사를 PASS로 기록하지 않으며, NOT_REQUIRED를 명시하는 실행 상태 필드는 현재 초안에 없어 후속 합의가 필요합니다. 샘플 시각은 2026-10-19 UTC 기준이므로 웹에서 전체 기간으로 확인할 수 있습니다.

## 아직 합의가 필요한 내용

현재 설명서의 TOP 불량 상세 제한과 새 팀 문서의 TOP 라벨·렌즈 검사는 충돌합니다. 실제 카메라 배치·핀 번호·검사 ID·최종 판정 규칙은 팀 합의에 맞춰 변경해야 합니다. 이 파일을 올렸다는 이유로 기존 초안을 확정 규약으로 취급하지 않습니다.
# 9개 테이블 점검 자료 — 2026-10-20 후속

[쉬운 점검표](TABLE_CHECKLIST_2026-10-20.md)와 [조회 전용 SQL](checks/read_only_table_checks.sql)을 추가했다. 이번 작업은 schema.sql 정적 점검이며 실제 Pi 점검 SQL 실행·테이블/데이터/권한 변경은 하지 않았다. 검사 실행 상태·MCU ID·재검사·통계 의미 등은 API/영향 담당자와 합의한다.
