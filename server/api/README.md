# ASP.NET Core API

업데이트: 2026-10-20 / 우지훈.

## 개발 진행상황 — 2026-10-20 / 우지훈

- PC API에서 SSH 터널을 통해 Pi MySQL에 연결했다. 사용자가 실행한 시험에서 `GET /api/v1/database/health`의 CONNECTED 및 SELECT 1 성공을 확인했다.
- `GET /api/v1/passages/1`, `GET /api/v1/mfc/inspections/1`, `GET /api/v1/mfc/inspections/latest`의 실제 DB 조회를 확인했다. 회차1은 시뮬레이터 시험 기록이며 실제 생산 검사 기록은 아니다.
- 회차1은 MCP3008, TOP/RIGHT 정상, LEFT 핀3·6 누락, DB 최종 NG·MFC용 응답 DEFECT다. 이미지 경로는 NULL이라 이미지 없음이 정상이다.
- health의 서버 실행 상태와 DB 상태·저장 준비 상태는 구분한다. CONNECTED는 SELECT 1 성공이며 `schema_verified=false`, `ready_for_inspections=false`를 저장 완료로 해석하지 않는다.
- Flask 담당자가 Pi 웹의 API 호출 시험을 준비했다. PC API의 LAN5000 수신과 기존 SSH DB 경로를 유지해 시험하고, 실제 웹 회차1 표시가 확인되면 API를 Pi로 이전한다. Flask 화면 시험 성공·Pi 배포·서비스 등록은 아직 미완료다.
- 로컬에 Flask 시험용 LAN 실행 파일을 준비했다(DEMO·사진 시험 끔). 이번 README 업데이트에는 실행 파일·소스 변경이 포함되지 않는다.
- 저장은 JSON → Controller/DTO → Service → Repository/SQL 트랜잭션 → 검사 회차·위치별 결과·불량 상세의 구조로 연결할 계획이다. 실제 저장·이미지 업로드·중복 방지·재전송은 아직 미구현이다.
- 실제 DB 기반 불량률 집계·기준 비교·공정 점검 알림 생성/확인 API도 아직 미구현이다. 로컬 MFC의 품질 알림은 현재 시연 데이터임을 확인했다.

이번 변경은 README 진행상황만이다. DB 자격증명·개인 가이드·개발일지·담당자 전달 문서는 포함하지 않는다.

실행·진행 상태는 [서버 안내](../README.md)를 따른다. 실제 소스 src/Manufacturing.Server, 예제 examples, 검증 도구 ../../tests/server를 사용한다. DB 스키마 생성이나 Flask 실행을 자동 수행하지 않는다.
