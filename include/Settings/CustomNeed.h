#pragma once

#include "Settings.h"
#include "Utility.h"

#include <array>

// The Custom need is defined entirely by the shipped INI: [Custom Need] names the plugin that owns
// the rank spells, and each RankN entry names the spell marking that rank. Progression (and any
// race/condition handling) belongs to that external mod; this class only resolves the spells and
// reports which rank the player is currently in.
class CustomNeed
{
public:
	// Index i holds the spell marking Rank i+1; nullptr means the rank is not defined.
	std::array<RE::SpellItem*, kPenaltyRankCount> rankSpells{};

	static CustomNeed* GetSingleton()
	{
		static CustomNeed customNeed;
		return &customNeed;
	}

	void LoadCustomNeedForms()
	{
		const auto& spec = Settings::GetSingleton()->GetCustomNeedSpec();

		if (spec.pluginName.empty()) {
			logger::info("Custom need not configured; skipping");
			return;
		}

		auto* utility = Utility::GetSingleton();
		if (!utility->LookupLoadedModByName(spec.pluginName) && !utility->LookupLoadedLightModByName(spec.pluginName)) {
			logger::info("Custom need plugin {} is not loaded; skipping", spec.pluginName);
			return;
		}

		logger::info("Loading custom need forms from {}", spec.pluginName);

		const auto dataHandler = RE::TESDataHandler::GetSingleton();

		std::size_t resolvedRanks = 0;
		for (std::size_t i = 0; i < kPenaltyRankCount; ++i) {
			const auto formID = spec.spellFormIDs[i];
			// 0 is the spec's "rank not defined" marker, not a FormID: Settings parses an empty or
			// missing INI entry to FormID(0), and no plugin can own form 0. There is nothing to look
			// up, so the slot stays nullptr and the rank contributes nothing.
			if (formID == RE::FormID(0)) {
				continue;
			}

			auto* form = dataHandler->LookupForm(formID, spec.pluginName);
			if (form) {
				rankSpells[i] = form->As<RE::SpellItem>();
				if (rankSpells[i]) {
					++resolvedRanks;
				}
				else {
					logger::warn("Custom need Rank{} form 0x{:X} in {} is not a spell; skipped", i + 1, formID, spec.pluginName);
				}
			}
			else {
				rankSpells[i] = nullptr;
				logger::warn("Custom need Rank{} form 0x{:X} not found in {}; skipped", i + 1, formID, spec.pluginName);
			}
		}

		logger::info("Custom need forms loaded; {} rank spell(s) resolved", resolvedRanks);
	}

	// 1-based active rank, highest first; 0 when no rank spell is active.
	int GetActiveRank() const
	{
		auto* player = Utility::GetPlayer();

		for (std::size_t i = kPenaltyRankCount; i-- > 0;) {
			if (rankSpells[i] && player->HasSpell(rankSpells[i])) {
				return static_cast<int>(i) + 1;
			}
		}

		return 0;
	}
};