# MFC 관리자 프로그램

- 담당: 양승희 / feature/mfc
- 목적: C++ MFC. 작업/레시피·AUTO/MANUAL 요청·실시간 검사/장비·점검/관리자 조치 화면. MCU 상태를 표시하고 별도 공정 진행 엔진을 만들지 않는다.
- 상태: 2026-10-20 로컬 ManufacturingHMI 소스 제출. 현재 UI는 **운전 화면 / 점검·설정** 두 메뉴이며 실제 Serial·HTTP·카메라 수집은 미연결이다. 전체 장비 통합 완료가 아니다.

## 실행과 검증 기록

- 솔루션: [ManufacturingHMI.sln](ManufacturingHMI.sln). Visual Studio 2022, C++ 데스크톱 개발, MSVC v143용 MFC(ATL 포함), Windows SDK가 필요하다. C++17·Unicode·UTF-8 프로젝트다.
- Visual Studio에서 솔루션을 열어 **Debug / x64** 또는 **Release / x64**로 빌드하고 Ctrl+F5로 실행한다.
- VS 개발자 PowerShell에서 저장소 루트를 기준으로 다음 명령을 사용할 수 있다.

~~~powershell
msbuild mfc/ManufacturingHMI.sln /t:Rebuild /p:Configuration=Debug /p:Platform=x64
msbuild mfc/ManufacturingHMI.sln /t:Rebuild /p:Configuration=Release /p:Platform=x64
~~~

운전 화면은 TOP/LEFT/RIGHT 공유 프레임, 최근 확정 검사, 수량, 설비·저장 상태를 표시한다. 점검·설정에는 COM/Baud·서버 URL·카메라 상태와 수동 점검이 있다. 정상 시작은 미연결 상태이며, 품종 선택은 화면 표시용으로 실제 레시피 적용과 구분한다. `웹 이력`은 입력한 서버 기본 주소를 기본 브라우저로 연다. 특정 웹/API 경로를 확정하지 않는다.

현재 PC에서는 VS 18 Community/MSVC v145만 확인됐고 v143·MFC 라이브러리가 없어 재빌드가 차단됐다. v145를 명령행에서만 지정한 진단 시도도 MSB8041(MFC 필요)로 중단됐다. 소스의 v143 설정은 유지했다. 이전 로컬 검증 문서의 성공 수치는 이번 제출본의 재검증 결과가 아니다.

- [현재 화면·소스 안내](README_ko.md)
- [제출 작업 보고·미검증/통합 차이](WORK_REPORT.md)
- [기존 로컬 검증 기록과 이번 환경 제한](validation.txt)
- [이전 로컬 변경 목록](changes.txt)

서보 시험 버튼 1~4와 기존 알람/작업·레시피/카메라 Dialog 클래스는 로컬 코드 그대로 보존했다. 팀의 최신 총3서보 우선안과 맞출 실제 매핑은 미정이며, 보존 코드의 존재를 현재 메뉴 연결이나 실제 장비 지원 완료로 해석하지 않는다.

[공통 계약](../docs/INTERFACES.md) 변경은 영향 담당자와 사전 합의한다. 다른 담당 영역 수정 사유·영향은 작업 보고로 팀장에게 전달한다. 팀원은 담당 브랜치 commit/push까지, PR 생성·main 병합은 팀장이 담당한다.
