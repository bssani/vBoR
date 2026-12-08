# Claude 인계 — 행사 이후 수정·기능 구분·Calibration 재사용

> 2026-11-20, Codex 앱 대화 인계. 설계 논의 자료이며 구현 명세·승인된 최종 설계가 아니다.
> 사용자의 요청은 이 대화 내용을 Claude와 공유하는 것이다. 제품 코드·에셋 수정, 플러그인 구현, 커밋·push는 하지 않았다.

## 1. 사용자가 직접 알려 준 사실·의도

- 어제(2026-11-19) 행사는 잘 마쳤다. 이제 행사에서 발견한 수정 사항을 중심으로 바꾸려 한다. 구체적인 수정 목록은 아직 이 대화에서 받지 않았다.
- 기능별로 구분하고 싶고, Calibration을 별도 기능으로 빼고 싶다. 플러그인화 가능성을 질문했다.
- 재사용 목적을 물었을 때 **다른 Unreal 프로젝트에서도 재사용하는 것까지 목표**라고 답했다.
- **이 PC의 프로젝트와 회사 프로젝트는 많이 다르다.** 회사 프로젝트 원본을 Codex에 보여 줄 수 없어서 구조 보고서를 매개로 논의했다.
- 회사에서는 Unreal Editor·Python·PowerShell로 구조를 추출할 수 있다고 답했다. 이후 회사 AI가 보고서를 요약해 주었고 그 요약을 사용자가 이 대화에 전달했다. 회사 AI의 원본 코드 접근 가능 여부는 확인하지 않았다.
- **행사 때 실제 Calibration은 `L_M1_MarkerAlign`에서 마커 방식으로 수행했다.**
- `L_Calibration_01`은 Calibration을 위한 메시를 넣어 둔 레벨이다. 이 레벨의 vBoR 참조 미검출을 실제 보정 경로 부재·독립 구현의 근거로 해석하지 않는다.
- 행사 성공 보고는 최신 모든 기능의 개별 Quest 시험 통과를 뜻하지 않는다. 반대로 옛 문서의 `not-tested`를 근거로 행사가 준비되지 않았다고 평가해서도 안 된다.

## 2. 자료와 확인 범위

- 최초 요청: CLAUDE.md를 먼저 읽고 50% 준비도·아키텍처·시연 리스크 진단. 코드 수정 금지.
- 로컬 점검 기준: `main@1a17da9`. 소스와 당시 열린 로컬 `L_Main`을 읽기 전용으로 점검했다. 빌드·PIE·Quest 시험은 실행하지 않았다.
- 로컬 맵에는 근사 차량·Cube 부품이 있었다. **이 관찰로 회사의 실제 CAD·조명·행사 상태를 판정할 수 없다.** 최초 진단은 회사 프로젝트에 대한 준비도 판정으로 사용하지 않는다.
- 회사 프로젝트의 원본 `structure.json`·`summary.md`는 이 대화에 첨부되지 않았다. 아래 회사 정보는 **사용자가 전달한 회사 AI의 두 요약**이다.
- 구조 추출 스크립트는 프로젝트 밖에 만들었다. 파일명 `ExportProjectStructure.py`, ZIP은 같은 파일의 압축본이다. 보고서에는 모듈·플러그인, 소스 파일/include, 에셋 참조, 현재 레벨 클래스 수, 선택한 액터의 컴포넌트·태그·일부 참조를 수집한다. CAD 형상·Transform·치수·코드 본문은 내보내지 않는다.
- **보고서는 BP Event Graph 실행선·노드 로직·실행 중 이벤트 연결을 조사하지 않는다.** 에셋 참조나 include를 실제 호출 순서·런타임 동작으로 단정하지 않는다.
- 회사 스냅샷은 **L_Main만 연 상태**에서 수집했다. L_M1_MarkerAlign의 실제 배치 액터 목록은 없다.

## 3. 회사 프로젝트 요약 — 사용자 제공

표시: [확인]은 회사 AI가 보고서에 기재됐다고 한 내용이며 Codex가 회사 원본을 직접 확인했다는 뜻은 아니다. [추정]은 참조/include 기반 추론이다. 가명 VEH-A·TeamCommonPlugin은 유지한다.

### 환경

- UE 5.7.4. 회사 Git 커밋은 값이 없어 미확인.
- 자체 모듈: `vBoR` Runtime, `vBoREditorTools` Editor(→vBoR).
- 플러그인: OculusXR·OculusInteraction 1.205.0, TeamCommonPlugin(vBoR 의존 목록에는 없음).
- vBoR 의존: ISDK, OculusXRInput, OculusXRAnchors, MRUtilityKit, OpenCV(Win64 전용), HMD, XRBase, Json, UMG/Slate.

### 기능별 소유자·참조

