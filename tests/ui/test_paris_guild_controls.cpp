#include "stdafx.h"
#include "RmlLayoutFixture.h"
#include "UI/Scaling/UITransform.h"
#include <RmlUi/Core/ElementScroll.h>
#include "UI/RmlBridge/RmlDraggable.h"
#include <RmlUi/Core/ElementUtilities.h>
#include <RmlUi/Core/EventListener.h>
#include <doctest.h>
#include <cmath>

namespace
{
Rml::Vector2i Center(Rml::Element* element)
{
    REQUIRE(element);
    Rml::Rectanglef box;
    REQUIRE(Rml::ElementUtilities::GetBoundingBox(box, element, Rml::BoxArea::Border));
    const auto center = box.Position() + box.Size() * 0.5f;
    return {int(center.x), int(center.y)};
}

void PointAt(UI::Tests::RmlLayoutFixture& fixture, Rml::Element* element)
{
    auto point = Center(element);
    fixture.context->ProcessMouseMove(point.x, point.y, 0);
    auto* hit = fixture.context->GetHoverElement();
    INFO("target ", element->GetId(), " .", element->GetClassNames(), " at ", point.x, ",", point.y);
    while (hit && hit != element) hit = hit->GetParentNode();
    REQUIRE(hit == element);
}

struct ClickCounter : Rml::EventListener
{
    int clicks = 0;
    void ProcessEvent(Rml::Event&) override { ++clicks; }
};

void Click(UI::Tests::RmlLayoutFixture& fixture, Rml::Element* element)
{
    PointAt(fixture, element);
    ClickCounter counter;
    element->AddEventListener(Rml::EventId::Click, &counter);
    fixture.context->ProcessMouseButtonDown(0, 0);
    fixture.context->ProcessMouseButtonUp(0, 0);
    element->RemoveEventListener(Rml::EventId::Click, &counter);
    CHECK(counter.clicks == 1);
}
}

TEST_CASE("Guild preview captions and statistics use screen pixel layout [ui][guild-controls]")
{
    UI::Tests::RmlLayoutFixture fixture;
    for (const auto viewport : {Rml::Vector2i{1024, 768}, Rml::Vector2i{1600, 900}})
    {
        fixture.Configure(viewport, 100);
        const auto scale = UI::Scaling::DockRightTransform(viewport.x, viewport.y).scaleX;
        for (const char* theme : {"paris-gold", "legacy", "modern"})
        {
            auto* doc = fixture.Load(theme, "guild_info");
            auto* panel = doc->GetElementById("panel");
            panel->SetClass("slot-placed", true);
            panel->SetProperty("--slot-left", "300px");
            panel->SetProperty("--slot-top", "7px");
            panel->SetProperty("--root-scale", std::to_string(scale));
            auto* details = doc->QuerySelector(".pg-details");
            REQUIRE(details);
            details->SetProperty("font-size", "13px");
            fixture.Refresh();
            for (const char* selector : {".pg-size", ".pg-preview-label", "#gi_score", "#gi_member_count", "#gi_rival"})
            {
                INFO(theme, " ", selector, " at ", viewport.x, "x", viewport.y);
                auto* label = details->QuerySelector(selector);
                REQUIRE(label);
                CHECK(label->GetComputedValues().font_size() == 13.f);
                Rml::Rectanglef screen;
                REQUIRE(Rml::ElementUtilities::GetBoundingBox(screen, label, Rml::BoxArea::Border));
                CHECK(std::abs(screen.Width() - label->GetBox().GetSize().x) < 0.01f);
                CHECK((screen.Position() - label->GetAbsoluteOffset()).Magnitude() < 0.01f);
            }
            doc->Close();
            fixture.Refresh();
        }
    }
}

TEST_CASE("Guild announcement scrolls only when its text overflows [ui][guild-controls]")
{
    UI::Tests::RmlLayoutFixture fixture;
    for (const auto viewport : {Rml::Vector2i{1024, 768}, Rml::Vector2i{1600, 900}})
    {
        fixture.Configure(viewport, 100);
        const float scale = UI::Scaling::DockRightTransform(viewport.x, viewport.y).scaleX;
        for (const char* theme : {"legacy", "modern", "paris-gold"})
        {
            INFO(theme, " at ", viewport.x, "x", viewport.y);
            auto* doc = fixture.Load(theme, "guild_info");
            doc->GetElementById("panel")->SetProperty("--root-scale", std::to_string(scale));
            auto* pane = doc->GetElementById("gi_notice_list");
            REQUIRE(pane);
            const std::string row = "<div class=\"gi-pane-row\"><span class=\"gi-pane-cell\">Mensaje del clan</span></div>";
            std::string rows;
            for (int count = 0; count <= 5; ++count)
            {
                pane->SetInnerRML(rows);
                fixture.Refresh();
                CHECK(pane->GetBox().GetSize().x == doctest::Approx(153.f * scale).epsilon(0.01));
                const auto barWidth = pane->GetElementScroll()->GetScrollbarSize(Rml::ElementScroll::VERTICAL);
                CHECK((barWidth > 0) == (count > 2));
                if (count > 2)
                {
                    pane->SetScrollTop(pane->GetScrollHeight());
                    CHECK(pane->GetScrollTop() > 0);
                }
                rows += row;
            }
            pane->SetInnerRML("");
            fixture.Refresh();
            CHECK(pane->GetElementScroll()->GetScrollbarSize(Rml::ElementScroll::VERTICAL) == 0);
            doc->Close();
            fixture.Refresh();
        }
    }
}

