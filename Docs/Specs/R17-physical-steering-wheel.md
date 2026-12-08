# R17 스티어링 휠 — 벅의 실물 휠 따라 돌기 (체크박스)

> **SimPro3와 같이 쓰기 (사용자 2026-12-08):** 벅은 이 PC에 USB로 붙고, 벅 안의 CAN·UDP는 SimPro3가 받는다. 사용자가 전에 같은 휠을 RawInput `GenericUSBController` 축으로 UE에서 받았다(AI_Driving `Config/DefaultInput.ini:1-2`, VID `0x046D`·PID `0xC262`). 그래서 이 명세의 RawInput 방식을 그대로 쓴다. 조건 하나: UE RawInput은 장치를 `Flags=0`으로 등록해(`Engine/Plugins/Experimental/RawInput/Source/RawInput/Private/Windows/RawInputWindows.cpp:100,154`, `RIDEV_INPUTSINK` 없음) **UE 창이 앞에 있을 때만** 휠 값을 받는다. SimPro3 창을 누르면 가상 휠이 멈춘다. 코드로 고치지 않는다 — 운영 조건으로 둔다(아래 사용자 확인).

| 항목 | 값 |
|---|---|
| 결정 근거 | 사용자 2026-12-07. 벅에 연결한 실물 USB 휠의 각도로 가상 휠만 돌린다(차는 움직이지 않음). 손 잡기와 실물 휠은 **휠 BP 체크박스로만** 고른다(실행 중 전환 없음). AGENTS.md 확정 제약에 예외로 적음. 방식은 DynamicVRTemplate S1 D3·D5(`C:\Git\DynamicVRTemplate\Docs\Specs\S1-drive-rig.md`) |
| 베이스 / 작업 브랜치 | `main` / `codex/R17-physical-steering-wheel` |
| 에디터 작업 | 없음. 체크박스·장치 설정은 사용자가 한다 |

## 지금

- 휠은 손바닥 잡기로만 돈다. 잡기 허용은 `VBoRSteeringWheel.cpp:88`(`SetGrabInputMethodAllowed(Palm, bGrabValid)`), 각도 적용은 `ApplyAngle`(`:191-202`, 범위 자르기·한계 이벤트 포함), 부호는 운전자 기준 시계 방향 = `+AngleDeg`(`:179`, P5d D2). 한계 기본 450°(`VBoRSteeringWheel.h:81`) = lock-to-lock 900°.
- vBoR에는 RawInput 플러그인이 꺼져 있고 축 입력이 없다.

## 확인한 엔진 사실 (UE 5.7)

- RawInput 플러그인: `Engine/Plugins/Experimental/RawInput/RawInput.uplugin`, Win64 전용(`:18-21`). 장치 설정 `URawInputSettings::DeviceConfigurations`(`Source/RawInput/Public/RawInputSettings.h:107-108`, `config=Input` → `DefaultInput.ini [/Script/RawInput.RawInputSettings]`). 축 키 이름 `GenericUSBController_Axis1`…(`Private/RawInput.cpp:17`).
- 일반 축(`bGamepadStick=false`) 값 = `원시값/범위`(0..1) → `bInverted`면 부호를 먼저 뒤집고(−1..0) → **그다음** `Offset`을 더한다(`Public/Windows/RawInputWindows.h:142-143`). 그래서 중앙 0이 되는 값이 방향마다 다르다:
  - 정방향: `Offset=-0.5` → −0.5..0.5 (AI_Driving `Config/DefaultInput.ini:2` 조향 축).
  - 반전: `bInverted=true` + `Offset=+0.5` → 0.5..−0.5. `Offset=-0.5`와 반전을 같이 쓰면 −1.5..−0.5가 되어 휠이 −450°에 붙는다(R17 리뷰 Q1). AI_Driving 페달 `bInverted=True, Offset=1.0`(`:2`)도 같은 순서다.
  - **어느 쪽이든 한계 = 0.5이고, 1이 아니다.**
- 매핑 없이도 읽을 수 있다: `UPlayerInput::InputKey`가 아날로그 키마다 `KeyStateMap`을 채우고(`Engine/Source/Runtime/Engine/Private/UserInterface/PlayerInput.cpp:318`), `APlayerController::GetInputAnalogKeyState(FKey)`(`Classes/GameFramework/PlayerController.h:1601`)가 그 값을 준다. Enhanced Input도 `Super::InputKey`를 부른다(`EnhancedPlayerInput.cpp:249`). → IA·IMC 에셋은 필요 없다.

## 할 일

