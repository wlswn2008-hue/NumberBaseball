# 숫자야구(Number Baseball) 멀티플레이 — 언리얼 C++ 구현

과제 요구사항(GameModeBase 판정 로직, PlayerState 시도 횟수 관리, 승리/무승부/리셋)을
그대로 구현한 6개 파일입니다. Visual Studio에 추가한 뒤 빌드하면 바로 동작합니다.

```
NumberBaseball/
├── Public/
│   ├── NBGameMode.h            // 정답 생성 / 유효성 검사 / S·B 판정 / 승패 처리
│   ├── NBPlayerState.h         // 시도 횟수(기본 3회) 관리
│   ├── NBPlayerController.h    // 채팅(추리 입력 포함) 송수신 RPC
│   └── NBGameResultWidget.h    // 승리/무승부 공지 위젯 베이스 클래스
└── Private/
    ├── NBGameMode.cpp
    ├── NBPlayerState.cpp
    ├── NBPlayerController.cpp
    └── NBGameResultWidget.cpp
```

---

## 0. 가장 먼저 할 일 — 이름 바꾸기 (필수!)

과제 주의사항에 "클래스 이름이 CX-로 시작하면 안 된다 / 본인 프로젝트명+접두사를 쓰라"고
되어 있어서, 저는 임시로 **`NB` 접두사 + `NumberBaseball` 모듈명**으로 작성했습니다.
**그대로 제출하면 안 되고**, Visual Studio의 "모두 찾아 바꾸기"(Ctrl+Shift+H)로 아래 두 가지를
본인 프로젝트에 맞게 바꿔주세요.

| 바꿀 대상 | 예시 |
|---|---|
| `NB` (클래스 접두사) | 본인이 정한 접두사로 (예: `MNB`, `BB` 등) |
| `NUMBERBASEBALL_API` | 본인 프로젝트의 API 매크로 (예: `MYGAME_API`) — 본인 프로젝트의 기존 .h 파일을 열어보면 `프로젝트명_API` 형태로 이미 쓰이고 있는 걸 확인할 수 있습니다 |

`.generated.h` 파일 include문(`#include "NBGameMode.generated.h"`)도 파일명을 바꾸면
자동으로 같이 바뀌니, 파일을 리네임할 때 헤더 안의 include 줄도 같이 고쳐주세요.

---

## 1. 파일 적용하기

1. 본인 프로젝트의 `Source/프로젝트명/` 폴더 아래 `Public`, `Private` 폴더에 이름을 바꾼
   8개 파일을 복사해 넣습니다. (폴더가 없다면 새로 만들어도 됩니다)
2. Visual Studio에서 `.uproject` 우클릭 → **Generate Visual Studio project files** 실행
   (또는 솔루션 다시 빌드 시 자동 인식되는 경우도 있습니다)
3. 빌드(F7) 합니다.

## 2. GameMode / PlayerController / PlayerState 연결하기

`NBGameMode` 생성자에서 이미 아래처럼 자동 연결해 두었습니다.
```cpp
PlayerControllerClass = ANBPlayerController::StaticClass();
PlayerStateClass = ANBPlayerState::StaticClass();
```
그래서 따로 PlayerController/PlayerState를 GameMode 블루프린트에서 지정할 필요는 없지만,
**GameMode 자체는 지정**해줘야 합니다.
- 월드 세팅(World Settings) → GameMode Override → `BP_NBGameMode`(NBGameMode를 부모로 만든
  블루프린트) 또는 `ANBGameMode` 자체를 지정
- 또는 프로젝트 세팅(Project Settings) → Maps & Modes → Default GameMode

## 3. 결과 공지 위젯(WBP) 만들기

1. 콘텐츠 브라우저에서 위젯 블루프린트 생성 → 부모 클래스로 `NBGameResultWidget` 선택
   (이름 예: `WBP_GameResult`)
2. 디자이너에서 **TextBlock**을 하나 추가하고 이름을 정확히 **`ResultText`**로 지정
   → C++의 `BindWidget`과 자동으로 연결됩니다.
3. `ANBPlayerController`(또는 그 자식 블루프린트)의 디테일 패널에서
   `ResultWidgetClass` 항목에 방금 만든 `WBP_GameResult`를 지정합니다.

## 4. 채팅 입력 UI 연결하기

채팅창 UMG 위젯(에디터블 텍스트박스 + 엔터 입력 처리)에서, 사용자가 Enter를 눌렀을 때
블루프린트에서 다음과 같이 호출하면 됩니다.

```
Get Player Controller (Cast To NBPlayerController) → Send Chat Message (입력한 문자열)
```

서버는 들어온 문자열을 자동으로 "숫자 추리"인지 "일반 채팅"인지 신경 쓰지 않고
`GameMode->HandlePlayerChatInput()`으로 넘기며, GameMode가:
- 3자리/숫자/중복 검사를 통과하면 → 시도 횟수 증가 + S/B 판정 + 결과 브로드캐스트
- 통과하지 못하면 → 입력한 사람에게만 안내 문구 전송 (기회 차감 없음)

채팅 로그를 표시하려면 `ANBPlayerController`를 상속한 블루프린트에서
`OnChatMessageReceived(PlayerName, Message)` / `OnSystemMessageReceived(Message)`
이벤트를 오버라이드해서 채팅창 UMG에 텍스트를 추가해주면 됩니다.

## 5. 동작 확인 체크리스트

- 정답 생성: `386`처럼 1~9 중 중복 없는 3자리 (서버 로그 `Output Log`에서
  `[NumberBaseball] New Answer Generated: ...` 확인 가능)
- `123` 입력 → `386` 정답이면 `0S1B [1/3]` 출력
- `386` 입력 → `3S0B` + 즉시 "OOO 승리!" 위젯 표시 후 5초(기본 `ResetDelay`) 뒤 자동 리셋
- `12`(2자리) 입력 → "3자리 숫자를 입력해주세요." (기회 차감 안 됨)
- `112`(중복) 입력 → "중복되지 않은 숫자를 입력해주세요." (기회 차감 안 됨)
- 모든 플레이어가 3번 기회를 다 쓰고도 못 맞추면 → "무승부입니다." 위젯 표시 후 리셋

## 6. 참고: 멀티플레이 테스트 방법

언리얼 에디터 플레이 설정에서 **Net Mode: Play As Listen Server**, **Number of Players: 2**
이상으로 설정하고 플레이하면, 여러 클라이언트 창에서 채팅으로 숫자를 입력해
정상적으로 동기화되는지 확인할 수 있습니다.