TEST_CASE("Paris guild frame meets the dragon HUD and stays onscreen when the HUD closes [ui][guild-controls]")
{
    UI::Tests::RmlLayoutFixture fixture;
    for (const auto viewport : {Rml::Vector2i{1024, 768}, Rml::Vector2i{1600, 900}, Rml::Vector2i{2560, 1440}})
    {
        INFO(viewport.x, "x", viewport.y);
        fixture.Configure(viewport, 100);
        const float hudScale = UI::Scaling::BottomHudScale(viewport.x, viewport.y);
        const float dockScale = UI::Scaling::DockRightTransform(viewport.x, viewport.y).scaleX;
        auto* doc = fixture.Load("paris-gold", "workspace");
        auto* guild = doc->QuerySelector("[data-window=guild_info]");
        auto* hud = doc->QuerySelector("[data-window=main_hud]");
        REQUIRE(guild);
        REQUIRE(hud);
        const auto pixels = [](float value) { return std::to_string(value) + "px"; };
        guild->GetParentNode()->SetProperty("height", pixels(432.f * dockScale));
        guild->SetClass("open", true);
        guild->SetProperty("height", pixels(429.f * dockScale));
        guild->SetProperty("width", pixels(190.f * dockScale));
        hud->SetProperty("height", pixels(61.629630f * hudScale));
        for (bool visible : {true, false})
        {
            hud->SetClass("open", visible);
            fixture.Refresh();
            auto* safe = doc->GetElementById("safe_area");
            fixture.context->GetRootElement()->SetProperty("--workspace-bottom",
                pixels(safe->GetAbsoluteOffset().y + safe->GetBox().GetSize().y));
            fixture.Refresh();
            const auto pos = guild->GetAbsoluteOffset();
            const auto size = guild->GetBox().GetSize();
            CHECK(pos.y >= -1.f);
            CHECK(std::abs(pos.y + size.y - (viewport.y - (visible ? 51.f * hudScale : 0.f))) <= 1.f);
            CHECK(std::abs(pos.x + size.x - viewport.x) <= 1.f);
        }
        doc->Close();
        fixture.Refresh();
    }
}

