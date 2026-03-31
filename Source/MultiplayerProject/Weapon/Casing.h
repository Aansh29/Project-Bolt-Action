// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Casing.generated.h"

UCLASS()
class MULTIPLAYERPROJECT_API ACasing : public AActor
{
	GENERATED_BODY()
	
public:	
	
	ACasing();

protected:
	
	virtual void BeginPlay() override;

	UFUNCTION()
	virtual void OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit) ;

private:
	UPROPERTY(VisibleAnywhere, Category = "Casing Properties")
	UStaticMeshComponent* CasingMesh;

	UPROPERTY(EditAnywhere, Category = "Casing Properties")
	float ShellEjectionImpulse ;

	UPROPERTY(EditAnywhere, Category = "Casing Properties")
	class USoundCue* ShellSound;
};
