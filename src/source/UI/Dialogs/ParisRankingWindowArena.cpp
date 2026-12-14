#include "stdafx.h"

#include "UI/Dialogs/ParisRankingWindow.h"
#include "Core/Utilities/StringUtils.h"
#include "Data/Translation/ParisMarketText.h"
#include "I18N/All.h"
#include "Network/Paris/RankedArenaClient.h"
#include "UI/Character/RankedArenaEmblem.h"
#include "World/MapInfra/MapManager.h"

#include <SDL3/SDL_timer.h>

namespace mu::ui::window
{
namespace
{
namespace Arena = Network::Paris::RankedArena;
namespace Emblem = UI::Character::RankedArenaEmblem;
constexpr std::uint64_t ReplyTimeout = 5000;
constexpr std::uint64_t SearchUpdateInterval = 2500;

Rml::String RankLabel(std::uint8_t rank)
{
    if (!Emblem::IsKnown(rank)) return "—";
    return rank == Emblem::Labels.size() - 1 ? "STAR" : Rml::String(Emblem::Labels[rank]);
}

const char* ArenaStatus(Arena::Status status)
{
    switch (status)
    {
    case Arena::Status::Ready: return "Disponible para buscar rival.";
    case Arena::Status::Queued: return "Buscando rival…";
    case Arena::Status::Matched: return "Rival encontrado. Revisa la invitación al duelo.";
    case Arena::Status::Unavailable: return "Arena aún no está disponible en este servidor.";
    case Arena::Status::Ineligible: return "Este personaje no puede entrar en la cola ahora.";
    case Arena::Status::StoreError: return "La clasificación está temporalmente indisponible.";
    }
    return "";
}
}

void CParisRankingWindow::BindArena(Rml::DataModelConstructor& constructor, ArenaModel& arena)
{
    auto row = constructor.RegisterStruct<ArenaStanding>();
    row.RegisterMember("position", &ArenaStanding::position);
    row.RegisterMember("name", &ArenaStanding::name);
    row.RegisterMember("rankLabel", &ArenaStanding::rankLabel);
    row.RegisterMember("rank", &ArenaStanding::rank);
    row.RegisterMember("points", &ArenaStanding::points);
    row.RegisterMember("wins", &ArenaStanding::wins);
    row.RegisterMember("losses", &ArenaStanding::losses);
    constructor.RegisterArray<std::vector<ArenaStanding>>();

    auto map = constructor.RegisterStruct<ArenaMapSelection>();
    map.RegisterMember("preferred", &ArenaMapSelection::preferred);
    map.RegisterMember("label", &ArenaMapSelection::label);
    map.RegisterMember("any", &ArenaMapSelection::any);
    map.RegisterMember("lorencia", &ArenaMapSelection::lorencia);
    map.RegisterMember("devias", &ArenaMapSelection::devias);
    map.RegisterMember("atlans", &ArenaMapSelection::atlans);
    map.RegisterMember("tarkan", &ArenaMapSelection::tarkan);
    using Data::Translation::ParisMarket::Label;
    arena.map.label = StringUtils::WideToNarrow(I18N::Game::Map);
    arena.map.any = StringUtils::WideToNarrow(Data::Translation::ParisMarket::Get(Label::Any));
    arena.map.lorencia = StringUtils::WideToNarrow(I18N::Game::Lorencia);
    arena.map.devias = StringUtils::WideToNarrow(I18N::Game::Devias);
    arena.map.atlans = StringUtils::WideToNarrow(I18N::Game::Atlans);
    arena.map.tarkan = StringUtils::WideToNarrow(I18N::Game::Tarkan);

    auto type = constructor.RegisterStruct<ArenaModel>();
    type.RegisterMember("rows", &ArenaModel::rows);
    type.RegisterMember("map", &ArenaModel::map);
    type.RegisterMember("rankLabel", &ArenaModel::rankLabel);
    type.RegisterMember("points", &ArenaModel::points);
    type.RegisterMember("wins", &ArenaModel::wins);
    type.RegisterMember("losses", &ArenaModel::losses);
    type.RegisterMember("resets", &ArenaModel::resets);
    type.RegisterMember("streak", &ArenaModel::streak);
    type.RegisterMember("status", &ArenaModel::status);
    type.RegisterMember("rank", &ArenaModel::rank);
    type.RegisterMember("page", &ArenaModel::page);
    type.RegisterMember("pageCount", &ArenaModel::pageCount);
    type.RegisterMember("canJoin", &ArenaModel::canJoin);
    type.RegisterMember("canLeave", &ArenaModel::canLeave);
    type.RegisterMember("canPrevious", &ArenaModel::canPrevious);
    type.RegisterMember("canNext", &ArenaModel::canNext);
    type.RegisterMember("busy", &ArenaModel::busy);
    type.RegisterMember("showStandings", &ArenaModel::showStandings);
    constructor.Bind("arena", &arena);
    constructor.BindEventCallback("arena_search", [this](auto, auto&, const auto&)
    {
        const auto& view = m_RmlView.GetModel().arena;
        if (view.canJoin) RequestArena(Arena::Action::Join, view.page - 1);
        else if (view.canLeave) RequestArena(Arena::Action::Leave, view.page - 1);
    });
    constructor.BindEventCallback("arena_page", [this](auto, auto&, const Rml::VariantList& args)
    {
        if (args.empty()) return;
        const auto& view = m_RmlView.GetModel().arena;
        const int offset = args[0].Get<int>();
        if (offset == -1 && view.canPrevious) RequestArena(Arena::Action::Status, view.page - 2);
        if (offset == 1 && view.canNext) RequestArena(Arena::Action::Status, view.page);
    });
    constructor.BindEventCallback("arena_refresh", [this](auto, auto&, const auto&)
    {
        const auto& view = m_RmlView.GetModel().arena;
        RequestArena(Arena::Action::Status, view.page - 1);
    });
}

void CParisRankingWindow::RequestArena(Arena::Action action, std::uint8_t page)
{
    auto& arena = m_RmlView.GetModel().arena;
    if (arena.busy) return;
    m_arenaRevision = Arena::Revision();
    m_arenaSentAt = SDL_GetTicks();
    const int choice = arena.map.preferred;
    const auto map = choice >= static_cast<int>(Arena::MapPreference::Lorencia)
        && choice <= static_cast<int>(Arena::MapPreference::Devias)
        ? static_cast<Arena::MapPreference>(choice) : Arena::MapPreference::Any;
    arena.busy = Arena::Request(action, page, map);
    const auto* current = Arena::Current();
    if (!arena.busy) arena.status = "Sin conexión con el servidor.";
    else if (!current || action != Arena::Action::Status) arena.status = "Consultando Arena…";
    m_RmlView.MarkDirty("arena");
}

void CParisRankingWindow::SyncArena()
{
    const auto generation = Arena::Revision();
    auto& arena = m_RmlView.GetModel().arena;
    const auto* current = Arena::Current();
    if (m_arenaRevision != generation)
    {
        m_arenaRevision = generation;
        ShowArenaSnapshot(current);
    }
    const bool canLeave = current && Arena::CanCancel(current->QueueStatus,
        gMapManager.WorldActive == WD_76PARIS_DUELISTA_LOBBY);
    if (arena.canLeave != canLeave)
    {
        arena.canLeave = canLeave;
        m_RmlView.MarkDirty("arena");
    }
    const auto elapsed = SDL_GetTicks() - m_arenaSentAt;
    if (arena.busy)
    {
        if (elapsed < ReplyTimeout) return;
        ShowArenaSnapshot(current);
        arena.status = "El servidor no respondió.";
        m_RmlView.MarkDirty("arena");
        m_arenaSentAt = SDL_GetTicks();
        return;
    }

    if (current && elapsed >= SearchUpdateInterval && (current->QueueStatus == Arena::Status::Queued
        || current->QueueStatus == Arena::Status::Matched))
        RequestArena(Arena::Action::Status, current->Page);
}

void CParisRankingWindow::ShowArenaSnapshot(const Arena::Snapshot* snapshot)
{
    auto& arena = m_RmlView.GetModel().arena;
    auto map = std::move(arena.map);
    arena = {};
    arena.map = std::move(map);
    if (!snapshot)
    {
        arena.status = "La clasificación no está disponible.";
        m_RmlView.MarkDirty("arena");
        return;
    }

    arena.rank = Emblem::IsKnown(snapshot->Rank) ? snapshot->Rank : -1;
    arena.rankLabel = RankLabel(snapshot->Rank);
    arena.points = std::to_string(snapshot->Points);
    arena.wins = std::to_string(snapshot->Wins);
    arena.losses = std::to_string(snapshot->Losses);
    arena.resets = std::to_string(snapshot->Resets);
    arena.streak = std::to_string(snapshot->Streak);
    arena.status = ArenaStatus(snapshot->QueueStatus);
    arena.page = snapshot->Page + 1;
    arena.pageCount = std::max(1, static_cast<int>(snapshot->PageCount));
    arena.canJoin = snapshot->QueueStatus == Arena::Status::Ready;
    arena.canLeave = Arena::CanCancel(snapshot->QueueStatus, gMapManager.WorldActive == WD_76PARIS_DUELISTA_LOBBY);
    arena.canPrevious = arena.page > 1;
    arena.canNext = arena.page < arena.pageCount;
    arena.showStandings = snapshot->QueueStatus != Arena::Status::Unavailable
        && snapshot->QueueStatus != Arena::Status::StoreError;
    for (unsigned i = 0; i < snapshot->Count; ++i)
    {
        const auto& entry = snapshot->Standings[i];
        const auto position = snapshot->Page * Arena::PageSize + i + 1;
        arena.rows.push_back({std::to_string(position), entry.Name.data(), RankLabel(entry.Rank),
            std::to_string(entry.Points), std::to_string(entry.Wins), std::to_string(entry.Losses),
            Emblem::IsKnown(entry.Rank) ? entry.Rank : -1});
    }
    m_RmlView.MarkDirty("arena");
}
}
