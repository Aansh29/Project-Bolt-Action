// Fill out your copyright notice in the Description page of Project Settings.


#include "Weapon.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "MultiplayerProject/BlasterCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Animation/AnimationAsset.h"
#include "Components/SkeletalMeshComponent.h"
#include "Casing.h"
#include "Components/TextBlock.h"
#include "Engine/SkeletalMeshSocket.h"
#include "MultiplayerProject/PlayerController/BlasterPlayerController.h"
#include "MultiplayerProject/BlasterComponent/CombatComponent.h"
#include "Kismet/KismetMathLibrary.h"

// Sets default values
AWeapon::AWeapon()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
    SetReplicateMovement(true);
    
	WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
	WeaponMesh->SetupAttachment(RootComponent);
	SetRootComponent(WeaponMesh);
	

	WeaponMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
	WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
	WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_BLUE);
    WeaponMesh->MarkRenderStateDirty();
    EnableCustomDepth(true);

	AreaSphere = CreateDefaultSubobject<USphereComponent>(TEXT("AreaSphere"));
	AreaSphere->SetupAttachment(RootComponent);
	AreaSphere->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PickupWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("PickupWidget"));
	PickupWidget->SetupAttachment(RootComponent);
}


void AWeapon::EnableCustomDepth(bool bEnable)
{
    if(WeaponMesh)
    {
        WeaponMesh->SetRenderCustomDepth(bEnable);
    }
}

void AWeapon::BeginPlay()
{
	Super::BeginPlay();

		AreaSphere->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		AreaSphere->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
		AreaSphere->OnComponentBeginOverlap.AddDynamic(this, &AWeapon::OnSphereOverlap);
		AreaSphere->OnComponentEndOverlap.AddDynamic(this, &AWeapon::OnSphereEndOverlap);
	
	if(PickupWidget)
	{
		PickupWidget->SetVisibility(false);
	}
}

void AWeapon::OnSphereOverlap(UPrimitiveComponent *OverlappedComponent, AActor *OtherActor, UPrimitiveComponent *OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult &SweepResult)
{
	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(OtherActor);
	if(BlasterCharacter)
	{
        if(WeaponType == EWeaponType::EWT_Flag && BlasterCharacter->GetTeam() == Team)
        {
            return;
        }
        if(BlasterCharacter->IsHoldingTheFlag()) return;
		BlasterCharacter->SetOverlappingWeapon(this);

        if(WeaponMesh && BlasterCharacter->IsLocallyControlled())
        {
            WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_RED);
            WeaponMesh->MarkRenderStateDirty();
        }
	}
}

void AWeapon::OnSphereEndOverlap(UPrimitiveComponent *OverlappedComponent, AActor *OtherActor, UPrimitiveComponent *OtherComp, int32 OtherBodyIndex)
{
	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(OtherActor);
	if(BlasterCharacter)
	{
        if(WeaponType == EWeaponType::EWT_Flag && BlasterCharacter->GetTeam() == Team)
        {
            return;
        }
        if(BlasterCharacter->IsHoldingTheFlag()) return;
		BlasterCharacter->SetOverlappingWeapon(nullptr);
        if(WeaponMesh)
        {
            WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_BLUE);
            WeaponMesh->MarkRenderStateDirty();
        }
	}
}

FString AWeapon::GetWeaponTypeString() const
{
    switch(WeaponType)
    {
        case EWeaponType::EWT_AssaultRifle:
            return "Assault Rifle";

        case EWeaponType::EWT_Pistol:
            return "Pistol";

        case EWeaponType::EWT_Shotgun:
            return "Shotgun";

        case EWeaponType::EWT_SubmachineGun:
            return "SMG";

        case EWeaponType::EWT_SniperRifle:
            return "Sniper";

        case EWeaponType::EWT_RocketLauncher:
            return "Rocket Launcher";
        case EWeaponType::EWT_GrenadeLauncher:
            return "Grenade Launcher";
        case EWeaponType::EWT_Flag:
            return "Flag";
        default:
            return "Weapon";
    }
}

void AWeapon::SetHUDAmmo()
{
    BlasterOwnerCharacter = BlasterOwnerCharacter == nullptr ? Cast<ABlasterCharacter>(GetOwner()) : BlasterOwnerCharacter;
    if(BlasterOwnerCharacter)    {
        BlasterOwnerController = BlasterOwnerController == nullptr ? Cast<ABlasterPlayerController>(BlasterOwnerCharacter->Controller) : BlasterOwnerController;
        if(BlasterOwnerController)
        {
            BlasterOwnerController->SetHUDWeaponAmmo(Ammo);
        }
    }
}

void AWeapon::SpendRound()
{
    Ammo = FMath::Clamp(Ammo - 1, 0, MagazineCapacity);
    SetHUDAmmo();
    if(HasAuthority())
    {
        ClientUpdateAmmo(Ammo);
    }
    else
    {
        ++Sequence;
    }
}

void AWeapon::ClientUpdateAmmo_Implementation(int32 ServerAmmo)
{
    if(HasAuthority()) return;
    Ammo = ServerAmmo;
    --Sequence;
    Ammo -= Sequence;
    SetHUDAmmo();
}

