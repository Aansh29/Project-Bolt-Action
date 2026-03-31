// Fill out your copyright notice in the Description page of Project Settings.


#include "BlasterPlayerController.h"
#include "MultiplayerProject/HUD/BlasterHUD.h"
#include "MultiplayerProject/HUD/CharacterOverlay.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "MultiplayerProject/BlasterCharacter.h"
#include "Net/UnrealNetwork.h"
#include "MultiplayerProject/GameMode/BlasterGameMode.h"
#include "MultiplayerProject/HUD/Announcement.h"
#include "Kismet/GameplayStatics.h"
#include "MultiplayerProject/BlasterComponent/CombatComponent.h"
#include "MultiplayerProject/GameState/BlasterGameState.h"
#include "MultiplayerProject/PlayerState/BlasterPlayerState.h"
#include "Components/Image.h"
#include "MultiplayerProject/HUD/ReturnToMainMenu.h"
#include "MultiplayerProject/BlasterTypes/Announcement.h"
#include "MultiplayerProject/HUD/ChatSystem.h"
#include "MultiplayerProject/Weapon/Weapon.h"

void ABlasterPlayerController::BroadcastElim(APlayerState *Attacker, APlayerState *Victim)
{
    ClientElimAnnouncement(Attacker, Victim);
}

void ABlasterPlayerController::ClientElimAnnouncement_Implementation(APlayerState *Attacker, APlayerState *Victim)
{
    APlayerState* Self = GetPlayerState<APlayerState>();
    if(Attacker && Victim && Self)
    {
        BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;
        if(BlasterHUD)
        {
            if(Attacker == Self && Victim != Self)
            {
                BlasterHUD->AddElimAnnouncement("You", Victim->GetPlayerName());
                return;
            }
            if(Victim == Self && Attacker != Self)
            {
                BlasterHUD->AddElimAnnouncement(Attacker->GetPlayerName(), "You");
                return;
            }
            if(Attacker == Self && Victim == Self)
            {
                BlasterHUD->AddElimAnnouncement("You", "Yourself");
                return;
            }
            if(Attacker == Victim && Attacker != Self)
            {
                BlasterHUD->AddElimAnnouncement(Attacker->GetPlayerName(), "themselves");
                return;
            }
            BlasterHUD->AddElimAnnouncement(Attacker->GetPlayerName(), Victim->GetPlayerName());
        }
    }
}

void ABlasterPlayerController::BeginPlay()
{
    Super ::BeginPlay();
    
    BlasterHUD = Cast<ABlasterHUD>(GetHUD());
    ServerCheckMatchState();

}

void ABlasterPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    if(InputComponent)
    {
        InputComponent->BindAction("Quit", IE_Pressed, this, &ABlasterPlayerController::ShowReturnToMainMenu);
        InputComponent->BindAction("Chat", IE_Pressed, this, &ABlasterPlayerController::ShowChat);
    }
}

void ABlasterPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ABlasterPlayerController, MatchState);
    DOREPLIFETIME(ABlasterPlayerController, bShowTeamScores);
}

void ABlasterPlayerController::HideTeamScores()
{
    bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->RedTeamScore && 
    BlasterHUD->CharacterOverlay->BlueTeamScore &&
    BlasterHUD->CharacterOverlay->ScoreSpacerText;

    if(bHudValid)
    {
        BlasterHUD->CharacterOverlay->RedTeamScore->SetText(FText());
        BlasterHUD->CharacterOverlay->BlueTeamScore->SetText(FText());
        BlasterHUD->CharacterOverlay->ScoreSpacerText->SetText(FText());
    }
}

void ABlasterPlayerController::InitTeamScores()
{
    bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->RedTeamScore && 
    BlasterHUD->CharacterOverlay->BlueTeamScore &&
    BlasterHUD->CharacterOverlay->ScoreSpacerText;

    if(bHudValid)
    {
        FString Zero("0");
        FString Spacer(" | ");
        BlasterHUD->CharacterOverlay->RedTeamScore->SetText(FText::FromString(Zero));
        BlasterHUD->CharacterOverlay->BlueTeamScore->SetText(FText::FromString(Zero));
        BlasterHUD->CharacterOverlay->ScoreSpacerText->SetText(FText::FromString(Spacer));
    }
}

