// Fill out your copyright notice in the Description page of Project Settings.


#include "Rails/RailModulePointComponent.h"

// ----- Built-In ----- \\

URailModulePointComponent::URailModulePointComponent()
{
	LineThickness = 10.0f;
}

// ----- Others ----- \\

void URailModulePointComponent::SetIsUsed(bool bIsUsed)
{
	if (bIsUsed)
	{
		SetUsed();
	}
	else
	{
		SetUnused();
	}
}

void URailModulePointComponent::SetUsed()
{
	bIsCurrentlyUsed = true;
	SetSphereRadius(50.0f);
}

void URailModulePointComponent::SetUnused()
{
	bIsCurrentlyUsed = false;
	SetSphereRadius(0);
}