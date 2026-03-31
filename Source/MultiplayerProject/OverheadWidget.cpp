// Fill out your copyright notice in the Description page of Project Settings.


#include "OverheadWidget.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerState.h"

void UOverheadWidget::SetDisplayText(const FString &TextToDisplay)
{
    if (DisplayText)
    {
        DisplayText->SetText(FText::FromString(TextToDisplay));
    }
}

void UOverheadWidget::ShowPlayerNetRole(APawn *InPawn)
{
    if (!InPawn) return;

    APlayerState* PlayerState = InPawn->GetPlayerState();
    if (PlayerState)
    {
        FString PlayerName = PlayerState->GetPlayerName();
        SetDisplayText(PlayerName); 
    }
    

    //FString LocalRoleString = FString::Printf(TEXT("Remote Role: %s"), *Role);

    //SetDisplayText(LocalRoleString);
}

void UOverheadWidget::NativeDestruct()
{
    RemoveFromParent();
    Super::NativeDestruct();
}