| 기능 | 회사 요약의 클래스·에셋 |
|---|---|
| Calibration | VBoRVehicleAlignmentComponent, VBoRBuckAlignment, VBoRAlignPointComponent → BP_Car_Core |
| 손 입력 | VBoRHandRigPawn, VBoRPawn → BP_vBoRPawn, BP_vBoRGameMode |
| 차량 조작 | HingedPanel/Door, AxisPart, Knob, SteeringWheel, PokeButton, PoweredPanel, KeyFob, CarryObject, VehiclePowerComponent 등 → Car/Parts BP |
| 좌석 전환 | VBoRViewpointComponent(SgRP 5개), EyePoint, SeatTags, ParticipantZones → BP_Car_Core. 회사 버전의 전환 주체·호출은 미확인 |
| 시나리오 | VBoRScenarioRunner, VBoRScenarioAsset → DA_Main_Scenario, FloorRoute, PanelAnchor, ObjectSpawnPoint |
| 진행자·관전 | VBoROperatorPanel(Slate), VBoRSpectatorSubsystem, VBoROperatorToolbar(Editor) → ScenarioRunner |
| 조명·소리 | BP_LightChoreography, Showroom 조명, WBP_LightPanel / VBoRSoundCue, 부품별 Audio → KeyFob, Liftgate |

### 결합 관계

- 회사 AI는 ScenarioRunner↔OperatorPanel·SpectatorModel, HingedPanel↔AxisPart, MotionGuide↔부품 5종의 상호 참조, 부품 6종→HandRigPawn 의존을 보고했다. 상호 참조만으로 아키텍처 위반·런타임 순환 호출로 판정하지 않는다.
- BP_Car_Core에 AlignPoint 4개·Eye·SgRP 5개·Zone·Alignment가 집중돼 있다.
- 도어·리프트게이트 BP에 VEH-A CAD 메시가 내장돼 있고, L_Main은 Parts BP·시나리오를 하드 참조한다.
- KeyFob·LightPanel→Liftgate·Showroom 참조가 있다. Actor Tag 검색은 회사 보고서에서는 추정이다.
- 차량 교체 시 기준점·SgRP·버튼·조명 참조, 시나리오, Anchor/Route, Tag, 보정 데이터, 모듈 의존과 클래스 경로 등이 확인 대상이다. 런타임 actor swap이 구현돼 있거나 요구된다는 뜻은 아니다.

### L_M1_MarkerAlign 보정 경로 보고서

- [확인] 레벨의 하드 참조: BP_Car_Core, BP_vBoRGameMode, /Script/vBoR. M1MarkerAlignProbe 실제 배치는 보고서로는 미확인.
- [확인] Probe.cpp → MRUKPassthroughCameraAccess·MRUtilityKitSubsystem. Camera.cpp → Probe 헤더·RHI·TextureResource·OpenCV calib3d.
- [추정] Camera.cpp가 프레임·자세 추정을, Probe가 흐름을 관리한다. 보고서만으로 실제 검출 방식은 확인하지 못했다.
- [확인] Probe.h → VBoRBuckAlignment. Probe.cpp → AlignPoint·VehicleAlignment·HandRigPawn.
- [추정] 정렬 계산·저장은 VBoRBuckAlignment·BuckProfiles 쪽이다. 회사의 호출 순서·저장 형식·경로는 미확인.
- [확인] L_Main BP_Car_Core에 Alignment가 있고, L_Main 액터 기록에 M1 Probe는 없다(동적 생성 여부 미확인).
- [확인] 두 레벨이 같은 BP_Car_Core 에셋을 참조한다. 실제 인스턴스 값·오버라이드의 동일성까지 뜻하지 않는다.
- [미확인] 회사 버전의 공개 API·델리게이트·BP 호출·콘솔 명령·마커 ID/크기 설정·클래스 경로 이전 영향.

## 4. Codex가 로컬 C++에서 직접 확인한 내용

**아래는 로컬 코드 근거다. 회사 코드와 동일하다는 보장은 없다.** 회사 요약의 미확인을 조건 없이 확정으로 바꾸지 않는다.

| 항목 | 로컬 근거 |
|---|---|
| ArUco 검출 | `Source/vBoR/M1Probe/M1MarkerCamera.cpp:87` DetectM1Markers → FOpenCVHelper::IdentifyArucoMarkers, DICT_4X4_50 |
| 자세 추정 | `M1MarkerCamera.cpp:29` SolveM1Marker → solvePnP, OpenCV 좌표를 UE/Stage로 변환 |
| 마커 크기 | `M1MarkerAlignProbe.h:51` MarkerSizeMm 편집 프로퍼티. 기본 60 mm는 회사 실제 설정값으로 단정하지 않는다 |
| ID 대응 | `M1MarkerAlignProbe.cpp:232` Buck.FirstMarkerId + Point.Order - 1 |
| 정렬 계산 | `M1MarkerAlignProbe.cpp:443` 검출 Stage 점·기준점 월드 좌표·바닥 높이를 FVBoRBuckAlignment::FitPoints에 전달 |
| 저장 진입 | `M1MarkerAlignProbe.cpp:521` SaveFit → Alignment->SaveMarkerPoints(SessionBuck, Samples, Failure) |
| 저장 데이터 | `Interaction/VBoRBuckProfiles.cpp:139` version 2, 측정점·추적 환경 등을 구성해 Store::Save. 최종 Transform만 저장하는 구조가 아님 |
| 경로 | `VBoRBuckProfiles.cpp:13` Saved/Calibration, 프로필은 Bucks/<Name>.json. 무프로필 경로는 `VBoRVehicleAlignmentComponent.cpp:42` BuckEye.json |
| 시작 시 복원 | `VBoRVehicleAlignmentComponent.cpp:31` BeginPlay → LoadSetupAlignment(true), `:83` Store::Load, `:86` 선택적 앵커 복원 판단 |
| 좌석 전환 혼재 | `VBoRVehicleAlignmentComponent.h:34` SwitchViewpoint·ReturnToBase와 `:56` CapturePoint·SavePoints가 같은 컴포넌트에 있음 |
| 손끝 비교 | `M1MarkerAlignProbe.cpp:626` ReadTip은 AVBoRHandRigPawn 캐스팅. 마커 보정 필수 입력과 손끝 비교·진단용 입력의 의존성을 구분할 필요 |

