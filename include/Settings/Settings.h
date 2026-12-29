#pragma once

#include <SimpleIni.h>
#include <array>
#include <sstream>
#include <string>

enum class PenaltyHandler
{
	Stamina,
	Health,
	Magicka
};

enum class Need
{
	Cold,
	Hunger,
	Fatigue,
	Custom
};

// Rank1..Rank6 map to CurrentNeedStage 0..5 (NeedBase::SetNeedStage); Rank1 is index 0.
constexpr std::size_t kPenaltyRankCount = 6;

// One need's per-rank magnitudes for one handler; the handler total is the sum of its needs' ranks.
struct NeedPenaltyFactors
{
	std::array<float, kPenaltyRankCount> ranks{};
};

// One actor value's four factors, indexed by Need.
struct HandlerPenaltyConfig
{
	std::array<NeedPenaltyFactors, 4> needs{};
};

// The Custom need's shared half: which plugin the rank spells come from, and which spell marks which rank.
// spellFormIDs[i] == 0 means "rank not defined".
struct CustomNeedSpec
{
	std::string pluginName;
	std::array<RE::FormID, kPenaltyRankCount> spellFormIDs{};
};

struct PenaltyConfig
{
	bool continuous = true;
	std::array<HandlerPenaltyConfig, 3> handlers{};
	CustomNeedSpec custom;
};

class Settings
{
public:
	const char* DefaultSeasonMultHeader = "Default Seasons Mults";
	const char* SosSeasonMultHeader = "Seasons of Skyrim Mults";

	static Settings* GetSingleton()
	{
		static Settings settings;
		return &settings;
	}