void ABlasterPlayerController::SetHUDRedTeamScore(int32 RedScore)
{
    bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->RedTeamScore;

    if(bHudValid)
    {
        FString ScoreText = FString::Printf(TEXT("%d"), RedScore);
        BlasterHUD->CharacterOverlay->RedTeamScore->SetText(FText::FromString(ScoreText));
    }
    
}

void ABlasterPlayerController::SetHUDBlueTeamScore(int32 BlueScore)
{
    bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->BlueTeamScore;

    if(bHudValid)
    {
        FString ScoreText = FString::Printf(TEXT("%d"), BlueScore);
        BlasterHUD->CharacterOverlay->BlueTeamScore->SetText(FText::FromString(ScoreText));
    }
}

void ABlasterPlayerController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    SetHUDTime();
    CheckTimeSync(DeltaTime);

    PollInit();
    CheckPing(DeltaTime);
}

void ABlasterPlayerController::CheckTimeSync(float DeltaTime)
{
    TimeSyncRunningTime += DeltaTime;
    if(IsLocalController() && TimeSyncRunningTime > TimeSyncFrequency)
    {
        ServerRequestServerTime(GetWorld()->GetTimeSeconds());
        TimeSyncRunningTime = 0.f;
    }
}

void ABlasterPlayerController::HighPingWarning()
{
    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

    bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->HighPingImage && 
    BlasterHUD->CharacterOverlay->HighPingAnimation;

    if(bHudValid)
    {
        BlasterHUD->CharacterOverlay->HighPingImage->SetOpacity(1.f);
        BlasterHUD->CharacterOverlay->PlayAnimation(BlasterHUD->CharacterOverlay->HighPingAnimation, 0.f, 5);
    }
}

void ABlasterPlayerController::StopHighPingWarning()
{
    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

    bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->HighPingImage && 
    BlasterHUD->CharacterOverlay->HighPingAnimation;

    if(bHudValid)
    {
        BlasterHUD->CharacterOverlay->HighPingImage->SetOpacity(0.f);
        if(BlasterHUD->CharacterOverlay->IsAnimationPlaying(BlasterHUD->CharacterOverlay->HighPingAnimation))
        {
            BlasterHUD->CharacterOverlay->StopAnimation(BlasterHUD->CharacterOverlay->HighPingAnimation);
        }
    }
}

void ABlasterPlayerController::CheckPing(float DeltaTime)
{
    if (HasAuthority()) return;
	HighPingRunningTime += DeltaTime;
	if (HighPingRunningTime > CheckPingFrequency)
	{
		if (PlayerState == nullptr)
        {
            PlayerState = GetPlayerState<APlayerState>();
        }

		if (PlayerState)
		{
			//UE_LOG(LogTemp, Warning, TEXT("PlayerState->GetPing() * 4 : %d"), PlayerState->GetCompressedPing() * 4);
			if (PlayerState->GetCompressedPing() * 4 > HighPingThreshold) // ping is compressed; it's actually ping / 4
			{
				HighPingWarning();
				PingAnimationRunningTime = 0.f;
				ServerReportPingStatus(true);
			}
			else
			{
				ServerReportPingStatus(false);
			}
		}
		HighPingRunningTime = 0.f;
	}
	bool bHighPingAnimationPlaying =
		BlasterHUD && BlasterHUD->CharacterOverlay &&
		BlasterHUD->CharacterOverlay->HighPingAnimation &&
		BlasterHUD->CharacterOverlay->IsAnimationPlaying(BlasterHUD->CharacterOverlay->HighPingAnimation);
	if (bHighPingAnimationPlaying)
	{
		PingAnimationRunningTime += DeltaTime;
		if (PingAnimationRunningTime > HighPingDuration)
		{
			StopHighPingWarning();
		}
	}
}

void ABlasterPlayerController::ShowReturnToMainMenu()
{
    // TODO show the return to main menu widget
    if(ReturnToMainMenuWidget == nullptr) return;
    if(ReturnToMainMenu == nullptr)
    {
        ReturnToMainMenu = CreateWidget<UReturnToMainMenu>(this, ReturnToMainMenuWidget);
    }
    if(ReturnToMainMenu)
    {
        bReturnToMainMenuOpen = !bReturnToMainMenuOpen;
        if(bReturnToMainMenuOpen)
        {
            ReturnToMainMenu->MenuSetup();
        }
        else
        {
            ReturnToMainMenu->MenuTearDown();
        }
    }
}

