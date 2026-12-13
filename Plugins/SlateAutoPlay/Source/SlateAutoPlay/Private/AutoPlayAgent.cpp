// Copyright (c) 2026 pafuhana1213. MIT License.

#include "AutoPlayAgent.h"

#include "AutoPlayLog.h"
#include "AutoPlaySubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

FString UAutoPlayAgent::GetStateName() const
{
	return FString();
}

bool UAutoPlayAgent::IsKnownState(const FString& StateName) const
{
	return true;
}

FString UAutoPlayAgent::DescribeSituation() const
{
	return FString();
}

void UAutoPlayAgent::TickRules(FAutoPlayInput& Input)
{
	Finish(EAutoPlayResult::Fail, TEXT("NoRules"));
}

void UAutoPlayAgent::Finish(EAutoPlayResult Result, const FString& Reason)
{
	if (UAutoPlaySubsystem* Subsystem = GetAutoPlaySubsystem())
	{
		Subsystem->Finish(Result, Reason);
	}
}

void UAutoPlayAgent::ReportProblem(const FString& Type, const FString& Detail)
{
	++NumProblems;
	UE_LOG(LogAutoPlay, Warning, TEXT("[AutoPlay] Problem Type=%s %s"), *Type, *Detail);

	if (UAutoPlaySubsystem* Subsystem = GetAutoPlaySubsystem())
	{
		Subsystem->LogSituation(TEXT("Problem"));
	}
}

void UAutoPlayAgent::LogDecision(const FString& Action, const FString& Reason)
{
	if (LastAction == Action && LastReason == Reason)
	{
		return;
	}

	LastAction = Action;
	LastReason = Reason;
	UE_LOG(LogAutoPlay, Display, TEXT("[AutoPlay] Decide Action=%s Reason=%s"), *Action, *Reason);
}

APawn* UAutoPlayAgent::GetPlayerPawn() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
	return PlayerController ? PlayerController->GetPawn() : nullptr;
}

UAutoPlaySubsystem* UAutoPlayAgent::GetAutoPlaySubsystem() const
{
	return GetTypedOuter<UAutoPlaySubsystem>();
}