	static void LoadSettings()
	{
		logger::info("Loading settings");
		auto settings = Settings::GetSingleton();
		auto util = Utility::GetSingleton();

		CSimpleIniA ini;
		ini.SetUnicode();
		ini.LoadFile(R"(.\Data\SKSE\Plugins\SurvivalModeImproved.ini)");
		const auto dataHandler = RE::TESDataHandler::GetSingleton();

		logger::info("Loading general settings");
		util->DisableFastTravel = ini.GetBoolValue("General", "bDisableFastTravel", true);
		util->AutoStart = ini.GetBoolValue("General", "bAutoEnableSMOnNewGame", true);
		util->DisableCarryWeightPenalty = ini.GetBoolValue("General", "bDisableCarryWeightPenalty", false);
		util->DisableDiseaseApplicator = ini.GetBoolValue("General", "bDisableDiseaseApplication", false);
		util->forceEnableFoodPoisoning = ini.GetBoolValue("General", "bForceEnableFoodPoisoning", false);
		util->forceUpdateGlobalValues = ini.GetBoolValue("General", "bForceUpdateGlobalsOnSaveLoad", false);

		util->MaxAvPenaltyPercent = std::clamp(std::stof((ini.GetValue("General", "fMaxAvPenPercent", "1.0"))), 0.0f, 1.0f);

		util->vampireCold = ini.GetBoolValue("General", "bVampireColdEnabled", true);
		util->vampireHunger = ini.GetBoolValue("General", "bVampireHungerEnabled", true);
		util->vampireExhaustion = ini.GetBoolValue("General", "bVampireExhaustionEnabled", true);

		settings->penalty.continuous = ini.GetBoolValue("General", "bContinuousPenalties", true);

		logger::info("Loading stamina penalties");

		auto& staminaCfg = settings->penalty.handlers[static_cast<std::size_t>(PenaltyHandler::Stamina)];
		staminaCfg.needs[static_cast<std::size_t>(Need::Cold)].ranks[2] = ReadPenaltyFactor(ini, "Stamina", "ColdNeedRank3");
		staminaCfg.needs[static_cast<std::size_t>(Need::Cold)].ranks[3] = ReadPenaltyFactor(ini, "Stamina", "ColdNeedRank4");
		staminaCfg.needs[static_cast<std::size_t>(Need::Cold)].ranks[4] = ReadPenaltyFactor(ini, "Stamina", "ColdNeedRank5");
		staminaCfg.needs[static_cast<std::size_t>(Need::Cold)].ranks[5] = ReadPenaltyFactor(ini, "Stamina", "ColdNeedRank6");
		staminaCfg.needs[static_cast<std::size_t>(Need::Hunger)].ranks[2] = ReadPenaltyFactor(ini, "Stamina", "HungerNeedRank3");
		staminaCfg.needs[static_cast<std::size_t>(Need::Hunger)].ranks[3] = ReadPenaltyFactor(ini, "Stamina", "HungerNeedRank4");
		staminaCfg.needs[static_cast<std::size_t>(Need::Hunger)].ranks[4] = ReadPenaltyFactor(ini, "Stamina", "HungerNeedRank5");
		staminaCfg.needs[static_cast<std::size_t>(Need::Hunger)].ranks[5] = ReadPenaltyFactor(ini, "Stamina", "HungerNeedRank6");
		staminaCfg.needs[static_cast<std::size_t>(Need::Fatigue)].ranks[2] = ReadPenaltyFactor(ini, "Stamina", "FatigueNeedRank3");
		staminaCfg.needs[static_cast<std::size_t>(Need::Fatigue)].ranks[3] = ReadPenaltyFactor(ini, "Stamina", "FatigueNeedRank4");
		staminaCfg.needs[static_cast<std::size_t>(Need::Fatigue)].ranks[4] = ReadPenaltyFactor(ini, "Stamina", "FatigueNeedRank5");
		staminaCfg.needs[static_cast<std::size_t>(Need::Fatigue)].ranks[5] = ReadPenaltyFactor(ini, "Stamina", "FatigueNeedRank6");
		staminaCfg.needs[static_cast<std::size_t>(Need::Custom)].ranks[2] = ReadPenaltyFactor(ini, "Stamina", "CustomNeedRank3");
		staminaCfg.needs[static_cast<std::size_t>(Need::Custom)].ranks[3] = ReadPenaltyFactor(ini, "Stamina", "CustomNeedRank4");
		staminaCfg.needs[static_cast<std::size_t>(Need::Custom)].ranks[4] = ReadPenaltyFactor(ini, "Stamina", "CustomNeedRank5");
		staminaCfg.needs[static_cast<std::size_t>(Need::Custom)].ranks[5] = ReadPenaltyFactor(ini, "Stamina", "CustomNeedRank6");

		logger::info("Loading health penalties");

		auto& healthCfg = settings->penalty.handlers[static_cast<std::size_t>(PenaltyHandler::Health)];
		healthCfg.needs[static_cast<std::size_t>(Need::Cold)].ranks[2] = ReadPenaltyFactor(ini, "Health", "ColdNeedRank3");
		healthCfg.needs[static_cast<std::size_t>(Need::Cold)].ranks[3] = ReadPenaltyFactor(ini, "Health", "ColdNeedRank4");
		healthCfg.needs[static_cast<std::size_t>(Need::Cold)].ranks[4] = ReadPenaltyFactor(ini, "Health", "ColdNeedRank5");
		healthCfg.needs[static_cast<std::size_t>(Need::Cold)].ranks[5] = ReadPenaltyFactor(ini, "Health", "ColdNeedRank6");
		healthCfg.needs[static_cast<std::size_t>(Need::Hunger)].ranks[2] = ReadPenaltyFactor(ini, "Health", "HungerNeedRank3");
		healthCfg.needs[static_cast<std::size_t>(Need::Hunger)].ranks[3] = ReadPenaltyFactor(ini, "Health", "HungerNeedRank4");
		healthCfg.needs[static_cast<std::size_t>(Need::Hunger)].ranks[4] = ReadPenaltyFactor(ini, "Health", "HungerNeedRank5");
		healthCfg.needs[static_cast<std::size_t>(Need::Hunger)].ranks[5] = ReadPenaltyFactor(ini, "Health", "HungerNeedRank6");
		healthCfg.needs[static_cast<std::size_t>(Need::Fatigue)].ranks[2] = ReadPenaltyFactor(ini, "Health", "FatigueNeedRank3");
		healthCfg.needs[static_cast<std::size_t>(Need::Fatigue)].ranks[3] = ReadPenaltyFactor(ini, "Health", "FatigueNeedRank4");
		healthCfg.needs[static_cast<std::size_t>(Need::Fatigue)].ranks[4] = ReadPenaltyFactor(ini, "Health", "FatigueNeedRank5");
		healthCfg.needs[static_cast<std::size_t>(Need::Fatigue)].ranks[5] = ReadPenaltyFactor(ini, "Health", "FatigueNeedRank6");
		healthCfg.needs[static_cast<std::size_t>(Need::Custom)].ranks[2] = ReadPenaltyFactor(ini, "Health", "CustomNeedRank3");
		healthCfg.needs[static_cast<std::size_t>(Need::Custom)].ranks[3] = ReadPenaltyFactor(ini, "Health", "CustomNeedRank4");
		healthCfg.needs[static_cast<std::size_t>(Need::Custom)].ranks[4] = ReadPenaltyFactor(ini, "Health", "CustomNeedRank5");
		healthCfg.needs[static_cast<std::size_t>(Need::Custom)].ranks[5] = ReadPenaltyFactor(ini, "Health", "CustomNeedRank6");

		logger::info("Loading magicka penalties");

		auto& magickaCfg = settings->penalty.handlers[static_cast<std::size_t>(PenaltyHandler::Magicka)];
		magickaCfg.needs[static_cast<std::size_t>(Need::Cold)].ranks[2] = ReadPenaltyFactor(ini, "Magicka", "ColdNeedRank3");
		magickaCfg.needs[static_cast<std::size_t>(Need::Cold)].ranks[3] = ReadPenaltyFactor(ini, "Magicka", "ColdNeedRank4");
		magickaCfg.needs[static_cast<std::size_t>(Need::Cold)].ranks[4] = ReadPenaltyFactor(ini, "Magicka", "ColdNeedRank5");
		magickaCfg.needs[static_cast<std::size_t>(Need::Cold)].ranks[5] = ReadPenaltyFactor(ini, "Magicka", "ColdNeedRank6");
		magickaCfg.needs[static_cast<std::size_t>(Need::Hunger)].ranks[2] = ReadPenaltyFactor(ini, "Magicka", "HungerNeedRank3");
		magickaCfg.needs[static_cast<std::size_t>(Need::Hunger)].ranks[3] = ReadPenaltyFactor(ini, "Magicka", "HungerNeedRank4");
		magickaCfg.needs[static_cast<std::size_t>(Need::Hunger)].ranks[4] = ReadPenaltyFactor(ini, "Magicka", "HungerNeedRank5");
		magickaCfg.needs[static_cast<std::size_t>(Need::Hunger)].ranks[5] = ReadPenaltyFactor(ini, "Magicka", "HungerNeedRank6");
		magickaCfg.needs[static_cast<std::size_t>(Need::Fatigue)].ranks[2] = ReadPenaltyFactor(ini, "Magicka", "FatigueNeedRank3");
		magickaCfg.needs[static_cast<std::size_t>(Need::Fatigue)].ranks[3] = ReadPenaltyFactor(ini, "Magicka", "FatigueNeedRank4");
		magickaCfg.needs[static_cast<std::size_t>(Need::Fatigue)].ranks[4] = ReadPenaltyFactor(ini, "Magicka", "FatigueNeedRank5");
		magickaCfg.needs[static_cast<std::size_t>(Need::Fatigue)].ranks[5] = ReadPenaltyFactor(ini, "Magicka", "FatigueNeedRank6");
		magickaCfg.needs[static_cast<std::size_t>(Need::Custom)].ranks[2] = ReadPenaltyFactor(ini, "Magicka", "CustomNeedRank3");
		magickaCfg.needs[static_cast<std::size_t>(Need::Custom)].ranks[3] = ReadPenaltyFactor(ini, "Magicka", "CustomNeedRank4");
		magickaCfg.needs[static_cast<std::size_t>(Need::Custom)].ranks[4] = ReadPenaltyFactor(ini, "Magicka", "CustomNeedRank5");
		magickaCfg.needs[static_cast<std::size_t>(Need::Custom)].ranks[5] = ReadPenaltyFactor(ini, "Magicka", "CustomNeedRank6");

		logger::info("Loading custom need");

		auto& custom = settings->penalty.custom;
		custom.pluginName = ini.GetValue("Custom Need", "sCustomNeedPlugin", "");
		custom.spellFormIDs[2] = ReadCustomNeedFormID(ini, "Custom Need", "CustomNeedRank3FormID");
		custom.spellFormIDs[3] = ReadCustomNeedFormID(ini, "Custom Need", "CustomNeedRank4FormID");
		custom.spellFormIDs[4] = ReadCustomNeedFormID(ini, "Custom Need", "CustomNeedRank5FormID");
		custom.spellFormIDs[5] = ReadCustomNeedFormID(ini, "Custom Need", "CustomNeedRank6FormID");

		logger::info("Loading season mults");

		const char* currentHeader = settings->DefaultSeasonMultHeader;
		if (dataHandler->LookupLoadedModByName("SnowOverSkyrim.esp") || dataHandler->LookupLoadedLightModByName("SnowOverSkyrim.esp")) {
		currentHeader = settings->SosSeasonMultHeader;
		}
		
		auto cold = NeedCold::GetSingleton();

		logger::info("Loading warm season vals");		

		cold->SeasonWarmMults[0]=std::stof((ini.GetValue(currentHeader, "fMorningStarWarmMult", "1.0")));
		cold->SeasonWarmMults[1]=std::stof((ini.GetValue(currentHeader, "fSunsDawnWarmMult", "1.0")));
		cold->SeasonWarmMults[2]=std::stof((ini.GetValue(currentHeader, "fFirstSeedWarmMult", "1.0")));
		cold->SeasonWarmMults[3]=std::stof((ini.GetValue(currentHeader, "fRainsHandWarmMult", "1.0")));
		cold->SeasonWarmMults[4]=std::stof((ini.GetValue(currentHeader, "fSecondSeedWarmMult", "1.0")));
		cold->SeasonWarmMults[5]=std::stof((ini.GetValue(currentHeader, "fMidYearWarmMult", "1.0")));
		cold->SeasonWarmMults[6]=std::stof((ini.GetValue(currentHeader, "fSunsHeightWarmMult", "1.0")));
		cold->SeasonWarmMults[7]=std::stof((ini.GetValue(currentHeader, "fLastSeedWarmMult", "1.0")));
		cold->SeasonWarmMults[8]=std::stof((ini.GetValue(currentHeader, "fHearthfireWarmMult", "1.0")));
		cold->SeasonWarmMults[9]=std::stof((ini.GetValue(currentHeader, "fFrostFallWarmMult", "1.0")));
		cold->SeasonWarmMults[10]=std::stof((ini.GetValue(currentHeader, "fSunsDuskWarmMult", "1.0")));
		cold->SeasonWarmMults[11]=std::stof((ini.GetValue(currentHeader, "fEveningStarWarmMult", "1.0")));

		logger::info("Loading cool season vals");		
		cold->SeasonCoolMults[0] = std::stof((ini.GetValue(currentHeader, "fMorningStarCoolMult", "1.0")));
		cold->SeasonCoolMults[1] = std::stof((ini.GetValue(currentHeader, "fSunsDawnCoolMult", "1.0")));
		cold->SeasonCoolMults[2] = std::stof((ini.GetValue(currentHeader, "fFirstSeedCoolMult", "1.0")));
		cold->SeasonCoolMults[3] = std::stof((ini.GetValue(currentHeader, "fRainsHandCoolMult", "1.0")));
		cold->SeasonCoolMults[4] = std::stof((ini.GetValue(currentHeader, "fSecondSeedCoolMult", "1.0")));
		cold->SeasonCoolMults[5] = std::stof((ini.GetValue(currentHeader, "fMidYearCoolMult", "1.0")));
		cold->SeasonCoolMults[6] = std::stof((ini.GetValue(currentHeader, "fSunsHeightCoolMult", "1.0")));
		cold->SeasonCoolMults[7] = std::stof((ini.GetValue(currentHeader, "fLastSeedCoolMult", "1.0")));
		cold->SeasonCoolMults[8] = std::stof((ini.GetValue(currentHeader, "fHearthfireCoolMult", "1.0")));
		cold->SeasonCoolMults[9] = std::stof((ini.GetValue(currentHeader, "fFrostFallCoolMult", "1.0")));
		cold->SeasonCoolMults[10] = std::stof((ini.GetValue(currentHeader, "fSunsDuskCoolMult", "1.0")));
		cold->SeasonCoolMults[11] = std::stof((ini.GetValue(currentHeader, "fEveningStarCoolMult", "1.0")));

		logger::info("Loading reach season vals");		
		cold->SeasonReachMults[0] = std::stof((ini.GetValue(currentHeader, "fMorningStarReachMult", "1.0")));
		cold->SeasonReachMults[1] = std::stof((ini.GetValue(currentHeader, "fSunsDawnReachMult", "1.0")));
		cold->SeasonReachMults[2] = std::stof((ini.GetValue(currentHeader, "fFirstSeedReachMult", "1.0")));
		cold->SeasonReachMults[3] = std::stof((ini.GetValue(currentHeader, "fRainsHandReachMult", "1.0")));
		cold->SeasonReachMults[4] = std::stof((ini.GetValue(currentHeader, "fSecondSeedReachMult", "1.0")));
		cold->SeasonReachMults[5] = std::stof((ini.GetValue(currentHeader, "fMidYearReachMult", "1.0")));
		cold->SeasonReachMults[6] = std::stof((ini.GetValue(currentHeader, "fSunsHeightReachMult", "1.0")));
		cold->SeasonReachMults[7] = std::stof((ini.GetValue(currentHeader, "fLastSeedReachMult", "1.0")));
		cold->SeasonReachMults[8] = std::stof((ini.GetValue(currentHeader, "fHearthfireReachMult", "1.0")));
		cold->SeasonReachMults[9] = std::stof((ini.GetValue(currentHeader, "fFrostFallReachMult", "1.0")));
		cold->SeasonReachMults[10] = std::stof((ini.GetValue(currentHeader, "fSunsDuskReachMult", "1.0")));
		cold->SeasonReachMults[11] = std::stof((ini.GetValue(currentHeader, "fEveningStarReachMult", "1.0")));

		logger::info("Loading freezing season vals");		
		cold->SeasonFreezingMults[0] = std::stof((ini.GetValue(currentHeader, "fMorningStarFreezingMult", "1.0")));
		cold->SeasonFreezingMults[1] = std::stof((ini.GetValue(currentHeader, "fSunsDawnFreezingMult", "1.0")));
		cold->SeasonFreezingMults[2] = std::stof((ini.GetValue(currentHeader, "fFirstSeedFreezingMult", "1.0")));
		cold->SeasonFreezingMults[3] = std::stof((ini.GetValue(currentHeader, "fRainsHandFreezingMult", "1.0")));
		cold->SeasonFreezingMults[4] = std::stof((ini.GetValue(currentHeader, "fSecondSeedFreezingMult", "1.0")));
		cold->SeasonFreezingMults[5] = std::stof((ini.GetValue(currentHeader, "fMidYearFreezingMult", "1.0")));
		cold->SeasonFreezingMults[6] = std::stof((ini.GetValue(currentHeader, "fSunsHeightFreezingMult", "1.0")));
		cold->SeasonFreezingMults[7] = std::stof((ini.GetValue(currentHeader, "fLastSeedFreezingMult", "1.0")));
		cold->SeasonFreezingMults[8] = std::stof((ini.GetValue(currentHeader, "fHearthfireFreezingMult", "1.0")));
		cold->SeasonFreezingMults[9] = std::stof((ini.GetValue(currentHeader, "fFrostFallFreezingMult", "1.0")));
		cold->SeasonFreezingMults[10] = std::stof((ini.GetValue(currentHeader, "fSunsDuskFreezingMult", "1.0")));
		cold->SeasonFreezingMults[11] = std::stof((ini.GetValue(currentHeader, "fEveningStarFreezingMult", "1.0")));

		logger::info("Loading cold settings");
		cold->BlizzardWindspeedThreshold = std::stof((ini.GetValue("Cold Settings", "fBlizzardWindSpeedThreshold", "150.0")));
		cold->ColdToRestoreInWarmArea = std::stof((ini.GetValue("Cold Settings", "fColdToRestoreInWarmArea", "1.5")));
		cold->AmbientWarmthWidgetColdLevelThreshold = std::stof((ini.GetValue("Cold Settings", "fAmbientWarmthWidgetColdLevelThreshold", "200.0")));
		cold->MaxWarmthRatingBonusPerc = std::clamp(std::stof((ini.GetValue("Cold Settings", "fMaxWarmthRatingBonus", "0.8"))), 0.0f, 1.0f);

		logger::info("Settings loaded");		
	}

