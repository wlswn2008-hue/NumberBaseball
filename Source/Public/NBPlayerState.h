// ※ 이 파일의 "NB" 접두사와 "NUMBERBASEBALL_API" 매크로는
//    반드시 본인 프로젝트명 + 본인 클래스 접두사로 바꿔서 사용하세요.
//    (예: 프로젝트명이 MyBaseball 이라면 -> MNB_PlayerState, MYBASEBALL_API 등)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "NBPlayerState.generated.h"

/**
 * 숫자야구 게임에서 플레이어별 "시도 횟수"와 "라운드 승리 여부"를 관리하는 PlayerState.
 * - 시도 횟수는 서버에서만 증가/초기화하며, Replicated 변수로 모든 클라이언트의 UI에 동기화됩니다.
 */
UCLASS()
class ENGINE_API ANBPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ANBPlayerState();

	// === 시도 횟수 관리 ===

	/** 현재 시도 횟수를 1 증가시킵니다. 서버(HasAuthority)에서만 동작합니다. */
	void IncreaseAttempt();

	/** 시도 횟수와 승리 여부를 초기화합니다. (게임 리셋 시 GameMode가 호출) */
	void ResetAttempt();

	/** 남은 기회가 있는지 확인합니다. (CurrentAttempt < MaxAttempt) */
	bool HasAttemptsLeft() const;

	/** 현재까지 시도한 횟수를 반환합니다. */
	int32 GetCurrentAttempt() const { return CurrentAttempt; }

	/** 부여된 최대 시도 횟수를 반환합니다. (기본 3회) */
	int32 GetMaxAttempt() const { return MaxAttempt; }

	/** 요구사항의 "[현재 시도 횟수 / 최대 시도 횟수]" 형태 문자열을 반환하는 Getter. */
	FString GetAttemptStatusText() const;

	// === 승리 여부 ===

	void SetWinner(bool bNewIsWinner) { bIsWinner = bNewIsWinner; }
	bool IsWinner() const { return bIsWinner; }

protected:
	/** 현재까지 시도한 횟수. 클라이언트 UI 표시를 위해 Replicate 됩니다. */
	UPROPERTY(ReplicatedUsing = OnRep_CurrentAttempt, VisibleAnywhere, BlueprintReadOnly, Category = "NumberBaseball")
	int32 CurrentAttempt;

	/** 플레이어에게 부여되는 최대 시도 횟수. 요구사항에 따라 기본값 3. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NumberBaseball")
	int32 MaxAttempt;

	/** 현재 라운드에서 3S(정답)를 맞춰 승리했는지 여부. */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "NumberBaseball")
	bool bIsWinner;

	/** CurrentAttempt 값이 클라이언트에 복제되었을 때 호출됩니다. (UI 갱신 훅으로 사용 가능) */
	UFUNCTION()
	void OnRep_CurrentAttempt();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
