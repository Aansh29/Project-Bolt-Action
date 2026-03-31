// Fill out your copyright notice in the Description page of Project Settings.


#include "ProjectileBullet.h"
#include "Kismet/GameplayStatics.h"
#include "MultiplayerProject/BlasterCharacter.h"
#include "MultiplayerProject/PlayerController/BlasterPlayerController.h"
#include "MultiplayerProject/BlasterComponent/LagCompensationComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"

AProjectileBullet::AProjectileBullet()
{
    ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovementComponent"));
    ProjectileMovementComponent->bRotationFollowsVelocity = true;
    ProjectileMovementComponent->SetIsReplicated(true);
    ProjectileMovementComponent->InitialSpeed = InitialSpeed;
    ProjectileMovementComponent->MaxSpeed = InitialSpeed;
}

#if WITH_EDITOR
void AProjectileBullet::PostEditChangeProperty(FPropertyChangedEvent &Event)
{
    Super::PostEditChangeProperty(Event);

    FName PropertyName = Event.Property != nullptr ? Event.Property->GetFName() : NAME_None;

    if (PropertyName == GET_MEMBER_NAME_CHECKED(AProjectileBullet, InitialSpeed))
    {
       if(ProjectileMovementComponent)
       {
           ProjectileMovementComponent->InitialSpeed = InitialSpeed;
           ProjectileMovementComponent->MaxSpeed = InitialSpeed;
       }
    }
}
#endif

void AProjectileBullet::OnHit(UPrimitiveComponent *HitComponent, AActor *OtherActor, UPrimitiveComponent *OtherComp, FVector NormalImpulse, const FHitResult &Hit)
{   
    ABlasterCharacter* OwnerCharacter = Cast<ABlasterCharacter>(GetOwner());
    if (OwnerCharacter)
    {
       ABlasterPlayerController* OwnerController = Cast<ABlasterPlayerController>(OwnerCharacter->Controller);
       if(OwnerController)
       {    
            if(OwnerCharacter->HasAuthority() && !bUseServerSideRewind)
            {
                const float DamageToCause = Hit.BoneName.ToString() == FString("head") ? HeadShotDamage : Damage;

                UGameplayStatics::ApplyDamage(OtherActor, DamageToCause, OwnerController, this, UDamageType::StaticClass());
                Super::OnHit(HitComponent, OtherActor, OtherComp, NormalImpulse, Hit);
                return;
            }
            ABlasterCharacter* HitCharacter = Cast<ABlasterCharacter>(OtherActor);
            if(OwnerCharacter->IsLocallyControlled() && bUseServerSideRewind && OwnerCharacter->GetLagCompensation() && HitCharacter)
            {
                OwnerCharacter->GetLagCompensation()->ProjectileServerScoreRequest(
                    HitCharacter,
                    TraceStart, 
                    InitialVelocity, 
                    OwnerController->GetServerTime() - OwnerController->SingleTripTime
                );
            }
           
       }
    }
    Super::OnHit(HitComponent, OtherActor, OtherComp, NormalImpulse, Hit);
}

void AProjectileBullet::BeginPlay()
{
    Super::BeginPlay();
    
    // For learning purposes
    // FPredictProjectilePathParams PathParams;
    // PathParams.bTraceWithChannel = true;
    // PathParams.bTraceWithCollision = true;
    // PathParams.LaunchVelocity = GetActorForwardVector() * InitialSpeed;
    // PathParams.MaxSimTime = 4.f;
    // PathParams.ProjectileRadius = 5.f;
    // PathParams.SimFrequency = 30.f;
    // PathParams.StartLocation = GetActorLocation();
    // PathParams.TraceChannel = ECC_Visibility;
    // PathParams.ActorsToIgnore.Add(this);
    // PathParams.DrawDebugType = EDrawDebugTrace::ForDuration;
    // PathParams.DrawDebugTime = 5.f;
    // FPredictProjectilePathResult PathResult;

    // UGameplayStatics::PredictProjectilePath(this, PathParams, PathResult);
    
}