TEST_CASE("Paris guild and tower controls accept pointer clicks [ui][guild-controls]")
{
    UI::Tests::RmlLayoutFixture fixture;
    bool showShortcuts = true, hasOwner = true, minimized = false;
    auto model = fixture.context->CreateDataModel("tower_test");
    REQUIRE(model.Bind("paris_shortcuts_visible", &showShortcuts));
    REQUIRE(model.Bind("tower_owner_visible", &hasOwner));
    REQUIRE(model.Bind("tower_compact", &minimized));
    auto handle = model.GetModelHandle();
    const auto original = UI::Tests::ReadFile(std::filesystem::path(MU_RMLUI_DIR)/"main_frame.rml");
    const auto towerTag = original.find("<div id=\"tower_owner\"");
    REQUIRE(towerTag != std::string::npos);
    const auto bound = original.substr(towerTag, original.find('>',towerTag) + 1 - towerTag);
    for (const auto& viewport : {Rml::Vector2i{1024,768}, {1600,900}})
    {
        fixture.Configure(viewport,100);
        for (const char* theme : {"paris-gold", "legacy", "modern"})
        {
            INFO("theme ", theme, " viewport ", viewport.x, "x", viewport.y);
            auto* guild = fixture.Load(theme, "guild_info");
            auto* panel = guild->GetElementById("panel");
            REQUIRE(panel);
            Rml::ElementList pages;
            panel->QuerySelectorAll(pages, ".gi-page");
            auto* upload = panel->QuerySelector(".pg-upload");
            REQUIRE(upload);
            for (auto* page : pages)
                if (page != upload->GetParentNode()) page->SetProperty("display", "none");
            fixture.Refresh();
            Click(fixture, upload);
            Click(fixture, panel->QuerySelector(".pg-save"));
            Click(fixture, guild->GetElementById("gi_tab_hit_2"));
            upload->GetParentNode()->SetProperty("display","none");
            auto* alliance = panel->QuerySelector(".gi-alliance-note");
            REQUIRE(alliance);
            alliance->RemoveProperty("display");
            fixture.Refresh();
            Click(fixture, alliance->QuerySelector(".pg-alliance-action"));
            Click(fixture, guild->GetElementById("btn_exit"));
            guild->Close();
            fixture.Refresh();

            auto markup = UI::Tests::AssetMarkup(theme,"main_frame");
            auto tag = markup.find("<div id=\"tower_owner\"");
            REQUIRE(tag != std::string::npos);
            markup.replace(tag, markup.find('>',tag)+1-tag, bound);
            markup.insert(markup.find("<body")+5," data-model=\"tower_test\"");
            minimized = false;
            handle.DirtyVariable("tower_compact");
            auto* hud = fixture.LoadMarkup(markup);
            auto* card = hud->GetElementById("tower_owner");
            auto* header = hud->GetElementById("tower_drag");
            REQUIRE(card);
            REQUIRE(header);
            UI::RmlBridge::MakeDraggable(header, card);
            auto* toggle = card->QuerySelector(".tower-toggle");
            for (bool compact : {true, false})
            {
                minimized = compact;
                handle.DirtyVariable("tower_compact");
                fixture.Refresh();
                Click(fixture, toggle);
                PointAt(fixture, header);
                const auto before = Center(header);
                fixture.context->ProcessMouseButtonDown(0,0);
                for(int delta : {5,12,24})
                    fixture.context->ProcessMouseMove(before.x-delta,before.y-delta,0);
                fixture.context->ProcessMouseButtonUp(0,0);
                fixture.Refresh();
                const auto after = Center(header);
                CHECK(after.x < before.x-10);
                CHECK(after.y < before.y-10);
                showShortcuts = false;
                handle.DirtyVariable("paris_shortcuts_visible");
                fixture.Refresh();
                CHECK_FALSE(card->IsVisible(true));
                showShortcuts = true;
                handle.DirtyVariable("paris_shortcuts_visible");
                fixture.Refresh();
                REQUIRE(card->IsVisible(true));
                CHECK(card->IsClassSet("compact") == compact);
                CHECK(Center(header) == after);
            }
            hasOwner = false;
            handle.DirtyVariable("tower_owner_visible");
            fixture.Refresh();
            CHECK_FALSE(card->IsVisible(true));
            hasOwner = true;
            handle.DirtyVariable("tower_owner_visible");
            hud->Close();
            fixture.Refresh();
        }
    }
}

TEST_CASE("Guild emblem fills the preview in PNG and classic mark modes [ui][guild-controls]")
{
    UI::Tests::RmlLayoutFixture fixture;
    fixture.Configure({1024, 768}, 100);
    Rml::String image;
    std::vector<Rml::String> cells(64, "#00d8ff");
    auto model = fixture.context->CreateDataModel("preview_test");
    model.RegisterArray<std::vector<Rml::String>>();
    REQUIRE(model.Bind("crest_preview", &image));
    REQUIRE(model.Bind("mark_cells", &cells));
    auto handle = model.GetModelHandle();
    const auto original = UI::Tests::ReadFile(std::filesystem::path(MU_RMLUI_DIR) / "guild_info.rml");
    const std::string start = "<div class=\"pg-preview\">";
    const std::string end = "<div id=\"guild_mark\">";
    const auto first = original.find(start);
    const auto last = original.find(end, first);
    REQUIRE(first != std::string::npos);
    REQUIRE(last != std::string::npos);
    for (const char* theme : {"paris-gold", "legacy", "modern"})
    {
        auto markup = UI::Tests::AssetMarkup(theme, "guild_info");
        const auto begin = markup.find(start);
        markup.replace(begin, markup.find(end, begin) - begin, original.substr(first, last-first));
        markup.insert(markup.find("<body") + 5, " data-model=\"preview_test\"");
        auto* doc = fixture.LoadMarkup(markup);
        CHECK(doc->GetElementById("tab_head") == nullptr);
        auto* preview = doc->QuerySelector(".pg-preview");
        REQUIRE(preview);
        auto* png = preview->QuerySelector(".pg-image");
        REQUIRE(png);
        for (bool custom : {false, true})
        {
            image = custom ? "/Data/Interface/ParisGuild/clan-skin.tga" : "";
            handle.DirtyVariable("crest_preview");
            fixture.Refresh();
            CHECK(png->IsVisible(true) == custom);
            Rml::ElementList pixels;
            preview->QuerySelectorAll(pixels, ".mark-cell");
            if (custom) CHECK(png->GetBox().GetSize() == preview->GetBox().GetSize());
            else
            {
                std::vector<Rml::Vector2i> centers;
                for (auto* cell : pixels)
                    if (cell->IsVisible(true)) centers.push_back(Center(cell));
                REQUIRE(centers.size() == 64);
                CHECK(centers[0].x == centers[56].x);
                CHECK(centers[0].y == centers[7].y);
                CHECK(centers[0].x < centers[7].x);
                CHECK(centers[0].y < centers[56].y);
            }
        }
        doc->Close();
        fixture.Refresh();
    }
}
