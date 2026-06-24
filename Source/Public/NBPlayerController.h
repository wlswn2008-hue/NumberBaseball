// ※ 접두사/모듈명은 본인 프로젝트에 맞게 변경하세요.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NBPlayerController.generated.h"

class UNBGameResultWidget;

/**
 * 숫자야구 게임의 멀티플레이 채팅(숫자 추리 입력 포함)을 담당하는 PlayerController.
 *
 * 흐름:
 *  1) 플레이어가 채팅창(UMG)에 메시지를 입력 -> Blueprint에서 SendChatMessage() 호출
 *  2) 클라이언트 -> ServerSendChatMessage (Server RPC) -> 서버의 GameMode로 전달
 *  3) GameMode가 입력을 검사/판정한 뒤, 모든 PlayerController에게 결과를 Client RPC로 전송
 *  4) 각 클라이언트는 ClientReceiveChatMessage / ClientReceiveSystemMessage /
 *     ClientShowGameResultWidget 을 통해 화면에 결과를 표시
 */
UCLASS()
class ENGINE_API ANBPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANBPlayerController();

	/**
	 * 플레이어가 채팅창에 메시지(숫자 추리 포함)를 입력했을 때 UMG 블루프린트에서 호출하는 함수.
	 * 내부적으로 서버 RPC를 호출해 서버로 메시지를 전달합니다.
	 */
	UFUNCTION(BlueprintCallable, Category = "NumberBaseball|Chat")
	void SendChatMessage(const FString& Message);

protected:
	/** 클라이언트가 입력한 채팅(숫자 입력 포함)을 서버로 전달하는 RPC. */
	UFUNCTION(Server, Reliable, WithValidation)
	void ServerSendChatMessage(const FString& Message);
	void ServerSendChatMessage_Implementation(const FString& Message);
	bool ServerSendChatMessage_Validate(const FString& Message);

public:
	/** 서버 -> 클라이언트: 정상적으로 처리된 채팅/추리 결과 로그를 전달합니다. */
	UFUNCTION(Client, Reliable)
	void ClientReceiveChatMessage(const FString& PlayerName, const FString& Message);

	/** 서버 -> 클라이언트: 입력 형식이 잘못되었을 때 본인에게만 보내는 안내 문구입니다. (예: "다시 입력하세요") */
	UFUNCTION(Client, Reliable)
	void ClientReceiveSystemMessage(const FString& Message);

	/** 서버 -> 클라이언트: 게임 결과(승리/무승부) 공지 위젯을 표시합니다. */
	UFUNCTION(Client, Reliable)
	void ClientShowGameResultWidget(const FString& ResultMessage);

	/** UMG 채팅창 위젯에서 구현: 일반/판정 결과 메시지가 도착했을 때 호출됩니다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "NumberBaseball|Chat")
	void OnChatMessageReceived(const FString& PlayerName, const FString& Message);

	/** UMG 채팅창 위젯에서 구현: 본인에게만 보이는 시스템 안내 메시지가 도착했을 때 호출됩니다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "NumberBaseball|Chat")
	void OnSystemMessageReceived(const FString& Message);

protected:
	/** 게임 결과 공지에 사용할 위젯 블루프린트 클래스. 에디터(블루프린트 디폴트)에서 지정하세요. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "NumberBaseball|UI")
	TSubclassOf<UNBGameResultWidget> ResultWidgetClass;

	UPROPERTY()
	UNBGameResultWidget* ResultWidgetInstance;
};
