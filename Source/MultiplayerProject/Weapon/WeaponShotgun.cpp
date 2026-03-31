// Fill out your copyright notice in the Description page of Project Settings.


#include "WeaponShotgun.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundCue.h"
#include "Kismet/KismetMathLibrary.h"
#include "MultiplayerProject/BlasterCharacter.h"
#include "MultiplayerProject/PlayerController/BlasterPlayerController.h"
#include "MultiplayerProject/BlasterComponent/LagCompensationComponent.h"

void AWeaponShotgun::FireShotgun(const TArray<FVector_NetQuantize> &HitTargets)
{
    AWeapon::Fire(FVector());
    
    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    if(OwnerPawn == nullptr) return;
    AController* InstigatorController = OwnerPawn->GetController();

    const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
    if(MuzzleFlashSocket )
    {
        const FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
        const FVector Start = SocketTransform.GetLocation();

        // Map to keep track of how many times character was hit by the pellets
        TMap<ABlasterCharacter*, uint32> HitMap;
        TMap<ABlasterCharacter*, uint32> HeadShotHitMap;

        for(FVector_NetQuantize HitTarget : HitTargets)
        {
            FHitResult FireHit;
            WeaponTraceHit(Start, HitTarget, FireHit);

            ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(FireHit.GetActor());
            if(BlasterCharacter)
            {   
                const bool bHeadShot = FireHit.BoneName.ToString() == FString("head");

                if(bHeadShot)
                {
                    if(HeadShotHitMap.Contains(BlasterCharacter)) HeadShotHitMap[BlasterCharacter]++;
                    else HeadShotHitMap.Emplace(BlasterCharacter, 1);
                }
                else
                {
                    if(HitMap.Contains(BlasterCharacter)) HitMap[BlasterCharacter]++;
                    else HitMap.Emplace(BlasterCharacter, 1);
                }

                if(ImpactParticles)
                {
                    UGameplayStatics::SpawnEmitterAtLocation(
                        GetWorld(),
                        ImpactParticles,
                        FireHit.ImpactPoint,
                        FireHit.ImpactNormal.Rotation()
                    );
                }

                if (HitSound)
                {
                    UGameplayStatics::PlaySoundAtLocation(
                        this,
                        HitSound,
                        FireHit.ImpactPoint,
                        .5F,
                        FMath::FRandRange(-0.5f, 0.5f)
                    );
                }
            }
        }
        
        TArray<ABlasterCharacter*> HitCharacters;

        TMap<ABlasterCharacter*, float> DamageMap;
        // Calculate body shot damage - Store in damage map
        for (auto HitPair : HitMap)
        {
            if(HitPair.Key)
            {   
                DamageMap.Emplace(HitPair.Key, HitPair.Value * Damage);

                HitCharacters.AddUnique(HitPair.Key);      
            }
        }

        // Calculate head shot damage - Store in damage map
        for (auto HeadShotHitPair : HeadShotHitMap)
        {
            if(HeadShotHitPair.Key)
            {   
                if(DamageMap.Contains(HeadShotHitPair.Key))
                    DamageMap[HeadShotHitPair.Key] += HeadShotHitPair.Value * HeadShotDamage;
                else
                    DamageMap.Emplace(HeadShotHitPair.Key, HeadShotHitPair.Value * HeadShotDamage);

                HitCharacters.AddUnique(HeadShotHitPair.Key);      
            }
        }

        // loop through damage map and apply damage to characters
        for(auto DamagePair : DamageMap)
        {
            if(DamagePair.Key && InstigatorController)
            {
                if(HasAuthority() && OwnerPawn->IsLocallyControlled())
                {
                        UGameplayStatics::ApplyDamage(
                        DamagePair.Key, // The character that was hit
                        DamagePair.Value, // Total damage from all pellets that hit the character
                        InstigatorController,
                        this,
                        UDamageType::StaticClass()
                    );      
                }
            }
        }

        if(!HasAuthority() && bUseServerSideRewind)
        {
            BlasterOwnerCharacter = BlasterOwnerCharacter == nullptr ? Cast<ABlasterCharacter>(OwnerPawn) : BlasterOwnerCharacter;
            BlasterOwnerController = BlasterOwnerController == nullptr ? Cast<ABlasterPlayerController>(InstigatorController) : BlasterOwnerController;
            if(BlasterOwnerCharacter && BlasterOwnerController && BlasterOwnerCharacter->GetLagCompensation())
            {
                BlasterOwnerCharacter->GetLagCompensation()->ShotgunServerScoreRequest(
                    HitCharacters,
                    Start,
                    HitTargets,
                    BlasterOwnerController->GetServerTime() - BlasterOwnerController->SingleTripTime
                );
            }   
        }
    }
}

void AWeaponShotgun::ShotgunTraceEndWithScatter(const FVector &HitTarget, TArray<FVector_NetQuantize> &HitTargets)
{
    const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
    if(MuzzleFlashSocket == nullptr) return;

    const FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
    const FVector Start = SocketTransform.GetLocation();
    

    const FVector ToTargetNormalized = (HitTarget - Start).GetSafeNormal();
    const FVector SphereCenter = Start + ToTargetNormalized * DistanceToScatterSphere;

    

    for (uint32 i = 0; i < NumberOfPellets; i++)
    {
        const FVector RandVec = UKismetMathLibrary::RandomUnitVector() * FMath::FRandRange(0.f, SphereRadius);
        const FVector EndLoc = SphereCenter + RandVec;
        FVector ToEndLoc = EndLoc - Start;
        ToEndLoc = Start + ToEndLoc * TRACE_LENGTH / ToEndLoc.Size();

        HitTargets.Add(ToEndLoc);
    }
} 
