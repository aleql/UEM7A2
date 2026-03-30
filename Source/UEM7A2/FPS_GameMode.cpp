// Copyright Epic Games, Inc. All Rights Reserved.

#include "FPS_GameMode.h"
#include "FPS_Character.h"

AFPS_GameMode::AFPS_GameMode()
{
	DefaultPawnClass = AFPS_Character::StaticClass();
}