void ABlasterPlayerController::OnRep_ShowTeamScores()
{
    UE_LOG(LogTemp, Warning, TEXT("CALLED"));
    if(bShowTeamScores)
    {
        InitTeamScores();
    }
    else
    {
        HideTeamScores();
    }
}

void ABlasterPlayerController::ServerCheckMatchState_Implementation()
{
    ABlasterGameMode* GameMode = Cast<ABlasterGameMode>(UGameplayStatics::GetGameMode(this));
    if(GameMode)
    {
        WarmupTime = GameMode->WarmupTime;
        MatchTime = GameMode->MatchTime;
        CooldownTime = GameMode->CooldownTime;
        LevelStartingTime = GameMode->LevelStartingTime;
        MatchState = GameMode->GetMatchState();
        ClientJoinMidgame(MatchState, WarmupTime, MatchTime,CooldownTime, LevelStartingTime);
    }
}

void ABlasterPlayerController::ClientJoinMidgame_Implementation(FName StateOfMatch, float Warmup, float Match,float Cooldown, float StartingTime)
{
    MatchState = StateOfMatch;
    WarmupTime = Warmup;
    MatchTime = Match;
    CooldownTime = Cooldown;
    LevelStartingTime = StartingTime;
    OnMatchStateSet(MatchState);
    if(BlasterHUD && MatchState == MatchState::WaitingToStart)
    {
        BlasterHUD->AddAnnouncement();
    }
}

void ABlasterPlayerController::OnPossess(APawn * InPawn)
{
    Super::OnPossess(InPawn);

    ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(InPawn);
    if(BlasterCharacter)
    {
        SetHUDHealth(BlasterCharacter->GetHealth(), BlasterCharacter->GetMaxHealth());
        if(BlasterCharacter->GetCombat() && BlasterCharacter->GetEquippedWeapon())
        {
            SetHUDWeaponAmmo(BlasterCharacter->GetEquippedWeapon()->GetAmmo());
        }
    }
}

void ABlasterPlayerController::SetHUDHealth(float Health, float MaxHealth)
{   
    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

    bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->HealthBar && 
    BlasterHUD->CharacterOverlay->HealthText;

    if(bHudValid)
    {
        const float HealthPercent = Health / MaxHealth;
        BlasterHUD->CharacterOverlay->HealthBar->SetPercent(HealthPercent);
        FString HealthText = FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(Health), FMath::CeilToInt(MaxHealth));
        BlasterHUD->CharacterOverlay->HealthText->SetText(FText::FromString(HealthText));
    }
    else
    {
        bInitializeHealth = true;
        HUDHealth = Health;
        HUDMaxHealth = MaxHealth;
    }
}

void ABlasterPlayerController::SetHUDShield(float Shield, float MaxShield)
{
    // Always cache values first (important)
    HUDShield = Shield;
    HUDMaxShield = MaxShield;

    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

    if (!BlasterHUD)
    {
        bInitializeShield = true;
        return;
    }

    if (!BlasterHUD->CharacterOverlay)
    {
        bInitializeShield = true;
        return;
    }

    if (!BlasterHUD->CharacterOverlay->ShieldBar || 
        !BlasterHUD->CharacterOverlay->ShieldText)
    {
        bInitializeShield = true;
        return;
    }

   
    bInitializeShield = false;

    const float ShieldPercent = MaxShield > 0.f ? Shield / MaxShield : 0.f;
    BlasterHUD->CharacterOverlay->ShieldBar->SetPercent(ShieldPercent);

    FString ShieldTextStr = FString::Printf(TEXT("%d / %d"),
        FMath::CeilToInt(Shield),
        FMath::CeilToInt(MaxShield));

    BlasterHUD->CharacterOverlay->ShieldText->SetText(FText::FromString(ShieldTextStr));
}

void ABlasterPlayerController::SetHUDScore(float Score)
{
   BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

   bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->ScoreAmount;
    
    if(bHudValid)
    {
        FString ScoreText = FString::Printf(TEXT("%d"), FMath::CeilToInt(Score));
        BlasterHUD->CharacterOverlay->ScoreAmount->SetText(FText::FromString(ScoreText));
    }
    else
    {
        bInitializeScore = true;
        HUDScore = Score;
    }
}

