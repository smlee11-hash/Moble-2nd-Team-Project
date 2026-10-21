# PC 검사와 최신 MFC 연결

이 폴더는 feature/mfc의 최신 화면/관리 기능과 기존 PC 비전 연결부를 함께 사용하는 최소 연결 계층이다. MCU가 공정을 결정하고 MFC만 USB Serial을 소유한다. 활성화 전 기본값은 Enabled=0, ApiEnabled=0이다.

## 빌드

기존 VS2022 v143/MFC·Windows SDK·OpenCV4.13.0을 사용한다. 새 패키지 설치는 하지 않는다. 저장소 루트 PowerShell에서:

```powershell
.\integration\pcuild.ps1 -Configuration Release -OpenCvRoot C:\opencvuild
.\integration\pcuild.ps1 -Configuration Debug -OpenCvRoot C:\opencvuild
```

두 빌드는 같은 CMake 캐시를 쓰므로 순서대로 실행한다. 통합 빌드는 EnablePcIntegration=true로 라이브러리를 연결한다. 일반 ManufacturingHMI.sln 빌드는 기존 설정을 유지하고 비전 라이브러리를 요구하지 않는다. 빌드가 MFC 실행·카메라·COM·서버 연결을 시작하지 않는다.

검증한 추론 모델은 assets/top_yolo_46fd595.onnx다. 원래 vision/top_yolo/best.pt·best.onnx의 학습/내보내기 쌍을 교체하지 않는다. 소스 출처와 해시는 SOURCES.json에 고정했다. 이 MFC 연결용으로 가져온 비전 런타임19파일 중 YOLO 확정 후보 선별은 앞서 승인된 qualified-v2이며 모델·임계값·SIDE 알고리즘을 이번에 변경하지 않았다.

## 검사 실행과 결과 표시

- 설정의 Enabled=1로 초기화한 PC 연결부가 검사 실행을 담당한다. 이때 기존 SetInspectionHandler 경로는 실행하지 않고 중복 등록도 거부한다. 비활성 기본 MFC에서는 양승희의 callback worker를 계속 사용할 수 있다.
- 요청의 연결 세대·SESSION·PASSAGE·REQUEST·VIEW를 확인하고 요청한 TOP 또는 SIDE만 검사한다. 결과는 최신 MFC의 currentInspection에 전달한다. legacy liveVision은 같은 스냅샷의 별칭이며 DB 조회 apiInspection과는 분리한다.
- TOP MCP PASS만으로 최종 PASS를 표시하지 않는다. MCP SIDE는 MCU의 별도 요청 뒤 실행한다. 품종 미확정 TOP UNKNOWN/HOLD와 촬영/추론/기한 초과 ERROR를 구분한다. UNKNOWN의 측면을 임의로 NOT_REQUIRED로 바꾸지 않는다.
- 통합 요청 기한은 기존25초다. 별도 callback 경로 기본5초를 동시에 적용하지 않는다. 기한 초과 시 INSPECT_ERROR를 한 번 요청하고 늦은 결과·자동 재검사는 차단한다. MCU 독립 기한은 유지한다.
- STOP·단절·FAULT·회차 변경 뒤 취소 결과를 현재 제품에 적용하지 않는다. 재연결만으로 STOP을 풀거나 자동 재출발하지 않는다.

실제 일반 송신 허용은 STATUS/HELP/STOP 그대로다. 통합 연결부만 유효 요청에 묶인 TOP_RESULT/SIDE_RESULT/INSPECT_ERROR를 별도 형식 검사로 보낼 수 있다. 결과 송신 대기열 등록은 MCU 접수·물리 분류 완료·DB 저장 완료가 아니다.

## 장비 없는 재검증

```powershell
# 통합 Debug/Release 빌드와 PC·메모리 Serial·숨김 MFC 시험
.	ests\integrationun_pc_mfc_checks.ps1
# 이미 같은 소스를 빌드했을 때
.	ests\integrationun_pc_mfc_checks.ps1 -SkipBuild
```

모든 Serial Connect는 MemoryChannel, AI 입력은 저장사진/합성 SIDE, MFC는 숨김 preview 모드다. 실제 COM·카메라·운영 API/DB에 연결하지 않는다. build/verification에 결과를 저장한다. 94개 기본 Serial 검증은111개 MFC 통합 검증과 숨김 화면 검증의 기반이므로 합산하지 않는다. 자세한 변경·검증/한계는 [공유 보고](../../docs/MFC_INTEGRATION_FIX_20261022.md)에 있다.

## 이후 명시적으로 활성화할 때

아직 이번 작업에서는 실제 MFC/장비 연결을 실행하지 않았다.

1. config/mfc.example.ini를 config/mfc.local.ini로 복사한다. 로컬 파일은 Git 제외다.
2. 저장사진 시험은 Mode=files와 실제 사진 경로를 사용한다. 실카메라는 역할을 다시 확인한 뒤 Mode=live, CamerasConfirmed=1 및 서로 다른 TopDevice/LeftDevice/RightDevice를 지정한다. live로 시작하면 수집기가 카메라를 열 수 있다.
3. Enabled=1은 PC 검사 연결만 활성화한다. COM은 사용자 연결 버튼으로 열며 장비 구동·운전 준비를 자동 실행하지 않는다.
4. 아래 환경변수를 지정한 같은 창에서 통합 빌드 MFC를 실행한다. 설정은 시작할 때 한 번 읽는다.

```powershell
$env:MOBLE_PIPELINE_CONFIG=(Resolve-Path .\integration\pc\config\mfc.local.ini).Path
.\mfcd\Release\ManufacturingHMI.exe
```

MCU의 외부 SESSION·HOME·START/LIVE PING 준비와 실제 운전 버튼 연결은 아직 후속이다. 검사·Serial 기능이 있어도 전체 AUTO 실물 검증 완료는 아니다.

ApiEnabled=0을 기본으로 유지한다. 실제 저장을 연결하려면 사용자 승인된 최신 서버의 주소·작업 번호·레시피·저장 계약을 확인해야 한다. WorkOrderId=0이면 업로드를 생성하지 않는다. 이 변경은 서버/API/DB/Arduino 소스를 갱신하지 않았으며 해당 브랜치의 이전 서버를 최신 저장 API로 간주하면 안 된다. API 검증 응답·DB 저장 응답·실제 배출을 구분한다.
