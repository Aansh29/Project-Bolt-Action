// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Weapon.h"
#include "HitscanWeapon.generated.h"

/**
 * 
 */
UCLASS()
class MULTIPLAYERPROJECT_API AHitscanWeapon : public AWeapon
{
	GENERATED_BODY()

protected:
	void WeaponTraceHit(const FVector& TraceStart, const FVector& HitTarget, FHitResult& OutHit);

	UPROPERTY(EditAnywhere)
	class UParticleSystem* ImpactParticles;

	UPROPERTY(EditAnywhere)
	USoundCue* HitSound;
	
public:
	virtual void Fire(const FVector& HitTarget) override;


private:

	UPROPERTY(EditAnywhere)
	UParticleSystem* BeamParticles;

	UPROPERTY(EditAnywhere)
	UParticleSystem* MuzzeleFlash;

	UPROPERTY(EditAnywhere)
	USoundCue* FireSound;

	FVector BeamEnd;
};