void ABlasterPlayerController::SetHUDDefeats(int32 Defeats)
{
   BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

   bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->DefeatsAmount;
    
    if(bHudValid)
    {
        FString DefeatsText = FString::Printf(TEXT("%d"), Defeats);
        BlasterHUD->CharacterOverlay->DefeatsAmount->SetText(FText::FromString(DefeatsText));
    }
    else
    {
        bInitializeDefeats = true;
        HUDDefeats = Defeats;
    }
}

void ABlasterPlayerController::SetHUDWeaponAmmo(int32 Ammo)
{
    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

   bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->WeaponAmmoAmount;
    
    if(bHudValid)
    {
        FString AmmoText = FString::Printf(TEXT("%d"), Ammo);
        BlasterHUD->CharacterOverlay->WeaponAmmoAmount->SetText(FText::FromString(AmmoText));
    }
    else
    {
        bInitializeWeaponAmmo = true;
        HUDWeaponAmmo = Ammo;
    }
}

void ABlasterPlayerController::SetHUDCarriedAmmo(int32 Ammo)
{
    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

   bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->CarriedAmmoAmount;
    
    if(bHudValid)
    {
        FString AmmoText = FString::Printf(TEXT("%d"), Ammo);
        BlasterHUD->CharacterOverlay->CarriedAmmoAmount->SetText(FText::FromString(AmmoText));
    }
    else
    {
        bInitializeCarriedAmmo = true;
        HUDCarriedAmmo = Ammo;
    }
}

void ABlasterPlayerController::SetHUDMatchCountdown(float CountdownTime)
{
    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

   bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->MatchCountdownText;
    
    if(bHudValid)
    {
        if(CountdownTime <= 0.f)
        {
            BlasterHUD->CharacterOverlay->MatchCountdownText->SetText(FText());
            return;
        }

        int32 Minutes = FMath::FloorToInt(CountdownTime / 60);
        int32 Seconds = CountdownTime - Minutes * 60;



        FString CountdownText = FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
        BlasterHUD->CharacterOverlay->MatchCountdownText->SetText(FText::FromString(CountdownText));
    }
}

void ABlasterPlayerController::SetHUDAnnouncementCountdown(float CountdownTime)
{
    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

   bool bHudValid = BlasterHUD && 
    BlasterHUD->Announcement && 
    BlasterHUD->Announcement->WarmupTime;
    
    if(bHudValid)
    {
        if(CountdownTime <= 0.f)
        {
            BlasterHUD->Announcement->WarmupTime->SetText(FText());
            return;
        }   
        int32 Minutes = FMath::FloorToInt(CountdownTime / 60);
        int32 Seconds = CountdownTime - Minutes * 60;

        FString CountdownText = FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
        BlasterHUD->Announcement->WarmupTime->SetText(FText::FromString(CountdownText));
    }
}

void ABlasterPlayerController::SetHUDGrenades(int32 Grenades)
{
    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

   bool bHudValid = BlasterHUD && 
    BlasterHUD->CharacterOverlay && 
    BlasterHUD->CharacterOverlay->GrenadesText;
    
    if(bHudValid)
    {
        bInitializeGrenades = false;
        FString GrenadesText = FString::Printf(TEXT("%d"), Grenades);
        BlasterHUD->CharacterOverlay->GrenadesText->SetText(FText::FromString(GrenadesText));
    }
    else
    {
        bInitializeGrenades = true;
        HUDGrenades = Grenades;
    }
}

void ABlasterPlayerController::SetHUDTime()
{
    float TimeLeft = 0.f;

    if(MatchState == MatchState::WaitingToStart)
    {
        TimeLeft = WarmupTime - GetServerTime() + LevelStartingTime;
    }
    else if(MatchState == MatchState::InProgress)
    {
        TimeLeft = WarmupTime + MatchTime - GetServerTime() + LevelStartingTime;
    }
    else if(MatchState == MatchState::Cooldown)
    {
        TimeLeft = CooldownTime + WarmupTime + MatchTime - GetServerTime() + LevelStartingTime;
    }

    uint32 SecondsLeft = FMath::CeilToInt(TimeLeft);

    if(SecondsLeft != CountdownInt)
    {
        if(MatchState == MatchState::WaitingToStart || MatchState == MatchState::Cooldown)
        {
            SetHUDAnnouncementCountdown(TimeLeft);
        }
        else if(MatchState == MatchState::InProgress)
        {
            SetHUDMatchCountdown(TimeLeft);
        }
    }

    CountdownInt = SecondsLeft;
}