	bool UsesContinuousFormula() const
	{
		return penalty.continuous;
	}

	// 1-based rank; any rank outside 1..kPenaltyRankCount returns 0.0f.
	float GetNeedFactor(PenaltyHandler handler, Need need, int rank) const
	{
		if (rank < 1 || rank > static_cast<int>(kPenaltyRankCount)) {
			return 0.0f;
		}
		return penalty.handlers[static_cast<std::size_t>(handler)].needs[static_cast<std::size_t>(need)].ranks[static_cast<std::size_t>(rank) - 1];
	}

	const CustomNeedSpec& GetCustomNeedSpec() const
	{
		return penalty.custom;
	}

private:
	static float ReadPenaltyFactor(CSimpleIniA& ini, const char* section, const char* key)
	{
		return std::clamp(std::stof(ini.GetValue(section, key, "0.0")), 0.0f, 1.0f);
	}

	// Stores the parsed ID only; no data-handler lookup happens here. Empty means "rank not defined".
	static RE::FormID ReadCustomNeedFormID(CSimpleIniA& ini, const char* section, const char* key)
	{
		const char* value = ini.GetValue(section, key, "");
		if (value == nullptr || value[0] == '\0') {
			return RE::FormID(0);
		}
		std::string text(value);
		if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
			text.erase(0, 2);
		}
		return static_cast<RE::FormID>(std::stoul(text, nullptr, 16));
	}

	PenaltyConfig penalty{};
};
