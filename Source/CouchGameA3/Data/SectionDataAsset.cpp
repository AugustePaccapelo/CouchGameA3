// Fill out your copyright notice in the Description page of Project Settings.


#include "Data/SectionDataAsset.h"

bool FPoint::DoesConnectionsInclude(const ERailNodeConnection Connection) const
{
	return (Connections & static_cast<int32>(Connection)) != 0;
}

TArray<ERailNodeConnection> FPoint::GetConnectionsAsArray(TArray<ERailNodeConnection> Filter, bool bFilterAsWhiteList) const
{
	TArray<ERailNodeConnection> Result;
	
	if (bFilterAsWhiteList)
	{
		// Only accept elements in the filter
		for (ERailNodeConnection FilterConnection : Filter)
		{
			if (DoesConnectionsInclude(FilterConnection))
			{
				Result.Add(FilterConnection);
			}
		}
	}
	else
	{
		// Only accept elements that aren't in the filter
		for (int i = 0; i < NumEnumValues; ++i)
		{
			ERailNodeConnection Connection = static_cast<ERailNodeConnection>(1 << i);
			if (!Filter.Contains(Connection))
			{
				Result.Add(Connection);
			}
		}
	}
	
	return Result;
}