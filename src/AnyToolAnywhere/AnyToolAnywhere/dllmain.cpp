// dllmain.cpp : Defines the entry point for the DLL application.
#include "stdafx.h"
#include <Spore/Simulator/cToolStrategy.h>
#include <Spore/Simulator/cSimulatorPlayerUFO.h>

void Initialize()
{
	ModAPI::Log("AnyTool, AnyWhere initialized!");
}

void Dispose()
{
}

bool IsSpecialToolValid(Simulator::cToolStrategy* strat, Simulator::cSpaceToolData* pTool, bool showErrors, const char16_t** ppFailText)
{
	auto planet = Simulator::GetActivePlanet();
	auto planetR = Simulator::GetActivePlanetRecord();
	auto starR = Simulator::GetActiveStarRecord();
	switch(pTool->GetItemID().instanceID)
	{
		// Monolith can only work on a planet without a space empire and with animals!!
		// Otherwise you'd get all sorts of weirdness, or you'd get a big ol' game crash.
		case (id("monolith")):
		{
			if (starR->mTechLevel == Simulator::TechLevel::Empire)
			{
				return false;
			}
			if (planetR->mAnimalSpecies.size() == 0)
			{
				return false;
			}
			break;
		}

		// probably not necessary, but just in case, the Staff of Life is barred from acting on planets that are already fully populated.
		case (id("genesisdevice")):
		{
			if (planetR->mAnimalSpecies.size() == 9 && planetR->mPlantSpecies.size() == 9)
			{
				return false;
			}
			break;
		}
		default:
			break;
	}
	return true;
}

virtual_detour(ToolUpdateDetour, Simulator::cToolStrategy, Simulator::cToolStrategy, bool(Simulator::cSpaceToolData* pTool, bool showErrors, const char16_t** ppFailText))
{
		bool detoured(Simulator::cSpaceToolData* pTool, bool showErrors, const char16_t** ppFailText)
		{
			// try to recreate all of the functionality apart from the stupid limitations we don't want.'
			if (pTool->mCurrentAmmoCount < pTool->mAmmoUsedPerShot)
			{
				// Return original function when something's wrong, that way it'll still give error text.
				return original_function(this, pTool, showErrors, ppFailText);
			}
			if (pTool->mRechargeTimer.IsRunning())
			{
				return original_function(this, pTool, showErrors, ppFailText);
			}
			auto ufo = Simulator::GetPlayerUFO();
			if (pTool->mEnergyCost > ufo->mEnergy)
			{
				return original_function(this, pTool, showErrors, ppFailText);
			}
			if (pTool->mUseCost > Simulator::GetPlayerEmpire()->mEmpireMoney)
			{
				return original_function(this, pTool, showErrors, ppFailText);
			}
			auto context = Simulator::SpacePlayerData::Get()->mCurrentContext;
			switch(pTool->mContext)
			{
				case (id("planet")):
				{
					if (context != Simulator::SpaceContext::Planet)
					{
						return original_function(this, pTool, showErrors, ppFailText);
					}
					break;
				}
				case (id("space")):
				{
					if (context == Simulator::SpaceContext::Planet)
					{
						return original_function(this, pTool, showErrors, ppFailText);
					}
					break;
				}
				default:
					break;

			}

			// i don't want to bloat up this function any further soooo go go gadget helper function.

			if (IsSpecialToolValid(this, pTool, showErrors, ppFailText))
			{
				return true;
			}
			else
			{
				original_function(this, pTool, showErrors, ppFailText);
				return false;
			}
		}
};

void AttachDetours()
{
	// for some reason ToolUpdateDetour::attach(GetAddress(cToolStrategy, Update)); isn't compiling??? genuinely not sure why, that is the correct notation.
	// but as a workaround uhhhh here's johnny!!
	ToolUpdateDetour::attach(Address(ModAPI::ChooseAddress(0x1056CC0, 0x1056130)));
}


// Generally, you don't need to touch any code here
BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
					 )
{
	switch (ul_reason_for_call)
	{
	case DLL_PROCESS_ATTACH:
		ModAPI::AddPostInitFunction(Initialize);
		ModAPI::AddDisposeFunction(Dispose);

		PrepareDetours(hModule);
		AttachDetours();
		CommitDetours();
		break;

	case DLL_PROCESS_DETACH:
	case DLL_THREAD_ATTACH:
	case DLL_THREAD_DETACH:
		break;
	}
	return TRUE;
}