- `vBoR.uproject`에 `RawInput` 플러그인을 켠다(`PlatformAllowList` Win64). 모듈 의존은 더하지 않는다(키를 `FKey` 이름으로만 읽는다).
- `AVBoRSteeringWheel`에 프로퍼티 셋 (`Category="Steering wheel|Input"`):
  - `bFollowPhysicalWheel` (DisplayName `Follow physical wheel`, 기본 false)
  - `PhysicalWheelAxis` (`FKey`, 기본 `GenericUSBController_Axis1`)
  - `PhysicalAxisAtLimit` (기본 0.5, `ClampMin` 0.01) — 이 축 값에서 한계 각도
  - 뒤 두 개는 `EditCondition="bFollowPhysicalWheel"`.
- 켜져 있으면:
  - 잡기를 끈다(`:88`의 Palm 허용을 false). 호버·잡기 색도 나오지 않는다.
  - 매 Tick: 축 값 읽기 → `목표 = clamp(축 / PhysicalAxisAtLimit, −1, 1) × LimitAngleDeg` → `ApplyAngle(목표 − AngleDeg)`. 그래서 한계 소리·`OnLimitReached`가 손 잡기와 같게 나온다.
  - 축 읽기는 `virtual bool ReadPhysicalAxis(float& Value) const`로 둔다(`ReadHand`처럼 시험에서 바꾼다). 기본 구현은 플레이어 0 controller의 `GetInputAnalogKeyState`. controller가 없거나 값이 유한하지 않으면 false → 그 프레임 각도를 바꾸지 않는다.
  - 방향(오른쪽으로 돌리면 `+`)은 코드가 아니라 장치 설정으로 맞춘다(반전이면 `bInverted=true` + `Offset=+0.5`, 위 엔진 사실).
- 꺼져 있으면 지금 동작 그대로다.
- `Docs/Blueprint-Guide.md` 스티어링 휠 표 줄(154줄 근처) 아래에 체크박스와 장치 설정 방법을 세 줄 정도 더한다.

## 하지 말 것

- 실행 중 전환(콘솔 변수·진행자 창), 차 움직임, 포스 피드백, 손이 휠에 붙는 표현.
- 장치 VID/PID·축 번호를 C++나 `DefaultInput.ini`에 넣기(장치는 PC마다 다르다).
- 손 잡기 로직(`AdvanceMotion`·`BeginHold` 등) 수정. 기존 P5d·P5s 시험 단언 수정.

## 시험 `vBoR.R17.*`

- E1: 기본값 — 체크박스 false, 축 키 `GenericUSBController_Axis1`, 한계 축 0.5. 꺼져 있으면 Palm 잡기 허용(지금과 같음).
- E2: 켬, 한계 450° — 축 0.25 → 225°, −0.5 → −450°, 0.8 → 450°(자름). 켜면 Palm 잡기 불허.
- E3: 켬 — 축 0 → 0.5로 가면 `OnLimitReached(+1)` 한 번. 0.5에 머물면 다시 나지 않는다. 읽기 실패 프레임은 각도 그대로.

## 완료 조건

E1–E3 통과, 두 빌드 성공, `vBoR.*` 전체 통과. 보고 ①–⑤.

## 사용자 확인

- 실물 휠이 있는 PC에서 Project Settings → Raw Input에 장치(VID/PID)와 조향 축(`Key`, `bGamepadStick` 끔, `Offset -0.5`)을 넣는다. 오른쪽으로 돌렸는데 값이 `−`로 가면 `bInverted`를 켜고 **`Offset`을 `+0.5`로 바꾼다**. 어느 경우든 휠을 가운데 두었을 때 값이 0인지 본다. 저장 위치는 그 PC의 `DefaultInput.ini`이다.
- 휠 BP에서 `Follow physical wheel`을 켜고, 실물 휠의 lock-to-lock이 `LimitAngleDeg × 2`와 같은지 본다(다르면 `PhysicalAxisAtLimit`이나 `LimitAngleDeg`로 맞춤). 오른쪽으로 돌렸을 때 가상 휠도 오른쪽으로 도는지 본다.
- 실물 휠을 CAD 휠 위치에 설치해야 손과 가상 휠이 겹친다(설치 작업).
- SimPro3를 켠 채로 UE 창을 앞에 두고 휠이 따라 도는지, SimPro3 창을 누르면 멈추는지(예상) 본다. SimPro3에서 정한 휠 회전 범위와 `LimitAngleDeg × 2`를 맞춘다.
- Quest 3 `not-tested`.

## 개정 이력
- 개정 1 (2026-12-08, Claude): 반전 시 Offset을 `+0.5`로(R17 리뷰 Q1). 엔진은 반전 뒤 Offset을 더한다. 코드·시험 E1–E3는 그대로.
