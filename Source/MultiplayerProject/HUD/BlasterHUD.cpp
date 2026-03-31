// Fill out your copyright notice in the Description page of Project Settings.


#include "BlasterHUD.h"
#include "GameFramework/PlayerController.h"
#include "CharacterOverlay.h"
#include "Announcement.h"
#include "ElimAnnouncement.h"
#include "TimerManager.h"
#include "Components/HorizontalBox.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanelSlot.h"
#include "ChatSystem.h"
#include "MultiplayerProject/PlayerController/BlasterPlayerController.h"

void ABlasterHUD::BeginPlay()
{
    Super::BeginPlay();
}

void ABlasterHUD::AddCharacterOverlay()
{
    APlayerController* PlayerController = GetOwningPlayerController();
    
    if(PlayerController && CharacterOverlayClass)
    {
        CharacterOverlay = CreateWidget<UCharacterOverlay>(PlayerController, CharacterOverlayClass);
        CharacterOverlay->AddToViewport();
        
    }
}

void ABlasterHUD::AddAnnouncement()
{
    APlayerController* PlayerController = GetOwningPlayerController();
    
    if(PlayerController && AnnouncementClass)
    {
        Announcement = CreateWidget<UAnnouncement>(PlayerController, AnnouncementClass);
        Announcement->AddToViewport();
    }
}

void ABlasterHUD::AddElimAnnouncement(FString AttackerName, FString VictimName)
{
    OwningPlayer = OwningPlayer == nullptr ? GetOwningPlayerController() : OwningPlayer;
    if(OwningPlayer && ElimAnnouncementClass)
    {
        UElimAnnouncement* ElimAnnouncement = CreateWidget<UElimAnnouncement>(OwningPlayer, ElimAnnouncementClass);
        if(ElimAnnouncement)
        {
            ElimAnnouncement->SetEliminationAnnouncementText(AttackerName, VictimName);
            ElimAnnouncement->AddToViewport();

            for(UElimAnnouncement* Msg : ElimMessages)
            {
                if(Msg && Msg->AnnouncementBox)
                {
                    UCanvasPanelSlot* CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(Msg->AnnouncementBox);
                    if(CanvasSlot)
                    {
                        FVector2D CurrentPosition = CanvasSlot->GetPosition();
                        FVector2D NewPosition(
                            CanvasSlot->GetPosition().X, 
                            CurrentPosition.Y - CanvasSlot->GetSize().Y
                        );
                        CanvasSlot->SetPosition(NewPosition);
                    }
                }
            }

            ElimMessages.Add(ElimAnnouncement);
            FTimerHandle ElimMsgTimer;
            FTimerDelegate ElimMsgDelegate;
            ElimMsgDelegate.BindUFunction(this, FName("ElimAnnouncementTimerFinished"), ElimAnnouncement);
            GetWorldTimerManager().SetTimer(
                ElimMsgTimer, 
                ElimMsgDelegate, 
                ElimAnnouncementTime, 
                false
            );
        }
    }
}

void ABlasterHUD::ElimAnnouncementTimerFinished(UElimAnnouncement * MsgToRemove)
{
    if(MsgToRemove)
    {
        MsgToRemove->RemoveFromParent();
    }
}

void ABlasterHUD::DrawHUD()
{
    Super::DrawHUD();

   FVector2D ViewportSize;
   if (GEngine )
    {
        GEngine->GameViewport->GetViewportSize(ViewportSize);
        const FVector2D ViewportCenter(ViewportSize.X / 2.f, ViewportSize.Y / 2.f);

        float SpreadScaled = HUDPackage.CrosshairSpread * CrosshairSpreadMax;
        
        if(HUDPackage.CrosshairsCenter)
        {   
            FVector2D Spread(0.f, 0.f);
            DrawCrosshairs(HUDPackage.CrosshairsCenter, ViewportCenter, Spread, HUDPackage.CrosshairColor);
        }
        if(HUDPackage.CrosshairsLeft)
        {
            FVector2D Spread(-SpreadScaled, 0.f);
            DrawCrosshairs(HUDPackage.CrosshairsLeft, ViewportCenter, Spread, HUDPackage.CrosshairColor);
        }
        if(HUDPackage.CrosshairsRight)
        {
            FVector2D Spread(SpreadScaled, 0.f);
            DrawCrosshairs(HUDPackage.CrosshairsRight, ViewportCenter, Spread, HUDPackage.CrosshairColor);
        }
        if(HUDPackage.CrosshairsTop)
        {
            FVector2D Spread(0.f, -SpreadScaled);
            DrawCrosshairs(HUDPackage.CrosshairsTop, ViewportCenter, Spread, HUDPackage.CrosshairColor);
        }
        if(HUDPackage.CrosshairsBottom)
        {
            FVector2D Spread(0.f, SpreadScaled);
            DrawCrosshairs(HUDPackage.CrosshairsBottom, ViewportCenter, Spread, HUDPackage.CrosshairColor);
        }
    }
}



void ABlasterHUD::DrawCrosshairs(UTexture2D *Texture, FVector2D ViewportCenter, FVector2D Spread, FLinearColor CrosshairColor)
{
    const float TextureWidth = Texture->GetSizeX();
    const float TextureHeight = Texture->GetSizeY();
    const FVector2D TextureDrawPoint(
        ViewportCenter.X - (TextureWidth / 2.f) + Spread.X,
        ViewportCenter.Y - (TextureHeight / 2.f) + Spread.Y
    );

    DrawTexture(
        Texture,
        TextureDrawPoint.X,
        TextureDrawPoint.Y,
        TextureWidth,
        TextureHeight,
        0.f,
        0.f,
        1.f,
        1.f,
        CrosshairColor
    );
}

void ABlasterHUD::AddChat()
{
	APlayerController* PC = GetOwningPlayerController();
	if (PC && ChatWidgetClass)
	{
		ChatWidget = CreateWidget<UChatSystem>(PC, ChatWidgetClass);
		
		if (ChatWidget)
		{
			ChatWidget->AddToViewport();
			ChatWidget->SetVisibility(ESlateVisibility::Hidden); 
		}
	}
}

void ABlasterHUD::AddChatMessage(const FString& Message, bool bGlobal, ETeam SenderTeam)
{
    if (!ChatWidget) return;

    ChatWidget->AddMessage(Message, bGlobal, SenderTeam);

    ChatWidget->SetVisibility(ESlateVisibility::Visible);

    ABlasterPlayerController* PC = Cast<ABlasterPlayerController>(GetOwningPlayerController());

    
    if (PC && PC->bChatOpen)
    {
        HideChat();
        return; 
    }

    GetWorldTimerManager().ClearTimer(ChatHideTimer);

    GetWorldTimerManager().SetTimer(
        ChatHideTimer,
        this,
        &ABlasterHUD::HideChat,
        ChatVisibleTime
    );
}

void ABlasterHUD::HideChat()
{
    if (!ChatWidget) return;

    ChatWidget->SetVisibility(ESlateVisibility::Hidden);

    ABlasterPlayerController* PC = Cast<ABlasterPlayerController>(GetOwningPlayerController());

    if (PC)
    {
        PC->bChatOpen = false;

        FInputModeGameOnly InputMode;
        PC->SetInputMode(InputMode);

        PC->SetShowMouseCursor(false);
    }
}
