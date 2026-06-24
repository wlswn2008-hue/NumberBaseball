#include "NBGameMode.h"
#include "NBPlayerController.h"
#include "NBPlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "TimerManager.h"

ANBGameMode::ANBGameMode()
	: bRoundEnded(false)
	, ResetDelay(5.0f)
{
	// 이 GameMode를 쓰는 모든 플레이어는 ANBPlayerController / ANBPlayerState를 사용합니다.
	PlayerControllerClass = ANBPlayerController::StaticClass();
	PlayerStateClass = ANBPlayerState::StaticClass();
}

void ANBGameMode::BeginPlay()
{
	Super::BeginPlay();

	GenerateAnswerNumber();
}

void ANBGameMode::GenerateAnswerNumber()
{
	// 1~9 사이의 숫자 풀을 만들고 Fisher-Yates 셔플로 무작위 중복없는 3자리를 뽑습니다.
	TArray<int32> Pool;
	Pool.Reserve(9);
	for (int32 Digit = 1; Digit <= 9; ++Digit)
	{
		Pool.Add(Digit);
	}

	for (int32 i = Pool.Num() - 1; i > 0; --i)
	{
		const int32 j = FMath::RandRange(0, i);
		Pool.Swap(i, j);
	}

	AnswerNumber = FString::Printf(TEXT("%d%d%d"), Pool[0], Pool[1], Pool[2]);
	bRoundEnded = false;

	UE_LOG(LogTemp, Log, TEXT("[NumberBaseball] New Answer Generated: %s"), *AnswerNumber);
}

bool ANBGameMode::ValidateGuess(const FString& Guess, FString& OutErrorMessage) const
{
	// 1) 3자리 숫자인가?
	if (Guess.Len() != 3)
	{
		OutErrorMessage = TEXT("3자리 숫자를 입력해주세요.");
		return false;
	}

	// 2) 숫자 이외의 문자가 포함되지는 않았는가?
	for (const TCHAR Char : Guess)
	{
		if (!FChar::IsDigit(Char))
		{
			OutErrorMessage = TEXT("숫자만 입력해주세요.");
			return false;
		}
	}

	// 3) 중복되는 숫자가 있는가?
	TSet<TCHAR> UniqueChars;
	for (const TCHAR Char : Guess)
	{
		UniqueChars.Add(Char);
	}

	if (UniqueChars.Num() != Guess.Len())
	{
		OutErrorMessage = TEXT("중복되지 않은 숫자를 입력해주세요.");
		return false;
	}

	OutErrorMessage.Empty();
	return true;
}

FString ANBGameMode::JudgeGuess(const FString& Guess, bool& bOutIsCorrect) const
{
	int32 Strike = 0;
	int32 Ball = 0;

	for (int32 i = 0; i < AnswerNumber.Len(); ++i)
	{
		const TCHAR GuessChar = Guess[i];

		if (GuessChar == AnswerNumber[i])
		{
			// S(Strike): 숫자와 자리가 모두 일치
			++Strike;
			continue;
		}

		// B(Ball): 숫자는 존재하지만 자리가 불일치 -> 정답의 다른 자리에 같은 숫자가 있는지 확인
		bool bFoundElsewhere = false;
		for (int32 j = 0; j < AnswerNumber.Len(); ++j)
		{
			if (j != i && AnswerNumber[j] == GuessChar)
			{
				bFoundElsewhere = true;
				break;
			}
		}

		if (bFoundElsewhere)
		{
			++Ball;
		}
	}

	bOutIsCorrect = (Strike == AnswerNumber.Len());

	// OUT: 일치하는 숫자가 하나도 없음
	if (Strike == 0 && Ball == 0)
	{
		return TEXT("OUT");
	}

	return FString::Printf(TEXT("%dS%dB"), Strike, Ball);
}

bool ANBGameMode::CheckIsDraw() const
{
	const AGameStateBase* CurrentGameState = GetWorld()->GetGameState<AGameStateBase>();
	if (!CurrentGameState || CurrentGameState->PlayerArray.Num() == 0)
	{
		return false;
	}

	for (APlayerState* PS : CurrentGameState->PlayerArray)
	{
		const ANBPlayerState* NBState = Cast<ANBPlayerState>(PS);
		if (NBState && NBState->HasAttemptsLeft())
		{
			// 아직 기회가 남은 플레이어가 한 명이라도 있으면 무승부가 아닙니다.
			return false;
		}
	}

	return true;
}

