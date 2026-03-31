 // Fill out your copyright notice in the Description page of Project Settings.


#include "BlasterPlayerState.h"
#include "MultiplayerProject/BlasterCharacter.h"
#include "MultiplayerProject/PlayerController/BlasterPlayerController.h"
#include "Net/UnrealNetwork.h"

void ABlasterPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ABlasterPlayerState, Defeats);
    DOREPLIFETIME(ABlasterPlayerState, Team);
}

 void ABlasterPlayerState::AddToScore(float ScoreAmount)
 {
    SetScore(GetScore() + ScoreAmount);
    BlasterCharacter = BlasterCharacter == nullptr ? Cast<ABlasterCharacter>(GetPawn()) : BlasterCharacter;
    if (BlasterCharacter)
    {
        BlasterPlayerController = BlasterPlayerController == nullptr ? Cast<ABlasterPlayerController>(BlasterCharacter->Controller) : BlasterPlayerController;
        if (BlasterPlayerController)
        {
            BlasterPlayerController->SetHUDScore(GetScore());
        }
    }
 }

 void ABlasterPlayerState::AddToDefeats(int32 DefeatsAmount)
 {
    Defeats += DefeatsAmount;
    BlasterCharacter = BlasterCharacter == nullptr ? Cast<ABlasterCharacter>(GetPawn()) : BlasterCharacter;
    if (BlasterCharacter)
    {
        BlasterPlayerController = BlasterPlayerController == nullptr ? Cast<ABlasterPlayerController>(BlasterCharacter->Controller) : BlasterPlayerController;
        if (BlasterPlayerController)
        {
            BlasterPlayerController->SetHUDDefeats(Defeats);
        }
    }
 }

 void ABlasterPlayerState::OnRep_Team()
 {
    ABlasterCharacter* BCharacter = Cast<ABlasterCharacter>(GetPawn());
    if(BCharacter)
    {
        BCharacter->SetTeamColor(Team);
    }
 }

void ABlasterPlayerState::SetTeam(ETeam TeamToSet)
{
    Team = TeamToSet;

    ABlasterCharacter* BCharacter = Cast<ABlasterCharacter>(GetPawn());
    if(BCharacter)
    {
        BCharacter->SetTeamColor(Team);
    }
}

 void ABlasterPlayerState::OnRep_Score()
 {
    Super::OnRep_Score();

    BlasterCharacter = BlasterCharacter == nullptr ? Cast<ABlasterCharacter>(GetPawn()) : BlasterCharacter;
    if (BlasterCharacter)
    {
        BlasterPlayerController = BlasterPlayerController == nullptr ? Cast<ABlasterPlayerController>(BlasterCharacter->Controller) : BlasterPlayerController;
        if (BlasterPlayerController)
        {
            BlasterPlayerController->SetHUDScore(GetScore());
        }
    }
 }

void ABlasterPlayerState::OnRep_Defeats()
{
    BlasterCharacter = BlasterCharacter == nullptr ? Cast<ABlasterCharacter>(GetPawn()) : BlasterCharacter;
    if (BlasterCharacter)
    {
        BlasterPlayerController = BlasterPlayerController == nullptr ? Cast<ABlasterPlayerController>(BlasterCharacter->Controller) : BlasterPlayerController;
        if (BlasterPlayerController)
        {
            BlasterPlayerController->SetHUDDefeats(Defeats);
        }
    }
}
