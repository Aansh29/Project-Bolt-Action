// Fill out your copyright notice in the Description page of Project Settings.


#include "LagCompensationComponent.h"
#include "MultiplayerProject/BlasterCharacter.h"
#include "MultiplayerProject/Weapon/Weapon.h"
#include "Components/BoxComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "MultiplayerProject/MultiplayerProject.h"

ULagCompensationComponent::ULagCompensationComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void ULagCompensationComponent::BeginPlay()
{
	Super::BeginPlay();
}

FFramePackage ULagCompensationComponent::InterpBetweenFrames(const FFramePackage &OlderFrame, const FFramePackage &YoungerFrame, float HitTime)
{
	const float Distance = YoungerFrame.Time - OlderFrame.Time;
	const float InterpFraction = FMath::Clamp((HitTime - OlderFrame.Time) / Distance, 0.f, 1.f);
	
	FFramePackage InterpFramePackage;
	InterpFramePackage.Time = HitTime;

	for(auto& YoungerPair : YoungerFrame.HitBoxInfo)
	{
		const FName& BoxInfoName = YoungerPair.Key;

		const FBoxInformation& OlderBox = OlderFrame.HitBoxInfo[BoxInfoName];
		const FBoxInformation& YoungerBox = YoungerPair.Value; // We can use YoungerFrame.HitBoxPair[BoxInfoName] too instead of YoungerPair.Value

		FBoxInformation InterpBoxInfo;

		InterpBoxInfo.Location = FMath::VInterpTo(OlderBox.Location, YoungerBox.Location, 1.f, InterpFraction);
		InterpBoxInfo.Rotation = FMath::RInterpTo(OlderBox.Rotation, YoungerBox.Rotation, 1.f, InterpFraction);
		InterpBoxInfo.BoxExtent = YoungerBox.BoxExtent; // Box Extent doesn't need to be interpolated since it shouldn't change, but if it did we could interpolate it as well

		InterpFramePackage.HitBoxInfo.Add(BoxInfoName, InterpBoxInfo);
	}

    return InterpFramePackage;
}

FServerSideRewindResult ULagCompensationComponent::ConfirmHit(const FFramePackage & Package, ABlasterCharacter * HitCharacter, const FVector_NetQuantize & TraceStart, const FVector_NetQuantize & HitLocation)
{
	if (HitCharacter == nullptr) return FServerSideRewindResult();

	FFramePackage CurrentFrame;
	CacheBoxPositions(HitCharacter, CurrentFrame);
	MoveBoxes(HitCharacter, Package);
	EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::NoCollision);

	// Enable collision for the head first
	UBoxComponent* HeadBox = HitCharacter->HitCollisionBoxes[FName("head")];
	HeadBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	HeadBox->SetCollisionResponseToChannel(ECC_HitBox, ECollisionResponse::ECR_Block);

	FHitResult ConfirmHitResult;
	const FVector TraceEnd = TraceStart + (HitLocation - TraceStart) * 1.25f;
	UWorld* World = GetWorld();
	if (World)
	{
		World->LineTraceSingleByChannel(
			ConfirmHitResult,
			TraceStart,
			TraceEnd,
			ECC_HitBox
		);
		if (ConfirmHitResult.bBlockingHit) // we hit the head, return early
		{
			// if (ConfirmHitResult.Component.IsValid())
			// {
			// 	UBoxComponent* Box = Cast<UBoxComponent>(ConfirmHitResult.Component);
			// 	if (Box)
			// 	{
			// 		DrawDebugBox(GetWorld(), Box->GetComponentLocation(), Box->GetScaledBoxExtent(), FQuat(Box->GetComponentRotation()), FColor::Red, false, 8.f);
			// 	}
			// }

			ResetHitBoxes(HitCharacter, CurrentFrame);
			EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::QueryAndPhysics);
			return FServerSideRewindResult{ true, true };
		}
		else // didn't hit head, check the rest of the boxes
		{
			for (auto& HitBoxPair : HitCharacter->HitCollisionBoxes)
			{
				if (HitBoxPair.Value != nullptr)
				{
					HitBoxPair.Value->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					HitBoxPair.Value->SetCollisionResponseToChannel(ECC_HitBox, ECollisionResponse::ECR_Block);
				}
			}
			// UE_LOG(LogTemp, Warning, TEXT("---- CONFIRM HIT ----"));
			// UE_LOG(LogTemp, Warning, TEXT("TraceStart: %s"), *TraceStart.ToString());
			// UE_LOG(LogTemp, Warning, TEXT("TraceEnd: %s"), *TraceEnd.ToString());
			World->LineTraceSingleByChannel(
				ConfirmHitResult,
				TraceStart,
				TraceEnd,
				ECC_HitBox
			);
			// UE_LOG(LogTemp, Warning, TEXT("BlockingHit: %d"), ConfirmHitResult.bBlockingHit);
			// UE_LOG(LogTemp, Warning, TEXT("HitActor: %s"),
			// *GetNameSafe(ConfirmHitResult.GetActor()));
			if (ConfirmHitResult.bBlockingHit)
			{
				// if (ConfirmHitResult.Component.IsValid())
				// {
				// 	UBoxComponent* Box = Cast<UBoxComponent>(ConfirmHitResult.Component);
				// 	if (Box)
				// 	{
				// 		DrawDebugBox(GetWorld(), Box->GetComponentLocation(), Box->GetScaledBoxExtent(), FQuat(Box->GetComponentRotation()), FColor::Blue, false, 8.f);
				// 	}
				// }

				ResetHitBoxes(HitCharacter, CurrentFrame);
				EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::QueryAndPhysics);
				return FServerSideRewindResult{ true, false };
			}
		}
	}

	ResetHitBoxes(HitCharacter, CurrentFrame);
	EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::QueryAndPhysics);
	return FServerSideRewindResult{ false, false };

}