## 5. 논의한 방향 — 제안이며 세부 설계 승인 전

### 추천 경계

재사용 플러그인 하나에 두 역할을 둔다. 물리적인 모듈 수·이름·공개 API는 아직 정하지 않았다.

1. **Calibration Runtime:** 기준점·프로필 데이터, 정렬 계산·오차 검사, 저장·읽기, 정렬 적용·복원, 선택적 앵커 연동.
2. **Marker Calibration:** 카메라 입력, 마커 검출·자세 추정, 측정 세션, 보정 미리보기·품질 진단 표시.

- 마커로 데이터를 생성하는 기능뿐 아니라 L_Main이 그 데이터를 읽고 사용하는 기능까지 경계에 포함한다.
- 마커 보정은 VR Play 중 실행하므로 Marker Calibration 전체를 Editor-only 모듈로 만들지 않는다. 에디터 메뉴·배치 도구만 별도 Editor 기능 후보이다.
- vBoR에는 차량별 메시·기준점·마커 ID/크기 설정·SgRP 배치, 좌석 선택·이동·암전, 시나리오·진행자 UI·차량 표현을 남기는 방향이다.
- 플러그인이 VBoRHandRigPawn·ScenarioRunner를 직접 요구하지 않게 연결부를 작게 둔다. 불필요한 범용 프레임워크·기기 추상화는 만들지 않는다.
- **범위는 우선 Quest 3 + PCVR(Link) 재사용이다.** 회사 보고서의 Quest/Windows 헤더 확인을 Android 빌드 요구로 확장하지 않는다.
- 실제 사용한 M1 경로는 Probe라는 이름만 보고 버리거나 단순 실험으로 제외하지 않는다.
- 첫 추출 때 기존 저장 데이터·정렬 계산·품질 기준·사용 절차의 호환을 유지한다. 클래스 이동 시 BP의 /Script/vBoR 참조·리다이렉트도 고려한다.
- 성공 기준 후보: 차량·시나리오가 없는 작은 별도 Unreal 프로젝트에서 보정 → 저장 → 재시작 후 복원이 가능하고 vBoR 제품 코드를 요구하지 않는 것.
- 행사 후 버그 수정과 Calibration 구조 변경은 별도 작업 단위로 두는 것을 제안했다. 사용자의 세부 수정 목록·최종 우선순위는 미수신이다.

### 다른 기능

손 조작, 시나리오, 표현/진행자 UI를 기능별로 구분하는 방향을 논의했다. 이들을 모두 즉시 플러그인으로 만들기로 결정한 것은 아니다. 첫 후보는 Calibration이다.

## 6. Claude가 이어서 할 일

1. 이 인계와 현재 Git 상태·AGENTS.md를 먼저 읽는다. 회사 요약과 로컬 소스의 증거 범위를 유지한다.
2. 사용자의 행사 후 수정 목록을 받아 범위·우선순위를 정리한다. 이미 끝난 행사의 준비도 재진단으로 돌아가지 않는다.
3. Calibration 재사용 방향을 검토하고 필요하면 기존 Docs/Specs 형식의 작은 명세로 구체화한다. 이 문서는 구현 착수 지시가 아니다.
4. 구현 전 꼭 필요한 회사 차이만 확인한다: 실제 MarkerAlign 배치·설정, 사용한 앵커 옵션, 관련 C++ 변경 여부, 저장 데이터·BP 호환 조건. 전체 CAD·대규모 덤프를 반복 요청하지 않는다.
5. 명세·리뷰는 Claude, 구현은 Codex 앱이라는 기존 역할 분담을 유지한다.

## 7. 이번 공유 작업 상태

- 이 문서와 HANDOFF.md의 인계 링크만 작성했다.
- 제품 C++·에셋·Config 변경 없음. 빌드·PIE·Quest 시험 미실행.
- 커밋·push·PR 없음. Claude Code 실행·메시지 전달·열람 확인은 하지 않았다.
