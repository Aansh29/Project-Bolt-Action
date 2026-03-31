#include "ChatSystem.h"
#include "MultiplayerProject/PlayerController/BlasterPlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "MultiplayerProject/GameState/BlasterGameState.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/ScrollBox.h"
#include "Framework/Application/SlateApplication.h"

bool UChatSystem::Initialize()
{
	if (!Super::Initialize()) return false;
    SetIsFocusable(true);
	PC = Cast<ABlasterPlayerController>(GetOwningPlayer());

    if (ChatTextbox)
	{
		ChatTextbox->OnTextCommitted.AddDynamic(this, &UChatSystem::OnTextCommitted);
	}

    ABlasterGameState* GS = GetWorld()->GetGameState<ABlasterGameState>();
    bool bIsTeamMatch = GS && GS->bTeamsMatch;

    if(bIsTeamMatch)
    {
        bGlobalMode = false;
    }
    else
    {
        bGlobalMode = true;
    }
    UpdateChatModeUI();
    
	return true;
}

void UChatSystem::SendMessage(const FString& Message, bool bGlobal)
{
	if (PC)
	{
		PC->ServerSendChatMessage(Message, bGlobal);
        bGlobalMode = false;
        UpdateChatModeUI();
	}
}

void UChatSystem::AddMessage(const FString& Message, bool bGlobal, ETeam SenderTeam)
{
    if (!ChatScrollBox || !ChatText) return;

    UTextBlock* NewText = DuplicateObject<UTextBlock>(ChatText, this);

    FLinearColor TextColor = FLinearColor::White;
    FString Prefix = "[ALL] ";

    if (!bGlobal)
    {
        Prefix = "[TEAM] ";

        if (SenderTeam == ETeam::ET_RedTeam)
        {
            TextColor = FLinearColor(1.f, 0.2f, 0.2f);
        }
        else if (SenderTeam == ETeam::ET_BlueTeam)
        {
            TextColor = FLinearColor(0.2f, 0.4f, 1.f);
        }
    }

    FString FinalText = Prefix + Message;

    NewText->SetText(FText::FromString(FinalText));
    NewText->SetColorAndOpacity(TextColor);

    ChatScrollBox->AddChild(NewText);
    ChatScrollBox->ScrollToEnd();
}

FReply UChatSystem::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::F1)
    {
        bGlobalMode = !bGlobalMode; 
        UpdateChatModeUI();

        return FReply::Handled();
    }

    return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UChatSystem::OnTextCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
    if (CommitMethod != ETextCommit::OnEnter) return;
    if (!PC) return;

    FString Message = Text.ToString();
    if (Message.IsEmpty()) return;

    ABlasterGameState* GS = GetWorld()->GetGameState<ABlasterGameState>();
    bool bIsTeamMatch = GS && GS->bTeamsMatch;

    bool bShiftPressed = false;
    if (FSlateApplication::IsInitialized())
    {
        bShiftPressed = FSlateApplication::Get().GetModifierKeys().IsShiftDown();
    }

    bool bSendGlobal = bIsTeamMatch ? bGlobalMode : true;

    SendMessage(Message, bSendGlobal);

    ChatTextbox->SetText(FText::GetEmpty());

    FSlateApplication::Get().SetKeyboardFocus(ChatTextbox->TakeWidget());
}

void UChatSystem::FocusChat()
{
    if (!ChatTextbox) return;

    if (!PC) return;

    FInputModeGameAndUI InputMode;
    InputMode.SetWidgetToFocus(ChatTextbox->TakeWidget()); 
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

    PC->SetInputMode(InputMode);
    PC->SetShowMouseCursor(true);

    ChatTextbox->SetKeyboardFocus();
}
void UChatSystem::UpdateChatModeUI()
{
    if (!ChatTextbox) return;

    FString Prefix = bGlobalMode ? "[ALL] " : "[TEAM] ";

    ChatTextbox->SetHintText(FText::FromString(Prefix + "Type message..."));
}