FServerSideRewindResult ULagCompensationComponent::ProjectileConfirmHit(const FFramePackage & Package, ABlasterCharacter * HitCharacter, const FVector_NetQuantize & TraceStart, const FVector_NetQuantize100 & InitialVelocity, float HitTime)
{
	FFramePackage CurrentFrame;
	CacheBoxPositions(HitCharacter, CurrentFrame);
	MoveBoxes(HitCharacter, Package);
	EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::NoCollision);

	// Enable collision for the head first
	if (UBoxComponent* HeadBox = HitCharacter->HitCollisionBoxes["head"])
	{
		HeadBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		HeadBox->SetCollisionResponseToChannel(ECC_HitBox, ECR_Block);
	}

	FPredictProjectilePathParams PathParams;
	PathParams.bTraceWithCollision = true;
	PathParams.MaxSimTime = MaxRecordTime;
	PathParams.LaunchVelocity = InitialVelocity;
	PathParams.StartLocation = TraceStart;
	PathParams.SimFrequency = 15.f;
	PathParams.ProjectileRadius = 5.f;
	PathParams.TraceChannel = ECC_HitBox;
	PathParams.ActorsToIgnore.Add(GetOwner());
	// PathParams.DrawDebugType = EDrawDebugTrace::ForDuration;
	// PathParams.DrawDebugTime = 5.f;
	// PathParams.bTraceWithChannel = true;
    // PathParams.bTraceWithCollision = true;
    // PathParams.LaunchVelocity = InitialVelocity;
    // PathParams.MaxSimTime = 4.f;
    // PathParams.ProjectileRadius = 5.f;
    // PathParams.SimFrequency = 30.f;
    // PathParams.StartLocation = TraceStart;
    // PathParams.TraceChannel = ECC_Visibility;
    // PathParams.ActorsToIgnore.Add(GetOwner());
    // PathParams.DrawDebugType = EDrawDebugTrace::ForDuration;
    // PathParams.DrawDebugTime = 5.f;
	FPredictProjectilePathResult PathResult;
	bool bHit = UGameplayStatics::PredictProjectilePath(
		this,
		PathParams,
		PathResult
	);
	
	
	if(PathResult.HitResult.bBlockingHit) //head hit return early
	{
		ResetHitBoxes(HitCharacter, CurrentFrame);
		EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::QueryAndPhysics);
		// if (PathResult.HitResult.Component.IsValid())
		// {
		// 	UBoxComponent* Box = Cast<UBoxComponent>(PathResult.HitResult.Component);
		// 	if (Box)
		// 	{
		// 		DrawDebugBox(GetWorld(), Box->GetComponentLocation(), Box->GetScaledBoxExtent(), FQuat(Box->GetComponentRotation()), FColor::Red, false, 8.f);
		// 	}
		// }
		return FServerSideRewindResult{ true, true };
	}
	else // didnt hit the head check the reset boxes
	{
		for(auto& HitBoxPair : HitCharacter->HitCollisionBoxes)
		{
			if(HitBoxPair.Value != nullptr)
			{
				HitBoxPair.Value->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				HitBoxPair.Value->SetCollisionResponseToChannel(ECC_HitBox, ECollisionResponse::ECR_Block);
			}
		}

		UGameplayStatics::PredictProjectilePath(
			this,
			PathParams,
			PathResult
		);
		if(PathResult.HitResult.bBlockingHit) // We hit a non-head hitbox, return a body shot
		{
			ResetHitBoxes(HitCharacter, CurrentFrame);
			EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::QueryAndPhysics);
			// if (PathResult.HitResult.Component.IsValid())
			// {
			// 	UBoxComponent* Box = Cast<UBoxComponent>(PathResult.HitResult.Component);
			// 	if (Box)
			// 	{
			// 		DrawDebugBox(GetWorld(), Box->GetComponentLocation(), Box->GetScaledBoxExtent(), FQuat(Box->GetComponentRotation()), FColor::Blue, false, 8.f);
			// 	}
			// }
			return FServerSideRewindResult{ true, false };
		}
	}

    ResetHitBoxes(HitCharacter, CurrentFrame);
	EnableCharacterMeshCollision(HitCharacter, ECollisionEnabled::QueryAndPhysics);
	return FServerSideRewindResult{ false, false };
}

