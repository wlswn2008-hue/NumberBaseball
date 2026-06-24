#include "NBPlayerState.h"
#include "Net/UnrealNetwork.h"

ANBPlayerState::ANBPlayerState()
	: CurrentAttempt(0)
	, MaxAttempt(3)
	, bIsWinner(false)
{
}

void ANBPlayerState::IncreaseAttempt()
{
	// 서버에서만 값을 바꿔야 클라이언트로 올바르게 복제(Replicate)됩니다.
	if (HasAuthority())
	{
		CurrentAttempt = FMath::Clamp(CurrentAttempt + 1, 0, MaxAttempt);
	}
}

void ANBPlayerState::ResetAttempt()
{
	if (HasAuthority())
	{
		CurrentAttempt = 0;
		bIsWinner = false;
	}
}

bool ANBPlayerState::HasAttemptsLeft() const
{
	return CurrentAttempt < MaxAttempt;
}

FString ANBPlayerState::GetAttemptStatusText() const
{
	// 요구사항 예시: [현재 시도 횟수 / 최대 시도 횟수]
	return FString::Printf(TEXT("[%d/%d]"), CurrentAttempt, MaxAttempt);
}

void ANBPlayerState::OnRep_CurrentAttempt()
{
	// 필요하다면 여기서 위젯 갱신용 델리게이트를 Broadcast 하면 됩니다.
}

void ANBPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANBPlayerState, CurrentAttempt);
	DOREPLIFETIME(ANBPlayerState, bIsWinner);
}