void ABlasterPlayerController::PollInit()
{
    if(CharacterOverlay == nullptr)
    {
        if(BlasterHUD && BlasterHUD->CharacterOverlay)
        {
            CharacterOverlay = BlasterHUD->CharacterOverlay;
            if(CharacterOverlay)
            {
                if(bInitializeHealth) SetHUDHealth(HUDHealth, HUDMaxHealth);
                if(bInitializeShield) SetHUDShield(HUDShield, HUDMaxShield);
                if(bInitializeScore) SetHUDScore(HUDScore);
                if(bInitializeDefeats) SetHUDDefeats(HUDDefeats);
                if(bInitializeCarriedAmmo) SetHUDCarriedAmmo(HUDCarriedAmmo);
                if(bInitializeWeaponAmmo) SetHUDWeaponAmmo(HUDWeaponAmmo);
                
                ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(GetPawn());
                if(BlasterCharacter && BlasterCharacter->GetCombat())
                {
                    if(!bInitializeGrenades) SetHUDGrenades(BlasterCharacter->GetCombat()->GetGreandes());
                   
                }
                if (bShowTeamScores)
                {
                    InitTeamScores();
                }
                else
                {
                    HideTeamScores();
                }
            }
        }
    }
}

void ABlasterPlayerController::ServerRequestServerTime_Implementation(float TimeOfClientRequest)
{
    float ServerTimeOfReceipt = GetWorld()->GetTimeSeconds();
    ClientReportServerTime(TimeOfClientRequest, ServerTimeOfReceipt);
}

void ABlasterPlayerController::ClientReportServerTime_Implementation(float TimeOfClientRequest, float TimeServerReceivedRequest)
{
    float RoundTripTime = GetWorld()->GetTimeSeconds() - TimeOfClientRequest;
    SingleTripTime = 0.5f * RoundTripTime;
    float CurrentServerTime = TimeServerReceivedRequest + SingleTripTime;
    ClientServerDelta = CurrentServerTime - GetWorld()->GetTimeSeconds();

}

float ABlasterPlayerController::GetServerTime()
{   
    if(HasAuthority())
    {
        return GetWorld()->GetTimeSeconds();
    }
    else return GetWorld()->GetTimeSeconds() + ClientServerDelta;
}

void ABlasterPlayerController::ReceivedPlayer()
{
    Super::ReceivedPlayer();

    if(IsLocalController())
    {
        ServerRequestServerTime(GetWorld()->GetTimeSeconds());
    }
}

void ABlasterPlayerController::OnMatchStateSet(FName State, bool bTeamsMatch)
{
    MatchState = State;

    if(MatchState == MatchState::InProgress)
    {
        HandleMatchHasStarted(bTeamsMatch);
    }
    else if(MatchState == MatchState::Cooldown)
    {
        HandleCooldown();
    }
}

void ABlasterPlayerController::OnRep_MatchState()
{
    ABlasterGameState* GS = GetWorld()->GetGameState<ABlasterGameState>();

    // 🔥 FIX: if GameState not ready, retry next frame
    if (GS == nullptr)
    {
        GetWorldTimerManager().SetTimerForNextTick([this]()
        {
            OnRep_MatchState(); // retry same function
        });
        return;
    }

    bool bTeams = GS->bTeamsMatch;

    UE_LOG(LogTemp, Warning, TEXT("bTeamsMatch VALUE: %d"), bTeams);
    
    if(MatchState == MatchState::InProgress)
    {
        HandleMatchHasStarted(bTeams);
    }
    else if(MatchState == MatchState::Cooldown)
    {
        HandleCooldown();
    }
   
    GetWorldTimerManager().SetTimerForNextTick([this, bTeams]()
    {
        if (!BlasterHUD)
        {
            BlasterHUD = Cast<ABlasterHUD>(GetHUD());
        }

        if (BlasterHUD && BlasterHUD->CharacterOverlay)
        {
            if (bTeams)
            {
                InitTeamScores();
            }
            else
            {
                HideTeamScores();
            }
        }
    });
    
}
// Is Ping too High?
void ABlasterPlayerController::ServerReportPingStatus_Implementation(bool bHighPing)
{
    HighPingDelegate.Broadcast(bHighPing);
}