void ULagCompensationComponent::CacheBoxPositions(ABlasterCharacter * HitCharacter, FFramePackage & OutFramePackage)
{
	if(HitCharacter == nullptr)
	{
		return;
	}

	for(auto& HitBoxPair : HitCharacter->HitCollisionBoxes)
	{
		if(HitBoxPair.Value != nullptr)
		{
			FBoxInformation BoxInfo;
			BoxInfo.Location = HitBoxPair.Value->GetComponentLocation();
			BoxInfo.Rotation = HitBoxPair.Value->GetComponentRotation();
			BoxInfo.BoxExtent = HitBoxPair.Value->GetScaledBoxExtent();
			OutFramePackage.HitBoxInfo.Add(HitBoxPair.Key, BoxInfo);
		}
	}
}

void ULagCompensationComponent::MoveBoxes(ABlasterCharacter *HitCharacter, const FFramePackage &Package)
{
	if(HitCharacter == nullptr)
	{
		return;
	}

	for(auto& HitBoxPair : HitCharacter->HitCollisionBoxes)
	{
		if(HitBoxPair.Value != nullptr && Package.HitBoxInfo.Contains(HitBoxPair.Key))
		{
			HitBoxPair.Value->SetWorldLocation(Package.HitBoxInfo[HitBoxPair.Key].Location);
			HitBoxPair.Value->SetWorldRotation(Package.HitBoxInfo[HitBoxPair.Key].Rotation);
			HitBoxPair.Value->SetWorldScale3D(FVector(1.f));
			HitBoxPair.Value->SetBoxExtent(Package.HitBoxInfo[HitBoxPair.Key].BoxExtent);
		}
	}
}

