#include "LobbyGameMode.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "Engine/Engine.h"
#include "MultiplayerSessionsSubsystem.h"

void ALobbyGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);

    int32 NumberOfPlayers = GameState.Get()->PlayerArray.Num();

    UGameInstance* GameInstance = GetGameInstance();
    if(GameInstance)
    {
        UMultiplayerSessionsSubsystem* Subsystem = GameInstance->GetSubsystem<UMultiplayerSessionsSubsystem>();
        check(Subsystem);

        if(NumberOfPlayers == Subsystem->DesiredNumPublicConnections)
        {
            UWorld* World = GetWorld();
            if(World)
            {
                bUseSeamlessTravel = true;

                FString MatchType = Subsystem->DesiredMatchType;
                if(MatchType == "FreeForAll")
                {
                    World->ServerTravel(FString("/Game/Level/BlasterMap?listen"));
                }
                else if(MatchType == "Teams")
                {
                    World->ServerTravel(FString("/Game/Level/Teams?listen"));
                }
                else if(MatchType == "CaptureTheFlag")
                {
                    World->ServerTravel(FString("/Game/Level/CaptureTheFlag?listen"));
                }
                
            }

        }
    }

    if (GameState)
    {   
        int32 CurrentNumPlayers = GameState->PlayerArray.Num(); 
        APlayerState* NewPlayerState = NewPlayer->GetPlayerState<APlayerState>();

        if (GEngine && NewPlayerState)
        {
            FString PlayerName = NewPlayerState->GetPlayerName();
            // GEngine->AddOnScreenDebugMessage(
            //     1,
            //     15.f,
            //     FColor::Green,
            //     FString::Printf(TEXT("Player Joined the Lobby: %s. Total Players: %d"), *PlayerName, CurrentNumPlayers)
            // );
        }
    }
}

void ALobbyGameMode::Logout(AController* Exiting)
{
    Super::Logout(Exiting);

    APlayerState* ExitingPlayerState = Exiting->GetPlayerState<APlayerState>();
    if (ExitingPlayerState && GameState)
    {
        int32 CurrentNumPlayers = GameState->PlayerArray.Num();
        if (GEngine)
        {
            // GEngine->AddOnScreenDebugMessage(
            //     1,
            //     15.f,
            //     FColor::Yellow,
            //     FString::Printf(TEXT("Total Players after logout: %d"), CurrentNumPlayers - 1)
            // );
        }

        FString PlayerName = ExitingPlayerState->GetPlayerName();
        if (GEngine)
        {
            // GEngine->AddOnScreenDebugMessage(
            //     -1,
            //     15.f,
            //     FColor::Red,
            //     FString::Printf(TEXT("Player Left the Lobby: %s"), *PlayerName)
            // );
        }
    }
}
