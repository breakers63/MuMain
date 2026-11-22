#pragma once
#include <RmlUi/Core/Types.h>
#include <vector>

namespace mu::ui::window
{
struct ParisCrywolfAltar
{
    Rml::String number;
    bool contracted = false;
    bool available = false;
    bool operator==(const ParisCrywolfAltar&) const = default;
};
struct ParisCrywolfHero
{
    Rml::String name;
    Rml::String score;
    bool operator==(const ParisCrywolfHero&) const = default;
};
struct CryWolfNoticeEntry
{
    Rml::String text;
    bool heading = false;
    bool operator==(const CryWolfNoticeEntry&) const = default;
};
struct CryWolfRmlModel
{
    bool minimized = false;
    bool contractVisible = false;
    bool contractConfirmation = true;
    bool resultVisible = false;
    bool hudVisible = false;
    bool victory = false;
    bool timerUrgent = false;
    float shieldPercent = 0.f;
    Rml::String clockText;
    Rml::String shieldText;
    Rml::String balgassHealth;
    Rml::String darkElfText;
    Rml::String gradeText;
    Rml::String experienceText;
    std::vector<ParisCrywolfAltar> altarStates;
    std::vector<ParisCrywolfHero> heroes;
};
}
