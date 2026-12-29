#pragma once

#include "Utility.h"
#include "Settings/CustomNeed.h"

struct AvPenaltyHandler
{
    std::optional<std::function<std::optional<float>()>> calculatePenalty;
    RE::ActorValue         trackedAV;
    RE::ActorValue         affectedAV;
    RE::TESGlobal*         uiGlobal;
};

class AvPenaltyManager
{
public:
    RE::TESGlobal* StaminaUIGlobal;
    RE::TESGlobal* HealthUIGlobal;
    RE::TESGlobal* MagickaUIGlobal;

    static AvPenaltyManager* GetSingleton()
    {
        static AvPenaltyManager avPenManager;
        return &avPenManager;
    }

    void InitializeHandlers()
    {
        continuousMode = Settings::GetSingleton()->UsesContinuousFormula();

        staminaHandler = { [this] { return EvaluateHandlerPenalties(PenaltyHandler::Stamina); },
                           RE::ActorValue::kVariable02, RE::ActorValue::kStamina, StaminaUIGlobal };

        healthHandler = { [this] { return EvaluateHandlerPenalties(PenaltyHandler::Health); },
                          RE::ActorValue::kVariable04, RE::ActorValue::kHealth, HealthUIGlobal };

        magickaHandler  = { [this] { return EvaluateHandlerPenalties(PenaltyHandler::Magicka); },
                            RE::ActorValue::kVariable03, RE::ActorValue::kMagicka, MagickaUIGlobal };
    }

    void UpdateActorValuePenalties()
    {
        ApplyHandler(staminaHandler);
        ApplyHandler(healthHandler);
        ApplyHandler(magickaHandler);
    }

    void RemoveAllAvPenalties()
    {
        RemoveNeedAttributePenalty(NeedCold::GetSingleton());
        RemoveNeedAttributePenalty(NeedHunger::GetSingleton());
        RemoveNeedAttributePenalty(NeedExhaustion::GetSingleton());
    }

private:

#pragma region Utility

    //Util

    void SetAttributePenaltyUIGlobal(float penaltyPerc, RE::TESGlobal* needUIGlobal)
    {
        auto newVal = penaltyPerc * 100.0f;
        newVal      = std::clamp(newVal, 0.0f, 100.0f);

        needUIGlobal->value = newVal;
    }

    float GetMaxAttributeAv(RE::ActorValue avPenAttribute, RE::ActorValue needPenaltyAv)
    {
        return (Utility::GetPlayer()->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, avPenAttribute)
                + Utility::GetPlayer()->AsActorValueOwner()->GetPermanentActorValue(avPenAttribute) + Utility::GetPlayer()->AsActorValueOwner()->GetActorValue(needPenaltyAv));
    }

#pragma endregion

private:
    AvPenaltyHandler  staminaHandler;
    AvPenaltyHandler  healthHandler;
    AvPenaltyHandler  magickaHandler;
    bool              continuousMode{ true };

    NeedBase* GetNeedBase(Need need)
    {
        switch (need) {
        case Need::Cold:
            return NeedCold::GetSingleton();
        case Need::Hunger:
            return NeedHunger::GetSingleton();
        case Need::Fatigue:
            return NeedExhaustion::GetSingleton();
        default:
            return nullptr;
        }
    }

    float GetNeedPenaltyFactor(PenaltyHandler handlerId, Need need)
    {
        if (need == Need::Custom) {
            return Settings::GetSingleton()->GetNeedFactor(handlerId, need, CustomNeed::GetSingleton()->GetActiveRank());
        }

        auto* needBase = GetNeedBase(need);
        if (!needBase || needBase->CurrentlyStopped) {
            return 0.0f;
        }

        if (continuousMode) {
            //In continuous mode Rank6 doubles as the need's impact weight on this AV:
            //the continuous formula result (0..1) is scaled by it, so 0.0 disables this need for this AV.
            return GetPenaltyPercentAmount(needBase) *
                   Settings::GetSingleton()->GetNeedFactor(handlerId, need, static_cast<int>(kPenaltyRankCount));
        }

        return Settings::GetSingleton()->GetNeedFactor(handlerId, need, static_cast<int>(needBase->CurrentNeedStage->value) + 1);
    }

    float EvaluateHandlerPenalties(PenaltyHandler handlerId)
    {
        float total = 0.0f;
        for (auto need : { Need::Hunger, Need::Cold, Need::Fatigue, Need::Custom }) {
            total += GetNeedPenaltyFactor(handlerId, need);
        }
        return std::clamp(total, 0.0f, Utility::GetSingleton()->MaxAvPenaltyPercent);
    }

    void ApplyHandler(const AvPenaltyHandler& handler)
    {
        auto player   = Utility::GetPlayer();
        auto maxPenAv = GetMaxAttributeAv(handler.affectedAV, handler.trackedAV);

        float penPerc = 0.0f;
        if (handler.calculatePenalty) {
            auto result = (*handler.calculatePenalty)();
            if (!result) {
                return;
            }
            penPerc = std::clamp(*result, 0.0f, 1.0f);
        }
        else {
            return;
        }

        float lastPenaltyMag = player->AsActorValueOwner()->GetActorValue(handler.trackedAV);
        float newPenaltyMag  = std::roundf(maxPenAv * penPerc);
        newPenaltyMag        = std::min(newPenaltyMag, maxPenAv);

        float magDelta = lastPenaltyMag - newPenaltyMag;

        if (magDelta > 0) {
            player->AsActorValueOwner()->RestoreActorValue(handler.affectedAV, magDelta);
        }

        player->AsActorValueOwner()->SetActorValue(handler.trackedAV, newPenaltyMag);
        player->AsActorValueOwner()->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, handler.affectedAV, magDelta);

        SetAttributePenaltyUIGlobal(penPerc, handler.uiGlobal);
    }

    virtual void RemoveNeedAttributePenalty(NeedBase* need)
    {
        float currentPenaltyMag = Utility::GetPlayer()->AsActorValueOwner()->GetActorValue(need->NeedPenaltyAV);

        if (currentPenaltyMag > 0) {
            Utility::GetPlayer()->AsActorValueOwner()->SetActorValue(need->NeedPenaltyAV, 0.0f);
            SetAttributePenaltyUIGlobal(0.0f, need->NeedPenaltyUIGlobal);
            Utility::GetPlayer()->AsActorValueOwner()->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, need->ActorValPenaltyAttribute, currentPenaltyMag);
        }
    }

    virtual float GetPenaltyPercentAmount(NeedBase* need)
    {
        float penalty = 0.0f;
        if (!need->CurrentlyStopped)
        {
            penalty = (need->CurrentNeedValue->value - need->NeedStage2->value - 1) / (need->NeedMaxValue->value - need->NeedStage2->value - 1);
        }

        return penalty;
    }
};
