// Copyright (c) 2024 Rasna Studios. All rights reserved.

#include "Character/OpenShooterPlayerController.h"

#include "Character/OpenShooterCharacter.h"
#include "Components/ProgressBar.h"
#include "Components/RichTextBlock.h"
#include "Components/TextBlock.h"
#include "GameModes/OpenShooterGameMode.h"
#include "HUD/CharacterOverlay.h"
#include "HUD/OpenShooterHUD.h"
#include "Net/UnrealNetwork.h"

void AOpenShooterPlayerController::BeginPlay()
{
    Super::BeginPlay();

    HUD = Cast<AOpenShooterHUD>(GetHUD());
    ClearAnnoucementText();
}

void AOpenShooterPlayerController::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AOpenShooterPlayerController, MatchState);
}

void AOpenShooterPlayerController::CheckTimeSync(float DeltaSeconds)
{
    SyncRunningTimeSeconds += DeltaSeconds;
    if (IsLocalController() && SyncRunningTimeSeconds > SyncFrequencySeconds)
    {
        ServerSequestServerTime(GetWorld()->GetTimeSeconds());
        SyncRunningTimeSeconds = 0.f;
    }
}

void AOpenShooterPlayerController::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    SetHUDTime();

    CheckTimeSync(DeltaSeconds);
}

void AOpenShooterPlayerController::SetHUDTime()
{
    uint32 SecondsLeft = FMath::CeilToInt(MatchTime - GetServerTime());
    if (CountDownInt != SecondsLeft)
    {
        SetHUDMatchCountdown(MatchTime - GetServerTime());
    }
    CountDownInt = SecondsLeft;
}

void AOpenShooterPlayerController::ServerSequestServerTime_Implementation(float TimeOfClientRequest)
{
    // Called on the client and executed on the server.

    const float ServerTime = GetWorld()->GetTimeSeconds();
    ClientReportServerTime(TimeOfClientRequest, ServerTime);
}

void AOpenShooterPlayerController::ClientReportServerTime_Implementation(
    float TimeOfClientRequest, float TimeServerReceivedClientRequest)
{
    // Calculate the round trip time
    float RoundTripTime = GetWorld()->GetTimeSeconds() - TimeOfClientRequest;
    // Calculate the server time
    float CurrentServerTime = TimeServerReceivedClientRequest + RoundTripTime / 2;
    // Calculate the offset
    ClientServerDelta = CurrentServerTime - GetWorld()->GetTimeSeconds();
}

float AOpenShooterPlayerController::GetServerTime()
{
    // This requires the ServerSequestServerTime and ClientReportServerTime RPCs to be called
    // it's done in the ReceivedPlayer function for the earliest possible time, but then it's done periodically in Tick
    if (HasAuthority())
        return GetWorld()->GetTimeSeconds();    // Server
    else
        return GetWorld()->GetTimeSeconds() + ClientServerDelta;    // Client
}

void AOpenShooterPlayerController::ReceivedPlayer()
{
    Super::ReceivedPlayer();
    if (IsLocalController())
    {
        ServerSequestServerTime(GetWorld()->GetTimeSeconds());
    }
}

void AOpenShooterPlayerController::OnMatchStateSet(FName NewState)
{
    MatchState = NewState;

    HUD = HUD == nullptr ? Cast<AOpenShooterHUD>(GetHUD()) : HUD;
    if (MatchState == MatchState::WaitingPostMatch)
    {
        if (HUD)
        {
            HUD->CharacterOverlay->SetVisibility(ESlateVisibility::Hidden);
            HUD->Announcement->SetVisibility(ESlateVisibility::Visible);
        }
    }
    else if (MatchState == MatchState::InProgress)
    {
        if (HUD)
        {
            HUD->CharacterOverlay->SetVisibility(ESlateVisibility::Visible);
            HUD->Announcement->SetVisibility(ESlateVisibility::Hidden);
        }
    }
}

void AOpenShooterPlayerController::OnRep_MatchState()
{
    if (MatchState == MatchState::InProgress)
    {
        HUD = HUD == nullptr ? Cast<AOpenShooterHUD>(GetHUD()) : HUD;
        if (HUD)
            HUD->CharacterOverlay->SetVisibility(ESlateVisibility::Visible);
    }
}

void AOpenShooterPlayerController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    if (const AOpenShooterCharacter* Character = Cast<AOpenShooterCharacter>(InPawn))
    {
        SetHUDHealth(Character->GetHealth(), Character->GetMaxHealth());
        ClearAnnoucementText();
    }
}

void AOpenShooterPlayerController::SetHUDHealth(float Health, float MaxHealth)
{
    HUD = HUD == nullptr ? Cast<AOpenShooterHUD>(GetHUD()) : HUD;

    if (HUD && HUD->CharacterOverlay && HUD->CharacterOverlay->HealthBar && HUD->CharacterOverlay->HealthText)
    {
        const float HealthPercentage = Health / MaxHealth;
        HUD->CharacterOverlay->HealthBar->SetPercent(HealthPercentage);
        const FText HealthText =
            FText::FromString(FString::Printf(TEXT("%d/%d"), FMath::CeilToInt(Health), FMath::CeilToInt(MaxHealth)));
        HUD->CharacterOverlay->HealthText->SetText(HealthText);
    }
}

