// Fill out your copyright notice in the Description page of Project Settings.


#include "CaptureTheFlagGameMode.h"
#include "MultiplayerProject/Weapon/Flag.h"
#include "MultiplayerProject/CaptureTheFlag/FlagZone.h"
#include "MultiplayerProject/GameState/BlasterGameState.h"

void ACaptureTheFlagGameMode::PlayerEliminated(ABlasterCharacter *ElimmedCharacter, ABlasterPlayerController *VictimController, ABlasterPlayerController *AttackerController)
{
    ABlasterGameMode::PlayerEliminated(ElimmedCharacter, VictimController, AttackerController);
}

void ACaptureTheFlagGameMode::FlagCaptured(AFlag *Flag, AFlagZone *Zone)
{
    bool bValidCapture = Flag->GetTeam() != Zone->Team;
    ABlasterGameState* BGameState = Cast<ABlasterGameState>(GameState);
    if(BGameState)
    {
        if(Zone->Team == ETeam::ET_BlueTeam)
        {
            BGameState->BlueTeamScores();
        }
        if(Zone->Team == ETeam::ET_RedTeam)
        {
            BGameState->RedTeamScores();
        }
    }
}
