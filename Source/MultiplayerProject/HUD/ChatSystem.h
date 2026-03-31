#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MultiplayerProject/BlasterTypes/Team.h"
#include "ChatSystem.generated.h"

UCLASS()
class MULTIPLAYERPROJECT_API UChatSystem : public UUserWidget
{
	GENERATED_BODY()
	
public:
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	UFUNCTION()
	void OnTextCommitted(const FText& Text, ETextCommit::Type CommitMethod);
	void AddMessage(const FString& Message, bool bGlobal, ETeam SenderTeam);
	void SendMessage(const FString& Message, bool bGlobal);
	void FocusChat();
	void UpdateChatModeUI();

protected:
	virtual bool Initialize() override;

	UPROPERTY(meta = (BindWidget))
	class UEditableTextBox* ChatTextbox;

	UPROPERTY(meta = (BindWidget))
	class UScrollBox* ChatScrollBox;

	UPROPERTY(meta = (BindWidget))
	class UTextBlock* ChatText;

	bool bShiftPressedCached = false;
	bool bGlobalMode = false;
private:
	class ABlasterPlayerController* PC;
	
};