void AWeapon::AddAmmo(int32 AmmoToAdd)
{
    Ammo = FMath::Clamp(Ammo + AmmoToAdd, 0, MagazineCapacity);
    SetHUDAmmo();
    ClientAddAmmo(AmmoToAdd);
}

void AWeapon::ClientAddAmmo_Implementation(int32 AmmoToAdd)
{
    if(HasAuthority()) return;
    Ammo = FMath::Clamp(Ammo + AmmoToAdd, 0, MagazineCapacity);
    BlasterOwnerCharacter = BlasterOwnerCharacter == nullptr ? Cast<ABlasterCharacter>(GetOwner()) : BlasterOwnerCharacter;
    if(BlasterOwnerCharacter && BlasterOwnerCharacter->GetCombat() && IsFull())
    {
        BlasterOwnerCharacter->GetCombat()->JumpToShotgunEnd();
    }
    SetHUDAmmo();
}

void AWeapon::OnRep_Owner()
{
    Super::OnRep_Owner();
    if(Owner == nullptr)
    {
        BlasterOwnerCharacter = nullptr;
        BlasterOwnerController = nullptr;
    }
    else
    {
        BlasterOwnerCharacter = BlasterOwnerCharacter == nullptr ? Cast<ABlasterCharacter>(Owner) : BlasterOwnerCharacter;
        if(BlasterOwnerCharacter && BlasterOwnerCharacter->GetEquippedWeapon() && BlasterOwnerCharacter->GetEquippedWeapon() == this)
        {
            SetHUDAmmo();
        }
        
    }
}

void AWeapon::SetWeaponState(EWeaponState State)
{
	WeaponState = State;
	OnWeaponStateSet();
}

void AWeapon::OnPingTooHigh(bool bPingTooHigh)
{
    bUseServerSideRewind = !bPingTooHigh;
}

void AWeapon::OnRep_WeaponState()
{
	OnWeaponStateSet();
}

void AWeapon::OnWeaponStateSet()
{
    switch (WeaponState)
	{
	case EWeaponState::EWS_Equipped:
		OnEquipped();
		break;
    case EWeaponState::EWS_EquippedSecondary:
        OnEquippedSecondary();
        break;
    case EWeaponState::EWS_Dropped:
        OnDropped();
        break;
	}
}

void AWeapon::OnEquipped()
{
    ShowPickupWidget(false);
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WeaponMesh->SetSimulatePhysics(false);
    WeaponMesh->SetEnableGravity(false);
    WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if(WeaponType == EWeaponType::EWT_SubmachineGun)
    {
        WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        WeaponMesh->SetEnableGravity(true);
        WeaponMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
    }
    EnableCustomDepth(false);

    BlasterOwnerCharacter = BlasterOwnerCharacter == nullptr ? Cast<ABlasterCharacter>(GetOwner()) : BlasterOwnerCharacter;
    if(BlasterOwnerCharacter && bUseServerSideRewind)    
    {
        BlasterOwnerController = BlasterOwnerController == nullptr ? Cast<ABlasterPlayerController>(BlasterOwnerCharacter->Controller) : BlasterOwnerController;
        if(BlasterOwnerController && HasAuthority() && !BlasterOwnerController->HighPingDelegate.IsBound())
        {
           BlasterOwnerController->HighPingDelegate.AddDynamic(this, &AWeapon::OnPingTooHigh);
        }
    }

}

void AWeapon::OnDropped()
{
    if(HasAuthority())
    {
        AreaSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    }
    WeaponMesh->SetSimulatePhysics(true);
    WeaponMesh->SetEnableGravity(true);
    WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    WeaponMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
    WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Ignore);
    WeaponMesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
    WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_BLUE);
    WeaponMesh->MarkRenderStateDirty();
    EnableCustomDepth(true);

    BlasterOwnerCharacter = BlasterOwnerCharacter == nullptr ? Cast<ABlasterCharacter>(GetOwner()) : BlasterOwnerCharacter;
    if(BlasterOwnerCharacter && bUseServerSideRewind)    
    {
        BlasterOwnerController = BlasterOwnerController == nullptr ? Cast<ABlasterPlayerController>(BlasterOwnerCharacter->Controller) : BlasterOwnerController;
        if(BlasterOwnerController && HasAuthority() && BlasterOwnerController->HighPingDelegate.IsBound())
        {
           BlasterOwnerController->HighPingDelegate.RemoveDynamic(this, &AWeapon::OnPingTooHigh);
        }
    }
}

