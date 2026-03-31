// Fill out your copyright notice in the Description page of Project Settings.


#include "ElimAnnouncement.h"
#include "Components/TextBlock.h"

void UElimAnnouncement::SetEliminationAnnouncementText(FString AttackerName, FString VictimName)
{
    FString ElimAnnouncement = FString::Printf(TEXT("%s Eliminated %s!"), *AttackerName, *VictimName);
    if(AnnouncementText)
    {
        AnnouncementText->SetText(FText::FromString(ElimAnnouncement));
    }
}
