#include "main.hpp"
#include "ModConfig.hpp"

#include "config-utils/shared/config-utils.hpp"

#include "GlobalNamespace/PracticeViewController.hpp"

#include "HMUI/Touchable.hpp"
#include "HMUI/PercentSlider.hpp"
#include "HMUI/RangeValuesTextSlider.hpp"
#include "HMUI/TextSlider.hpp"

#include "beatsaber-hook/shared/config/rapidjson-utils.hpp"
#include "beatsaber-hook/shared/rapidjson/include/rapidjson/filereadstream.h"

#include "UnityEngine/GameObject.hpp"

#include "bsml/shared/BSML/MainThreadScheduler.hpp"
#include "bsml/shared/BSML-Lite.hpp"
#include "bsml/shared/BSML.hpp"

using namespace GlobalNamespace;
using namespace UnityEngine;
using namespace HMUI;

#include <algorithm>

// Called at the early stages of game loading
MOD_EXPORT void setup(CModInfo *info) noexcept
{
    *info = modInfo.to_c();

    getModConfig().Init(modInfo);

    Paper::Logger::RegisterFileContextId(PTLogger.tag);

    PTLogger.info("Completed setup!");
}

UnityEngine::Transform *GetSubcontainer(UnityEngine::UI::VerticalLayoutGroup *vertical)
{
    auto horizontal = BSML::Lite::CreateHorizontalLayoutGroup(vertical);
    horizontal->GetComponent<UnityEngine::UI::LayoutElement *>()->set_minHeight(8);
    horizontal->set_childForceExpandHeight(true);
    horizontal->set_childAlignment(UnityEngine::TextAnchor::MiddleCenter);
    return horizontal->get_transform();
}

void GameplaySettings(GameObject *gameObject, bool firstActivation)
{
    if (firstActivation)
    {
        auto vertical = BSML::Lite::CreateVerticalLayoutGroup(gameObject->get_transform());

        BSML::Lite::CreateSliderSetting(GetSubcontainer(vertical), "Qube size", 0.01, getModConfig().QubeSize.GetValue(), 0.01, 2, [](float newValue)
                                        { getModConfig().QubeSize.SetValue(newValue); });
    }
}

static void AddIncDecButtonsToSlider(RangeValuesTextSlider *slider, bool isTimeSlider)
{
    if (!slider)
        return;

    auto parent = slider->get_transform();
    if (!parent)
        return;

    auto createStepAdjust = [slider, isTimeSlider](bool increment)
    {
        float step = slider->numberOfSteps > 0 ? 1.0f / static_cast<float>(slider->numberOfSteps)
                                               : 1.0f / static_cast<float>(slider->maxValue);
        float current = slider->get_normalizedValue();
        float next = increment ? current + step : current - step;
        next = std::clamp(next, 0.0f, 1.0f);
        slider->set_normalizedValue(next);
    };

    auto decBtn = BSML::Lite::CreateUIButton(parent, "◀", {-6, -5}, {10, 10}, [createStepAdjust]()
                                             { createStepAdjust(false); });
    auto incBtn = BSML::Lite::CreateUIButton(parent, "▶", {116, -5}, {10, 10}, [createStepAdjust]()
                                             { createStepAdjust(true); });

    if (decBtn && incBtn)
    {
        // Try to place the dec button before and inc button after for sensible layout
        decBtn->get_transform()->SetAsFirstSibling();
        incBtn->get_transform()->SetAsLastSibling();
    }
}

MAKE_HOOK_MATCH(PracticeViewControllerDidActivate, &PracticeViewController::DidActivate, void, PracticeViewController *self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling)
{
    PracticeViewControllerDidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);

    self->_speedSlider->numberOfSteps = 599;

    self->_speedSlider->minValue = 0.01f;
    self->_speedSlider->maxValue = 3.0f;

    if (firstActivation)
    {
        AddIncDecButtonsToSlider(self->_speedSlider, false);
        AddIncDecButtonsToSlider(self->_songStartSlider, true);
    }
}

// Called later on in the game loading - a good time to install function hooks
MOD_EXPORT "C" void late_load()
{
    il2cpp_functions::Init();
    BSML::Init();
    // BSML::Register::RegisterGameplaySetupTab("Small qubes", GameplaySettings);

    INSTALL_HOOK(PTLogger, PracticeViewControllerDidActivate);
}