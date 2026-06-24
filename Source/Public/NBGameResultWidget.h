// ※ 접두사/모듈명은 본인 프로젝트에 맞게 변경하세요.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NBGameResultWidget.generated.h"

class UTextBlock;

/**
 * 게임 결과(승리/무승부)를 알리는 공지 위젯의 C++ 베이스 클래스.
 * 실제 디자인은 UMG 에디터에서 이 클래스를 부모로 하는 위젯 블루프린트(예: WBP_GameResult)를
 * 만들고, ResultText 라는 이름의 TextBlock을 추가해서 자동 바인딩 시키면 됩니다.
 */
UCLASS()
class ENGINE_API UNBGameResultWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 결과 문구를 세팅하고 위젯을 화면(Viewport)에 표시합니다. 예: "플레이어 B 승리!", "무승부입니다." */
	UFUNCTION(BlueprintCallable, Category = "NumberBaseball")
	void ShowResult(const FString& ResultMessage);

	/** 위젯을 화면에서 내립니다. (다음 라운드 시작 시 GameMode/PlayerController에서 호출 가능) */
	UFUNCTION(BlueprintCallable, Category = "NumberBaseball")
	void HideResult();

protected:
	/** UMG 에디터에서 동일한 이름("ResultText")의 TextBlock과 자동 바인딩됩니다. */
	UPROPERTY(meta = (BindWidget), BlueprintReadOnly, Category = "NumberBaseball")
	UTextBlock* ResultText;

	/** 블루프린트에서 등장 애니메이션 등을 자유롭게 구현할 수 있도록 열어둔 이벤트입니다. */
	UFUNCTION(BlueprintImplementableEvent, Category = "NumberBaseball")
	void OnResultShown();
};