void ABlasterPlayerController::HandleMatchHasStarted(bool bTeamsMatch)
{
    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;
        if(BlasterHUD)
        {
            if(BlasterHUD->CharacterOverlay == nullptr) BlasterHUD->AddCharacterOverlay();
            if(BlasterHUD->Announcement)
            {
                BlasterHUD->Announcement->SetVisibility(ESlateVisibility::Hidden);
            }
            if (BlasterHUD && BlasterHUD->ChatWidget == nullptr)
            {
                BlasterHUD->AddChat();
            }
            if(HasAuthority())
            {
                if (bTeamsMatch)
                {
                    InitTeamScores();
                    bShowTeamScores = true;
                }
                else
                {
                    HideTeamScores();
                }
            }
        }
}

void ABlasterPlayerController::HandleCooldown()
{
    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;
        if(BlasterHUD)
        {
            BlasterHUD->CharacterOverlay->RemoveFromParent();
            if (BlasterHUD->Announcement == nullptr)
            {
                BlasterHUD->AddAnnouncement();
            }
            bool bHudValid = BlasterHUD->Announcement && 
            BlasterHUD->Announcement->AnnouncementText && 
            BlasterHUD->Announcement->InfoText;
            UE_LOG(LogTemp, Warning, TEXT("HUD: %s"), BlasterHUD ? TEXT("OK") : TEXT("NULL"));
            UE_LOG(LogTemp, Warning, TEXT("Announcement: %s"), BlasterHUD && BlasterHUD->Announcement ? TEXT("OK") : TEXT("NULL"));
            UE_LOG(LogTemp, Warning, TEXT("AnnouncementText: %s"), 
                (BlasterHUD && BlasterHUD->Announcement && BlasterHUD->Announcement->AnnouncementText) ? TEXT("OK") : TEXT("NULL"));
            UE_LOG(LogTemp, Warning, TEXT("InfoText: %s"), 
                (BlasterHUD && BlasterHUD->Announcement && BlasterHUD->Announcement->InfoText) ? TEXT("OK") : TEXT("NULL"));

            
            if(bHudValid)
            {
                BlasterHUD->Announcement->SetVisibility(ESlateVisibility::Visible);
                FString AnnouncementText = Announcement::NewMatchStartsIn;
                BlasterHUD->Announcement->AnnouncementText->SetText(FText::FromString(AnnouncementText));

                ABlasterGameState* BlasterGameState = Cast<ABlasterGameState>(UGameplayStatics::GetGameState(this));
                ABlasterPlayerState* BlasterPlayerState = GetPlayerState<ABlasterPlayerState>();

                if(BlasterGameState && BlasterPlayerState)
                {
                    TArray<ABlasterPlayerState*> TopPlayers = BlasterGameState->TopScoringPlayers;
                    FString InfoTextString = BlasterGameState->bTeamsMatch ? GetTeamsInfoText(BlasterGameState) : GetInfoText(TopPlayers);
                    UE_LOG(LogTemp, Warning, TEXT("bTeamsMatch: %s"),  BlasterGameState->bTeamsMatch ? TEXT("true") : TEXT("false"));
                    UE_LOG(LogTemp, Warning, TEXT("Red: %f Blue: %f"), BlasterGameState->RedTeamScore, BlasterGameState->BlueTeamScore);
                    BlasterHUD->Announcement->InfoText->SetText(FText::FromString(InfoTextString));
                }
            }
        }

        ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(GetPawn());
        if(BlasterCharacter && BlasterCharacter->GetCombat())
        {
            BlasterCharacter->bDisableGameplay = true;
            BlasterCharacter->GetCombat()->FireButtonPressed(false);
        }
}

FString ABlasterPlayerController::GetInfoText(const TArray<class ABlasterPlayerState*>& Players)
{
    ABlasterPlayerState* BlasterPlayerState = GetPlayerState<ABlasterPlayerState>();
    if(BlasterPlayerState == nullptr) return FString();
    FString InfoTextString;
    if(Players.Num() == 0)
    {
        InfoTextString = Announcement::ThereIsNoWinner;
    }
    else if(Players.Num()== 1 && Players[0] == BlasterPlayerState)
    {
        InfoTextString = Announcement::YouAreTheWinner;
    }
    else if (Players.Num() == 1)
    {
        InfoTextString = FString::Printf(TEXT("Winner: \n%s"), *Players[0]->GetPlayerName());
    }
    else if(Players.Num() > 1)
    {
        InfoTextString = Announcement::PlayersTiedForTheWin;
        InfoTextString.Append(FString("\n"));
        for(auto TiedPlayer : Players)
        {
            InfoTextString.Append(FString::Printf(TEXT("%s\n"), *TiedPlayer->GetPlayerName()));
        }
    }
    return InfoTextString;
}