void ANBGameMode::HandlePlayerChatInput(ANBPlayerController* Sender, const FString& Message)
{
	if (!Sender)
	{
		return;
	}

	const FString PlayerName = (Sender->PlayerState) ? Sender->PlayerState->GetPlayerName() : TEXT("Player");

	// 라운드가 이미 끝났다면(승리/무승부 발표 후 리셋 대기 중) 추가 추리는 막습니다.
	if (bRoundEnded)
	{
		Sender->ClientReceiveSystemMessage(TEXT("결과 발표 후 새 라운드를 기다려주세요."));
		return;
	}

	ANBPlayerState* SenderState = Sender->GetPlayerState<ANBPlayerState>();
	if (!SenderState)
	{
		return;
	}

	// 이미 기회를 모두 소진한 플레이어는 더 이상 추리에 참여할 수 없습니다. (일반 채팅으로만 전달)
	if (!SenderState->HasAttemptsLeft())
	{
		BroadcastChatToAll(PlayerName, Message);
		return;
	}

	FString ErrorMessage;
	if (!ValidateGuess(Message, ErrorMessage))
	{
		// 형식이 잘못된 입력은 기회를 소진하지 않고 본인에게만 안내합니다.
		Sender->ClientReceiveSystemMessage(ErrorMessage);
		return;
	}

	// --- 여기서부터는 유효한 3자리 추리 입력입니다. ---
	SenderState->IncreaseAttempt();

	bool bIsCorrect = false;
	const FString JudgeResult = JudgeGuess(Message, bIsCorrect);

	const FString ResultLog = FString::Printf(
		TEXT("%s: %s -> %s %s"),
		*PlayerName, *Message, *JudgeResult, *SenderState->GetAttemptStatusText());

	// 모든 클라이언트에게 입력값과 판정 결과를 채팅 로그로 브로드캐스트합니다.
	BroadcastChatToAll(PlayerName, ResultLog);

	if (bIsCorrect)
	{
		// 3S0B: 즉시 승리 처리
		HandleWin(SenderState, PlayerName);
		return;
	}

	// 아직 정답을 못 맞췄다면, 전체 플레이어가 기회를 소진했는지 확인합니다.
	if (CheckIsDraw())
	{
		HandleDraw();
	}
}

void ANBGameMode::HandleWin(ANBPlayerState* WinnerState, const FString& WinnerName)
{
	bRoundEnded = true;

	if (WinnerState)
	{
		WinnerState->SetWinner(true);
	}

	const FString ResultMessage = FString::Printf(TEXT("%s 승리!"), *WinnerName);

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ANBPlayerController* PC = Cast<ANBPlayerController>(It->Get()))
		{
			PC->ClientShowGameResultWidget(ResultMessage);
		}
	}

	GetWorldTimerManager().SetTimer(ResetTimerHandle, this, &ANBGameMode::ResetGame, ResetDelay, false);
}

void ANBGameMode::HandleDraw()
{
	bRoundEnded = true;

	const FString ResultMessage = TEXT("무승부입니다.");

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ANBPlayerController* PC = Cast<ANBPlayerController>(It->Get()))
		{
			PC->ClientShowGameResultWidget(ResultMessage);
		}
	}

	GetWorldTimerManager().SetTimer(ResetTimerHandle, this, &ANBGameMode::ResetGame, ResetDelay, false);
}

void ANBGameMode::ResetGame()
{
	if (AGameStateBase* CurrentGameState = GetWorld()->GetGameState<AGameStateBase>())
	{
		for (APlayerState* PS : CurrentGameState->PlayerArray)
		{
			if (ANBPlayerState* NBState = Cast<ANBPlayerState>(PS))
			{
				NBState->ResetAttempt();
			}
		}
	}

	GenerateAnswerNumber();

	const FString NoticeMessage = TEXT("새로운 게임이 시작되었습니다!");
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ANBPlayerController* PC = Cast<ANBPlayerController>(It->Get()))
		{
			PC->ClientReceiveSystemMessage(NoticeMessage);
		}
	}
}

void ANBGameMode::BroadcastChatToAll(const FString& PlayerName, const FString& Message)
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ANBPlayerController* PC = Cast<ANBPlayerController>(It->Get()))
		{
			PC->ClientReceiveChatMessage(PlayerName, Message);
		}
	}
}
