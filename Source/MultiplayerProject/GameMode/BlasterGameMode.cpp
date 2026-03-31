// Fill out your copyright notice in the Description page of Project Settings.


#include "BlasterGameMode.h"
#include "MultiplayerProject/BlasterCharacter.h"
#include "MultiplayerProject/PlayerController/BlasterPlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerStart.h"
#include "MultiplayerProject/PlayerState/BlasterPlayerState.h"
#include "MultiplayerProject/GameState/BlasterGameState.h"
namespace MatchState 
{ 
    const FName Cooldown = FName(TEXT("Cooldown"));
}

ABlasterGameMode::ABlasterGameMode()
{
    bDelayedStart = true;
}

void ABlasterGameMode::BeginPlay()
{
    Super::BeginPlay();

    LevelStartingTime = GetWorld()->GetTimeSeconds();
}

void ABlasterGameMode::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if(MatchState == MatchState::WaitingToStart)
    {
        CountdownTime = WarmupTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
        if(CountdownTime <= 0.f)
        {
            StartMatch();
        }
    }
    else if(MatchState == MatchState::InProgress)
    {
        CountdownTime = WarmupTime + MatchTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
        if(CountdownTime <= 0.f)
        {
            SetMatchState(MatchState::Cooldown);
        }
    }
    else if(MatchState == MatchState::Cooldown)
    {
        CountdownTime = CooldownTime + WarmupTime + MatchTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
        if (CountdownTime <= 0.f)
        {
            UWorld* World = GetWorld();
            if (World)
            {
                FString CurrentLevel = UGameplayStatics::GetCurrentLevelName(this, true);
                GetWorld()->ServerTravel(CurrentLevel + "?listen");
            }
        }
    }
}

void ABlasterGameMode::OnMatchStateSet()
{
    Super::OnMatchStateSet();

    ABlasterGameState* GS = GetGameState<ABlasterGameState>();
    if (GS)
    {
        GS->bTeamsMatch = bTeamsMatch;
    }

    for(FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        ABlasterPlayerController* BlasterPlayerController = Cast<ABlasterPlayerController>(*It);
        if(BlasterPlayerController)
        {
            BlasterPlayerController->OnMatchStateSet(MatchState, bTeamsMatch);
        }
    }
}

void ABlasterGameMode::PlayerEliminated(ABlasterCharacter *ElimmedCharacter, ABlasterPlayerController *VictimController, ABlasterPlayerController *AttackerController)
{   
    ABlasterPlayerState* AttackerPlayerState = AttackerController ? Cast<ABlasterPlayerState>(AttackerController->PlayerState) : nullptr;
    ABlasterPlayerState* VictimPlayerState = VictimController ? Cast<ABlasterPlayerState>(VictimController->PlayerState) : nullptr;
    ABlasterGameState* BlasterGameState = GetGameState<ABlasterGameState>();

    if(AttackerPlayerState && AttackerPlayerState != VictimPlayerState && BlasterGameState)
    {
        TArray<ABlasterPlayerState*> PlayersCurrentlyInTheLead;
        for(auto LeadPlayer : BlasterGameState->TopScoringPlayers)
        {
            PlayersCurrentlyInTheLead.Add(LeadPlayer);
        }

        AttackerPlayerState->AddToScore(1.f);
        BlasterGameState->UpdateTopScore(AttackerPlayerState);

        if(BlasterGameState->TopScoringPlayers.Contains(AttackerPlayerState))
        {
            ABlasterCharacter* Leader = Cast<ABlasterCharacter>(AttackerPlayerState->GetPawn());
            if(Leader)
            {
                Leader->MulticastGainedTheLead();
            }
        }


        for(int32 i = 0; i < PlayersCurrentlyInTheLead.Num(); i++)
        {
            if(!BlasterGameState->TopScoringPlayers.Contains(PlayersCurrentlyInTheLead[i]))
            {
                ABlasterCharacter* Loser = Cast<ABlasterCharacter>(PlayersCurrentlyInTheLead[i]->GetPawn());
                if(Loser)
                {
                    Loser->MulticastLostTheLead();
                }
            }
        }
    }

    if(VictimPlayerState)
    {
        VictimPlayerState->AddToDefeats(1);
    }
    
    if(ElimmedCharacter)
    {
        ElimmedCharacter->Elim(false);
    }

    for(FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        ABlasterPlayerController* BlasterPlayerController = Cast<ABlasterPlayerController>(*It);
        if(BlasterPlayerController && AttackerPlayerState && VictimPlayerState)
        {
            BlasterPlayerController->BroadcastElim(AttackerPlayerState, VictimPlayerState);
        }
    }
}

void ABlasterGameMode::RequestRespawn(ACharacter *ElimmedCharacter, AController *ElimmedController)
{
    if(ElimmedCharacter)
    {   
        ElimmedCharacter->Reset();
        ElimmedCharacter->Destroy();
    }
    if(ElimmedController)
    {
        TArray<AActor*> PlayersStarts;
        UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), PlayersStarts);
        int32 Selection = FMath::RandRange(0, PlayersStarts.Num() - 1);
        RestartPlayerAtPlayerStart(ElimmedController, PlayersStarts[Selection]);
    }
}

void ABlasterGameMode::PlayerLeftGame(class ABlasterPlayerState* PlayerLeaving)
{
    if(PlayerLeaving == nullptr) return;
    ABlasterGameState* BlasterGameState = GetGameState<ABlasterGameState>();
    if(BlasterGameState && BlasterGameState->TopScoringPlayers.Contains(PlayerLeaving))
    {
        BlasterGameState->TopScoringPlayers.Remove(PlayerLeaving);
    }
    ABlasterCharacter* CharacterLeaving = Cast<ABlasterCharacter>(PlayerLeaving->GetPawn());
    if(CharacterLeaving)
    {
        CharacterLeaving->Elim(true);
    }
}

float ABlasterGameMode::CalculateDamage(AController *Attacker, AController *Victim, float BaseDamage)
{
    return BaseDamage;
}
