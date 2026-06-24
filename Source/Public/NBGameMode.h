// ※ 접두사/모듈명은 본인 프로젝트에 맞게 변경하세요.
// ★ 클래스 이름이 "CX-"로 시작하면 안 됩니다. (과제 주의사항)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "NBGameMode.generated.h"

class ANBPlayerController;
class ANBPlayerState;

/**
 * 숫자야구(Bulls and Cows) 게임의 핵심 규칙을 담당하는 GameMode.
 *  - 정답(1~9 중복없는 3자리) 생성
 *  - 입력 유효성 검사 (3자리 / 숫자만 / 중복 없음)
 *  - S(Strike)/B(Ball)/OUT 판정
 *  - 승리/무승부 판정 및 공지 위젯 브로드캐스트
 *  - 게임 리셋
 */
UCLASS()
class ENGINE_API ANBGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANBGameMode();

	virtual void BeginPlay() override;

	/**
	 * PlayerController로부터 전달받은 채팅(숫자 추리 포함) 메시지를 처리하는 진입점.
	 *  1) 라운드가 이미 끝났으면 대기 안내만 전송
	 *  2) 이미 기회를 소진한 플레이어의 입력은 일반 채팅으로만 처리
	 *  3) 추리 형식 유효성 검사 -> 실패 시 안내만 보내고 기회 차감 없음
	 *  4) 성공 시 시도 횟수 증가, S/B 판정, 결과 브로드캐스트
	 *  5) 승리(3S) / 무승부 여부 확인 후 필요 시 라운드 종료 처리
	 */
	void HandlePlayerChatInput(ANBPlayerController* Sender, const FString& Message);

protected:
	/** 1~9 사이의 숫자 중 중복되지 않는 3자리 정답을 생성합니다. (예: "386", "594") */
	void GenerateAnswerNumber();

	/**
	 * 입력값이 규칙에 맞는지 검사합니다.
	 *  - 3자리 숫자인가?
	 *  - 숫자 이외의 문자가 포함되지 않았는가?
	 *  - 중복되는 숫자가 있는가?
	 * 유효하지 않다면 OutErrorMessage에 안내 문구를 채우고 false를 반환합니다.
	 */
	bool ValidateGuess(const FString& Guess, FString& OutErrorMessage) const;

	/**
	 * 정답과 추리 숫자를 비교해 "1S1B", "3S0B", "OUT" 형태의 결과 문자열을 반환합니다.
	 * bOutIsCorrect 에는 3S(정답을 모두 맞춘 경우) 여부가 채워집니다.
	 */
	FString JudgeGuess(const FString& Guess, bool& bOutIsCorrect) const;

	/** 현재 접속한 모든 플레이어가 기회를 소진했는지(=무승부 조건) 확인합니다. */
	bool CheckIsDraw() const;

	/** 승리 처리: 위젯 공지 브로드캐스트 + 라운드 종료 플래그 설정 + 리셋 타이머 시작. */
	void HandleWin(ANBPlayerState* WinnerState, const FString& WinnerName);

	/** 무승부 처리: 위젯 공지 브로드캐스트 + 라운드 종료 플래그 설정 + 리셋 타이머 시작. */
	void HandleDraw();

	/** 모든 플레이어의 시도 횟수를 초기화하고 정답을 새로 생성해 다음 라운드를 시작합니다. */
	void ResetGame();

	/** 모든 접속 중인 PlayerController에게 채팅 메시지(일반/판정결과)를 전달합니다. */
	void BroadcastChatToAll(const FString& PlayerName, const FString& Message);

protected:
	/** 현재 라운드의 정답. 예: "386" */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NumberBaseball")
	FString AnswerNumber;

	/** 현재 라운드가 이미 종료(승리/무승부 판정 완료)되었는지 여부. 종료 후 추가 추리는 무시합니다. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NumberBaseball")
	bool bRoundEnded;

	/** 결과 발표 후 다음 라운드를 시작하기까지 대기하는 시간(초). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NumberBaseball")
	float ResetDelay;

	FTimerHandle ResetTimerHandle;
};
