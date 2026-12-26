// Copyright (c) 2025 Rasna Studios. All rights reserved.

#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"

#include "Announcement.generated.h"

/**
 *
 */
UCLASS()
class OPENSHOOTER_API UAnnouncement : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(meta = (BindWidget))
    UTextBlock* AnnouncementText;

    UPROPERTY(meta = (BindWidget))
    UTextBlock* CountdownTime;
};
