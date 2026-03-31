// Fill out your copyright notice in the Description page of Project Settings.

#include "TeamsGameMode.h"
#include "MultiplayerProject/GameState/BlasterGameState.h"
#include "MultiplayerProject/PlayerState/BlasterPlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "MultiplayerProject/PlayerController/BlasterPlayerController.h"

ATeamsGameMode::ATeamsGameMode()
{
    bTeamsMatch = true;
}

void ATeamsGameMode::PostLogin(APlayerController *NewPlayer)
{
    Super::PostLogin(NewPlayer);

    ABlasterGameState* BGameState = Cast<ABlasterGameState>(UGameplayStatics::GetGameState(this));
    if(BGameState)
    {
        ABlasterPlayerState* BPS = NewPlayer->GetPlayerState<ABlasterPlayerState>();
        if (BPS && BPS->GetTeam() == ETeam::ET_NoTeam)
        {
            if(BGameState->BlueTeam.Num() >= BGameState->RedTeam.Num())
            {
                BGameState->RedTeam.AddUnique(BPS);
                BPS->SetTeam(ETeam::ET_RedTeam);
            }
            else
            {
                BGameState->BlueTeam.AddUnique(BPS);
                BPS->SetTeam(ETeam::ET_BlueTeam);
            }
        }
        BGameState->bTeamsMatch = bTeamsMatch;
    }
}

void ATeamsGameMode::Logout(AController *Exiting)
{
    ABlasterGameState* BGameState = Cast<ABlasterGameState>(UGameplayStatics::GetGameState(this));
    ABlasterPlayerState* BPS = Exiting->GetPlayerState<ABlasterPlayerState>();
    if(BGameState && BPS)
    {
        if(BGameState->RedTeam.Contains(BPS))
        {
            BGameState->RedTeam.Remove(BPS);
        }
        if(BGameState->BlueTeam.Contains(BPS))
        {
            BGameState->BlueTeam.Remove(BPS);
        }
    }
}

float ATeamsGameMode::CalculateDamage(AController *Attacker, AController *Victim, float BaseDamage)
{
    ABlasterPlayerState* AttackerPState = Attacker->GetPlayerState<ABlasterPlayerState>();
    ABlasterPlayerState* VictimPState = Victim->GetPlayerState<ABlasterPlayerState>();

    if(AttackerPState == nullptr || VictimPState == nullptr) return BaseDamage;
    if(VictimPState == AttackerPState) return BaseDamage;

    if(VictimPState->GetTeam() == AttackerPState->GetTeam())
    {
        return 0.f; // can do by BaseDamage * 0.5f; // Reduce damage by 50% for friendly fire
    } 

    return BaseDamage;
}

void ATeamsGameMode::HandleMatchHasStarted()
{
    Super::HandleMatchHasStarted();

    ABlasterGameState* BGameState = Cast<ABlasterGameState>(UGameplayStatics::GetGameState(this));
    if(BGameState)
    {
        for (auto PS : BGameState->PlayerArray)
        {
            ABlasterPlayerState* BPS = Cast<ABlasterPlayerState>(PS.Get());
            if (BPS && BPS->GetTeam() == ETeam::ET_NoTeam)
            {
                if(BGameState->BlueTeam.Num() >= BGameState->RedTeam.Num())
                {
                    BGameState->RedTeam.AddUnique(BPS);
                    BPS->SetTeam(ETeam::ET_RedTeam);
                }
                else
                {
                    BGameState->BlueTeam.AddUnique(BPS);
                    BPS->SetTeam(ETeam::ET_BlueTeam);
                }
            }
        }
    }
    
}

void ATeamsGameMode::PlayerEliminated(ABlasterCharacter *ElimmedCharacter, ABlasterPlayerController *VictimController, ABlasterPlayerController *AttackerController)
{
    Super::PlayerEliminated(ElimmedCharacter, VictimController, AttackerController);

    ABlasterGameState* BGameState = Cast<ABlasterGameState>(UGameplayStatics::GetGameState(this));
    ABlasterPlayerState* AttackerPState = AttackerController ? Cast<ABlasterPlayerState>(AttackerController->PlayerState) : nullptr;
    if(BGameState && AttackerPState)
    {
        if(AttackerPState->GetTeam() == ETeam::ET_RedTeam)
        {
            BGameState->RedTeamScores();
        }
        if(AttackerPState->GetTeam() == ETeam::ET_BlueTeam)
        {
            BGameState->BlueTeamScores();
        }
    }
}