void AWeapon::OnEquippedSecondary()
{
    ShowPickupWidget(false);
	AreaSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WeaponMesh->SetSimulatePhysics(false);
    WeaponMesh->SetEnableGravity(false);
    WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if(WeaponType == EWeaponType::EWT_SubmachineGun)
    {
        WeaponMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        WeaponMesh->SetEnableGravity(true);
        WeaponMesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
    }
    EnableCustomDepth(true);
    if(WeaponMesh)
	{
		WeaponMesh->SetCustomDepthStencilValue(CUSTOM_DEPTH_TAN);
		WeaponMesh->MarkRenderStateDirty();
	}

    BlasterOwnerCharacter = BlasterOwnerCharacter == nullptr ? Cast<ABlasterCharacter>(GetOwner()) : BlasterOwnerCharacter;
    if(BlasterOwnerCharacter && bUseServerSideRewind)    
    {
        BlasterOwnerController = BlasterOwnerController == nullptr ? Cast<ABlasterPlayerController>(BlasterOwnerCharacter->Controller) : BlasterOwnerController;
        if(BlasterOwnerController && HasAuthority() && BlasterOwnerController->HighPingDelegate.IsBound())
        {
           BlasterOwnerController->HighPingDelegate.RemoveDynamic(this, &AWeapon::OnPingTooHigh);
        }
    }
}

bool AWeapon::IsEmpty()
{
    return Ammo <= 0;
}

bool AWeapon::IsFull()
{
	return Ammo == MagazineCapacity;
}

void AWeapon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AWeapon, WeaponState);
    DOREPLIFETIME_CONDITION(AWeapon, bUseServerSideRewind, COND_OwnerOnly);
}

void AWeapon::ShowPickupWidget(bool bShowWidget)
{
	if (!PickupWidget) return;

	PickupWidget->SetVisibility(bShowWidget);

	if (!bShowWidget) return;

	UUserWidget* Widget = PickupWidget->GetUserWidgetObject();
	if (!Widget) return;

	UTextBlock* WeaponText =
	Cast<UTextBlock>(Widget->GetWidgetFromName(TEXT("WeaponNameText")));

	if (!WeaponText) return;

	WeaponText->SetText(FText::FromString(GetWeaponTypeString()));
}

void AWeapon::Fire(const FVector& HitTarget)
{
    if (!WeaponMesh) return;

    // -------------------------
    // 1. Muzzle socket
    // -------------------------
    const USkeletalMeshSocket* MuzzleSocket =
        WeaponMesh->GetSocketByName(FName("MuzzleFlash"));

    if (!MuzzleSocket) return;

    FTransform MuzzleTransform =
        MuzzleSocket->GetSocketTransform(WeaponMesh);

    FVector MuzzleLocation = MuzzleTransform.GetLocation();

    // -------------------------
    // 2. FORCE direction to crosshair
    // -------------------------
    FVector ShotDirection = (HitTarget - MuzzleLocation).GetSafeNormal();
    FVector TraceEnd = MuzzleLocation + ShotDirection * 80000.f;

    // -------------------------
    // 3. Hitscan trace (THIS is the shot)
    // -------------------------
    FHitResult FireHit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(GetOwner());
    Params.AddIgnoredActor(this);

    GetWorld()->LineTraceSingleByChannel(
        FireHit,
        MuzzleLocation,
        TraceEnd,
        ECC_Visibility,
        Params
    );

    // // Debug (remove later)
    // DrawDebugLine(
    //     GetWorld(),
    //     MuzzleLocation,
    //     TraceEnd,
    //     FColor::Red,
    //     false,
    //     1.f
    // );

    // -------------------------
    // 4. Play fire animation
    // -------------------------
    if (FireAnimation)
    {
        WeaponMesh->PlayAnimation(FireAnimation, false);
    }

    // -------------------------
    // 5. Spawn casing
    // -------------------------
    if (CasingClass)
    {
        const USkeletalMeshSocket* AmmoEjectSocket =
            WeaponMesh->GetSocketByName(FName("AmmoEject"));

        if (AmmoEjectSocket)
        {
            GetWorld()->SpawnActor<ACasing>(
                CasingClass,
                AmmoEjectSocket->GetSocketTransform(WeaponMesh)
            );
        }
    }
    SpendRound();
  
}

void AWeapon::Dropped()
{
    SetWeaponState(EWeaponState::EWS_Dropped);
    FDetachmentTransformRules DetachRules(EDetachmentRule::KeepWorld, true);
    WeaponMesh->DetachFromComponent(DetachRules);
    SetOwner(nullptr);
    BlasterOwnerCharacter = nullptr;
    BlasterOwnerController = nullptr;
}

FVector AWeapon::TraceEndWithScatter(const FVector &HitTarget)
{
    const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
    if(MuzzleFlashSocket == nullptr) return FVector();

    const FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
    const FVector Start = SocketTransform.GetLocation();
    

    const FVector ToTargetNormalized = (HitTarget - Start).GetSafeNormal();
    const FVector SphereCenter = Start + ToTargetNormalized * DistanceToScatterSphere;
    const FVector RandVec = UKismetMathLibrary::RandomUnitVector() * FMath::FRandRange(0.f, SphereRadius);
    const FVector EndLoc = SphereCenter + RandVec;

    const FVector ToEndLoc = EndLoc - Start;
    // ToEndLoc = ToEndLoc.GetSafeNormal() * TraceLength;

    return FVector(Start + ToEndLoc * TRACE_LENGTH / ToEndLoc.Size());
}
