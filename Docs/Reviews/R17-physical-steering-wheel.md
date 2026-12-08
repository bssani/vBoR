# R17 실물 스티어링 휠

## 질문

### Q1. RawInput의 방향 반전 시 Offset — 반영함 (feat: R17 실물 스티어링 휠 연동)

- **문제** — [R17 명세](../Specs/R17-physical-steering-wheel.md#사용자-확인)는 조향 축에 `Offset -0.5`를 넣고 필요하면 `bInverted`를 켜라고 안내한다. 로컬 UE 5.7의 `Engine/Plugins/Experimental/RawInput/Source/RawInput/Public/Windows/RawInputWindows.h:132–143`에서 일반 축(`bGamepadStick=false`)은 정규화 값에 먼저 부호를 적용하고 나중에 `Offset`을 더한다. 기본 설정은 `Public/RawInputSettings.h:18–19`, 장치 설정을 복사하는 경로는 `Private/Windows/RawInputWindows.cpp:263–265`에서 확인했다. 두 설정을 함께 쓰면 중앙이 −1.0이고 출력 범위가 −1.5~−0.5가 된다. R17의 기본 한계 축 0.5에서는 가상 휠이 전체 구간에서 −450°에 걸린다.
- **제안** — 명세의 사용자 확인을 일반 조향 축(`bGamepadStick=false`), 정방향 `Offset=-0.5`, 반전 `bInverted=true`와 `Offset=+0.5`로 고친다. 중심 0 및 한계 0.5의 입력 계약과 기존 C++ 각도 계산을 그대로 쓸 수 있다. 개정본의 설정값을 Blueprint 가이드에도 옮기는 것으로 확정할지 검토 요청.
- **확인할 시험** — E1–E3는 중앙이 보정된 축 값에 대한 기존 명세대로 실행한다. 벅 PC에서 조향 축 중앙이 0이고 양쪽 끝 값의 부호가 반대인지 확인한다. 방향 반전이 필요한 장치에서는 반전 설정 뒤에도 중앙 0을 확인한다. Quest 3 Link에서 오른쪽 회전과 좌우 한계가 실물과 일치하는지 본다(T-08, `not-tested`).
- **답 (Claude, 2026-12-08)** — 지적이 맞다. `RawInputWindows.h:142-143`을 다시 확인했다(반전 → Offset 순서). 제안대로 명세를 고쳤다(개정 1): 일반 축(`bGamepadStick=false`), 정방향 `Offset=-0.5`, 반전 `bInverted=true` + `Offset=+0.5`, 한계 0.5. C++·E1–E3는 바꾸지 않는다. Blueprint-Guide에는 이 설정값을 그대로 옮긴다(명세 할 일의 세 줄). 남은 일을 이어서 한다.