FString ABlasterPlayerController::GetTeamsInfoText(ABlasterGameState *BlasterGameState)
{
    if(BlasterGameState == nullptr)return FString();
    FString InfoTextString;

    const int32 RedScore = BlasterGameState->RedTeamScore;
    const int32 BlueScore = BlasterGameState->BlueTeamScore;

    if(RedScore == 0 && BlueScore == 0)
    {
        InfoTextString = Announcement::ThereIsNoWinner;
    }
    else if(RedScore == BlueScore)
    {
        InfoTextString = FString::Printf(TEXT("%s\n"), *Announcement::TeamsTiedForTheWin);
        InfoTextString.Append(Announcement::RedTeam);
        InfoTextString.Append(FString("\n"));
        InfoTextString.Append(Announcement::BlueTeam);
        InfoTextString.Append(FString("\n"));
    }
    else if(RedScore > BlueScore)
    {
        InfoTextString = Announcement::RedTeamWins;
        InfoTextString.Append(FString("\n"));
        InfoTextString.Append(FString::Printf(TEXT("%s: %d\n"), *Announcement::RedTeam, RedScore));
        InfoTextString.Append(FString::Printf(TEXT("%s: %d\n"), *Announcement::BlueTeam, BlueScore));
    }
    else if(BlueScore > RedScore)
    {
        InfoTextString = Announcement::BlueTeamWins;
        InfoTextString.Append(FString("\n"));
        InfoTextString.Append(FString::Printf(TEXT("%s: %d\n"), *Announcement::BlueTeam, BlueScore));
        InfoTextString.Append(FString::Printf(TEXT("%s: %d\n"), *Announcement::RedTeam, RedScore));
    }

    return InfoTextString;
}

void ABlasterPlayerController::ShowChat()
{
    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

    if (!BlasterHUD || !BlasterHUD->ChatWidget) return;

    bChatOpen = !bChatOpen;

    if (bChatOpen)
    {
        BlasterHUD->ChatWidget->SetVisibility(ESlateVisibility::Visible);

        BlasterHUD->ChatWidget->FocusChat();
    }
    else
    {
        BlasterHUD->ChatWidget->SetVisibility(ESlateVisibility::Hidden);

        FInputModeGameOnly InputMode;
        SetInputMode(InputMode);
        SetShowMouseCursor(false);
    }
}

void ABlasterPlayerController::ServerSendChatMessage_Implementation(const FString& Message, bool bGlobal)
{
    UE_LOG(LogTemp, Warning, TEXT("SERVER: %s"), *Message);
	ABlasterPlayerState* SenderPS = GetPlayerState<ABlasterPlayerState>();
	if (!SenderPS) return;

	ABlasterGameState* GS = GetWorld()->GetGameState<ABlasterGameState>();
	if (!GS) return;

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ABlasterPlayerController* TargetPC = Cast<ABlasterPlayerController>(*It);
		if (!TargetPC) continue;

		ABlasterPlayerState* TargetPS = TargetPC->GetPlayerState<ABlasterPlayerState>();
		if (!TargetPS) continue;

		
		if (!bGlobal && GS->bTeamsMatch)
		{
			if (SenderPS->GetTeam() != TargetPS->GetTeam())
			{
				continue; 
			}
		}

		FString FinalMessage = FString::Printf(TEXT("%s: %s"), *SenderPS->GetPlayerName(), *Message);

        TargetPC->ClientReceiveChatMessage(FinalMessage, bGlobal, SenderPS->GetTeam());
	}
}

void ABlasterPlayerController::ClientReceiveChatMessage_Implementation(const FString& Message, bool bGlobal, ETeam SenderTeam)
{
    UE_LOG(LogTemp, Warning, TEXT("CLIENT RECEIVED: %s"), *Message);
    BlasterHUD = BlasterHUD == nullptr ? Cast<ABlasterHUD>(GetHUD()) : BlasterHUD;

    if (BlasterHUD)
    {
        BlasterHUD->AddChatMessage(Message, bGlobal, SenderTeam);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("ChatWidget NULL on client"));
    }
}