void AOpenShooterPlayerController::SetHUDMatchCountdown(float Countdown)
{
    HUD = HUD == nullptr ? Cast<AOpenShooterHUD>(GetHUD()) : HUD;

    if (HUD && HUD->CharacterOverlay && HUD->CharacterOverlay->MatchCountdownText)
    {
        int32 Minutes = FMath::FloorToInt(Countdown / 60.f);
        int32 Seconds = Countdown - Minutes * 60;
        FString CountdownText = FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
        HUD->CharacterOverlay->MatchCountdownText->SetText(FText::FromString(CountdownText));
    }
}

void AOpenShooterPlayerController::SetHUDScore(float Score)
{
    HUD = HUD == nullptr ? Cast<AOpenShooterHUD>(GetHUD()) : HUD;

    if (HUD && HUD->CharacterOverlay && HUD->CharacterOverlay->ScoreAmount)
    {
        const FText ScoreText = FText::FromString(FString::Printf(TEXT("%d"), FMath::FloorToInt(Score)));
        HUD->CharacterOverlay->ScoreAmount->SetText(ScoreText);
    }
}

void AOpenShooterPlayerController::SetHUDDefeats(int32 Defeats)
{
    HUD = HUD == nullptr ? Cast<AOpenShooterHUD>(GetHUD()) : HUD;

    if (HUD && HUD->CharacterOverlay && HUD->CharacterOverlay->DefeatsAmount)
    {
        const FText DefeatsText = FText::FromString(FString::Printf(TEXT("%d"), Defeats));
        HUD->CharacterOverlay->DefeatsAmount->SetText(DefeatsText);
    }
}

void AOpenShooterPlayerController::SetHUDAnnoucement(const FString& Message, const float DisplayTime)
{
    HUD = HUD == nullptr ? Cast<AOpenShooterHUD>(GetHUD()) : HUD;

    if (HUD && HUD->CharacterOverlay && HUD->CharacterOverlay->AnnouncementText)
    {
        HUD->CharacterOverlay->AnnouncementText->SetText(FText::FromString(Message));
        HUD->CharacterOverlay->AnnouncementText->SetVisibility(ESlateVisibility::Visible);

        // Start a timer to hide the text after DisplayTime seconds
        GetWorldTimerManager().ClearTimer(HideAnnoucementTextTimerHandle);    // Clear any existing timers
        GetWorldTimerManager().SetTimer(
            HideAnnoucementTextTimerHandle, this, &AOpenShooterPlayerController::ClearAnnoucementText, DisplayTime, false);
    }
}

void AOpenShooterPlayerController::ClearAnnoucementText()
{
    HUD = HUD == nullptr ? Cast<AOpenShooterHUD>(GetHUD()) : HUD;

    if (HUD && HUD->CharacterOverlay && HUD->CharacterOverlay->AnnouncementText)
    {
        HUD->CharacterOverlay->AnnouncementText->SetText(FText::GetEmpty());
        HUD->CharacterOverlay->AnnouncementText->SetVisibility(ESlateVisibility::Hidden);
    }
}

void AOpenShooterPlayerController::SetHUDWeaponAmmo(int32 Ammo)
{
    HUD = HUD == nullptr ? Cast<AOpenShooterHUD>(GetHUD()) : HUD;

    if (HUD && HUD->CharacterOverlay && HUD->CharacterOverlay->WeaponAmmoAmount)
    {
        const FText AmmoText = FText::FromString(FString::Printf(TEXT("%d"), Ammo));
        HUD->CharacterOverlay->WeaponAmmoAmount->SetText(AmmoText);
    }
}

void AOpenShooterPlayerController::SetHUDWeaponType(EWeaponType WeaponType)
{
    HUD = HUD == nullptr ? Cast<AOpenShooterHUD>(GetHUD()) : HUD;
    if (HUD && HUD->CharacterOverlay && HUD->CharacterOverlay->WeaponType)
    {
        HUD->CharacterOverlay->WeaponType->SetText(UEnum::GetDisplayValueAsText(WeaponType));
    }
}

void AOpenShooterPlayerController::SetHUDCarriedAmmo(int32 Ammo)
{
    HUD = HUD == nullptr ? Cast<AOpenShooterHUD>(GetHUD()) : HUD;

    if (HUD && HUD->CharacterOverlay && HUD->CharacterOverlay->CarriedAmmoAmount)
    {
        const FText AmmoText = FText::FromString(FString::Printf(TEXT("%d"), Ammo));
        HUD->CharacterOverlay->CarriedAmmoAmount->SetText(AmmoText);
    }
}
