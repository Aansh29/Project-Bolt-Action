// Fill out your copyright notice in the Description page of Project Settings.


#include "HitscanWeapon.h"
#include "Engine/SkeletalMeshSocket.h"
#include "MultiplayerProject/BlasterCharacter.h"
#include "MultiplayerProject/PlayerController/BlasterPlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundCue.h"
#include "WeaponTypes.h"
#include "Weapon.h"
#include "MultiplayerProject/BlasterComponent/LagCompensationComponent.h"
#include "DrawDebugHelpers.h"
#include "MultiplayerProject/MultiplayerProject.h"

void AHitscanWeapon::Fire(const FVector &HitTarget)
{
    Super::Fire(HitTarget);

    
    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    if(OwnerPawn == nullptr) return;
    AController* InstigatorController = OwnerPawn->GetController();
   
    const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
    if(MuzzleFlashSocket )
    {
        FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
        FVector Start = SocketTransform.GetLocation();
        
        if(GetWeaponType() == EWeaponType::EWT_Pistol || GetWeaponType() == EWeaponType::EWT_SubmachineGun)
        {
            
        }

        FHitResult FireHit;
        WeaponTraceHit(Start, HitTarget, FireHit);

        ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(FireHit.GetActor());
        if(MuzzeleFlash)
        {
            UGameplayStatics::SpawnEmitterAtLocation(
                GetWorld(),
                MuzzeleFlash,
                SocketTransform
            );
        }
        if (FireSound)
        {
            UGameplayStatics::PlaySoundAtLocation(
                this,
                FireSound,
                GetActorLocation()
            );
        }   
        
        if(BlasterCharacter && InstigatorController && OwnerPawn->IsLocallyControlled())
        {   
            bool bCauseAuthDamage = OwnerPawn->IsLocallyControlled() || !bUseServerSideRewind;

            if(HasAuthority())
            {   
                // UE_LOG(LogTemp, Warning, TEXT("Damage path: Authority=%d SSR=%d"),
                // HasAuthority(),
                // bUseServerSideRewind);
                const float DamageToCause = FireHit.BoneName.ToString() == FString("head") ? HeadShotDamage : Damage;
                
                UGameplayStatics::ApplyDamage(
                    BlasterCharacter,
                    DamageToCause,
                    InstigatorController,
                    this,
                    UDamageType::StaticClass()
                );
            }
            if (!HasAuthority() && bUseServerSideRewind)
            {
                // UE_LOG(LogTemp, Warning, TEXT("Damage path: Authority=%d SSR=%d"),
                // HasAuthority(),
                // bUseServerSideRewind);
                // UE_LOG(LogTemp, Warning, TEXT("---- SSR REQUEST ----"));

                // UE_LOG(LogTemp, Warning, TEXT("BlasterOwnerCharacter: %s"),
                // *GetNameSafe(BlasterOwnerCharacter));

                // UE_LOG(LogTemp, Warning, TEXT("BlasterOwnerController: %s"),
                // *GetNameSafe(BlasterOwnerController));

                // UE_LOG(LogTemp, Warning, TEXT("LagCompensation: %s"),
                // BlasterOwnerCharacter && BlasterOwnerCharacter->GetLagCompensation() ? TEXT("VALID") : TEXT("NULL"));

                // UE_LOG(LogTemp, Warning, TEXT("HitCharacter: %s"),
                // *GetNameSafe(BlasterCharacter));

                // UE_LOG(LogTemp, Warning, TEXT("TraceStart: %s"), *Start.ToString());
                // UE_LOG(LogTemp, Warning, TEXT("ImpactPoint: %s"), *FireHit.ImpactPoint.ToString());

                // if (BlasterOwnerController)
                // {
                //     // UE_LOG(LogTemp, Warning, TEXT("ServerTime: %f"), BlasterOwnerController->GetServerTime());
                //     // UE_LOG(LogTemp, Warning, TEXT("SingleTripTime: %f"), BlasterOwnerController->SingleTripTime);

                //     // UE_LOG(LogTemp, Warning, TEXT("HitTime: %f"),
                //     BlasterOwnerController->GetServerTime() - BlasterOwnerController->SingleTripTime);
                // }
                BlasterOwnerCharacter = BlasterOwnerCharacter == nullptr ? Cast<ABlasterCharacter>(OwnerPawn) : BlasterOwnerCharacter;
                BlasterOwnerController = BlasterOwnerController == nullptr ? Cast<ABlasterPlayerController>(InstigatorController) : BlasterOwnerController;

                if(BlasterOwnerCharacter && BlasterOwnerController && BlasterOwnerCharacter->GetLagCompensation())
                {
                    BlasterOwnerCharacter->GetLagCompensation()->ServerScoreRequest(
                        BlasterCharacter,
                        Start,
                        FireHit.ImpactPoint,
                        BlasterOwnerController->GetServerTime() - BlasterOwnerController->SingleTripTime
                    );
                }    
            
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
                    FireHit.ImpactPoint
                );
            }

        }     
    }
    
}

void AHitscanWeapon::WeaponTraceHit(const FVector& TraceStart, const FVector& HitTarget, FHitResult& OutHit)
{
    UWorld* World = GetWorld();
    if(World)
    {
        FVector End = TraceStart + (HitTarget - TraceStart) * 1.25f;
        
        FCollisionQueryParams QueryParams;
        QueryParams.AddIgnoredActor(this);        // Ignore weapon
        QueryParams.AddIgnoredActor(GetOwner());  // Ignore owner character
        QueryParams.bReturnPhysicalMaterial = true;

        // DrawDebugLine(
		// 	World,
		// 	TraceStart,
		// 	End,
		// 	FColor::Green,
		// 	false,
		// 	15.f,
		// 	0,
		// 	1.f
		// );

        World->LineTraceSingleByChannel(
            OutHit,
            TraceStart,
            End,
            ECollisionChannel::ECC_Visibility,
            QueryParams
        );
        BeamEnd = End;
        if(OutHit.bBlockingHit)
        {
            // UE_LOG(LogTemp, Warning, TEXT("Hit Actor: %s"),
            // *GetNameSafe(OutHit.GetActor()));
            BeamEnd = OutHit.ImpactPoint;
        }
        else
        {
            OutHit.ImpactPoint = End;
        }
        
        // DrawDebugSphere(
        //     World,
        //     BeamEnd,
        //     10.f,
        //     12,
        //     FColor::Red,
        //     true
        // );

            if(BeamParticles)
            {
                UParticleSystemComponent* Beam = UGameplayStatics::SpawnEmitterAtLocation(
                    World,
                    BeamParticles,
                    TraceStart,
                    FRotator::ZeroRotator,
                    true
                );
                    
                if(Beam)
                    {   
                        Beam->SetVectorParameter(FName("Target"), BeamEnd);
                    }
             }
        
    }
}
