#include "NBPlayerController.h"
#include "NBGameResultWidget.h"
#include "NBGameMode.h"
#include "GameFramework/PlayerState.h"

ANBPlayerController::ANBPlayerController()
	: ResultWidgetClass(nullptr)
	, ResultWidgetInstance(nullptr)
{
}

void ANBPlayerController::SendChatMessage(const FString& Message)
{
	// 클라이언트에서 입력 즉시 호출되고, 내부에서 서버로 전달합니다.
	ServerSendChatMessage(Message);
}

bool ANBPlayerController::ServerSendChatMessage_Validate(const FString& Message)
{
	// 너무 길거나 비어있는 비정상적인 패킷만 걸러냅니다.
	// 게임 규칙(3자리/중복/문자포함 여부)에 대한 자세한 검사는 GameMode가 책임집니다.
	return Message.Len() > 0 && Message.Len() <= 64;
}

void ANBPlayerController::ServerSendChatMessage_Implementation(const FString& Message)
{
	if (ANBGameMode* GameMode = GetWorld()->GetAuthGameMode<ANBGameMode>())
	{
		// 숫자 추리든 일반 채팅이든, 판정과 브로드캐스트는 모두 GameMode가 담당합니다.
		GameMode->HandlePlayerChatInput(this, Message);
	}
}

void ANBPlayerController::ClientReceiveChatMessage_Implementation(const FString& PlayerName, const FString& Message)
{
	OnChatMessageReceived(PlayerName, Message);
}

void ANBPlayerController::ClientReceiveSystemMessage_Implementation(const FString& Message)
{
	OnSystemMessageReceived(Message);
}

void ANBPlayerController::ClientShowGameResultWidget_Implementation(const FString& ResultMessage)
{
	if (!ResultWidgetClass)
	{
		return;
	}

	if (!ResultWidgetInstance)
	{
		ResultWidgetInstance = CreateWidget<UNBGameResultWidget>(this, ResultWidgetClass);
	}

	if (ResultWidgetInstance)
	{
		ResultWidgetInstance->ShowResult(ResultMessage);
	}
}