void ULagCompensationComponent::ResetHitBoxes(ABlasterCharacter *HitCharacter, const FFramePackage &Package)
{
	if(HitCharacter == nullptr)
	{
		return;
	}

	for(auto& HitBoxPair : HitCharacter->HitCollisionBoxes)
	{
		if(HitBoxPair.Value != nullptr)
		{
			HitBoxPair.Value->SetWorldLocation(Package.HitBoxInfo[HitBoxPair.Key].Location);
			HitBoxPair.Value->SetWorldRotation(Package.HitBoxInfo[HitBoxPair.Key].Rotation);
			HitBoxPair.Value->SetWorldScale3D(FVector(1.f));
			HitBoxPair.Value->SetBoxExtent(Package.HitBoxInfo[HitBoxPair.Key].BoxExtent);
			HitBoxPair.Value->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

}

void ULagCompensationComponent::EnableCharacterMeshCollision(ABlasterCharacter * HitCharacter, ECollisionEnabled::Type CollisionEnabled)
{
	if(HitCharacter && HitCharacter->GetMesh())
	{
		HitCharacter->GetMesh()->SetCollisionEnabled(CollisionEnabled);
	}
}

void ULagCompensationComponent::ShowFramePackage(const FFramePackage & Package, const FColor & BoxColor)
{
	for(auto& BoxInfo : Package.HitBoxInfo)
	{
		DrawDebugBox(
			GetWorld(),
			BoxInfo.Value.Location,
			BoxInfo.Value.BoxExtent,
			FQuat(BoxInfo.Value.Rotation),
			BoxColor,
			false,
			4.f
		);
	}
}

FServerSideRewindResult ULagCompensationComponent::ServerSideRewind(
    ABlasterCharacter* HitCharacter,
    const FVector_NetQuantize& TraceStart,
    const FVector_NetQuantize& HitLocation,
    float HitTime)
{
    // UE_LOG(LogTemp, Warning, TEXT("========== SERVER SIDE REWIND START =========="));

    // UE_LOG(LogTemp, Warning, TEXT("Shooter Character: %s"),
    //     Character ? *Character->GetName() : TEXT("NULL"));

    // UE_LOG(LogTemp, Warning, TEXT("HitCharacter: %s"),
    //     HitCharacter ? *HitCharacter->GetName() : TEXT("NULL"));

    // UE_LOG(LogTemp, Warning, TEXT("TraceStart: %s"), *TraceStart.ToString());
    // UE_LOG(LogTemp, Warning, TEXT("HitLocation: %s"), *HitLocation.ToString());
    // UE_LOG(LogTemp, Warning, TEXT("HitTime: %f"), HitTime);

    // if (HitCharacter && HitCharacter->GetLagCompensation())
    // {
    //     UE_LOG(LogTemp, Warning, TEXT("FrameHistory Size BEFORE: %d"),
    //         HitCharacter->GetLagCompensation()->FrameHistory.Num());
	// 	UE_LOG(LogTemp, Warning, TEXT("HitCharacter Role: %d"), (int)HitCharacter->GetLocalRole());
	// 	UE_LOG(LogTemp, Warning, TEXT("LagComp Owner: %s"),
	// 	*GetNameSafe(HitCharacter->GetLagCompensation()->GetOwner()));
    // }
    // else
    // {
    //     UE_LOG(LogTemp, Error, TEXT("LagCompensation component missing on HitCharacter"));
    // }

    FFramePackage FrameToCheck = GetFrameToCheck(HitCharacter, HitTime);

    // UE_LOG(LogTemp, Warning, TEXT("FrameToCheck Character: %s"),
    //     FrameToCheck.Character ? *FrameToCheck.Character->GetName() : TEXT("NULL"));

    // UE_LOG(LogTemp, Warning, TEXT("FrameToCheck Time: %f"), FrameToCheck.Time);
    // UE_LOG(LogTemp, Warning, TEXT("FrameToCheck HitBoxes: %d"), FrameToCheck.HitBoxInfo.Num());

    // if (FrameToCheck.HitBoxInfo.Num() == 0)
    // {
    //     UE_LOG(LogTemp, Error, TEXT("FrameToCheck has NO HITBOX DATA"));
    // }

    FServerSideRewindResult Result =
        ConfirmHit(FrameToCheck, HitCharacter, TraceStart, HitLocation);

    // UE_LOG(LogTemp, Warning, TEXT("SSR RESULT"));
    // UE_LOG(LogTemp, Warning, TEXT("bHitConfirmed: %d"), Result.bHitConfirmed);
    // UE_LOG(LogTemp, Warning, TEXT("bHeadShot: %d"), Result.bHeadShot);

    // UE_LOG(LogTemp, Warning, TEXT("========== SERVER SIDE REWIND END =========="));

    return Result;
}

FServerSideRewindResult ULagCompensationComponent::ProjectileServerSideRewind(ABlasterCharacter * HitCharacter, const FVector_NetQuantize & TraceStart, const FVector_NetQuantize100 & InitVelocity, float HitTime)
{
	FFramePackage FrameToCheck = GetFrameToCheck(HitCharacter, HitTime);
	
	if (FrameToCheck.Character == nullptr || FrameToCheck.HitBoxInfo.Num() == 0)
    {
        return FServerSideRewindResult{ false, false };
    }

	return ProjectileConfirmHit(FrameToCheck, HitCharacter, TraceStart, InitVelocity, HitTime);
}

FShotgunServerSideRewindResult ULagCompensationComponent::ShotgunServerSideRewind(const TArray<ABlasterCharacter *> &HitCharacters, const FVector_NetQuantize &TraceStart, const TArray<FVector_NetQuantize> &HitLocations, float HitTime)
{
	TArray<FFramePackage> FramesToCheck;
	for(ABlasterCharacter* HitCharacter : HitCharacters)
	{
		FramesToCheck.Add(GetFrameToCheck(HitCharacter, HitTime));
	}

    return ShotgunConfirmHit(FramesToCheck, TraceStart, HitLocations);
}

FShotgunServerSideRewindResult ULagCompensationComponent::ShotgunConfirmHit(const TArray<FFramePackage> &FramePackages, const FVector_NetQuantize &TraceStart, const TArray<FVector_NetQuantize> &HitLocations)
{
	for(auto& Frame : FramePackages)
	{
		if(Frame.Character == nullptr)
		{
			return FShotgunServerSideRewindResult();
		}
	}

	FShotgunServerSideRewindResult ShotgunResult;
	TArray<FFramePackage> CurrentFrames;
	for(auto& FramePackage : FramePackages)
	{
		FFramePackage CurrentFrame;
		CurrentFrame.Character = FramePackage.Character;
		CacheBoxPositions(FramePackage.Character, CurrentFrame);
		MoveBoxes(FramePackage.Character, FramePackage);
		EnableCharacterMeshCollision(FramePackage.Character, ECollisionEnabled::NoCollision);
		CurrentFrames.Add(CurrentFrame);
	}

	for(auto& Frame : FramePackages)
	{
		// Enable collision for the head first
		UBoxComponent* HeadBox = Frame.Character->HitCollisionBoxes["head"];
		HeadBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		HeadBox->SetCollisionResponseToChannel(ECC_HitBox, ECollisionResponse::ECR_Block);
	}

	UWorld* World = GetWorld();

	//Check for headshots first
	for(auto& HitLocation : HitLocations)
	{	
		FHitResult ConfirmHitResult;
		const FVector TraceEnd = TraceStart + (HitLocation - TraceStart) * 1.25f;
		if(World)
		{
			World->LineTraceSingleByChannel(
				ConfirmHitResult,
				TraceStart,
				TraceEnd,
				ECC_HitBox
			);
			ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(ConfirmHitResult.GetActor());
			if(BlasterCharacter)
			{
				if(ShotgunResult.HeadShots.Contains(BlasterCharacter))
				{
					ShotgunResult.HeadShots[BlasterCharacter]++;
				}
				else
				{
					ShotgunResult.HeadShots.Emplace(BlasterCharacter, 1);
				}
			}
		}
	}

	//enable collision for all boxes, then disable for head box
	for(auto& Frame : FramePackages)
	{
		for(auto& HitBoxPair : Frame.Character->HitCollisionBoxes)
		{
			if(HitBoxPair.Value != nullptr)
			{
				HitBoxPair.Value->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				HitBoxPair.Value->SetCollisionResponseToChannel(ECC_HitBox, ECollisionResponse::ECR_Block);
			}
		}
		UBoxComponent* HeadBox = Frame.Character->HitCollisionBoxes["head"];
		HeadBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	// Check for body shots
	for(auto& HitLocation : HitLocations)
	{	
		FHitResult ConfirmHitResult;
		const FVector TraceEnd = TraceStart + (HitLocation - TraceStart) * 1.25f;
		if(World)
		{
			World->LineTraceSingleByChannel(
				ConfirmHitResult,
				TraceStart,
				TraceEnd,
				ECC_HitBox
			);
			ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(ConfirmHitResult.GetActor());
			if(BlasterCharacter)
			{
				if(ShotgunResult.BodyShots.Contains(BlasterCharacter))
				{
					ShotgunResult.BodyShots[BlasterCharacter]++;
				}
				else
				{
					ShotgunResult.BodyShots.Emplace(BlasterCharacter, 1);
				}
			}
		}
	}

	for(auto& Frame : CurrentFrames)
	{
		ResetHitBoxes(Frame.Character, Frame);
		EnableCharacterMeshCollision(Frame.Character, ECollisionEnabled::QueryAndPhysics);
	}

    return ShotgunResult;
}

FFramePackage ULagCompensationComponent::GetFrameToCheck(ABlasterCharacter *HitCharacter, float HitTime)
{
	bool bReturn = 
		HitCharacter == nullptr ||
		HitCharacter->GetLagCompensation() == nullptr ||
		HitCharacter->GetLagCompensation()->FrameHistory.GetHead() == nullptr || 
		HitCharacter->GetLagCompensation()->FrameHistory.GetTail() == nullptr;

	// UE_LOG(LogTemp, Warning, TEXT("---- FRAME CHECK ----"));

	// UE_LOG(LogTemp, Warning, TEXT("HitCharacter: %s"), *GetNameSafe(HitCharacter));

	// if(HitCharacter && HitCharacter->GetLagCompensation())
	// {
	// 	UE_LOG(LogTemp, Warning, TEXT("FrameHistory Size: %d"),
	// 	HitCharacter->GetLagCompensation()->FrameHistory.Num());
	// }
	if(bReturn) return FFramePackage();

	// Frame package that we will check to verify the hit 	
	FFramePackage FrameToCheck;
	bool bShouldInterpolate = true;
	// Hit Character's Frame History
	const TDoubleLinkedList<FFramePackage>& History = HitCharacter->GetLagCompensation()->FrameHistory;
	const float OldestHistoryTime = History.GetTail()->GetValue().Time;
	const float NewestHistoryTime = History.GetHead()->GetValue().Time;
	if(OldestHistoryTime > HitTime)
	{
		FrameToCheck = History.GetTail()->GetValue();
		FrameToCheck.Character = HitCharacter;
		return FrameToCheck;
	}
	if(OldestHistoryTime == HitTime)
	{
		FrameToCheck = History.GetTail()->GetValue();
		bShouldInterpolate = false;
	}
	if(NewestHistoryTime <= HitTime)
	{
		FrameToCheck = History.GetHead()->GetValue();
		bShouldInterpolate = false;
	}

	TDoubleLinkedList<FFramePackage>::TDoubleLinkedListNode* Younger = History.GetHead();
	TDoubleLinkedList<FFramePackage>::TDoubleLinkedListNode* Older = Younger;
	while(Older->GetValue().Time > HitTime) // Is older still younger than the hit time?
	{	
		if(Older->GetNextNode() == nullptr) // We've reached the end of the history, break out of the loop
		{
			break;
		}
		Older = Older->GetNextNode();
		if(Older->GetValue().Time > HitTime) 
		{
			Younger = Older;
		}
	}
	if(Older->GetValue().Time == HitTime) // Highly unlikely, but we found our frame to check
	{
		FrameToCheck = Older->GetValue();
		bShouldInterpolate = false;
	}
	if(bShouldInterpolate)
	{
		// Interpolate between Older and Younger 
		FrameToCheck = InterpBetweenFrames(Older->GetValue(), Younger->GetValue(), HitTime);
	}
	FrameToCheck.Character = HitCharacter;
	// UE_LOG(LogTemp, Warning, TEXT("OldestHistoryTime: %f"), OldestHistoryTime);
	// UE_LOG(LogTemp, Warning, TEXT("NewestHistoryTime: %f"), NewestHistoryTime);
	// UE_LOG(LogTemp, Warning, TEXT("HitTime: %f"), HitTime);
    return FrameToCheck;
}

void ULagCompensationComponent::ServerScoreRequest_Implementation(
    ABlasterCharacter* HitCharacter,
    const FVector_NetQuantize& TraceStart,
    const FVector_NetQuantize& HitLocation,
    float HitTime)
{
    
	if (!HitCharacter)
	{
		//UE_LOG(LogTemp, Warning, TEXT("HitCharacter NULL on server"));
		return;
	}

    FServerSideRewindResult Confirm = ServerSideRewind(
        HitCharacter,
        TraceStart,
        HitLocation,
        HitTime
    );
	// UE_LOG(LogTemp, Warning, TEXT("---- SERVER SCORE REQUEST ----"));

	// UE_LOG(LogTemp, Warning, TEXT("HitCharacter: %s"), *GetNameSafe(HitCharacter));
	// UE_LOG(LogTemp, Warning, TEXT("TraceStart: %s"), *TraceStart.ToString());
	// UE_LOG(LogTemp, Warning, TEXT("HitLocation: %s"), *HitLocation.ToString());
	// UE_LOG(LogTemp, Warning, TEXT("HitTime: %f"), HitTime);
	// UE_LOG(LogTemp, Warning, TEXT("DamageCauser: %s"), *GetNameSafe(DamageCauser));

	// UE_LOG(LogTemp, Warning, TEXT("---- DAMAGE CHECK ----"));

	// UE_LOG(LogTemp, Warning, TEXT("Character: %s"),
	// Character ? *Character->GetName() : TEXT("NULL"));

	// UE_LOG(LogTemp, Warning, TEXT("HitCharacter: %s"),
	// HitCharacter ? *HitCharacter->GetName() : TEXT("NULL"));

	// UE_LOG(LogTemp, Warning, TEXT("DamageCauser: %s"),
	// DamageCauser ? *DamageCauser->GetName() : TEXT("NULL"));

	// UE_LOG(LogTemp, Warning, TEXT("bHitConfirmed: %d"),
	// Confirm.bHitConfirmed);

    if (Character && HitCharacter &&  Character->GetEquippedWeapon() && Confirm.bHitConfirmed)
    {
		const float Damage = Confirm.bHeadShot ? Character->GetEquippedWeapon()->GetHeadShotDamage() :  Character->GetEquippedWeapon()->GetDamage();

        UGameplayStatics::ApplyDamage(
            HitCharacter,
            Damage,
            Character->Controller,
            Character->GetEquippedWeapon(),
            UDamageType::StaticClass()
        );
    }
   
}

void ULagCompensationComponent::ProjectileServerScoreRequest_Implementation(ABlasterCharacter * HitCharacter, const FVector_NetQuantize & TraceStart, const FVector_NetQuantize100 & InitVelocity, float HitTime)
{
	FServerSideRewindResult Confirm = ProjectileServerSideRewind(HitCharacter, TraceStart, InitVelocity, HitTime);

	if(Character && HitCharacter && Confirm.bHitConfirmed && Character->GetEquippedWeapon())
	{
		const float Damage = Confirm.bHeadShot ? Character->GetEquippedWeapon()->GetHeadShotDamage() :  Character->GetEquippedWeapon()->GetDamage();

		UGameplayStatics::ApplyDamage(
			HitCharacter,
			Damage,
			Character ->Controller,
			Character->GetEquippedWeapon(),
			UDamageType::StaticClass()
		);
	}
}

void ULagCompensationComponent::ShotgunServerScoreRequest_Implementation(
	const TArray<ABlasterCharacter*>& HitCharacters,
	const FVector_NetQuantize& TraceStart,
	const TArray<FVector_NetQuantize>& HitLocations,
	float HitTime)
{
	FShotgunServerSideRewindResult Confirm = ShotgunServerSideRewind(HitCharacters, TraceStart, HitLocations, HitTime);

	AWeapon* DamageWeapon = Character ? Character->GetEquippedWeapon() : nullptr;
	if (!DamageWeapon) return;

	for (auto& HitCharacter : HitCharacters)
	{
		if (!HitCharacter) continue;

		float TotalDamage = 0.f;

		if (Confirm.HeadShots.Contains(HitCharacter))
		{
			TotalDamage += Confirm.HeadShots[HitCharacter] * DamageWeapon->GetHeadShotDamage();
		}

		if (Confirm.BodyShots.Contains(HitCharacter))
		{
			TotalDamage += Confirm.BodyShots[HitCharacter] * DamageWeapon->GetDamage();
		}

		if (TotalDamage > 0.f)
		{
			UGameplayStatics::ApplyDamage(
				HitCharacter,
				TotalDamage,
				Character->Controller,
				DamageWeapon,
				UDamageType::StaticClass()
			);
		}
	}
}

void ULagCompensationComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	SaveFramePackage();
}

void ULagCompensationComponent::SaveFramePackage()
{
	Character = Character == nullptr ? Cast<ABlasterCharacter>(GetOwner()) : Character;
	if(Character == nullptr || !Character -> HasAuthority()) return;

	if(FrameHistory.Num() <= 1)
	{
		FFramePackage ThisFrame;
		SaveFramePackage(ThisFrame);
		FrameHistory.AddHead(ThisFrame);
	}
	else
	{
		float HistoryLength = FrameHistory.GetHead()->GetValue().Time - FrameHistory.GetTail()->GetValue().Time;
		while(HistoryLength > MaxRecordTime)
		{
			FrameHistory.RemoveNode(FrameHistory.GetTail());
			HistoryLength = FrameHistory.GetHead()->GetValue().Time - FrameHistory.GetTail()->GetValue().Time;
		}
		FFramePackage ThisFrame;
		SaveFramePackage(ThisFrame);
		FrameHistory.AddHead(ThisFrame);

		//ShowFramePackage(ThisFrame, FColor::Red);
	}
	static TSet<ABlasterCharacter*> LoggedCharacters;
	if (!LoggedCharacters.Contains(Character))
	{
		LoggedCharacters.Add(Character);

		// UE_LOG(LogTemp, Warning, TEXT("Saving Frame | Character: %s | HistorySize: %d"),
		// 	Character ? *Character->GetName() : TEXT("NULL"),
		// 	FrameHistory.Num());
	}
}

void ULagCompensationComponent::SaveFramePackage(FFramePackage &Package)
{
	Character = Character == nullptr ? Cast<ABlasterCharacter>(GetOwner()) : Character;
	if(Character)
	{
		Package.Time = GetWorld()->GetTimeSeconds();
		Package.Character = Character;
		for(auto& BoxPair : Character->HitCollisionBoxes)
		{
			FBoxInformation BoxInfo;
			BoxInfo.Location = BoxPair.Value->GetComponentLocation();
			BoxInfo.Rotation = BoxPair.Value->GetComponentRotation();
			BoxInfo.BoxExtent = BoxPair.Value->GetScaledBoxExtent();
			Package.HitBoxInfo.Add(BoxPair.Key, BoxInfo);
		}
	}
}