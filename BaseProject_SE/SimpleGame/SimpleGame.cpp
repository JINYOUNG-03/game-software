#include "stdafx.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <random>
#include <iterator>
#include <optional>
#include <utility>
#include <GL/glew.h>
#include "GlfwInput.h"
#include "KoreanFont.h"
#include "Renderer.h"
#include "LevelOne.h"
#include "Profiler.h"
#include "HarborWorld.h"
#include "WorldMonitor.h"
#include "CharacterPresentation.h"
#include "InventoryPresentation.h"
#include "TradePresentation.h"
#include "GameSave.h"
#include "GameAudio.h"

namespace
{
    Monitor::Server worldMonitor;
    Audio::Mixer gameAudio;
    constexpr int ScreenWidth = 1280;
    constexpr int ScreenHeight = 800;
    constexpr int MapSize = Level::MapSize;
    constexpr float TileWidth = 96;
    constexpr float TileHeight = 48;
    constexpr float NpcNameDistance = 2.5f;
    constexpr int UiFontHeight = 15;
    constexpr int TitleFontHeight = 66;
    constexpr wchar_t GameTitle[] = L"\uccad\ud608\uc758 \uae38";
    constexpr float TitleLeft = 96;
    constexpr float TitleMenuWidth = 308;
    constexpr float TitleMenuTop = 342;
    constexpr float TitleButtonHeight = 48;
    constexpr float TitleButtonStride = 60;
    constexpr float VolumeTop = 365;
    constexpr float VolumeStride = 76;
    constexpr float VolumeTrackLeft = TitleLeft + 13;
    constexpr float VolumeTrackWidth = TitleMenuWidth - 26;
    constexpr float SettingsBackTop = 548;
    enum class TitleMenuItem
    {
        NewGame,
        Continue,
        Settings,
        Exit,
        Count
    };

    constexpr std::array<const wchar_t*, size_t(TitleMenuItem::Count)> TitleMenuLabels = {
        L"\uc0c8\ub85c \ud558\uae30", L"\uc774\uc5b4\ud558\uae30", L"\uc124\uc815", L"\ub098\uac00\uae30"};
    constexpr float TextLineHeight = 21;
    constexpr size_t DialogueChoiceLimit = 3;
    constexpr float DialogueRowLeft = 28;
    constexpr float DialogueRowTop = 632;
    constexpr float DialogueRowWidth = 804;
    constexpr float DialogueRowHeight = 19;
    constexpr float DialogueNextTop = 670;
    constexpr float DialogueNextWidth = 248;
    constexpr float DialogueNextHeight = 26;
    constexpr float DialoguePreviousLeft = 650;
    constexpr float DialoguePreviousTop = 541;
    constexpr float DialoguePreviousWidth = 182;
    constexpr float DialoguePreviousHeight = 25;
    constexpr float ChapterContinueLeft = 304;
    constexpr float ChapterContinueTop = 514;
    constexpr float ChapterContinueWidth = 264;
    constexpr float ChapterContinueHeight = 38;
    constexpr int JournalVisibleRows = 17;
    constexpr float JournalTextWidth = 938;
    constexpr float DodgeInputWindow = .12f;
    constexpr float QuestPanelWidth = 740;
    constexpr float QuestPanelHeight = 88;
    constexpr float HelpPanelWidth = 720;
    constexpr float HelpPanelHeight = 360;
    constexpr float WorldMapCenterX = 478;
    constexpr float WorldMapCenterY = 408;
    constexpr float VillageLabelHeight = 22;
    constexpr float ClearWaypointX = 920;
    constexpr float ClearWaypointY = 617;
    constexpr float ClearWaypointWidth = 250;
    constexpr float ClearWaypointHeight = 32;
    constexpr wchar_t SaveShortcutHint[] = L"F5 \uc800\uc7a5 \u00b7 F9 \uc774\uc5b4\ud558\uae30";
    using Vec3 = Level::Position;

    using Npc = Harbor::Npc;

    enum class UiPart
    {
        Hud,
        MiniMap,
        Stats,
        Prompt,
        Pause,
        Journal,
        SiteLabel,
        NpcLabel,
        QuestMarker,
        QuestTracker,
        GuideHelp,
        Dialogue,
        Trade,
        WorldMap,
        Checkpoint,
        Title
    };
    ActorId promptId = InvalidActorId;
    ActorId questMarkerId = InvalidActorId;
    ActorId inventoryPanelId = InvalidActorId;
    ActorId dialoguePanelId = InvalidActorId;
    ActorId tradePanelId = InvalidActorId;
    ActorId worldMapPanelId = InvalidActorId;
    float uiOriginX = 0;
    float uiOriginY = 0;

    Renderer* renderer = nullptr;
    GLFWwindow* gameWindow = nullptr;
    KoreanFont koreanFont;
    KoreanFont titleFont;
    Level::FirstLevel firstLevel;
    Harbor::World harbor(firstLevel);
    Vec3 renderCamera;
    Harbor::ObjectiveGuide frameGuide;
    ActorId huntHintTarget = InvalidActorId;
    bool huntHintIsHide = false;

    struct NavigationRoute
    {
        ActorId target = InvalidActorId;
        std::uint64_t revision = 0;
        Vec3 start;
        Vec3 destination;
        std::vector<Vec3> points;
        size_t waypoint = 0;
        float refreshIn = 0;
        bool visible = false;
    };

    NavigationRoute navigationRoute;
    int waypointVillage = -1;

    Vec3 PlayerPosition()
    {
        return firstLevel.Player().WorldPosition();
    }

    bool keys[256] = {};
    bool interactionPressed = false;
    bool audioTogglePressed = false;
    ActorId interactionTarget = InvalidActorId;
    bool potionPressed = false;
    bool tradePressed = false;
    ActorId nearbyTradeTarget = InvalidActorId;
    ActorId tradeInputTarget = InvalidActorId;
    bool sitePressed = false;
    ActorId nearbySiteTarget = InvalidActorId;
    ActorId siteInputTarget = InvalidActorId;
    bool revealPressed = false;

    struct MovementInput
    {
        float x;
        float y;
    };

    std::optional<MovementInput> dodgeInput;
    std::optional<MovementInput> queuedDodge;
    bool journalPanel = false;
    bool journalTogglePressed = false;
    int journalScrollPressed = 0;
    int journalFirstRow = 0;
    std::vector<std::wstring> journalRows;
    bool worldMap = false;
    bool worldMapTogglePressed = false;
    bool worldMapClickPressed = false;
    float worldMapClickX = 0;
    float worldMapClickY = 0;
    int attributePressed = 0;
    bool statsPanel = false;
    bool inventoryTogglePressed = false;
    bool inventoryClosePressed = false;
    bool inventoryUsePressed = false;
    bool inventoryClickPressed = false;
    int inventoryMovePressed = 0;
    int inventorySelection = 0;
    float inventoryClickX = 0, inventoryClickY = 0;
    std::wstring inventoryActionNote;
    bool paused = false;
    enum class CheckpointRequest
    {
        None,
        Save,
        Load,
        ConfirmLoad,
        CancelLoad
    };
    CheckpointRequest checkpointRequest = CheckpointRequest::None;
    bool loadConfirmation = false;
    std::wstring checkpointNotice;
    bool helpVisible = true;
    bool helpPressed = false;
    bool continueHelpPressed = false;
    bool introVisible = true;
    bool titleVisible = true;
    bool titleSettings = false;
    bool volumesChanged = false;
    float titleElapsed = 0;
    int titleSelection = 0;
    int titleMovePressed = 0;
    int titleVolumePressed = 0;
    bool titleConfirmPressed = false;
    bool titleBackPressed = false;
    std::optional<std::array<float, 2>> titleClick;
    int introPage = 0;
    bool skipIntroPressed = false;
    bool dialogueNextPressed = false;
    bool dialoguePreviousPressed = false;
    bool dialogueClosePressed = false;
    int dialogueChoicePressed = -1;
    bool dialogueClickPressed = false;
    float dialogueClickX = 0, dialogueClickY = 0;
    bool tradeClosePressed = false;
    bool tradeConfirmPressed = false;
    bool tradeClickPressed = false;
    bool tradeConfirmPending = false;
    int tradeSelection = 0;
    int tradeQuantity = 1;
    int tradeMovePressed = 0;
    int tradeQuantityPressed = 0;
    float tradeClickX = 0;
    float tradeClickY = 0;
    std::chrono::steady_clock::time_point previousTime{};
    int outputWidth = ScreenWidth;
    int outputHeight = ScreenHeight;
    int inputWidth = ScreenWidth;
    int inputHeight = ScreenHeight;
    float elapsed = 0;
    const wchar_t* strikeMissHint = nullptr;
    float strikeHintTime = 0;
    HDC fontDC = nullptr;
    HFONT fontHandle = nullptr;

    MovementInput ReadMovementInput()
    {
        return {(keys['d'] ? 1.0f : 0) - (keys['a'] ? 1.0f : 0),
                (keys['s'] ? 1.0f : 0) - (keys['w'] ? 1.0f : 0)};
    }

    float Distance2D(const Vec3& a, const Vec3& b)
    {
        return std::hypot(a.x - b.x, a.y - b.y);
    }

    void WorldToScreen(const Vec3& point, float& x, float& y)
    {
        x = ScreenWidth * .5f + ((point.x - point.y) - (renderCamera.x - renderCamera.y)) * TileWidth * .5f;
        y = ScreenHeight * .52f +
            ((point.x + point.y) - (renderCamera.x + renderCamera.y)) * TileHeight * .5f - point.z;
    }

    bool Visible(float x, float y)
    {
        return x > -260 && x < ScreenWidth + 260 && y > -100 && y < ScreenHeight + 260;
    }

    bool InitializeKoreanFont()
    {
        if (!koreanFont.Initialize(UiFontHeight))
        {
            std::cerr << "[font] initialization_failed; deploy Fonts/NanumGothic-Regular.ttf\n";
            return false;
        }
        fontDC = static_cast<HDC>(koreanFont.Context());
        fontHandle = static_cast<HFONT>(koreanFont.Handle());
        if (!titleFont.Initialize(TitleFontHeight))
        {
            std::cerr << "[font] title_font_unavailable\n";
        }
        return true;
    }

    void DrawText(float x,
                  float y,
                  const wchar_t* text,
                  float r = .93f,
                  float g = .88f,
                  float b = .73f,
                  float alpha = 1)
    {
        renderer->DrawText(x, y, text, r, g, b, fontDC, fontHandle, alpha);
    }

    void Say(const wchar_t* name, const wchar_t* line)
    {
        firstLevel.message = std::wstring(name) + L" : " + line;
        firstLevel.messageTime = 7;
    }

    bool InitializeModels()
    {
        wchar_t executable[32768] = {};
        DWORD length = GetModuleFileNameW(nullptr, executable, 32768);
        if (!length || length >= 32768)
        {
            return false;
        }
        std::wstring directory(executable, length);
        directory.resize(directory.find_last_of(L"\\/") + 1);
        if (!renderer->LoadResourceSprites(directory + L"Resources"))
        {
            return false;
        }
        std::vector<std::string> required = {
            "drain", "sluice", "sluice_open", "notice", "wreck", "ledger", "key", "corpse", "bandit_sign"};
        for (int kind = 0; kind < 20; ++kind)
        {
            required.push_back("prop" + std::to_string(kind));
        }
        for (int kind = 0; kind < 6; ++kind)
        {
            required.push_back("tile" + std::to_string(kind));
        }
        for (int kind = 0; kind < 3; ++kind)
        {
            required.push_back("loot" + std::to_string(kind));
        }
        for (int direction = 0; direction < CharacterPresentation::DirectionCount; ++direction)
        {
            const std::string suffix = "@" + std::to_string(direction);
            required.push_back("hero_idle" + suffix);
            for (int frame = 0; frame < CharacterPresentation::WalkFrames; ++frame)
            {
                required.push_back("hero" + std::to_string(frame) + suffix);
            }
            for (int frame = 0; frame < CharacterPresentation::AttackFrames; ++frame)
            {
                required.push_back("hero_attack" + std::to_string(frame) + suffix);
            }
            for (int look = 0; look < WorldLayout::NpcAppearanceCount; ++look)
            {
                const std::string prefix = "citizen" + std::to_string(look) + "_";
                required.push_back(prefix + "idle" + suffix);
                for (int frame = 0; frame < CharacterPresentation::WalkFrames; ++frame)
                {
                    required.push_back(prefix + std::to_string(frame) + suffix);
                }
            }
            for (int kind = 0; kind < 3; ++kind)
            {
                const std::string prefix = "beast" + std::to_string(kind) + "_";
                required.push_back(prefix + "idle" + suffix);
                for (int frame = 0; frame < CharacterPresentation::WalkFrames; ++frame)
                {
                    required.push_back(prefix + std::to_string(frame) + suffix);
                    required.push_back(prefix + "run" + std::to_string(frame) + suffix);
                }
                for (int frame = 0; frame < CharacterPresentation::BeastAttackFrames; ++frame)
                {
                    required.push_back(prefix + "attack" + std::to_string(frame) + suffix);
                }
            }
        }
        return std::all_of(required.begin(),
                           required.end(),
                           [](const std::string& model)
                           {
                               return renderer->HasModel(model);
                           });
    }

    void InitializeSceneActors()
    {
        Perf::Scope scope(Perf::Cpu::ScenePrepare);
        SceneGraph& scene = firstLevel.Scene();
        for (ActorKind kind : {ActorKind::Player, ActorKind::Npc, ActorKind::Enemy, ActorKind::Prop})
        {
            for (ActorId id : scene.FindByKind(kind))
            {
                Actor& actor = scene.Get(id);
                actor.visualHeight = renderer->ModelVisualHeight(actor.model) + 4;
                if (actor.shadowWidth > 0)
                {
                    actor.shadowHeight = actor.visualHeight;
                }
            }
        }
        for (Harbor::Landmark* site : scene.Actors<Harbor::Landmark>(ActorKind::Prop))
        {
            Actor& label = scene.Create(site->Id(), "SiteLabel", ActorKind::UI);
            label.pass = ScenePass::Overlay;
            label.variant = int(UiPart::SiteLabel);
            label.drawable = true;
            label.SetLocalPosition({0, 0, 105});
        }
        for (Npc* npc : scene.Actors<Npc>(ActorKind::Npc))
        {
            Actor& label = scene.Create(npc->Id(), "NpcIdentity", ActorKind::UI);
            label.pass = ScenePass::Overlay;
            label.variant = int(UiPart::NpcLabel);
            label.drawable = true;
            label.drawOrder = 1;
            label.SetLocalPosition({0, 0, npc->visualHeight + 36});
        }
        scene.DestroyChildren(firstLevel.OverlayRoot());
        for (UiPart part : {UiPart::Hud,
                            UiPart::MiniMap,
                            UiPart::Stats,
                            UiPart::Journal,
                            UiPart::Pause,
                            UiPart::QuestTracker,
                            UiPart::GuideHelp,
                            UiPart::Dialogue,
                            UiPart::Trade,
                            UiPart::WorldMap,
                            UiPart::Checkpoint,
                            UiPart::Title})
        {
            Actor& ui = scene.Create(firstLevel.OverlayRoot(), "UIPanel", ActorKind::UI);
            ui.variant = int(part);
            if (part == UiPart::Stats)
            {
                inventoryPanelId = ui.Id();
            }
            if (part == UiPart::Dialogue)
            {
                dialoguePanelId = ui.Id();
            }
            if (part == UiPart::Trade)
            {
                tradePanelId = ui.Id();
            }
            if (part == UiPart::WorldMap)
            {
                worldMapPanelId = ui.Id();
            }
            ui.drawable = true;
            ui.pass = ScenePass::Overlay;
            ui.drawOrder = part == UiPart::Checkpoint  ? 210
                           : part == UiPart::GuideHelp ? 200
                           : part == UiPart::Dialogue  ? 150
                           : part == UiPart::Trade     ? 140
                           : part == UiPart::WorldMap  ? 130
                           : part == UiPart::Stats     ? 120
                           : part == UiPart::Pause     ? 100
                                                       : int(part);
        }
        helpVisible = introVisible = true;
        introPage = 0;
        helpPressed = continueHelpPressed = skipIntroPressed = false;
        dialogueNextPressed = dialoguePreviousPressed = dialogueClosePressed = false;
        dialogueChoicePressed = -1;
        promptId = InvalidActorId;
        Actor& marker = scene.Create(firstLevel.OverlayRoot(), "CurrentQuestTarget", ActorKind::UI);
        marker.variant = int(UiPart::QuestMarker);
        marker.pass = ScenePass::Overlay;
        marker.drawable = true;
        marker.drawOrder = 9;
        marker.SetVisible(false);
        questMarkerId = marker.Id();
    }

    bool WorldPaused();

    void UpdatePromptActor()
    {
        SceneGraph& scene = firstLevel.Scene();
        if (Actor* marker = scene.Find(questMarkerId))
        {
            ActorId target = harbor.ObjectiveTarget();
            marker->SetVisible(target != InvalidActorId);
            if (target)
            {
                if (marker->ParentId() != target)
                {
                    scene.Reparent(marker->Id(), target, false);
                }
                marker->SetLocalPosition({0, 0, 125});
            }
        }
        Actor* prompt = scene.Find(promptId);
        if (!prompt)
        {
            prompt = &scene.Create(firstLevel.OverlayRoot(), "InteractionPrompt", ActorKind::UI);
            promptId = prompt->Id();
            prompt->variant = int(UiPart::Prompt);
            prompt->pass = ScenePass::Overlay;
            prompt->drawable = true;
            prompt->drawOrder = 10;
        }

        nearbySiteTarget = nearbyTradeTarget = InvalidActorId;
        if (WorldPaused() || !firstLevel.CanInteract())
        {
            prompt->SetVisible(false);
            return;
        }

        ActorId target = InvalidActorId;
        if (const Npc* questGiver = harbor.NearbyQuestSpeaker())
        {
            target = questGiver->Id();
        }
        if (!target)
        {
            for (const auto* drop : firstLevel.Drops())
            {
                if (firstLevel.CanPickUp(*drop))
                {
                    target = drop->Id();
                    break;
                }
            }
        }
        if (!target)
        {
            if (const Npc* npc = harbor.Nearest())
            {
                target = npc->Id();
            }
        }
        nearbySiteTarget = harbor.NearbySite();
        if (const Npc* trader = harbor.NearbyTrader())
        {
            nearbyTradeTarget = trader->Id();
        }
        prompt->SetVisible(target != InvalidActorId);
        if (target)
        {
            scene.Reparent(promptId, target, false);
            const Actor* owner = scene.Find(target);
            prompt->SetLocalPosition({0, 0, owner && owner->Kind() == ActorKind::Npc ? -22.0f : 70.0f});
        }
    }

    void DrawEffectActor(const Actor& actor, float x, float y)
    {
        renderer->SetMaterial(0);
        switch (ActorEffect(actor.variant))
        {
        case ActorEffect::HitImpact:
            if (const auto* hit = dynamic_cast<const Level::HitImpact*>(&actor))
            {
                Perf::Scope scope(Perf::Cpu::HitFeedbackRender);
                const float progress = hit->age / hit->duration;
                renderer->SetSurfaceData(
                    {{progress, hit->directionX, hit->directionY, float(hit->Id() % 17)}});
                renderer->SetMaterial(28);
                renderer->DrawSolidRect(x,
                                        y,
                                        hit->outgoing ? 106.0f : 82.0f,
                                        82,
                                        1,
                                        hit->incoming ? .30f : .78f,
                                        hit->incoming ? .18f : .37f,
                                        hit->outgoing || hit->incoming ? 1.0f : .65f);
            }
            break;
        case ActorEffect::WarmLight:
            renderer->SetMaterial(17);
            renderer->DrawSolidRect(x, y, 150, 110, 1, .66f, .29f, .065f);
            break;
        case ActorEffect::HarborMist:
            renderer->SetMaterial(16);
            renderer->DrawSolidRect(x, y, 290, 70, .63f, .72f, .67f, .085f);
            break;
        case ActorEffect::Flame:
            renderer->SetMaterial(17);
            renderer->DrawSolidRect(x, y + 4, 70, 65, 1, .54f, .19f, .11f);
            renderer->SetMaterial(8);
            renderer->DrawSolidRect(x, y, 10, 18, 1, 1, 1, .92f);
            break;
        case ActorEffect::Smoke:
            renderer->SetMaterial(9);
            renderer->DrawSolidRect(x, y, 75, 95, .47f, .52f, .50f, .19f);
            break;
        case ActorEffect::PlayerHurt:
            if (firstLevel.Dodging())
            {
                renderer->DrawEllipse(x, y + 2, 38, 14, .42f, .83f, .94f, .32f);
            }
            if (firstLevel.hurtFlash > 0)
            {
                renderer->DrawEllipse(x, y - 25, 40, 60, 1, .14f, .09f, .35f);
            }
            break;
        case ActorEffect::SwordTrail:
            if (firstLevel.attackAnimation > 0)
            {
                float frame = CharacterPresentation::Clamp01(1 - firstLevel.attackAnimation /
                                                                     CharacterPresentation::AttackDuration) *
                              (CharacterPresentation::AttackFrames - 1);
                renderer->DrawResourceSwordTrail(
                    frame,
                    firstLevel.Player().visualDirection,
                    x,
                    y,
                    CharacterPresentation::AttackTrailStrength(firstLevel.attackAnimation));
            }
            break;
        case ActorEffect::EnemyStatus:
            if (const auto* enemy =
                    dynamic_cast<const Level::Enemy*>(firstLevel.Scene().Find(actor.ParentId())))
            {
                if (enemy->attackTime >= 0 && enemy->attackImpactPending)
                {
                    using namespace CharacterPresentation;
                    const float windup = BeastAttackDuration(enemy->kind) * BeastImpactFraction;
                    constexpr float span = BeastAttackRange * 1.41421356f;
                    const float progress = Clamp01(enemy->attackTime / windup);
                    renderer->SetSurfaceData(
                        {{enemy->attackForward.x, enemy->attackForward.y, BeastAttackConeDot, progress}});
                    renderer->SetMaterial(29);
                    renderer->DrawSolidRect(x, y, span * TileWidth, span * TileHeight, 1, .46f, .14f, .9f);
                    renderer->SetMaterial(0);
                    Perf::Count(Perf::Counter::EnemyAttackCuesDrawn);
                }
                if (enemy->flash > 0)
                {
                    renderer->DrawEllipse(x, y - 20, 48, 40, 1, .7f, .45f, .4f);
                }
                if (enemy->health < enemy->maxHealth ||
                    Distance2D(enemy->WorldPosition(), PlayerPosition()) < 4)
                {
                    const float barY = y - enemy->visualHeight - 8;
                    renderer->DrawSolidRect(x, barY, 42, 5, .07f, .055f, .05f, 1);
                    float width = 40.0f * enemy->health / enemy->maxHealth;
                    if (width > 0)
                    {
                        renderer->DrawSolidRect(x - 20 + width * .5f, barY, width, 3, .73f, .25f, .18f, 1);
                    }
                }
            }
            break;
        case ActorEffect::NpcStatus:
            if (const auto* npc = dynamic_cast<const Npc*>(firstLevel.Scene().Find(actor.ParentId())))
            {
                constexpr float flashDuration = .16f;
                using namespace CharacterPresentation;
                if (npc->attackTime >= 0 && npc->attackTime < NpcAttackWindup + flashDuration)
                {
                    const bool warning = npc->attackTime < NpcAttackWindup;
                    const float strength =
                        warning ? .18f + .20f * npc->attackTime / NpcAttackWindup
                                : .48f * (1 - (npc->attackTime - NpcAttackWindup) / flashDuration);
                    const float fx = npc->attackForward.x, fy = npc->attackForward.y;
                    const float sx = (fx - fy) * TileWidth * .5f * NpcAttackRange;
                    const float sy = (fx + fy) * TileHeight * .5f * NpcAttackRange;
                    const float side = std::sqrt(1 - NpcAttackConeDot * NpcAttackConeDot);
                    renderer->DrawQuad(x,
                                       y,
                                       x + sx * NpcAttackConeDot - sy * (TileWidth / TileHeight) * side,
                                       y + sy * NpcAttackConeDot + sx * (TileHeight / TileWidth) * side,
                                       x + sx,
                                       y + sy,
                                       x + sx * NpcAttackConeDot + sy * (TileWidth / TileHeight) * side,
                                       y + sy * NpcAttackConeDot - sx * (TileHeight / TileWidth) * side,
                                       1.0f,
                                       warning ? .52f : .25f,
                                       .16f,
                                       strength);
                    Perf::Count(Perf::Counter::NpcAttackCuesDrawn);
                }
                if (npc->health > 0 &&
                    (npc->health < npc->maxHealth || Distance2D(npc->WorldPosition(), PlayerPosition()) < 2))
                {
                    float barY = y - npc->visualHeight - 12;
                    renderer->DrawSolidRect(x, barY, 42, 5, .07f, .055f, .05f, 1);
                    float width = 40.0f * npc->health / npc->maxHealth;
                    renderer->DrawSolidRect(x - 20 + width * .5f,
                                            barY,
                                            width,
                                            3,
                                            npc->threatTime > 0 ? .8f : .35f,
                                            .58f,
                                            .34f,
                                            1);
                }
            }
            break;
        }
        renderer->SetMaterial(0);
    }

    void UpdateWorldLights()
    {
        Perf::Scope scope(Perf::Cpu::Lighting);
        std::array<float, 32> lights{};
        std::array<float, 8> distances{};
        distances.fill(100000000.0f);
        int count = 0;
        for (const Actor* effect : firstLevel.Scene().FrameList(ScenePass::Effects))
        {
            if (effect->Kind() != ActorKind::Effect || (effect->variant != int(ActorEffect::WarmLight) &&
                                                        effect->variant != int(ActorEffect::Flame)))
            {
                continue;
            }
            Perf::Count(Perf::Counter::LightsConsidered);
            float x, y;
            WorldToScreen(effect->WorldPosition(), x, y);
            float distance = (x - ScreenWidth * .5f) * (x - ScreenWidth * .5f) +
                             (y - ScreenHeight * .52f) * (y - ScreenHeight * .52f);
            int slot = 0;
            if (count < 8)
            {
                slot = count++;
            }
            else
            {
                for (int i = 1; i < 8; ++i)
                {
                    if (distances[size_t(i)] > distances[size_t(slot)])
                    {
                        slot = i;
                    }
                }
                if (distance >= distances[size_t(slot)])
                {
                    continue;
                }
            }
            distances[size_t(slot)] = distance;
            size_t at = size_t(slot) * 4;
            lights[at] = x;
            lights[at + 1] = y;
            lights[at + 2] = effect->variant == int(ActorEffect::Flame) ? 180.0f : 150.0f;
            lights[at + 3] = effect->variant == int(ActorEffect::Flame) ? .72f : .52f;
        }
        renderer->SetWorldLights(lights, count);
        Perf::Count(Perf::Counter::LightsSelected, std::uint64_t(count));
    }

    void RenderWorldPass(ScenePass pass)
    {
        Perf::Scope scope(pass == ScenePass::Ground  ? Perf::Cpu::RenderGround
                          : pass == ScenePass::World ? Perf::Cpu::RenderWorld
                                                     : Perf::Cpu::RenderEffects);
        const SceneGraph& scene = firstLevel.Scene();
        if (pass == ScenePass::World)
        {
            Perf::Scope shadows(Perf::Cpu::RenderShadow);
            renderer->SetSurfaceData({{0, 0, -1, 0}});
            renderer->DrawScene(scene,
                                pass,
                                [&](const Actor& actor)
                                {
                                    float x, y;
                                    WorldToScreen(actor.WorldPosition(), x, y);
                                    if (actor.shadowWidth <= 0)
                                    {
                                        return;
                                    }
                                    Perf::Count(Perf::Counter::ShadowCasters);
                                    float width = actor.shadowWidth * .42f;
                                    float height = actor.shadowHeight > 0 ? actor.shadowHeight : 38.0f;
                                    float dx = height * .66f, dy = height * .30f;
                                    renderer->SetMaterial(19);
                                    renderer->DrawQuad(x - width,
                                                       y,
                                                       x + width,
                                                       y + 8,
                                                       x + dx + width * .65f,
                                                       y + dy + 10,
                                                       x + dx - width * .65f,
                                                       y + dy,
                                                       .065f,
                                                       .10f,
                                                       .11f,
                                                       .27f);
                                    renderer->DrawEllipse(
                                        x + 3, y + 2, actor.shadowWidth * .72f, 15, .04f, .065f, .07f, .32f);
                                });
            renderer->Flush();
            Perf::Profiler::Get().GpuMark("shadow");
        }
        renderer->DrawScene(scene,
                            pass,
                            [&](const Actor& actor)
                            {
                                float x, y;
                                WorldToScreen(actor.WorldPosition(), x, y);
                                renderer->SetSurfaceData(actor.surfaceData);
                                if (!actor.model.empty())
                                {
                                    renderer->DrawModel(actor.model,
                                                        x,
                                                        y,
                                                        actor.mirrorModel,
                                                        actor.visualDirection,
                                                        firstLevel.HitFlash(actor),
                                                        actor.nextModel,
                                                        actor.poseBlend);
                                }
                                if (pass == ScenePass::World && actor.Id() == huntHintTarget)
                                {
                                    renderer->SetMaterial(0);
                                    const float markerY =
                                        huntHintIsHide ? y - 22 : y - actor.visualHeight - 23;
                                    renderer->DrawSolidDiamond(x, markerY, 12, 16, .07f, .22f, .16f, 1);
                                    renderer->DrawSolidDiamond(x, markerY, 8, 11, .57f, 1, .72f, 1);
                                    Perf::Count(Perf::Counter::HuntHintMarkers);
                                }
                                if (actor.Kind() == ActorKind::Effect)
                                {
                                    DrawEffectActor(actor, x, y);
                                }
                            });
        if (pass == ScenePass::Effects)
        {
            // All burst quads precede all numbers: avoid atlas/font switches for every hit.
            Perf::Scope feedback(Perf::Cpu::HitFeedbackRender);
            for (const Actor* actor : scene.FrameList(ScenePass::Effects))
            {
                const auto* hit = dynamic_cast<const Level::HitImpact*>(actor);
                if (!hit)
                {
                    continue;
                }
                float x, y;
                WorldToScreen(hit->WorldPosition(), x, y);
                const float progress = hit->age / hit->duration;
                const std::wstring damage = L"-" + std::to_wstring(hit->damage);
                DrawText(x - renderer->TextWidth(damage.c_str(), fontDC, fontHandle) * .5f,
                         y - 17 - progress * 32,
                         damage.c_str(),
                         1,
                         hit->incoming ? .55f : .93f,
                         hit->incoming ? .42f : .62f,
                         std::pow(1 - progress, .7f));
                Perf::Count(Perf::Counter::HitNumbersDrawn);
            }
        }
        renderer->Flush();
        Perf::Profiler::Get().GpuMark(pass == ScenePass::Ground  ? "ground"
                                      : pass == ScenePass::World ? "world"
                                                                 : "effects");
    }

    void TryInteract()
    {
        Perf::Scope scope(Perf::Cpu::Interaction);
        if (!firstLevel.Player().IsActive())
        {
            return;
        }
        const Actor* target = firstLevel.Scene().Find(interactionTarget);
        if (target && target->Kind() == ActorKind::Loot)
        {
            if (firstLevel.PickUp(interactionTarget))
            {
                gameAudio.Play(Audio::Cue::Loot);
            }
            else
            {
                firstLevel.message =
                    L"\uc804\ub9ac\ud488\uc5d0 \ub2e4\uc2dc \uac00\uae4c\uc774 \uac00\uc790.";
                firstLevel.messageTime = 5;
            }
            return;
        }
        harbor.Talk(interactionTarget);
    }

    bool SameRouteTile(const Vec3& first, const Vec3& second)
    {
        return std::floor(first.x) == std::floor(second.x) && std::floor(first.y) == std::floor(second.y);
    }

    bool FollowRoute(const Vec3& player)
    {
        auto& route = navigationRoute;
        if (route.waypoint + 1 < route.points.size() &&
            Distance2D(player, route.points[route.waypoint]) < .30f)
        {
            ++route.waypoint;
        }
        if (SameRouteTile(player, route.points[route.waypoint]) ||
            (route.waypoint > 0 && SameRouteTile(player, route.points[route.waypoint - 1])))
        {
            return true;
        }

        const size_t end = (std::min)(route.points.size(), route.waypoint + 8);
        for (size_t i = route.waypoint + 1; i < end; ++i)
        {
            if (SameRouteTile(player, route.points[i]))
            {
                route.waypoint = i;
                return true;
            }
        }
        return false;
    }

    void SetWaypointVillage(int village)
    {
        if (waypointVillage != village)
        {
            waypointVillage = village;
            navigationRoute = {};
        }
    }

    void UpdateHuntHint()
    {
        huntHintTarget = InvalidActorId;
        huntHintIsHide = false;
        if (frameGuide.step != Harbor::GatherHides || !frameGuide.ready || introVisible)
        {
            return;
        }

        Perf::Scope scope(Perf::Cpu::HuntHint);
        const Vec3 player = PlayerPosition();
        float nearest = 9.0f;
        const auto consider = [&](const Actor& actor)
        {
            Perf::Count(Perf::Counter::HuntHintCandidates);
            const Vec3 position = actor.WorldPosition();
            const float distance = Distance2D(player, position);
            if (distance < nearest && actor.IsVisible() && firstLevel.ClearLine(player, position))
            {
                nearest = distance;
                huntHintTarget = actor.Id();
            }
        };
        for (const auto* drop : firstLevel.Drops())
        {
            if (drop->kind == Level::LootKind::Hide)
            {
                consider(*drop);
            }
        }
        if (huntHintTarget)
        {
            huntHintIsHide = true;
            return;
        }
        for (const auto* enemy : firstLevel.Enemies())
        {
            if (enemy->health > 0 && enemy->kind == 0)
            {
                consider(*enemy);
            }
        }
    }

    void UpdateNavigationRoute(float dt)
    {
        frameGuide = harbor.Guide();
        UpdateHuntHint();
        const Vec3 player = PlayerPosition();
        if (waypointVillage >= 0 && !worldMap)
        {
            const Vec3 market = WorldLayout::VillageMarket(waypointVillage);
            if (Distance2D(player, market) < 1.5f && firstLevel.ClearLine(player, market))
            {
                SetWaypointVillage(-1);
            }
        }

        auto& route = navigationRoute;
        route.visible = false;
        route.refreshIn = (std::max)(0.0f, route.refreshIn - dt);
        const Actor* goal = firstLevel.Scene().Find(frameGuide.target);
        const bool personal = waypointVillage >= 0;
        if (introVisible || (!personal && (!goal || frameGuide.ready)))
        {
            route.target = InvalidActorId;
            route.points.clear();
            return;
        }

        const Vec3 destination =
            personal ? WorldLayout::VillageMarket(waypointVillage) : goal->WorldPosition();
        const ActorId target = personal ? InvalidActorId : goal->Id();
        const auto revision = firstLevel.MapRevision();
        const bool changed = route.target != target || route.revision != revision;
        if (!changed && SameRouteTile(destination, route.destination))
        {
            if (!route.points.empty() && FollowRoute(player))
            {
                route.visible = true;
                Perf::Count(Perf::Counter::QuestRouteReused);
                return;
            }
            if (route.points.empty() && SameRouteTile(player, route.start))
            {
                return;
            }
        }
        if (!changed && route.refreshIn > 0)
        {
            return;
        }

        route.target = target;
        route.revision = revision;
        route.start = player;
        route.destination = destination;
        route.refreshIn = .40f;
        route.waypoint = 0;
        Perf::Count(Perf::Counter::QuestRouteSearches);
        route.points = firstLevel.FindPath(player, destination, Level::PathPurpose::Quest);
        route.visible = !route.points.empty();
        if (route.visible)
        {
            FollowRoute(player);
        }
        else
        {
            Perf::Count(Perf::Counter::QuestRouteFailures);
        }
    }

    struct VillageMapLabel
    {
        float markerX;
        float markerY;
        float x;
        float y;
        float width;
    };

    VillageMapLabel VillageLabel(int village)
    {
        constexpr float extent = Renderer::WorldMapExtent;
        constexpr float left = WorldMapCenterX - extent * .5f;
        constexpr float top = WorldMapCenterY - extent * .5f;
        constexpr float scale = extent / MapSize;
        const Vec3 market = WorldLayout::VillageMarket(village);
        const float markerX = left + market.x * scale;
        const float markerY = top + market.y * scale;
        const float width = renderer->TextWidth(WorldLayout::VillageName(village), fontDC, fontHandle) + 14;
        const float x = std::clamp(markerX, left + width * .5f + 1, left + extent - width * .5f - 1);
        const float y = (std::max)(top + 15, markerY - 24);
        return {markerX, markerY, x, y, width};
    }

    void RenderMiniMap(bool wholeWorld)
    {
        Perf::Scope scope(Perf::Cpu::MiniMap);
        const float cx = wholeWorld ? WorldMapCenterX : 1150, cy = wholeWorld ? WorldMapCenterY : 163;
        const float extent = wholeWorld ? Renderer::WorldMapExtent : 208;
        const int span = wholeWorld ? MapSize : 64;
        const int originX =
            wholeWorld
                ? 0
                : (std::max)(0, (std::min)(MapSize - span, int(PlayerPosition().x) / 8 * 8 - span / 2));
        const int originY =
            wholeWorld
                ? 0
                : (std::max)(0, (std::min)(MapSize - span, int(PlayerPosition().y) / 8 * 8 - span / 2));
        const float scale = extent / static_cast<float>(span);
        const float left = cx - extent * .5f, top = cy - extent * .5f;
        const bool personal = waypointVillage >= 0;
        renderer->SetMaterial(0);
        if (wholeWorld)
        {
            renderer->DrawSolidRect(640, 400, 1280, 800, .015f, .025f, .03f, .65f);
            renderer->DrawSolidRect(640, 408, 940, 616, .45f, .38f, .25f, 1);
            renderer->DrawSolidRect(640, 408, 936, 612, .055f, .085f, .09f, 1);
        }
        else
        {
            renderer->DrawSolidRect(cx, 164, Renderer::MiniMapWidth, 300, .16f, .21f, .18f, .98f);
        }

        // Each view retains its terrain texture when the other view is opened.
        const std::uint64_t revision =
            firstLevel.MapRevision() ^ (std::uint64_t(originX) << 48) ^ (std::uint64_t(originY) << 40);
        renderer->DrawMiniMapLayer(revision,
                                   cx,
                                   cy,
                                   wholeWorld,
                                   [&]()
                                   {
                                       renderer->DrawSolidRect(cx, cy, extent, extent, .67f, .72f, .51f, 1);
                                       const int stride = wholeWorld ? 2 : 1;
                                       for (int y = originY; y < originY + span; y += stride)
                                       {
                                           for (int x = originX; x < originX + span; x += stride)
                                           {
                                               bool water = false, road = false, blocked = false;
                                               for (int sy = 0; sy < stride; ++sy)
                                               {
                                                   for (int sx = 0; sx < stride; ++sx)
                                                   {
                                                       const auto& tile = firstLevel.At(x + sx, y + sy);
                                                       water = water || tile.terrain == Level::Terrain::Water;
                                                       road = road || tile.terrain == Level::Terrain::Road;
                                                       blocked = blocked || tile.blocked;
                                                   }
                                               }
                                               renderer->DrawSolidRect(
                                                   left + (x - originX + stride * .5f) * scale,
                                                   top + (y - originY + stride * .5f) * scale,
                                                   stride * scale + .1f,
                                                   stride * scale + .1f,
                                                   road      ? .82f
                                                   : water   ? .26f
                                                   : blocked ? .38f
                                                             : .61f,
                                                   road      ? .71f
                                                   : water   ? .56f
                                                   : blocked ? .49f
                                                             : .70f,
                                                   road      ? .48f
                                                   : water   ? .72f
                                                   : blocked ? .31f
                                                             : .46f,
                                                   1);
                                           }
                                       }
                                   });
        if (navigationRoute.visible)
        {
            const auto& points = navigationRoute.points;
            const size_t stride = wholeWorld ? 4 : 1;
            const float size = wholeWorld ? 3.5f : 3.0f;
            const float radius = size * .5f;
            for (size_t i = navigationRoute.waypoint; i < points.size(); ++i)
            {
                const auto& p = points[i];
                const bool corner = i > 0 && i + 1 < points.size() && points[i - 1].x != points[i + 1].x &&
                                    points[i - 1].y != points[i + 1].y;
                if (i % stride != 0 && i != navigationRoute.waypoint && !corner)
                {
                    continue;
                }
                const float x = left + (p.x - originX) * scale;
                const float y = top + (p.y - originY) * scale;
                if (x >= left + radius && x <= left + extent - radius && y >= top + radius &&
                    y <= top + extent - radius)
                {
                    renderer->DrawEllipse(
                        x, y, size, size, personal ? .83f : .14f, personal ? .55f : .90f, 1, 1);
                    Perf::Count(Perf::Counter::QuestRouteDots);
                }
            }
        }
        auto marker = [&](const Vec3& p, float r, float g, float b, float size, bool edge)
        {
            float x = left + (p.x - originX) * scale;
            float y = top + (p.y - originY) * scale;
            if (!edge && (x < left || x > left + extent || y < top || y > top + extent))
            {
                return;
            }
            x = (std::max)(left + size, (std::min)(left + extent - size, x));
            y = (std::max)(top + size, (std::min)(top + extent - size, y));
            renderer->DrawEllipse(x, y, size + 3, size + 3, .14f, .18f, .12f, 1);
            renderer->DrawEllipse(x, y, size, size, r, g, b, 1);
        };
        for (ActorId id : harbor.LandmarkIds())
        {
            const auto* site = dynamic_cast<const Harbor::Landmark*>(firstLevel.Scene().Find(id));
            if (site)
            {
                const bool raiderCamp = site->site == 7;
                if (!wholeWorld || raiderCamp)
                {
                    marker(site->WorldPosition(),
                           raiderCamp ? 1.0f : .9f,
                           raiderCamp ? .2f : .73f,
                           raiderCamp ? .15f : .42f,
                           6,
                           false);
                }
            }
        }
        if (!wholeWorld)
        {
            if (const Actor* parcel = firstLevel.Scene().Find(harbor.GingilParcelSite());
                parcel && parcel->IsVisible())
            {
                marker(parcel->WorldPosition(), .37f, .87f, .69f, 5, false);
            }
        }
        if (wholeWorld)
        {
            for (int village = 0; village < WorldLayout::VillageCount; ++village)
            {
                const Vec3 market = WorldLayout::VillageMarket(village);
                const wchar_t* name = WorldLayout::VillageName(village);
                const VillageMapLabel label = VillageLabel(village);
                const bool selected = village == waypointVillage;
                marker(market, selected ? .83f : .73f, .56f, selected ? 1 : .32f, 8, false);
                renderer->DrawSolidRect(label.x,
                                        label.y,
                                        label.width,
                                        VillageLabelHeight,
                                        selected ? .25f : .04f,
                                        .06f,
                                        selected ? .32f : .07f,
                                        .96f);
                DrawText(label.x - label.width * .5f + 7, label.y + 5, name);
            }
        }
        else
        {
            for (const Npc* npc : firstLevel.Scene().Actors<Npc>(ActorKind::Npc))
            {
                if (npc->health > 0)
                {
                    const bool raider = npc->job == Harbor::Job::Raider;
                    marker(npc->WorldPosition(), raider ? 1.0f : .3f, raider ? .2f : .45f, .2f, 3, false);
                }
            }
            for (const auto* enemy : firstLevel.Enemies())
            {
                if (enemy->health > 0 && Distance2D(enemy->WorldPosition(), PlayerPosition()) < 25)
                {
                    marker(enemy->WorldPosition(), .9f, .28f, .15f, 3, false);
                }
            }
        }
        if (const Actor* goal = firstLevel.Scene().Find(frameGuide.target))
        {
            marker(goal->WorldPosition(), 1, .85f, .15f, 8 + std::sin(elapsed * 4), true);
        }
        if (personal && !wholeWorld)
        {
            marker(WorldLayout::VillageMarket(waypointVillage), .83f, .55f, 1, 7, true);
        }
        if (const Actor* hunt = wholeWorld ? nullptr : firstLevel.Scene().Find(huntHintTarget))
        {
            marker(hunt->WorldPosition(), .57f, 1, .72f, 5, false);
            Perf::Count(Perf::Counter::HuntHintMarkers);
        }
        marker(PlayerPosition(), 1, 1, 1, 6, true);
        if (wholeWorld)
        {
            DrawText(795, 157, L"\uc804\uccb4 \uc9c0\ub3c4", .97f, .89f, .67f);
            DrawText(795, 213, L"\uc758\ub8b0 \ubaa9\uc801\uc9c0", .78f, .81f, .76f);
            DrawText(795, 242, frameGuide.destination.c_str());
            DrawText(795, 319, L"\ud770\uc0c9 \u00b7 \ub098\uc758 \uc704\uce58", 1, 1, 1);
            DrawText(795, 346, L"\uae08\ube5b \u00b7 \uc758\ub8b0 \ubaa9\ud45c", 1, .85f, .45f);
            DrawText(795,
                     373,
                     personal ? L"\ubcf4\ub77c\uc0c9 \u00b7 \ub0b4\uac00 \uace0\ub978 \uae38"
                              : L"\ud558\ub298\uc0c9 \u00b7 \uc758\ub8b0\ub85c \uac00\ub294 \uae38",
                     personal ? .83f : .54f,
                     personal ? .55f : .91f,
                     1);
            DrawText(
                795, 400, L"\ubd89\uc740\uc0c9 \u00b7 \uc57d\ud0c8\uc790 \uc57c\uc601\uc9c0", 1, .53f, .44f);
            DrawText(795,
                     471,
                     L"\ub9c8\uc744\uc744 \ub20c\ub7ec \uae38 \ud45c\uc2dc\ud558\uae30",
                     .91f,
                     .86f,
                     .72f);
            if (personal)
            {
                const auto& goods = Harbor::VillageMarketGoods[waypointVillage];
                DrawText(795, 501, WorldLayout::VillageName(waypointVillage), .89f, .69f, 1);
                DrawText(795, 525, goods.description, .82f, .85f, .75f);
                const std::wstring prices = L"\ud68c\ubcf5\uc57d " + std::to_wstring(goods.potionPrice) +
                                            L"\ub0e5 / \uac00\uc8fd \ub9e4\uc785 " +
                                            std::to_wstring(goods.hidePrice) + L"\ub0e5";
                DrawText(795, 549, prices.c_str(), .82f, .85f, .75f);
                const std::wstring meal =
                    std::wstring(goods.meal) + L" " + std::to_wstring(goods.mealPrice) + L"\ub0e5";
                DrawText(795, 573, meal.c_str(), .82f, .85f, .75f);
                renderer->DrawSolidRect(ClearWaypointX,
                                        ClearWaypointY,
                                        ClearWaypointWidth,
                                        ClearWaypointHeight,
                                        .25f,
                                        .15f,
                                        .33f,
                                        1);
                DrawText(808, 623, L"\ub0b4 \uae38 \ud45c\uc2dc \uc9c0\uc6b0\uae30", .96f, .87f, 1);
            }
            DrawText(795, 681, L"M / ESC \ub2eb\uae30", .78f, .81f, .76f);
            return;
        }

        DrawText(1040, 38, L"\uc8fc\ubcc0 \uc9c0\ub3c4 64x64 [M]", .97f, .89f, .67f);
        DrawText(1040, 290, L"\uae08\ube5b \ubaa9\ud45c / \ud770\uc0c9 \ub098", .97f, .9f, .7f);
        DrawText(1040,
                 313,
                 huntHintTarget
                     ? L"\uc5f0\ub450\uc0c9 \ud45c\uc2dd \u00b7 \uc0ac\uc2b4 \ub610\ub294 \uac00\uc8fd"
                 : personal ? L"\ubcf4\ub77c\uc0c9 \uc810 \u00b7 \ub0b4\uac00 \uace0\ub978 \uae38"
                 : navigationRoute.visible ? L"\ud558\ub298\uc0c9 \uc810 \u00b7 \uac78\uc5b4\uac08 \uae38"
                                           : L"\uc804\uccb4 \uc6d4\ub4dc \uc911 \uc77c\ubd80",
                 .83f,
                 .87f,
                 .71f);
    }

    float DrawWrapped(float x, float y, const std::wstring& text, float width, int maxLines = 2)
    {
        Perf::Scope scope(Perf::Cpu::Text);
        // Use actual cached glyph advances and a bounded line budget, not approximate Korean column counts.
        std::wstring line;
        float used = 0;
        int lines = 0;
        for (size_t i = 0; i < text.size(); ++i)
        {
            wchar_t ch = text[i];
            float advance = ch == L'\n' ? 0 : renderer->TextAdvance(ch, fontDC, fontHandle);
            if (ch == L'\n' || used + advance > width)
            {
                if (lines + 1 == maxLines)
                {
                    while (!line.empty() &&
                           renderer->TextWidth((line + L"...").c_str(), fontDC, fontHandle) > width)
                    {
                        line.pop_back();
                    }
                    line += L"...";
                    DrawText(x, y, line.c_str());
                    return float(lines + 1) * TextLineHeight;
                }
                DrawText(x, y, line.c_str());
                y += TextLineHeight;
                ++lines;
                line.clear();
                used = 0;
                if (ch == L'\n')
                {
                    continue;
                }
            }
            line += ch;
            used += advance;
        }
        if (!line.empty())
        {
            DrawText(x, y, line.c_str());
            ++lines;
        }
        return float(lines) * TextLineHeight;
    }

    std::wstring RouteDirections()
    {
        const Vec3 player = PlayerPosition();
        const Vec3& next = navigationRoute.points[navigationRoute.waypoint];
        const float dx = ((next.x - player.x) - (next.y - player.y)) * TileWidth * .5f;
        const float dy = ((next.x - player.x) + (next.y - player.y)) * TileHeight * .5f;
        std::wstring direction;
        if (std::abs(dx) > std::abs(dy) * 2)
        {
            direction = dx < 0 ? L"A \uc67c\ucabd" : L"D \uc624\ub978\ucabd";
        }
        else if (std::abs(dy) > std::abs(dx) * 2)
        {
            direction = dy < 0 ? L"W \uc704\ucabd" : L"S \uc544\ub798\ucabd";
        }
        else
        {
            direction =
                dy < 0 ? (dx < 0 ? L"W+A \uc67c\ucabd \uc704" : L"W+D \uc624\ub978\ucabd \uc704")
                       : (dx < 0 ? L"S+A \uc67c\ucabd \uc544\ub798" : L"S+D \uc624\ub978\ucabd \uc544\ub798");
        }
        const float remaining =
            Distance2D(player, next) + float(navigationRoute.points.size() - 1 - navigationRoute.waypoint);
        return L"\ub2e4\uc74c \ubc29\ud5a5 " + direction + L" \u00b7 \ub0a8\uc740 \uae38 \uc57d " +
               std::to_wstring(int(std::ceil(remaining))) + L"\ud0c0\uc77c";
    }

    std::wstring TravelHint(const Harbor::ObjectiveGuide& guide)
    {
        const Actor* target = firstLevel.Scene().Find(guide.target);
        if (!target)
        {
            return L"\ud070\uae38\uc744 \ub530\ub77c \uc8fc\ubcc0\uc744 \ud0d0\ud5d8\ud558\uc790.";
        }
        if (guide.ready)
        {
            if (guide.step == Harbor::GatherHides)
            {
                if (huntHintTarget)
                {
                    return huntHintIsHide
                               ? L"\uc5f0\ub450\uc0c9 \ud45c\uc2dd\uc740 \ub5a8\uc5b4\uc9c4 \uac00\uc8fd \u00b7 \uac00\uae4c\uc774\uc11c E\ub85c \uc90d\uae30"
                               : L"\uc5f0\ub450\uc0c9 \ud45c\uc2dd\uc740 \uc0ac\uc2b4 \u00b7 \uac00\uae4c\uc774\uc11c SPACE\ub85c \uacf5\uaca9";
                }
                return L"\ud070\uae38\uc744 \ub530\ub77c \uc194\ubc14\ub78c \ucabd\uc73c\ub85c \uac78\uc73c\uba70 \uc0ac\uc2b4\uc744 \ucc3e\uc544\ubcf4\uc790.";
            }
            return guide.interactionKey ? L"\ub3c4\ucc29\ud588\ub2e4. " + guide.action : guide.action;
        }
        const Vec3 player = PlayerPosition(), destination = target->WorldPosition();
        const bool waitingForRepair = guide.step == Harbor::OpenSluice && !guide.interactionKey;
        if ((SameRouteTile(player, destination) || waitingForRepair) &&
            Distance2D(destination, player) < 1.8f && firstLevel.ClearLine(player, destination))
        {
            if (waitingForRepair)
            {
                return guide.action;
            }
            return L"\uc870\uae08\ub9cc \ub354 \uac00\uae4c\uc774 \uac00\uc790. " + guide.action;
        }
        if (waypointVillage >= 0)
        {
            return L"M\uc5d0\uc11c \ub0b4 \uae38 \ud45c\uc2dc\ub97c \uc9c0\uc6b0\uba74 \uc758\ub8b0 \uae38\uc774 \ub2e4\uc2dc \ubcf4\uc778\ub2e4.";
        }
        if (!navigationRoute.visible)
        {
            return L"M\uc73c\ub85c \uc9c0\ub3c4\ub97c \ubcf4\uace0 \ud070\uae38 \ucabd\uc73c\ub85c \uc6c0\uc9c1\uc5ec \ubcf4\uc790.";
        }
        return RouteDirections() + L" \u00b7 \uc9c0\ub3c4 \ud558\ub298\uc0c9 \uc810";
    }

    std::wstring WaypointHint()
    {
        const std::wstring village = WorldLayout::VillageName(waypointVillage);
        return village + L" \u00b7 " +
               (navigationRoute.visible
                    ? RouteDirections()
                    : L"\uae38\uc774 \uc548 \ubcf4\uc774\uba74 \uac00\uae4c\uc6b4 \ud070\uae38\ub85c \uc62e\uaca8 \ubcf4\uc790.");
    }

    void DrawQuestTracker()
    {
        const auto& guide = frameGuide;
        renderer->SetMaterial(0);
        renderer->DrawSolidRect(390, 166, QuestPanelWidth, QuestPanelHeight, .035f, .055f, .06f, .94f);
        DrawText(32, 142, L"\uc9c0\uae08 \ud560 \uc77c \u00b7 H \uc790\uc138\ud788", 1, .83f, .4f);
        DrawWrapped(32, 164, guide.action, 716, 1);
        DrawWrapped(32, 188, waypointVillage >= 0 ? WaypointHint() : TravelHint(guide), 716, 1);
        if (guide.ready && guide.interactionKey && firstLevel.CanInteract())
        {
            renderer->DrawSolidRect(701, 138, 94, 24, .22f, .36f, .18f, 1);
            std::wstring key = L"[";
            key += wchar_t(guide.interactionKey);
            key += L"] \ub204\ub974\uae30";
            DrawText(662, 144, key.c_str(), 1, .94f, .55f);
        }
    }

    void DrawTitleButton(float top, const wchar_t* label, bool selected)
    {
        const float centerX = TitleLeft + TitleMenuWidth * .5f;
        const float centerY = top + TitleButtonHeight * .5f;
        renderer->DrawSolidRect(centerX,
                                centerY,
                                TitleMenuWidth,
                                TitleButtonHeight,
                                selected ? .49f : .25f,
                                selected ? .39f : .27f,
                                .20f,
                                1);
        renderer->DrawSolidRect(centerX,
                                centerY,
                                TitleMenuWidth - 2,
                                TitleButtonHeight - 2,
                                selected ? .145f : .052f,
                                selected ? .134f : .069f,
                                .073f,
                                .98f);
        if (selected)
        {
            renderer->DrawSolidRect(TitleLeft + 2, centerY, 4, TitleButtonHeight, .77f, .60f, .32f, 1);
        }
        DrawText(TitleLeft + 18, top + 30, label, selected ? .99f : .83f, .85f, .67f);
    }

    void DrawTitleScreen()
    {
        renderer->SetMaterial(0);
        renderer->DrawSolidRect(640, 400, 1280, 800, .015f, .028f, .047f, .30f);
        renderer->DrawSolidRect(200, 400, 400, 800, .021f, .031f, .039f, .91f);
        for (int i = 0; i < 16; ++i)
        {
            const float blend = 1 - (float(i) + .5f) / 16;
            renderer->DrawSolidRect(
                411 + 22 * float(i), 400, 22, 800, .021f, .031f, .039f, .91f * blend * blend);
        }
        renderer->DrawSolidRect(640, 22, 1280, 44, .016f, .022f, .028f, .87f);
        renderer->DrawSolidRect(640, 778, 1280, 44, .016f, .022f, .028f, .87f);
        renderer->DrawSolidRect(640, 44, 1280, 1, .54f, .46f, .31f, .35f);
        renderer->DrawSolidRect(640, 756, 1280, 1, .54f, .46f, .31f, .35f);
        DrawText(TitleLeft, 158, L"\ud574\ub3d9\uad6d \u00b7 \ubb34\uc5f0\ud56d", .72f, .69f, .54f);
        if (titleFont.Handle())
        {
            renderer->DrawText(
                TitleLeft, 239, GameTitle, .98f, .90f, .72f, titleFont.Context(), titleFont.Handle(), 1);
        }
        else
        {
            DrawText(TitleLeft, 219, GameTitle, .98f, .90f, .72f);
        }
        renderer->DrawSolidRect(TitleLeft + 154, 277, 308, 1, .59f, .47f, .29f, .84f);

        if (titleSettings)
        {
            DrawText(TitleLeft, 323, L"\uc18c\ub9ac \uc124\uc815", .97f, .87f, .68f);
            const std::array values{gameAudio.MusicVolume(), gameAudio.EffectsVolume()};
            const wchar_t* labels[] = {L"\uc74c\uc545 \ubcfc\ub968", L"\ud6a8\uacfc\uc74c \ubcfc\ub968"};
            for (int i = 0; i < int(values.size()); ++i)
            {
                const float y = VolumeTop + float(i) * VolumeStride;
                const float fill = VolumeTrackWidth * float(values[size_t(i)]) / 100;
                const bool selected = i == titleSelection;
                const auto number = std::to_wstring(values[size_t(i)]) + L"%";
                DrawText(TitleLeft, y + 13, labels[i], selected ? 1.0f : .83f, .88f, .71f);
                DrawText(TitleLeft + TitleMenuWidth - renderer->TextWidth(number.c_str(), fontDC, fontHandle),
                         y + 13,
                         number.c_str(),
                         .88f,
                         .81f,
                         .64f);
                renderer->DrawSolidRect(VolumeTrackLeft + VolumeTrackWidth * .5f,
                                        y + 38,
                                        VolumeTrackWidth,
                                        4,
                                        .29f,
                                        .29f,
                                        .25f,
                                        1);
                if (fill > 0)
                {
                    renderer->DrawSolidRect(
                        VolumeTrackLeft + fill * .5f, y + 38, fill, 4, .71f, .56f, .33f, 1);
                }
                renderer->DrawSolidDiamond(
                    VolumeTrackLeft + fill, y + 38, 11, 17, selected ? 1.0f : .76f, .75f, .45f, 1);
            }
            DrawTitleButton(SettingsBackTop, L"\ub3cc\uc544\uac00\uae30", titleSelection == 2);
            DrawText(TitleLeft,
                     634,
                     L"\u2190 / \u2192 \ubcfc\ub968 \uc870\uc808 \u00b7 ESC \ub3cc\uc544\uac00\uae30",
                     .72f,
                     .76f,
                     .72f);
        }
        else
        {
            for (int i = 0; i < int(TitleMenuLabels.size()); ++i)
            {
                DrawTitleButton(TitleMenuTop + float(i) * TitleButtonStride,
                                TitleMenuLabels[size_t(i)],
                                i == titleSelection);
            }
            DrawWrapped(TitleLeft, 618, checkpointNotice, TitleMenuWidth + 15, 2);
        }
        if (gameAudio.Muted())
        {
            DrawText(TitleLeft, 784, L"F8 \u00b7 \uc804\uccb4 \uc74c\uc18c\uac70 \uc911", .82f, .73f, .55f);
        }
    }

    void DrawStoryIntro()
    {
        const wchar_t* titles[] = {L"\uc81c1\uc77c \uc0c8\ubcbd \u00b7 \ubb34\uc5f0\ud56d",
                                   L"\ube44\uac00 \uadf8\uce5c \uc7a5\ud130",
                                   L"\uac00\uc8fd \ub124 \uc7a5"};
        const wchar_t* stories[] = {
            L"\uccad\ud608\ubcd1\uc774 \ubc88\uc9c4 \ub4a4 \uc57d\uac12\uc740 \uc62c\ub790\uace0 \uc77c\uac10\uc740 \uc904\uc5c8\ub2e4. \ubb34\uc5f0\ud56d\uc5d0 \ub3c4\ucc29\ud55c \ub2f9\uc2e0\ub3c4 \uc57d\uac12\uacfc \ub07c\ub2c8\ub97c \ubc8c \uc77c\uc774 \ud544\uc694\ud558\ub2e4.",
            L"\ubc24\uc0c8 \ube44\uac00 \uc3df\uc544\uc84c\ub2e4. \uc7a5\ud130 \uc0ac\ub78c\ub4e4\uc740 \uc816\uc740 \ud3ec\ub300\ub97c \ud587\ubcd5\uc5d0 \ub110\uace0, \uc57d \uc0c1\uc790\ub97c \ub9c8\ub978 \uc218\ub808\ub85c \uc62e\uae34\ub2e4. \uc9d0\uafbc \ud558\ub098\uac00 \ub04a\uc5b4\uc9c4 \ub048\uc744 \ub4e4\uace0 \uc7a5\ud130 \uac8c\uc2dc\ud310 \uc55e\uc73c\ub85c \uac04\ub2e4.",
            L"\uac8c\uc2dc\ud310\uc5d0 \uc0c8 \uc77c\uac10\uc774 \ubd99\uc5c8\ub2e4. \uc57d \uc0c1\uc790\ub97c \ubb36\uc744 \uac00\uc8fd\uc744 \ub124 \uc7a5 \uac00\uc838\uc624\uba74 \ud488\uc0af\uc744 \uc900\ub2e4. \uba3c\uc800 \uac00\uae4c\uc774 \uac00\uc11c \ubb34\uc2a8 \uc77c\uc778\uc9c0 \uc77d\uc5b4 \ubcf4\uc790."};
        renderer->SetMaterial(0);
        renderer->DrawSolidRect(640, 400, 1280, 800, .015f, .025f, .025f, .60f);
        renderer->DrawSolidRect(640, 390, HelpPanelWidth, HelpPanelHeight, .055f, .085f, .075f, 1);
        DrawText(304, 244, titles[introPage], 1, .83f, .45f);
        DrawWrapped(304, 286, stories[introPage], 672, 9);
        std::wstring page = std::to_wstring(introPage + 1) + L" / 3";
        DrawText(930, 244, page.c_str());
        DrawWrapped(304, 482, checkpointNotice, 672, 1);
        DrawText(
            304, 514, L"F9 \u00b7 \uc800\uc7a5\ud55c \uac8c\uc784 \uc774\uc5b4\ud558\uae30", .86f, .9f, .75f);
        DrawText(
            304,
            548,
            introPage < 2
                ? L"ENTER: \ub2e4\uc74c \uc774\uc57c\uae30 \u00b7 H: \ubc14\ub85c \uc2dc\uc791"
                : L"ENTER: \uc7a5\ud130 \uac8c\uc2dc\ud310\uc73c\ub85c \u00b7 H: \ubc14\ub85c \uc2dc\uc791",
            .86f,
            .9f,
            .75f);
    }

    float DialogueChoiceTop(size_t index)
    {
        return DialogueRowTop + float(index) * TextLineHeight;
    }

    void DrawChapterSummary(const Harbor::DialoguePage& page)
    {
        renderer->SetMaterial(0);
        renderer->DrawSolidRect(640, 400, 1280, 800, .015f, .025f, .025f, .62f);
        renderer->DrawSolidRect(640, 400, HelpPanelWidth + 4, HelpPanelHeight + 4, .47f, .38f, .24f, 1);
        renderer->DrawSolidRect(640, 400, HelpPanelWidth, HelpPanelHeight, .055f, .085f, .075f, 1);
        renderer->DrawSolidRect(640, 310, 672, 1, .39f, .34f, .24f, 1);
        DrawText(304, 260, L"1\uc7a5 \uc644\ub8cc", 1, .83f, .45f);
        DrawText(304, 288, page.speaker.c_str());
        DrawWrapped(304, 343, page.text, 672, 7);

        renderer->DrawSolidRect(ChapterContinueLeft + ChapterContinueWidth * .5f,
                                ChapterContinueTop + ChapterContinueHeight * .5f,
                                ChapterContinueWidth,
                                ChapterContinueHeight,
                                .13f,
                                .23f,
                                .22f,
                                1);
        DrawText(ChapterContinueLeft + 12,
                 ChapterContinueTop + 24,
                 L"\uc790\uc720 \ud0d0\ud5d8 \uc774\uc5b4\uac00\uae30 [ENTER / E]",
                 .93f,
                 .91f,
                 .75f);
        DrawText(586, ChapterContinueTop + 24, L"ESC \ub2eb\uae30", .76f, .8f, .75f);
    }

    void DrawDialogue()
    {
        const auto& dialogue = harbor.Conversation();
        if (!dialogue.Active())
        {
            return;
        }
        const auto& page = dialogue.DisplayedPage();
        if (dialogue.chapterSummary)
        {
            DrawChapterSummary(page);
            return;
        }
        const bool reviewing = dialogue.reviewDepth > 0;
        renderer->SetMaterial(0);
        renderer->DrawSolidRect(430, 624, 820, 176, .035f, .055f, .06f, .98f);
        const std::wstring speaker =
            reviewing ? page.speaker + L" \u00b7 \uc9c0\ub09c \ub300\uc0ac" : page.speaker;
        DrawText(32, 558, speaker.c_str(), 1, .83f, .45f);
        if (dialogue.HasPreviousPage())
        {
            renderer->DrawSolidRect(DialoguePreviousLeft + DialoguePreviousWidth * .5f,
                                    DialoguePreviousTop + DialoguePreviousHeight * .5f,
                                    DialoguePreviousWidth,
                                    DialoguePreviousHeight,
                                    .13f,
                                    .23f,
                                    .22f,
                                    1);
            DrawText(DialoguePreviousLeft + 8,
                     DialoguePreviousTop + 18,
                     L"\uc774\uc804 \ub300\uc0ac [\u2190]",
                     .86f,
                     .9f,
                     .75f);
        }
        DrawWrapped(32, 584, page.text, 796, 3);
        if (reviewing || page.choices.empty())
        {
            const wchar_t* next = dialogue.page + 1 < dialogue.pages.size()
                                      ? L"\ub2e4\uc74c \ub300\uc0ac [E / ENTER]"
                                      : L"\ub300\ud654 \ub9c8\uce58\uae30 [E / ENTER]";
            if (reviewing)
            {
                next = dialogue.reviewDepth == 1 ? L"\ud604\uc7ac \ub300\uc0ac [E / ENTER]"
                                                 : L"\ub2e4\uc74c \uae30\ub85d [E / ENTER]";
            }
            renderer->DrawSolidRect(DialogueRowLeft + DialogueNextWidth * .5f,
                                    DialogueNextTop + DialogueNextHeight * .5f,
                                    DialogueNextWidth,
                                    DialogueNextHeight,
                                    .13f,
                                    .23f,
                                    .22f,
                                    1);
            DrawText(DialogueRowLeft + 8, DialogueNextTop + 18, next, .86f, .9f, .75f);
            DrawText(296, DialogueNextTop + 18, L"ESC \ub2eb\uae30", .72f, .8f, .76f);
        }
        else
        {
            for (size_t i = 0; i < page.choices.size() && i < DialogueChoiceLimit; ++i)
            {
                const float top = DialogueChoiceTop(i);
                renderer->DrawSolidRect(DialogueRowLeft + DialogueRowWidth * .5f,
                                        top + DialogueRowHeight * .5f,
                                        DialogueRowWidth,
                                        DialogueRowHeight,
                                        .09f,
                                        .16f,
                                        .16f,
                                        1);
                const std::wstring choice = std::to_wstring(i + 1) + L". " + page.choices[i].text;
                DrawWrapped(DialogueRowLeft + 8, top + 16, choice, DialogueRowWidth - 16, 1);
            }
            DrawText(32,
                     708,
                     L"\ud074\ub9ad / \uc22b\uc790 \ud0a4 \uc120\ud0dd \u00b7 ESC \ub2eb\uae30",
                     .86f,
                     .9f,
                     .75f);
        }
    }

    void DrawGuideHelp()
    {
        if (!helpVisible)
        {
            return;
        }
        if (introVisible)
        {
            DrawStoryIntro();
            return;
        }
        const auto& guide = frameGuide;
        renderer->SetMaterial(0);
        renderer->DrawSolidRect(640, 400, 1280, 800, .015f, .025f, .025f, .60f);
        renderer->DrawSolidRect(640, 390, HelpPanelWidth, HelpPanelHeight, .055f, .085f, .075f, 1);
        DrawText(304,
                 244,
                 guide.step == Harbor::TakeHideJob
                     ? L"\ubb34\uc5f0\ud56d\uc5d0 \ub3c4\ucc29\ud588\ub2e4"
                     : L"\uc9c0\uae08 \ubb34\uc5c7\uc744 \ud558\uba74 \ub420\uae4c?",
                 1,
                 .83f,
                 .45f);
        DrawWrapped(304, 276, guide.reason, 672, 2);
        if (guide.step == Harbor::TakeHideJob)
        {
            DrawWrapped(304,
                        338,
                        L"\uccab \ubaa9\ud45c: " + guide.destination + L" \ucc3e\uc544\uac00\uae30",
                        672,
                        1);
            DrawWrapped(
                304,
                370,
                L"1. WASD\ub85c \uc774\ub984\uc774 \uc801\ud78c \uae08\ube5b \ud45c\uc2dd\uc744 \ub530\ub77c\uac00\uc138\uc694.",
                672,
                1);
            DrawWrapped(
                304,
                400,
                L"2. \uac00\uae4c\uc774 \uac00\uba74 \ud45c\uc2dc\ub418\ub294 \ud589\ub3d9\uc744 \ud558\uc138\uc694: " +
                    guide.action,
                672,
                1);
            DrawWrapped(
                304,
                440,
                L"\ub300\ud654\ub294 E / ENTER\ub85c \ub118\uae30\uace0 \uc22b\uc790 \ud0a4\ub85c \ub2f5\ud558\uc138\uc694. \uc218\ub77d\ud558\uae30 \uc804\uc5d0\ub294 \uc758\ub8b0\uac00 \uc2dc\uc791\ub418\uc9c0 \uc54a\uc2b5\ub2c8\ub2e4.",
                672,
                2);
        }
        else if (guide.step == Harbor::DecideLedger)
        {
            DrawWrapped(
                304,
                338,
                L"\uacf5\uac1c [\uc7a5\ud130 R \u2192 1] \u00b7 \ub3c4\ud558\ub97c \ubcf8 \uc0ac\ub78c\uc744 \ucc3e\uc744 \uc218 \uc788\ub2e4. \uc625\ubd84\uc740 \uc57d\uc744 \ube7c\ub3cc\ub838\ub2e4\ub294 \uc758\uc2ec\uc744 \ubc1b\uc744 \uc218 \uc788\ub2e4.",
                672,
                2);
            DrawWrapped(
                304,
                386,
                L"\uad00\uccad [\uc138\ub77c\ud2b8 \uacc1 T] \u00b7 30\ub0e5. \uc6d0\ubcf8\uc744 \uad00\uccad \uae30\ub85d\uacfc \ub300\uc870\ud55c\ub2e4. \ud604\uc7a5\uc740 \ub9c9\ud788\uace0 \uacf5\uac1c \uc2dc\uc810\uc740 \uad00\uccad\uc774 \uc815\ud55c\ub2e4.",
                672,
                2);
            DrawWrapped(
                304,
                434,
                L"\ud310\ub9e4 [\uc774\uc548 \uacc1 T] \u00b7 40\ub0e5. \uc6d0\ubcf8\uc740 \ubd80\ub450 \uc0c1\ud68c\ub85c \uac04\ub2e4. \uc0c1\ud68c\uac00 \uc625\ubd84\uc5d0\uac8c \uc61b \uc57d\uac12\uc744 \ubb3c\uc744 \uc218\ub3c4 \uc788\ub2e4.",
                672,
                2);
            DrawWrapped(
                304,
                482,
                L"J\uc5d0\uc11c \ub124 \uc0ac\ub78c\uc758 \uc774\uc57c\uae30\ub97c \ub2e4\uc2dc \uc77d\uc744 \uc218 \uc788\ub2e4.",
                672,
                2);
        }
        else
        {
            DrawWrapped(304, 338, L"\ucc3e\uc544\uac08 \uacf3: " + guide.destination, 672, 1);
            DrawWrapped(304, 370, L"\ud574\uc57c \ud560 \ud589\ub3d9: " + guide.action, 672, 2);
            DrawWrapped(304, 420, TravelHint(guide), 672, 2);
            DrawWrapped(
                304,
                474,
                L"\uae08\ube5b \ud45c\uc2dc\ub294 \uc9c0\uae08 \ucc3e\uc744 \ub300\uc0c1\uc785\ub2c8\ub2e4. \ub3c4\ucc29\ud558\uba74 \ud654\uba74\uc5d0 \ub204\ub97c \ud0a4\uac00 \ud45c\uc2dc\ub429\ub2c8\ub2e4.",
                672,
                2);
        }
        DrawText(
            304,
            548,
            L"ENTER \ub610\ub294 H: \uac8c\uc784\uc73c\ub85c \u00b7 \uc124\uba85\uc744 \uc77d\ub294 \ub3d9\uc548 \uc2dc\uac04\uc740 \uba48\ucda5\ub2c8\ub2e4.",
            .86f,
            .9f,
            .75f);
    }

    const wchar_t* StrikeMissHint(Level::PlayerStrike strike)
    {
        switch (strike)
        {
        case Level::PlayerStrike::OutOfRange:
            return L"\uce7c\uc774 \ub2ff\uc9c0 \uc54a\uc558\ub2e4. \uc870\uae08 \ub354 \uac00\uae4c\uc774.";
        case Level::PlayerStrike::WrongDirection:
            return L"\uc0c1\ub300\uac00 \uc788\ub294 \ucabd\uc744 \ubcf4\uace0 \ud718\ub458\ub7ec \ubcf4\uc790.";
        case Level::PlayerStrike::Obstructed:
            return L"\uc55e\uc774 \ub9c9\ud614\ub2e4. \uc606\uc73c\ub85c \ub3cc\uc544\uac00\uc790.";
        default:
            return nullptr;
        }
    }

    void DrawHud()
    {
        const auto& stats = firstLevel.stats;
        const int maxHealth = stats.MaxHealth();
        const float healthRatio = float(stats.health) / maxHealth;
        const bool lowHealth = healthRatio <= .30f;
        renderer->SetMaterial(0);
        renderer->DrawSolidRect(510, 61, 980, 102, .035f, .055f, .06f, .94f);
        DrawText(35,
                 38,
                 L"\ubb34\uc5f0\ud56d \u00b7 \ubb3c\uae38 \uc544\ub798\uc758 \uc774\ub984\ub4e4",
                 .92f,
                 .76f,
                 .48f);
        if (lowHealth && !WorldPaused())
        {
            const wchar_t* hint = stats.potions > 0
                                      ? L"\uccb4\ub825 \uc704\ud5d8 \u00b7 [Q] \ud68c\ubcf5\uc57d"
                                      : L"\uccb4\ub825 \uc704\ud5d8 \u00b7 \ud68c\ubcf5\uc57d \uc5c6\uc74c";
            DrawText(490, 38, hint, 1, .64f, .43f);
        }
        DrawText(785, 38, harbor.Clock().c_str(), .84f, .82f, .7f);
        std::wstring status = L"\ub808\ubca8 " + std::to_wstring(stats.level) + L"   \uccb4\ub825 " +
                              std::to_wstring(stats.health) + L"/" + std::to_wstring(maxHealth) +
                              L"   \uacf5\uaca9 " + std::to_wstring(stats.Attack()) + L"   \ubc29\uc5b4 " +
                              std::to_wstring(stats.Defense());
        DrawText(35, 65, status.c_str());
        const float hp = 260.0f * healthRatio;
        renderer->DrawSolidRect(165, 84, 260, 7, .18f, .13f, .12f, 1);
        if (hp > 0)
        {
            renderer->DrawSolidRect(
                35 + hp * .5f, 84, hp, 7, lowHealth ? .97f : .66f, lowHealth ? .43f : .28f, .21f, 1);
        }
        std::wstring xp = L"\uacbd\ud5d8\uce58 " + std::to_wstring(stats.experience) + L"/" +
                          std::to_wstring(stats.RequiredExperience());
        DrawText(325, 95, xp.c_str());
        float xpWidth = stats.level == Level::MaximumLevel
                            ? 260.0f
                            : 260.0f * stats.experience / stats.RequiredExperience();
        renderer->DrawSolidRect(690, 84, 260, 7, .16f, .18f, .17f, 1);
        if (xpWidth > 0)
        {
            renderer->DrawSolidRect(560 + xpWidth * .5f, 84, xpWidth, 7, .45f, .66f, .47f, 1);
        }
        const bool levelUp = firstLevel.HasRecentLevelUp();
        const std::wstring points = stats.points > 0
                                        ? (levelUp ? L"\ub808\ubca8\uc5c5 \u00b7 TAB \ubc30\ubd84 "
                                                   : L"TAB \ub2a5\ub825 \ubc30\ubd84 \u00b7 ") +
                                              std::to_wstring(stats.points) + L"\uc810"
                                        : L"I / TAB \uac00\ubc29";
        DrawText(780, 65, points.c_str(), .97f, levelUp ? .94f : .8f, .49f);

        if (!journalPanel && !harbor.Conversation().Active())
        {
            renderer->DrawSolidRect(390, 583, 740, 54, .035f, .055f, .06f, .93f);
            DrawWrapped(35, 573, harbor.AreaName(), 710, 1);
            if (nearbySiteTarget && !paused && !helpVisible && !statsPanel && !worldMap &&
                !harbor.Trading().Active())
            {
                renderer->DrawSolidRect(990, 583, 420, 38, .035f, .055f, .06f, .93f);
                DrawWrapped(792, 589, harbor.InspectionLabel(nearbySiteTarget), 396, 1);
            }
            const auto* trader = dynamic_cast<const Npc*>(firstLevel.Scene().Find(nearbyTradeTarget));
            if (trader)
            {
                renderer->DrawSolidRect(990, 617, 420, 26, .035f, .055f, .06f, .93f);
                DrawWrapped(792, 622, L"[T] " + trader->name + L" \uac70\ub798", 396, 1);
            }
            if (Npc* npc = harbor.Nearest(2.2f))
            {
                std::wstring info = npc->name + L" \u00b7 " + Harbor::World::ActionLabel(npc->action) +
                                    L"  \uccb4\ub825 " + std::to_wstring(npc->health);
                DrawWrapped(35, 603, info, 710, 1);
            }
            if (firstLevel.messageTime > 0)
            {
                renderer->DrawSolidRect(430, 672, 820, 80, .035f, .05f, .055f, .97f);
                DrawWrapped(32, 650, firstLevel.message, 796, 3);
            }
            if (strikeMissHint && strikeHintTime > 0 && !WorldPaused())
            {
                renderer->DrawSolidRect(1054, 672, 404, 38, .035f, .05f, .055f, .95f);
                DrawWrapped(864, 678, strikeMissHint, 380, 1);
            }
        }
        std::wstring inventory = L"\ud68c\ubcf5\uc57d " + std::to_wstring(stats.potions) +
                                 L"   \uc5fd\uc804 " + std::to_wstring(stats.coins) + L"   \uac00\uc8fd " +
                                 std::to_wstring(stats.hides) + L"   \ucc98\uce58 " +
                                 std::to_wstring(stats.kills);
        DrawWrapped(35, 744, inventory, 950, 1);
        const float dodgeReady = firstLevel.DodgeReadiness();
        DrawText(1015,
                 744,
                 firstLevel.CanDodge() ? L"SHIFT \ud68c\ud53c \uac00\ub2a5"
                                       : L"\ud68c\ud53c \uc900\ube44 \uc911");
        renderer->DrawSolidRect(1192, 737, 96, 5, .16f, .18f, .17f, 1);
        if (dodgeReady > 0)
        {
            const float width = 96 * dodgeReady;
            renderer->DrawSolidRect(1144 + width * .5f, 737, width, 5, .42f, .83f, .94f, 1);
        }
        constexpr float footerMargin = 28;
        constexpr float footerY = 777;
        const float saveHintX =
            ScreenWidth - footerMargin - renderer->TextWidth(SaveShortcutHint, fontDC, fontHandle);
        DrawWrapped(
            footerMargin,
            footerY,
            L"WASD \uc774\ub3d9  SPACE \uacf5\uaca9  SHIFT \ud68c\ud53c  E \ub300\ud654\u00b7\uc90d\uae30  F \uc870\uc0ac  Q \uc57d  H \ub3c4\uc6c0\ub9d0  M \uc9c0\ub3c4  J \uc77c\uc9c0  I \uac00\ubc29  ESC",
            saveHintX - footerMargin - 24,
            1);
        DrawText(saveHintX, footerY, SaveShortcutHint, .97f, .86f, .59f);
    }

    const wchar_t* InventoryName(Inventory::Item item)
    {
        switch (item)
        {
        case Inventory::Item::Potion:
            return L"\ud68c\ubcf5\uc57d";
        case Inventory::Item::Coins:
            return L"\uc5fd\uc804";
        case Inventory::Item::Hide:
            return L"\uac00\uc8fd";
        case Inventory::Item::Ledger:
            return L"\uc61b \uc7a5\ubd80";
        case Inventory::Item::Key:
            return L"\uc218\ubb38 \uc5f4\uc1e0";
        case Inventory::Item::LedgerCopy:
            return L"\uc7a5\ubd80 \uc0ac\ubcf8";
        default:
            return L"\ube48 \uce78";
        }
    }

    std::wstring InventoryDescription(Inventory::Item item, const Level::Stats& stats)
    {
        switch (item)
        {
        case Inventory::Item::Potion:
            return L"\uccb4\ub825\uc744 \ucd5c\ub300 " + std::to_wstring(stats.PotionHealing()) +
                   L" \ud68c\ubcf5\ud574\uc694.";
        case Inventory::Item::Coins:
            return L"\uc7a5\ud130\uc5d0\uc11c \ubb3c\uac74\uc744 \uc0ac\uace0\ud314 \ub54c \uc4f0\ub294 \ub3c8\uc774\uc5d0\uc694.";
        case Inventory::Item::Hide:
            return L"\uc0ac\ub0e5\ud574\uc11c \uc5bb\uc740 \uac00\uc8fd\uc774\uc5d0\uc694. \ub9c8\uc744 \uc0c1\uc778\uc5d0\uac8c \ud314 \uc218 \uc788\uc5b4\uc694.";
        case Inventory::Item::Ledger:
            return L"\ubb34\uc5f0\ud56d\uc758 \uc61b \uc774\ub984\ub4e4\uc774 \uc801\ud600 \uc788\uc5b4\uc694. \ub204\uad6c\uc5d0\uac8c \ub9e1\uae38\uc9c0\ub294 \ub2f9\uc2e0 \ubaab\uc774\uc5d0\uc694.";
        case Inventory::Item::Key:
            return L"\uc61b \uc218\ubb38\uc758 \uc7a0\uae08\uc7a5\uce58\ub97c \uc5ec\ub294 \uc5f4\uc1e0\uc608\uc694. \uc218\ubb38\uc5d0\uc11c F\ub85c \uc870\uc0ac\ud574 \ubcf4\uc138\uc694.";
        case Inventory::Item::LedgerCopy:
            return L"\uc6d0\ubcf8\uc744 \ub118\uaca8\ub3c4 \ub0a8\uaca8 \ub458 \uc218 \uc788\ub294 \uae30\ub85d\uc774\uc5d0\uc694. \uc801\ud78c \uc774\ub984\uc744 \uc78a\uc9c0 \ub9c8\uc138\uc694.";
        default:
            return L"\uc544\uc9c1 \ube44\uc5b4 \uc788\uc5b4\uc694. \uc804\ub9ac\ud488\uc740 \uac00\uae4c\uc774 \ub2e4\uac00\uac00 E\ub85c \ucc59\uae38 \uc218 \uc788\uc5b4\uc694.";
        }
    }

    std::array<Inventory::Stack, Inventory::SlotCount> InventorySlots()
    {
        return Inventory::Snapshot(firstLevel.stats,
                                   harbor.PlayerOwnsLedger(),
                                   harbor.PlayerOwnsKey(),
                                   harbor.PlayerHasLedgerCopy());
    }

    void DrawInventoryIcon(Inventory::Item item, float x, float y)
    {
        if (item == Inventory::Item::Potion)
        {
            renderer->DrawSolidRect(x, y, 22, 29, .30f, .65f, .48f, 1);
            renderer->DrawSolidRect(x, y - 18, 12, 9, .67f, .54f, .33f, 1);
            renderer->DrawSolidRect(x, y + 1, 16, 11, .88f, .86f, .66f, 1);
            renderer->DrawSolidRect(x - 6, y - 5, 3, 13, .75f, .91f, .76f, .8f);
        }
        else if (item == Inventory::Item::Coins)
        {
            renderer->DrawEllipse(x, y, 32, 29, .85f, .62f, .22f, 1);
            renderer->DrawEllipse(x, y, 24, 22, 1, .79f, .34f, 1);
            renderer->DrawSolidRect(x, y, 7, 7, .16f, .19f, .17f, 1);
        }
        else if (item == Inventory::Item::Key)
        {
            renderer->DrawEllipse(x - 9, y - 7, 18, 18, .88f, .72f, .37f, 1);
            renderer->DrawEllipse(x - 9, y - 7, 9, 9, .12f, .17f, .17f, 1);
            renderer->DrawSolidRect(x + 5, y + 1, 23, 5, .88f, .72f, .37f, 1);
            renderer->DrawSolidRect(x + 14, y + 5, 5, 10, .88f, .72f, .37f, 1);
        }
        else if (item == Inventory::Item::Ledger || item == Inventory::Item::LedgerCopy)
        {
            renderer->DrawSolidRect(x, y, 27, 34, .73f, .68f, .48f, 1);
            renderer->DrawSolidRect(x - 11, y, 4, 34, .29f, .39f, .41f, 1);
            for (int line = 0; line < 4; ++line)
            {
                renderer->DrawSolidRect(x + 2, y - 9 + float(line) * 6, 15, 2, .28f, .29f, .24f, 1);
            }
        }
        else if (item == Inventory::Item::Hide)
        {
            renderer->DrawModelPreview("loot2", x, y, 43, 37);
        }
    }

    void DrawStatsPanel()
    {
        if (!statsPanel)
        {
            return;
        }
        Perf::Scope scope(Perf::Cpu::InventoryUI);
        const auto& stats = firstLevel.stats;
        const auto slots = InventorySlots();
        renderer->SetMaterial(0);
        renderer->DrawSolidRect(640, 400, 1280, 800, .015f, .025f, .03f, .72f);
        renderer->DrawSolidRect(640, 420, 1004, 604, .46f, .39f, .25f, 1);
        renderer->DrawSolidRect(640, 420, 1000, 600, .055f, .085f, .09f, .99f);
        renderer->DrawSolidRect(640, 180, 950, 1, .42f, .38f, .26f, 1);
        renderer->DrawSolidRect(300, 440, 274, 490, .035f, .057f, .065f, 1);
        renderer->DrawEllipse(300, 395, 100, 20, .1f, .15f, .15f, 1);
        renderer->DrawModelPreview("hero_idle", 300, 306, 190, 192, 1);
        renderer->DrawSolidRect(300, 464, 214, 10, .18f, .21f, .20f, 1);
        const float hpWidth = 210.0f * stats.health / stats.MaxHealth();
        if (hpWidth > 0)
        {
            renderer->DrawSolidRect(195 + hpWidth * .5f, 464, hpWidth, 6, .62f, .33f, .28f, 1);
        }
        renderer->DrawSolidRect(300, 562, 214, 8, .18f, .21f, .20f, 1);
        const float xpWidth = stats.level == Level::MaximumLevel
                                  ? 210.0f
                                  : 210.0f * stats.experience / stats.RequiredExperience();
        if (xpWidth > 0)
        {
            renderer->DrawSolidRect(195 + xpWidth * .5f, 562, xpWidth, 4, .46f, .62f, .47f, 1);
        }
        for (int index = 0; index < Inventory::SlotCount; ++index)
        {
            const float x = Inventory::GridX + float(index % Inventory::Columns) * Inventory::SlotStride;
            const float y = Inventory::GridY + float(index / Inventory::Columns) * Inventory::SlotStride;
            const bool selected = index == inventorySelection;
            renderer->DrawSolidRect(x + 40,
                                    y + 40,
                                    84,
                                    84,
                                    selected ? .80f : .26f,
                                    selected ? .67f : .31f,
                                    selected ? .37f : .29f,
                                    1);
            renderer->DrawSolidRect(x + 40, y + 40, 80, 80, .075f, .11f, .115f, 1);
            DrawInventoryIcon(slots[size_t(index)].item, x + 40, y + 27);
            Perf::Count(Perf::Counter::InventorySlotsDrawn);
            if (slots[size_t(index)].quantity > 0)
            {
                Perf::Count(Perf::Counter::InventoryStacksDrawn);
            }
        }
        renderer->DrawSolidRect(795, 639, 610, 90, .035f, .057f, .065f, 1);
        renderer->DrawSolidRect(1040, 674, 118, 27, .25f, .34f, .29f, 1);
        for (int attribute = 1; attribute <= Inventory::AttributeCount; ++attribute)
        {
            renderer->DrawSolidRect(Inventory::AttributeLeft + Inventory::AttributeWidth * .5f,
                                    Inventory::AttributeRowTop(attribute) + Inventory::AttributeHeight * .5f,
                                    Inventory::AttributeWidth,
                                    Inventory::AttributeHeight,
                                    .12f,
                                    stats.points > 0 ? .24f : .15f,
                                    .17f,
                                    1);
        }

        // Text follows all icons so the atlas/font texture does not change for every slot.
        DrawText(166, 158, L"\uc18c\uc9c0\ud488\uacfc \ub0b4 \ubab8 \uc0c1\ud0dc", .98f, .83f, .52f);
        DrawText(860, 158, L"I / TAB / ESC  \ub2eb\uae30", .73f, .79f, .76f);
        DrawText(1090, 158, L"X", .98f, .83f, .52f);
        DrawText(
            188, 211, (L"\ub5a0\ub3cc\uc774  \u00b7  \ub808\ubca8 " + std::to_wstring(stats.level)).c_str());
        DrawText(188, 419, L"\uc190\uc5d0 \ub4e0 \uce7c", .72f, .78f, .75f);
        DrawText(
            188,
            451,
            (L"\uccb4\ub825  " + std::to_wstring(stats.health) + L" / " + std::to_wstring(stats.MaxHealth()))
                .c_str());
        DrawText(188, 495, (L"\uacf5\uaca9\ub825  " + std::to_wstring(stats.Attack())).c_str());
        DrawText(188, 520, (L"\ubc29\uc5b4\ub825  " + std::to_wstring(stats.Defense())).c_str());
        DrawText(188,
                 550,
                 (L"\uacbd\ud5d8\uce58  " + std::to_wstring(stats.experience) + L" / " +
                  std::to_wstring(stats.RequiredExperience()))
                     .c_str());
        DrawText(188,
                 592,
                 (L"\ub0a8\uc740 \ub2a5\ub825 \uc810\uc218  " + std::to_wstring(stats.points)).c_str(),
                 .95f,
                 .80f,
                 .46f);
        for (int attribute = 1; attribute <= Inventory::AttributeCount; ++attribute)
        {
            Level::Stats next = stats;
            next.Allocate(attribute);
            const std::wstring label =
                std::to_wstring(attribute) + L"  " + Level::DescribeAttributeChange(stats, next, attribute);
            DrawText(Inventory::AttributeLeft + 8,
                     Inventory::AttributeRowTop(attribute) + 16,
                     label.c_str(),
                     .87f,
                     stats.points > 0 ? .95f : .72f,
                     .69f);
        }
        const std::wstring potionEffect =
            L"\ud68c\ubcf5\uc57d " + std::to_wstring(stats.PotionHealing()) +
            (stats.vitality < Level::Stats::PotionVitalityLimit
                 ? L" \u00b7 \ud65c\ub825\ub2f9 +" + std::to_wstring(Level::Stats::PotionVitalityBonus)
                 : L" \u00b7 \ud6a8\uacfc \uc0c1\ud55c");
        DrawText(188, 700, potionEffect.c_str(), .72f, .79f, .75f);
        DrawText(
            490,
            194,
            L"\uac00\ubc29  \u00b7  \uac19\uc740 \ubb3c\uac74\uc740 \ud55c \uce78\uc5d0 \ubaa8\uc544\uc694.",
            .82f,
            .85f,
            .75f);
        for (int index = 0; index < Inventory::SlotCount; ++index)
        {
            const auto stack = slots[size_t(index)];
            if (stack.quantity <= 0)
            {
                continue;
            }
            const float x = Inventory::GridX + float(index % Inventory::Columns) * Inventory::SlotStride;
            const float y = Inventory::GridY + float(index / Inventory::Columns) * Inventory::SlotStride;
            DrawText(x + 6, y + 58, InventoryName(stack.item), .87f, .88f, .77f);
            const std::wstring count = stack.quantity > 9999 ? L"9999+" : std::to_wstring(stack.quantity);
            DrawText(x + 74 - renderer->TextWidth(count.c_str(), fontDC, fontHandle),
                     y + 75,
                     count.c_str(),
                     1,
                     .84f,
                     .48f);
        }
        const auto selected = slots[size_t(inventorySelection)];
        DrawText(
            502,
            613,
            (std::wstring(InventoryName(selected.item)) + L"  " + std::to_wstring(selected.quantity)).c_str(),
            .98f,
            .84f,
            .52f);
        DrawWrapped(502, 637, InventoryDescription(selected.item, stats), 580, 2);
        DrawText(992,
                 679,
                 selected.item == Inventory::Item::Potion ? L"E / ENTER \uc0ac\uc6a9"
                                                          : L"Q  \ud68c\ubcf5\uc57d",
                 .87f,
                 .91f,
                 .79f);
        if (inventoryActionNote.empty())
        {
            DrawText(
                490,
                705,
                L"\ud074\ub9ad / WASD / \ubc29\ud5a5\ud0a4\ub85c \uc120\ud0dd  \u00b7  \ud68c\ubcf5\uc57d\uc740 Q\ub85c\ub3c4 \ub9c8\uc2e4 \uc218 \uc788\uc5b4\uc694.",
                .72f,
                .79f,
                .75f);
        }
        else
        {
            DrawWrapped(490, 705, inventoryActionNote, 610, 1);
        }
    }

    Inventory::Item TradeIcon(Harbor::TradeAction action)
    {
        switch (action)
        {
        case Harbor::TradeAction::BuyPotion:
            return Inventory::Item::Potion;
        case Harbor::TradeAction::SellHide:
            return Inventory::Item::Hide;
        case Harbor::TradeAction::BuyLedger:
        case Harbor::TradeAction::SellLedger:
            return Inventory::Item::Ledger;
        case Harbor::TradeAction::GiveKey:
            return Inventory::Item::Key;
        default:
            return Inventory::Item::Coins;
        }
    }

    void DrawTradePanel()
    {
        if (!harbor.Trading().Active())
        {
            return;
        }
        Perf::Scope scope(Perf::Cpu::TradeUI);
        const auto offers = harbor.TradeOffers();
        const auto* npc = dynamic_cast<const Npc*>(firstLevel.Scene().Find(harbor.Trading().partner));
        renderer->SetMaterial(0);
        renderer->DrawSolidRect(640, 400, 1280, 800, .015f, .025f, .03f, .65f);
        renderer->DrawSolidRect(640, 410, 944, 584, .46f, .39f, .25f, 1);
        renderer->DrawSolidRect(640, 410, 940, 580, .055f, .085f, .09f, .99f);
        renderer->DrawSolidRect(640, 211, 890, 1, .42f, .38f, .26f, 1);
        renderer->DrawSolidRect(905, 405, 370, 350, .035f, .057f, .065f, 1);
        const int selected = offers.empty() ? -1 : (std::min)(tradeSelection, int(offers.size()) - 1);
        for (size_t i = 0; i < offers.size(); ++i)
        {
            const float y = Shop::RowsY + float(i) * Shop::RowStride;
            renderer->DrawSolidRect(440,
                                    y + 32,
                                    484,
                                    68,
                                    int(i) == selected ? .80f : .26f,
                                    int(i) == selected ? .67f : .31f,
                                    .29f,
                                    1);
            renderer->DrawSolidRect(440, y + 32, 480, 64, .075f, .11f, .115f, 1);
            Perf::Count(Perf::Counter::ShopRowsDrawn);
        }
        for (const auto button : {Shop::Less, Shop::More, Shop::Maximum, Shop::Confirm, Shop::Close})
        {
            const bool confirm = button.y == Shop::Confirm.y;
            const bool enabled = selected >= 0 && offers[size_t(selected)].maximum > 0;
            renderer->DrawSolidRect(button.x + button.width * .5f,
                                    button.y + button.height * .5f,
                                    button.width,
                                    button.height,
                                    confirm && tradeConfirmPending ? .48f : .18f,
                                    enabled ? .31f : .20f,
                                    .24f,
                                    1);
        }
        if (selected >= 0)
        {
            if (offers[size_t(selected)].action == Harbor::TradeAction::BuyMeal)
            {
                renderer->DrawEllipse(905, 314, 46, 25, .39f, .33f, .25f, 1);
                renderer->DrawEllipse(905, 304, 50, 17, .74f, .66f, .48f, 1);
                renderer->DrawEllipse(905, 304, 40, 11, .52f, .32f, .15f, 1);
            }
            else
            {
                DrawInventoryIcon(TradeIcon(offers[size_t(selected)].action), 905, 308);
            }
        }
        DrawText(195,
                 157,
                 (npc ? npc->name + L" \u00b7 \uac70\ub798" : L"\uac70\ub798").c_str(),
                 .98f,
                 .83f,
                 .52f);
        DrawText(1074, 159, L"X");
        DrawText(195,
                 190,
                 (L"\ub0b4 \ub3c8 " + std::to_wstring(firstLevel.stats.coins) +
                  L"\ub0e5    \ud68c\ubcf5\uc57d " + std::to_wstring(firstLevel.stats.potions) +
                  L"\ubcd1    \uac00\uc8fd " + std::to_wstring(firstLevel.stats.hides) + L"\uc7a5")
                     .c_str());
        DrawText(740,
                 190,
                 (L"\uc0c1\ub300\uc758 \ub3c8 " + std::to_wstring(npc ? npc->coins : 0) + L"\ub0e5").c_str());
        const int market = WorldLayout::MarketAt(PlayerPosition());
        if (market >= 0)
        {
            const auto& goods = Harbor::VillageMarketGoods[market];
            const std::wstring marketSummary =
                std::wstring(WorldLayout::VillageName(market)) + L" \u00b7 " + goods.description;
            DrawWrapped(200, 232, marketSummary, Shop::RowWidth, 1);
        }
        for (size_t i = 0; i < offers.size(); ++i)
        {
            const auto& offer = offers[i];
            const float y = Shop::RowsY + float(i) * Shop::RowStride;
            DrawText(213, y + 24, offer.name.c_str(), offer.maximum > 0 ? .96f : .64f, .83f, .65f);
            const std::wstring line =
                (Harbor::IsSale(offer.action) ? L"\ubc1b\ub294 \ub3c8 " : L"\ub0b4\ub294 \ub3c8 ") +
                std::to_wstring(offer.price) + L"\ub0e5 / 1\uac1c    " +
                (Harbor::IsSale(offer.action) ? L"\ub0b4 \ubcf4\uc720 " : L"\uc7ac\uace0 ") +
                std::to_wstring(offer.stock);
            DrawText(213, y + 49, line.c_str(), .72f, .79f, .75f);
        }
        if (selected >= 0)
        {
            const auto& offer = offers[size_t(selected)];
            const int quantity = Shop::Quantity(tradeQuantity, offer.maximum);
            DrawWrapped(740, 260, offer.name, 330, 1);
            DrawWrapped(740, 357, offer.description, 330, 3);
            DrawText(740,
                     435,
                     (L"\uac70\ub798 \uac00\ub2a5 \uc218\ub7c9: " + std::to_wstring(offer.maximum)).c_str());
            if (!offer.unavailable.empty())
            {
                DrawWrapped(740, 463, offer.unavailable, 330, 2);
            }
            const std::wstring total =
                (Harbor::IsSale(offer.action) ? L"\ubc1b\uc744 \ub3c8: " : L"\ub0bc \ub3c8: ") +
                std::to_wstring(offer.price * quantity) + L"\ub0e5";
            DrawText(740, 559, total.c_str(), .98f, .83f, .52f);
            DrawText(837, 517, std::to_wstring(quantity).c_str());
            DrawText(760, 517, L"-");
            DrawText(910, 517, L"+");
            DrawText(990, 517, L"\ucd5c\ub300");
            DrawText(752,
                     611,
                     tradeConfirmPending  ? L"ENTER / \ud074\ub9ad: \uc815\ub9d0 \ub118\uae30\uae30"
                     : offer.maximum <= 0 ? L"\uc9c0\uae08\uc740 \uac70\ub798\ud560 \uc218 \uc5c6\uc74c"
                     : Harbor::IsSale(offer.action)
                         ? L"ENTER / \ud074\ub9ad: \uc120\ud0dd\ud55c \uc218\ub7c9 \ud310\ub9e4"
                     : offer.action == Harbor::TradeAction::GiveKey
                         ? L"ENTER / \ud074\ub9ad: \uc5f4\uc1e0 \ub9e1\uae30\uae30"
                         : L"ENTER / \ud074\ub9ad: \uc120\ud0dd\ud55c \uc218\ub7c9 \uad6c\ub9e4");
        }
        else
        {
            DrawWrapped(
                200,
                274,
                L"\uc9c0\uae08 \uc774 \uc0ac\ub78c\uacfc \uac70\ub798\ud560 \uc218 \uc788\ub294 \ubb3c\uac74\uc774 \uc5c6\ub2e4.",
                470,
                2);
        }
        DrawWrapped(
            195,
            657,
            tradeConfirmPending
                ? L"\uc774 \uc120\ud0dd\uc740 \uc774\uc57c\uae30\uc758 \uc9c4\ud589\uc744 \ubc14\uafbc\ub2e4. \ud55c \ubc88 \ub354 \ud655\uc778\ud558\uba74 \uc6d0\ubcf8\uc774\ub098 \uc5f4\uc1e0\ub97c \ub118\uae34\ub2e4."
                : harbor.Trading().message,
            890,
            1);
        DrawText(
            195,
            685,
            L"W/S\u00b7\u2191/\u2193 \uc120\ud0dd   A/D\u00b7\u2190/\u2192 \uc218\ub7c9   ENTER \uad6c\ub9e4\u00b7\ud310\ub9e4   T / ESC \ub2eb\uae30",
            .72f,
            .79f,
            .75f);
    }

    void BuildJournalRows()
    {
        Perf::Scope scope(Perf::Cpu::Text);
        journalRows.clear();
        for (const auto& entry : harbor.Journal())
        {
            std::wstring row;
            float width = 0;
            for (const wchar_t character : entry)
            {
                const float advance =
                    character == L'\n' ? 0 : renderer->TextAdvance(character, fontDC, fontHandle);
                if (character == L'\n' || (!row.empty() && width + advance > JournalTextWidth))
                {
                    journalRows.push_back(row);
                    row.clear();
                    width = 0;
                }
                if (character != L'\n')
                {
                    row += character;
                    width += advance;
                }
            }
            if (!row.empty())
            {
                journalRows.push_back(row);
            }
        }
    }

    void DrawJournal()
    {
        if (!journalPanel)
        {
            return;
        }
        renderer->DrawSolidRect(510, 496, 980, 442, .03f, .055f, .065f, .98f);
        DrawText(38, 305, L"\uc758\ub8b0 \uc77c\uc9c0", .97f, .86f, .59f);
        const int rowCount = int(journalRows.size());
        const int end = (std::min)(journalFirstRow + JournalVisibleRows, rowCount);
        if (rowCount > JournalVisibleRows)
        {
            const std::wstring range = std::to_wstring(journalFirstRow + 1) + L"\u2013" +
                                       std::to_wstring(end) + L" / " + std::to_wstring(rowCount);
            DrawText(976 - renderer->TextWidth(range.c_str(), fontDC, fontHandle),
                     305,
                     range.c_str(),
                     .8f,
                     .83f,
                     .72f);
        }
        float y = 335;
        for (int row = journalFirstRow; row < end; ++row)
        {
            DrawText(38, y, journalRows[row].c_str());
            y += TextLineHeight;
        }
        DrawText(
            38,
            705,
            L"\u2191 / \u2193 \u00b7 \ub9c8\uc6b0\uc2a4 \ud720 \ub118\uae30\uae30   J / ESC \ub2eb\uae30",
            .8f,
            .83f,
            .72f);
    }

    void DrawPausePanel()
    {
        if (paused)
        {
            renderer->DrawSolidRect(640, 400, 500, 150, .03f, .05f, .06f, .96f);
            DrawText(409, 362, L"\uc77c\uc2dc\uc815\uc9c0 \u00b7 ESC \ub3cc\uc544\uac00\uae30");
            DrawText(409, 390, SaveShortcutHint);
            DrawText(409,
                     416,
                     gameAudio.Muted() ? L"F8 \uc18c\ub9ac \ucf1c\uae30" : L"F8 \uc18c\ub9ac \ub044\uae30");
            DrawWrapped(409, 445, checkpointNotice, 460, 1);
        }
    }

    void DrawLoadConfirmation()
    {
        if (!loadConfirmation)
        {
            return;
        }
        renderer->DrawSolidRect(640, 400, ScreenWidth, ScreenHeight, .015f, .025f, .03f, .70f);
        renderer->DrawSolidRect(640, 400, 624, 222, .45f, .38f, .25f, 1);
        renderer->DrawSolidRect(640, 400, 620, 218, .055f, .085f, .09f, 1);
        DrawText(359,
                 327,
                 L"\uc800\uc7a5\ud55c \uac8c\uc784\uc744 \ubd88\ub7ec\uc62c\uae4c\uc694?",
                 .97f,
                 .86f,
                 .59f);
        DrawText(
            359,
            365,
            L"\ub9c8\uc9c0\ub9c9\uc73c\ub85c \uc800\uc7a5\ud55c \uc2dc\uc810\uc73c\ub85c \ub3cc\uc544\uac11\ub2c8\ub2e4.");
        DrawText(
            359,
            391,
            L"\uadf8 \ub4a4\uc5d0 \uc9c4\ud589\ud55c \ub0b4\uc6a9\uc740 \uc0ac\ub77c\uc9d1\ub2c8\ub2e4.");
        DrawWrapped(359, 439, checkpointNotice, 560, 2);
        DrawText(359, 482, L"ENTER \ubd88\ub7ec\uc624\uae30    ESC \ucde8\uc18c", .78f, .84f, .76f);
    }

    struct LabelBounds
    {
        float left, top, right, bottom;
    };

    std::vector<LabelBounds> worldLabelBounds;

    bool ReserveWorldLabel(float x, float y, float width, float height)
    {
        LabelBounds bounds = {x - width * .5f, y - height * .5f, x + width * .5f, y + height * .5f};
        bool blocked = paused || helpVisible || harbor.Conversation().Active() || harbor.Trading().Active() ||
                       journalPanel || statsPanel || worldMap || bounds.left < 20 || bounds.right > 1000 ||
                       bounds.top < 226 || bounds.bottom > 540;
        for (const auto& other : worldLabelBounds)
        {
            blocked = blocked || (bounds.left < other.right + 4 && bounds.right + 4 > other.left &&
                                  bounds.top < other.bottom + 4 && bounds.bottom + 4 > other.top);
        }
        if (blocked)
        {
            Perf::Count(Perf::Counter::UiLabelsCulled);
            return false;
        }
        worldLabelBounds.push_back(bounds);
        return true;
    }

    bool CompactNpcMarker(const Actor& marker)
    {
        const Actor* target = firstLevel.Scene().Find(marker.ParentId());
        return target && target->Kind() == ActorKind::Npc &&
               Distance2D(target->WorldPosition(), PlayerPosition()) < NpcNameDistance;
    }

    void QuestMarkerPosition(const Actor& marker, float& x, float& y, bool& edge)
    {
        if (CompactNpcMarker(marker))
        {
            const Actor& target = firstLevel.Scene().Get(marker.ParentId());
            WorldToScreen(target.WorldPosition(), x, y);
            y -= target.visualHeight + 30;
            edge = false;
            return;
        }
        WorldToScreen(marker.WorldPosition(), x, y);
        edge = x < 180 || x > 850 || y < 248 || y > 500;
        x = (std::max)(180.0f, (std::min)(850.0f, x));
        y = (std::max)(248.0f, (std::min)(500.0f, y));
    }

    void RenderOverlay()
    {
        Perf::Scope scope(Perf::Cpu::RenderUI);
        renderer->SetSurfaceData({{0, 0, -1, 0}});
        worldLabelBounds.clear();
        const Npc* focusedNpc = titleVisible ? nullptr : harbor.Nearest(NpcNameDistance);
        const ActorId focusedNpcId = focusedNpc ? focusedNpc->Id() : InvalidActorId;
        if (const Actor* marker = firstLevel.Scene().Find(questMarkerId); !titleVisible && marker)
        {
            if (marker->IsVisible())
            {
                float x, y;
                bool edge;
                QuestMarkerPosition(*marker, x, y, edge);
                if (CompactNpcMarker(*marker))
                {
                    worldLabelBounds.push_back({x - 8, y - 8, x + 8, y + 8});
                }
                else
                {
                    worldLabelBounds.push_back({x - 145, y - 17, x + 145, y + 42});
                }
            }
        }
        renderer->DrawScene(
            firstLevel.Scene(),
            ScenePass::Overlay,
            [&](const Actor& actor)
            {
                UiPart part = UiPart(actor.variant);
                if (titleVisible)
                {
                    if (part == UiPart::Title)
                    {
                        DrawTitleScreen();
                    }
                    return;
                }
                if (part == UiPart::QuestMarker)
                {
                    if (paused || helpVisible || harbor.Conversation().Active() ||
                        harbor.Trading().Active() || journalPanel || statsPanel || worldMap)
                    {
                        return;
                    }
                    const Actor* goal = firstLevel.Scene().Find(actor.ParentId());
                    if (!goal)
                    {
                        return;
                    }
                    const auto& guide = frameGuide;
                    float x, y;
                    bool offscreen;
                    QuestMarkerPosition(actor, x, y, offscreen);
                    if (CompactNpcMarker(actor))
                    {
                        // Nearby characters stay unobscured; the tracker/prompt still shows the action.
                        if (y > 236 && y < 530)
                        {
                            renderer->DrawSolidDiamond(x, y, 10, 12, 1, .84f, .35f, 1);
                        }
                        return;
                    }
                    renderer->DrawEllipse(
                        x, y, 24 + std::sin(elapsed * 4) * 4, 24, guide.ready ? .45f : 1.0f, .85f, .16f, .8f);
                    if (offscreen)
                    {
                        const Vec3 p = goal->WorldPosition(), hero = PlayerPosition();
                        float dx = ((p.x - p.y) - (hero.x - hero.y)) * TileWidth * .5f;
                        float dy = ((p.x + p.y) - (hero.x + hero.y)) * TileHeight * .5f;
                        float length = (std::max)(.001f, std::hypot(dx, dy));
                        dx /= length;
                        dy /= length;
                        renderer->DrawQuad(x + dx * 15,
                                           y + dy * 15,
                                           x - dx * 7 - dy * 8,
                                           y - dy * 7 + dx * 8,
                                           x - dx * 7 + dy * 8,
                                           y - dy * 7 - dx * 8,
                                           x + dx * 15,
                                           y + dy * 15,
                                           1,
                                           .9f,
                                           .35f);
                    }
                    else
                    {
                        renderer->DrawSolidDiamond(x, y, 13, 17, 1, .9f, .35f, 1);
                    }
                    std::wstring label = guide.destination;
                    if (guide.ready && guide.interactionKey)
                    {
                        label += L" [";
                        label += wchar_t(guide.interactionKey);
                        label += L"]";
                    }
                    else
                    {
                        label += L" \u00b7 " +
                                 std::to_wstring(
                                     int(std::ceil(Distance2D(goal->WorldPosition(), PlayerPosition())))) +
                                 L"\ud0c0\uc77c";
                    }
                    renderer->DrawSolidRect(x, y + 26, 280, 30, .04f, .06f, .05f, .96f);
                    DrawWrapped(x - 132, y + 32, label, 264, 1);
                    return;
                }
                if (part == UiPart::NpcLabel)
                {
                    const auto* npc = dynamic_cast<const Npc*>(firstLevel.Scene().Find(actor.ParentId()));
                    if (!npc || npc->health <= 0 || npc->Id() != focusedNpcId ||
                        Distance2D(npc->WorldPosition(), PlayerPosition()) >= NpcNameDistance ||
                        npc->Id() == frameGuide.target)
                    {
                        return;
                    }
                    float x, y;
                    WorldToScreen(actor.WorldPosition(), x, y);
                    float width = renderer->TextWidth(npc->name.c_str(), fontDC, fontHandle) + 16;
                    if (ReserveWorldLabel(x, y, width, 24))
                    {
                        bool danger = npc->job == Harbor::Job::Raider;
                        renderer->DrawSolidRect(x, y, width, 24, .035f, .055f, .06f, .92f);
                        DrawText(x - width * .5f + 8,
                                 y + 5,
                                 npc->name.c_str(),
                                 danger ? 1.0f : .9f,
                                 danger ? .42f : .88f,
                                 danger ? .32f : .67f);
                    }
                    return;
                }
                if (part == UiPart::SiteLabel)
                {
                    const auto* site =
                        dynamic_cast<const Harbor::Landmark*>(firstLevel.Scene().Find(actor.ParentId()));
                    float x, y;
                    WorldToScreen(actor.WorldPosition(), x, y);
                    if (site && Distance2D(site->WorldPosition(), PlayerPosition()) < 9)
                    {
                        float width = (std::min)(
                            300.0f, renderer->TextWidth(site->label.c_str(), fontDC, fontHandle) + 16);
                        if (ReserveWorldLabel(x, y, width, 28))
                        {
                            renderer->DrawSolidRect(x, y, width, 28, .04f, .06f, .07f, .92f);
                            DrawWrapped(x - width * .5f + 8, y + 6, site->label, width - 16, 1);
                        }
                    }
                    return;
                }
                if (part == UiPart::Prompt)
                {
                    const Actor* owner = firstLevel.Scene().Find(actor.ParentId());
                    if (!owner)
                    {
                        return;
                    }
                    float x, y;
                    WorldToScreen(actor.WorldPosition(), x, y);
                    if (!ReserveWorldLabel(x, y, 170, 30))
                    {
                        return;
                    }
                    renderer->DrawSolidRect(x, y, 170, 30, .04f, .06f, .07f, .96f);
                    if (const auto* drop = dynamic_cast<const Level::Loot*>(owner))
                    {
                        DrawWrapped(
                            x - 76, y + 6, L"[E] " + Level::DescribeLoot(drop->kind, drop->amount), 152, 1);
                        return;
                    }
                    const Npc* npc = dynamic_cast<const Npc*>(owner);
                    const wchar_t* promptText = npc && npc->health <= 0 ? L"E \uc720\ud488 \ucc59\uae30\uae30"
                                                                        : L"E \ub9d0 \uac78\uae30";
                    DrawText(x - 76, y + 6, promptText, 1, .84f, .43f);
                    return;
                }

                Vec3 origin = actor.WorldPosition();
                uiOriginX = origin.x;
                uiOriginY = origin.y;
                renderer->SetScreenOffset(uiOriginX, uiOriginY);
                switch (part)
                {
                case UiPart::Hud:
                    DrawHud();
                    break;
                case UiPart::Dialogue:
                    DrawDialogue();
                    break;
                case UiPart::GuideHelp:
                    DrawGuideHelp();
                    break;
                case UiPart::QuestTracker:
                    DrawQuestTracker();
                    break;
                case UiPart::MiniMap:
                    if (!worldMap)
                    {
                        RenderMiniMap(false);
                    }
                    break;
                case UiPart::WorldMap:
                    if (worldMap)
                    {
                        RenderMiniMap(true);
                    }
                    break;
                case UiPart::Stats:
                    DrawStatsPanel();
                    break;
                case UiPart::Trade:
                    DrawTradePanel();
                    break;
                case UiPart::Journal:
                    DrawJournal();
                    break;
                case UiPart::Pause:
                    DrawPausePanel();
                    break;
                case UiPart::Checkpoint:
                    DrawLoadConfirmation();
                    break;
                default:
                    break;
                }
                renderer->SetScreenOffset(0, 0);
                uiOriginX = uiOriginY = 0;
            });
        renderer->FinishOverlay();
    }

    void ClearGameplayInput(bool keepTradeKeys = false)
    {
        const bool tradeHeld = keys['t'], escapeHeld = keys[27];
        interactionPressed = potionPressed = tradePressed = sitePressed = revealPressed = false;
        dodgeInput.reset();
        queuedDodge.reset();
        titleClick.reset();
        titleMovePressed = titleVolumePressed = 0;
        titleConfirmPressed = titleBackPressed = false;
        dialogueClickPressed = false;
        dialoguePreviousPressed = false;
        journalTogglePressed = false;
        journalScrollPressed = 0;
        worldMapTogglePressed = false;
        worldMapClickPressed = false;
        attributePressed = 0;
        inventoryTogglePressed = inventoryClosePressed = inventoryUsePressed = inventoryClickPressed = false;
        inventoryMovePressed = 0;
        tradeClosePressed = tradeConfirmPressed = tradeClickPressed = false;
        tradeMovePressed = tradeQuantityPressed = 0;
        std::fill(std::begin(keys), std::end(keys), false);
        if (keepTradeKeys)
        {
            keys['t'] = tradeHeld;
            keys[27] = escapeHeld;
        }
    }

    bool WorldPaused()
    {
        return journalPanel || paused || helpVisible || statsPanel || harbor.Conversation().Active() ||
               harbor.Trading().Active() || worldMap || loadConfirmation || titleVisible;
    }

    void UsePotion()
    {
        if (firstLevel.UsePotion())
        {
            gameAudio.Play(Audio::Cue::Potion);
        }
    }

    void UpdateInventoryInput()
    {
        Perf::Scope scope(Perf::Cpu::InventoryInput);
        inventorySelection = Inventory::MoveSelection(inventorySelection, inventoryMovePressed);
        if (inventoryClickPressed)
        {
            const Vec3 origin = firstLevel.Scene().Get(inventoryPanelId).WorldPosition();
            const float clickX = inventoryClickX - origin.x, clickY = inventoryClickY - origin.y;
            const int slot = Inventory::HitSlot(clickX, clickY);
            if (slot >= 0)
            {
                inventorySelection = slot;
            }
            const int clickedAttribute = Inventory::HitAttribute(clickX, clickY);
            if (!attributePressed && clickedAttribute)
            {
                attributePressed = clickedAttribute;
            }
            if (clickX >= 1070 && clickX <= 1120 && clickY >= 135 && clickY <= 170)
            {
                inventoryClosePressed = true;
            }
            if (clickX >= 981 && clickX <= 1099 && clickY >= 660 && clickY <= 688)
            {
                potionPressed = true;
            }
        }
        const auto slots = InventorySlots();
        if (potionPressed ||
            (inventoryUsePressed && slots[size_t(inventorySelection)].item == Inventory::Item::Potion))
        {
            UsePotion();
            inventoryActionNote = firstLevel.message;
        }
        if (attributePressed)
        {
            firstLevel.Allocate(attributePressed);
            inventoryActionNote = firstLevel.message;
        }
        inventoryMovePressed = attributePressed = 0;
        inventoryClickPressed = inventoryUsePressed = potionPressed = false;
    }

    void UpdateTradeInput()
    {
        Perf::Scope scope(Perf::Cpu::TradeInput);
        if (tradeClosePressed)
        {
            harbor.EndTrade();
            tradeConfirmPending = false;
            ClearGameplayInput(true);
            return;
        }
        auto offers = harbor.TradeOffers();
        auto select = [&](int row)
        {
            if (!offers.empty())
            {
                tradeSelection = (std::max)(0, (std::min)(row, int(offers.size()) - 1));
                tradeQuantity = 1;
                tradeConfirmPending = false;
            }
        };
        if (tradeMovePressed)
        {
            select(tradeSelection + tradeMovePressed);
        }
        if (tradeClickPressed)
        {
            const Vec3 origin = firstLevel.Scene().Get(tradePanelId).WorldPosition();
            const float x = tradeClickX - origin.x, y = tradeClickY - origin.y;
            if (Shop::Close.Contains(x, y))
            {
                harbor.EndTrade();
                tradeConfirmPending = false;
                ClearGameplayInput(true);
                return;
            }
            const int row = Shop::RowAt(x, y, int(offers.size()));
            if (row >= 0)
            {
                select(row);
            }
            if (Shop::Less.Contains(x, y))
            {
                tradeQuantityPressed = -1;
            }
            if (Shop::More.Contains(x, y))
            {
                tradeQuantityPressed = 1;
            }
            if (Shop::Maximum.Contains(x, y))
            {
                tradeQuantityPressed = Shop::QuantityLimit;
            }
            if (Shop::Confirm.Contains(x, y))
            {
                tradeConfirmPressed = true;
            }
        }
        if (!offers.empty())
        {
            tradeSelection = (std::max)(0, (std::min)(tradeSelection, int(offers.size()) - 1));
            const auto& offer = offers[size_t(tradeSelection)];
            if (tradeQuantityPressed)
            {
                tradeQuantity = Shop::Quantity(tradeQuantity + tradeQuantityPressed, offer.maximum);
                tradeConfirmPending = false;
            }
            tradeQuantity = Shop::Quantity(tradeQuantity, offer.maximum);
            if (tradeConfirmPressed)
            {
                if (offer.maximum > 0 && Harbor::NeedsTradeConfirmation(offer.action) && !tradeConfirmPending)
                {
                    tradeConfirmPending = true;
                }
                else
                {
                    if (harbor.ExecuteTrade(offer.action, tradeQuantity))
                    {
                        gameAudio.Play(Audio::Cue::Trade);
                    }
                    tradeConfirmPending = false;
                    tradeQuantity = 1;
                }
            }
        }
        tradeClosePressed = tradeConfirmPressed = tradeClickPressed = false;
        tradeMovePressed = tradeQuantityPressed = 0;
    }

    void UpdateWorldMapInput()
    {
        if (!worldMapClickPressed)
        {
            return;
        }
        worldMapClickPressed = false;
        const Vec3 origin = firstLevel.Scene().Get(worldMapPanelId).WorldPosition();
        const float x = worldMapClickX - origin.x, y = worldMapClickY - origin.y;
        if (waypointVillage >= 0 && std::abs(x - ClearWaypointX) <= ClearWaypointWidth * .5f &&
            std::abs(y - ClearWaypointY) <= ClearWaypointHeight * .5f)
        {
            SetWaypointVillage(-1);
            return;
        }
        for (int village = 0; village < WorldLayout::VillageCount; ++village)
        {
            const VillageMapLabel label = VillageLabel(village);
            const bool onLabel = std::abs(x - label.x) <= label.width * .5f &&
                                 std::abs(y - label.y) <= VillageLabelHeight * .5f;
            const bool onMarker = std::hypot(x - label.markerX, y - label.markerY) <= 10;
            if (onLabel || onMarker)
            {
                SetWaypointVillage(village);
                return;
            }
        }
    }

    void UpdateCheckpoint(CheckpointRequest request)
    {
        if (request == CheckpointRequest::CancelLoad)
        {
            loadConfirmation = false;
            checkpointNotice.clear();
            ClearGameplayInput();
            return;
        }
        const bool confirmingLoad = request == CheckpointRequest::ConfirmLoad;
        if (loadConfirmation != confirmingLoad || harbor.Conversation().Active() ||
            harbor.Trading().Active() || statsPanel)
        {
            return;
        }
        if (request == CheckpointRequest::Load && !introVisible)
        {
            loadConfirmation = true;
            checkpointNotice.clear();
            ClearGameplayInput();
            return;
        }
        const bool saving = request == CheckpointRequest::Save;
        if (saving && introVisible)
        {
            checkpointNotice =
                L"\uac8c\uc784\uc744 \uc2dc\uc791\ud55c \ub4a4 F5\ub85c \uc800\uc7a5\ud560 \uc218 \uc788\ub2e4.";
            return;
        }
        const auto result = saving ? GameSave::Save(firstLevel, harbor) : GameSave::Load(firstLevel, harbor);
        switch (result)
        {
        case GameSave::Result::Success:
            if (!saving)
            {
                loadConfirmation = false;
                titleVisible = false;
                InitializeSceneActors();
                paused = helpVisible = introVisible = journalPanel = statsPanel = false;
                worldMap = false;
                waypointVillage = -1;
                navigationRoute = {};
                strikeHintTime = 0;
                inventorySelection = 0;
                tradeConfirmPending = false;
                previousTime = std::chrono::steady_clock::now();
            }
            checkpointNotice = saving
                                   ? L"\uac8c\uc784\uc744 \uc800\uc7a5\ud588\ub2e4."
                                   : L"\uc800\uc7a5\ud55c \uac8c\uc784\uc5d0\uc11c \uc774\uc5b4\ud55c\ub2e4.";
            break;
        case GameSave::Result::Missing:
            checkpointNotice = L"\uc800\uc7a5\ub41c \uac8c\uc784\uc774 \uc5c6\ub2e4.";
            break;
        case GameSave::Result::Invalid:
            checkpointNotice =
                saving
                    ? L"\ud604\uc7ac \uc0c1\ud0dc\ub97c \uc800\uc7a5\ud558\uc9c0 \ubabb\ud588\ub2e4."
                    : L"\uc800\uc7a5 \ud30c\uc77c\uc774 \uc190\uc0c1\ub410\uac70\ub098 \ubc84\uc804\uc774 \ub2e4\ub974\ub2e4.";
            break;
        case GameSave::Result::IoError:
            checkpointNotice =
                L"\uc800\uc7a5 \ud30c\uc77c\uc5d0 \uc811\uadfc\ud558\uc9c0 \ubabb\ud588\ub2e4.";
            break;
        }
        if (!loadConfirmation)
        {
            firstLevel.message = checkpointNotice;
            firstLevel.messageTime = 5;
        }
        ClearGameplayInput();
    }

    void SetTitleVolume(int channel, int value)
    {
        const int music = gameAudio.MusicVolume();
        const int effects = gameAudio.EffectsVolume();
        value = std::clamp(value, 0, 100);
        if (value == (channel == 0 ? music : effects))
        {
            return;
        }
        gameAudio.SetVolumes(channel == 0 ? value : music, channel == 1 ? value : effects);
        volumesChanged = true;
        if (channel == 1)
        {
            gameAudio.Play(Audio::Cue::Dialogue);
        }
    }

    void LeaveTitleSettings()
    {
        if (volumesChanged && gameAudio.SaveVolumes())
        {
            volumesChanged = false;
        }
        titleSettings = false;
        titleSelection = int(TitleMenuItem::Settings);
        ClearGameplayInput();
    }

    void UpdateTitle(float dt)
    {
        titleElapsed += dt;
        const auto click = std::exchange(titleClick, std::nullopt);
        const int move = std::exchange(titleMovePressed, 0);
        const int adjust = std::exchange(titleVolumePressed, 0);
        bool activate = std::exchange(titleConfirmPressed, false);
        const bool back = std::exchange(titleBackPressed, false);
        const int count = titleSettings ? 3 : int(TitleMenuItem::Count);
        titleSelection = (titleSelection + move + count) % count;
        if (click && (*click)[0] >= TitleLeft && (*click)[0] < TitleLeft + TitleMenuWidth)
        {
            const float y = (*click)[1];
            const float first = titleSettings ? SettingsBackTop : TitleMenuTop;
            for (int i = 0; i < (titleSettings ? 1 : count); ++i)
            {
                const float top = first + float(i) * TitleButtonStride;
                if (y >= top && y < top + TitleButtonHeight)
                {
                    titleSelection = titleSettings ? 2 : i;
                    activate = true;
                    break;
                }
            }
            if (titleSettings)
            {
                for (int i = 0; i < 2; ++i)
                {
                    const float top = VolumeTop + float(i) * VolumeStride;
                    if (y >= top + 20 && y < top + 60)
                    {
                        titleSelection = i;
                        const float position = ((*click)[0] - VolumeTrackLeft) / VolumeTrackWidth;
                        SetTitleVolume(i, int(std::lround(position * 100)));
                        break;
                    }
                }
            }
        }

        if (titleSettings)
        {
            if (back || (activate && titleSelection == 2))
            {
                LeaveTitleSettings();
            }
            else if (adjust && titleSelection < 2)
            {
                const int current = titleSelection == 0 ? gameAudio.MusicVolume() : gameAudio.EffectsVolume();
                SetTitleVolume(titleSelection, current + adjust * 5);
            }
            return;
        }
        if (!activate)
        {
            return;
        }
        switch (TitleMenuItem(titleSelection))
        {
        case TitleMenuItem::NewGame:
            titleVisible = false;
            checkpointNotice.clear();
            ClearGameplayInput();
            break;
        case TitleMenuItem::Continue:
            UpdateCheckpoint(CheckpointRequest::Load);
            break;
        case TitleMenuItem::Settings:
            titleSettings = true;
            titleSelection = 0;
            ClearGameplayInput();
            break;
        case TitleMenuItem::Exit:
            glfwSetWindowShouldClose(gameWindow, GLFW_TRUE);
            break;
        case TitleMenuItem::Count:
            break;
        }
    }

    void ReadDialogueClick()
    {
        if (!dialogueClickPressed || dialogueClosePressed || dialoguePreviousPressed ||
            dialogueChoicePressed >= 0 || dialogueNextPressed)
        {
            return;
        }

        const auto& dialogue = harbor.Conversation();
        const auto& page = dialogue.DisplayedPage();
        const Vec3 origin = firstLevel.Scene().Get(dialoguePanelId).WorldPosition();
        const float x = dialogueClickX - origin.x, y = dialogueClickY - origin.y;
        if (dialogue.chapterSummary)
        {
            dialogueNextPressed = x >= ChapterContinueLeft &&
                                  x < ChapterContinueLeft + ChapterContinueWidth && y >= ChapterContinueTop &&
                                  y < ChapterContinueTop + ChapterContinueHeight;
            return;
        }
        if (dialogue.HasPreviousPage() && x >= DialoguePreviousLeft &&
            x < DialoguePreviousLeft + DialoguePreviousWidth && y >= DialoguePreviousTop &&
            y < DialoguePreviousTop + DialoguePreviousHeight)
        {
            dialoguePreviousPressed = true;
            return;
        }
        if (dialogue.reviewDepth > 0 || page.choices.empty())
        {
            dialogueNextPressed = x >= DialogueRowLeft && x < DialogueRowLeft + DialogueNextWidth &&
                                  y >= DialogueNextTop && y < DialogueNextTop + DialogueNextHeight;
            return;
        }
        if (x < DialogueRowLeft || x >= DialogueRowLeft + DialogueRowWidth)
        {
            return;
        }
        for (size_t i = 0; i < page.choices.size() && i < DialogueChoiceLimit; ++i)
        {
            const float top = DialogueChoiceTop(i);
            if (y >= top && y < top + DialogueRowHeight)
            {
                dialogueChoicePressed = int(i);
                return;
            }
        }
    }

    void Update(float dt)
    {
        Perf::Scope scope(Perf::Cpu::Update);
        if (std::exchange(audioTogglePressed, false))
        {
            gameAudio.ToggleMute();
        }
        const auto requestedDodge = std::exchange(dodgeInput, std::nullopt);
        if (WorldPaused())
        {
            queuedDodge.reset();
        }
        if (titleVisible)
        {
            UpdateTitle(dt);
            return;
        }
        if (checkpointRequest != CheckpointRequest::None)
        {
            const auto request = checkpointRequest;
            checkpointRequest = CheckpointRequest::None;
            UpdateCheckpoint(request);
            UpdatePromptActor();
            return;
        }
        if (loadConfirmation)
        {
            return;
        }
        if (harbor.Trading().Active())
        {
            UpdateTradeInput();
            UpdatePromptActor();
            return;
        }
        if (harbor.Conversation().Active())
        {
            ReadDialogueClick();
            dialogueClickPressed = false;
            if (dialogueClosePressed)
            {
                harbor.EndDialogue();
            }
            else if (dialoguePreviousPressed)
            {
                harbor.ReviewPreviousDialoguePage();
            }
            else if (dialogueChoicePressed >= 0)
            {
                harbor.ChooseDialogue(size_t(dialogueChoicePressed));
            }
            else if (dialogueNextPressed)
            {
                harbor.AdvanceDialogue();
            }
            dialogueClosePressed = dialogueNextPressed = dialoguePreviousPressed = false;
            dialogueChoicePressed = -1;
            interactionPressed = potionPressed = tradePressed = sitePressed = revealPressed = false;
            attributePressed = 0;
            if (!harbor.Conversation().Active())
            {
                ClearGameplayInput();
            }
            UpdatePromptActor();
            return;
        }
        if (helpPressed)
        {
            helpVisible = true;
            introVisible = false;
            helpPressed = false;
            journalPanel = statsPanel = false;
        }
        if (inventoryTogglePressed || inventoryClosePressed)
        {
            statsPanel = inventoryClosePressed || paused || helpVisible ? false : !statsPanel;
            inventoryActionNote.clear();
            journalPanel = false;
            ClearGameplayInput();
        }
        if (helpVisible && (continueHelpPressed || skipIntroPressed))
        {
            if (introVisible && continueHelpPressed && !skipIntroPressed && introPage < 2)
            {
                ++introPage;
            }
            else
            {
                helpVisible = introVisible = false;
            }
            continueHelpPressed = skipIntroPressed = false;
            ClearGameplayInput();
            UpdatePromptActor();
            return;
        }
        if (statsPanel && !paused && !helpVisible)
        {
            UpdateInventoryInput();
            UpdatePromptActor();
            return;
        }
        if (journalTogglePressed && !paused && !helpVisible)
        {
            journalPanel = !journalPanel;
            if (journalPanel)
            {
                journalFirstRow = 0;
                BuildJournalRows();
            }
            ClearGameplayInput();
            UpdatePromptActor();
            return;
        }
        if (journalPanel)
        {
            const int last = (std::max)(0, int(journalRows.size()) - JournalVisibleRows);
            journalFirstRow = std::clamp(journalFirstRow + journalScrollPressed, 0, last);
            journalScrollPressed = 0;
            return;
        }
        if (paused || helpVisible)
        {
            continueHelpPressed = false;
            journalTogglePressed = false;
            worldMapTogglePressed = false;
            interactionPressed = false;
            potionPressed = false;
            tradePressed = sitePressed = revealPressed = false;
            attributePressed = 0;
            UpdatePromptActor();
            return;
        }
        if (worldMapTogglePressed)
        {
            worldMap = !worldMap;
            ClearGameplayInput();
            UpdatePromptActor();
            return;
        }
        if (worldMap)
        {
            UpdateWorldMapInput();
            return;
        }
        elapsed += dt;
        strikeHintTime = (std::max)(0.0f, strikeHintTime - dt);
        const bool canInteractBeforeMovement = firstLevel.CanInteract();
        const MovementInput movement = ReadMovementInput();
        if (requestedDodge && firstLevel.CanDodge(DodgeInputWindow))
        {
            queuedDodge = requestedDodge;
        }
        if (queuedDodge && firstLevel.BeginDodge(queuedDodge->x, queuedDodge->y))
        {
            queuedDodge.reset();
            gameAudio.Play(Audio::Cue::Dodge);
        }
        // The 12-frame walk cycle has two footfalls.
        constexpr float HalfWalkCycle = 3.14159265f;
        const int previousStep = int(firstLevel.walkPhase / HalfWalkCycle);
        firstLevel.MovePlayer(movement.x, movement.y, dt);
        const int step = int(firstLevel.walkPhase / HalfWalkCycle);
        if (step != previousStep && firstLevel.moving && !firstLevel.Dodging() &&
            firstLevel.attackAnimation <= 0)
        {
            const Audio::Cue cue = firstLevel.PlayerTerrain() == Level::Terrain::Road ? Audio::Cue::RoadStep
                                                                                      : Audio::Cue::GrassStep;
            gameAudio.Play(cue, step % 2 == 0 ? .95f : 1.05f);
        }
        firstLevel.Update(dt);
        const Level::PlayerStrike beastStrike = firstLevel.ConsumeAttackImpact();
        if (beastStrike != Level::PlayerStrike::None)
        {
            const Level::PlayerStrike strike = (std::max)(beastStrike, harbor.PlayerAttack());
            if (strike == Level::PlayerStrike::Hit)
            {
                gameAudio.Play(Audio::Cue::Hit);
            }
            strikeMissHint = StrikeMissHint(strike);
            strikeHintTime = strikeMissHint ? .85f : 0.0f;
        }
        harbor.Update(dt);
        if (firstLevel.ConsumePlayerDamage())
        {
            gameAudio.Play(Audio::Cue::Hurt);
        }
        if (firstLevel.ConsumePlayerRecovery())
        {
            navigationRoute = {};
            strikeHintTime = 0;
            ClearGameplayInput();
            UpdatePromptActor();
            return;
        }
        if (interactionPressed || tradePressed || sitePressed || revealPressed)
        {
            keys[' '] = false;
            if (!canInteractBeforeMovement || !firstLevel.CanInteract())
            {
                interactionPressed = tradePressed = sitePressed = revealPressed = false;
            }
        }
        if (interactionPressed)
        {
            TryInteract();
            interactionPressed = false;
            if (harbor.Conversation().Active())
            {
                journalPanel = statsPanel = false;
                ClearGameplayInput();
                UpdatePromptActor();
                return;
            }
        }
        if (tradePressed)
        {
            harbor.Trade(tradeInputTarget);
            tradePressed = false;
            if (harbor.Trading().Active())
            {
                tradeSelection = 0;
                tradeQuantity = 1;
                tradeConfirmPending = false;
                journalPanel = statsPanel = false;
                ClearGameplayInput(true);
                UpdatePromptActor();
                return;
            }
        }
        if (sitePressed)
        {
            harbor.InteractSite(siteInputTarget);
            sitePressed = false;
            if (harbor.Conversation().Active())
            {
                journalPanel = statsPanel = false;
                ClearGameplayInput();
                UpdatePromptActor();
                return;
            }
        }
        if (revealPressed)
        {
            harbor.Reveal();
            revealPressed = false;
            if (harbor.Conversation().Active())
            {
                journalPanel = statsPanel = false;
                ClearGameplayInput();
                UpdatePromptActor();
                return;
            }
        }
        if (potionPressed)
        {
            UsePotion();
            potionPressed = false;
        }
        if (keys[' '] && !queuedDodge && firstLevel.Attack())
        {
            gameAudio.Play(Audio::Cue::Swing);
        }
        if (harbor.Conversation().Active())
        {
            journalPanel = statsPanel = false;
            ClearGameplayInput();
        }
        UpdatePromptActor();
    }
} // namespace

void RenderScene()
{
    if (!renderer)
    {
        return;
    }
    auto& profiler = Perf::Profiler::Get();
    profiler.BeginFrame();
    {
        Perf::Scope events(Perf::Cpu::WindowEvents);
        glfwPollEvents();
    }
    if (glfwWindowShouldClose(gameWindow) || glfwGetWindowAttrib(gameWindow, GLFW_ICONIFIED) ||
        outputWidth <= 0 || outputHeight <= 0)
    {
        gameAudio.SetSuspended(true);
        const Vec3 player = PlayerPosition();
        profiler.SetSceneState(firstLevel.seed, player.x, player.y, 0, true, outputWidth, outputHeight);
        profiler.EndFrame("window_suspended");
        profiler.ResetFrameClock();
        return;
    }
    gameAudio.SetSuspended(false);
    renderer->SetOutputSize(outputWidth, outputHeight);
    const auto now = std::chrono::steady_clock::now();
    float dt = previousTime.time_since_epoch().count()
                   ? std::chrono::duration<float>(now - previousTime).count()
                   : 0;
    previousTime = now;
    const bool inDialogue = harbor.Conversation().Active();
    Update((std::min)(dt, .05f));
    if (!inDialogue && harbor.Conversation().Active())
    {
        gameAudio.Play(Audio::Cue::Dialogue);
    }
    if (!titleVisible)
    {
        UpdateNavigationRoute((std::min)(dt, .05f));
    }
    const Vec3 player = PlayerPosition();
    gameAudio.Update((std::min)(dt, .05f), WorldLayout::VillageAt(player) == 0, WorldPaused());
    Vec3 camera = player;
    if (titleVisible)
    {
        camera = WorldLayout::Town(29.0f, 24.0f);
        camera.y += .28f * std::sin(titleElapsed * .17f);
    }
    else if (!WorldPaused())
    {
        const Vec3 kick = firstLevel.HitCameraOffset();
        camera.x += kick.x;
        camera.y += kick.y;
    }
    renderCamera = camera;
    firstLevel.UpdateVisibleChunks(titleVisible ? camera : player);
    profiler.SetSceneState(
        firstLevel.seed, player.x, player.y, (std::min)(dt, .05f), WorldPaused(), outputWidth, outputHeight);
    firstLevel.Scene().PrepareFrame(
        [&](const Actor& actor)
        {
            if (titleVisible && actor.Kind() != ActorKind::Terrain && actor.Kind() != ActorKind::Prop)
            {
                const auto effect = ActorEffect(actor.variant);
                if (actor.Kind() != ActorKind::Effect ||
                    (effect != ActorEffect::Flame && effect != ActorEffect::Smoke &&
                     effect != ActorEffect::HarborMist && effect != ActorEffect::WarmLight))
                {
                    return false;
                }
            }
            auto p = actor.WorldPosition();
            float x = ScreenWidth * .5f + ((p.x - p.y) - (camera.x - camera.y)) * TileWidth * .5f;
            float y = ScreenHeight * .52f + ((p.x + p.y) - (camera.x + camera.y)) * TileHeight * .5f - p.z;
            return Visible(x, y);
        });
    renderer->SetWorldCamera(camera.x, camera.y);
    UpdateWorldLights();
    profiler.GpuMark("render_begin");
    const float sceneTime = titleVisible ? titleElapsed + 10.0f : elapsed;
    renderer->SetTime(sceneTime);
    renderer->BeginFrame(.075f, .12f, .14f, 1);
    RenderWorldPass(ScenePass::Ground);
    RenderWorldPass(ScenePass::World);
    RenderWorldPass(ScenePass::Effects);
    renderer->EndWorld(sceneTime);
    RenderOverlay();
    {
        Perf::Scope swap(Perf::Cpu::Swap);
        glfwSwapBuffers(gameWindow);
    }
    worldMonitor.Tick(harbor, WorldPaused(), dt);
    renderer->EndFrame();
}

void KeyDown(unsigned char key)
{
    if (key >= 'A' && key <= 'Z')
    {
        key += 32;
    }
    if (keys[key])
    {
        return;
    }
    keys[key] = true;
    if (loadConfirmation)
    {
        if (key == 27)
        {
            checkpointRequest = CheckpointRequest::CancelLoad;
        }
        else if (key == 13 && checkpointRequest == CheckpointRequest::None)
        {
            checkpointRequest = CheckpointRequest::ConfirmLoad;
        }
        return;
    }
    if (harbor.Trading().Active())
    {
        if (key == 27 || key == 't')
        {
            tradeClosePressed = true;
        }
        if (key == 'e' || key == 13)
        {
            tradeConfirmPressed = true;
        }
        if (key == 'w')
        {
            tradeMovePressed = -1;
        }
        if (key == 's')
        {
            tradeMovePressed = 1;
        }
        if (key == 'a')
        {
            tradeQuantityPressed = -1;
        }
        if (key == 'd')
        {
            tradeQuantityPressed = 1;
        }
        return;
    }
    if (harbor.Conversation().Active())
    {
        if (key == 27)
        {
            dialogueClosePressed = true;
        }
        else if (key >= '1' && key <= '3')
        {
            dialogueChoicePressed = key - '1';
        }
        else if (key == 'e' || key == 13)
        {
            dialogueNextPressed = true;
        }
        return;
    }
    if (helpVisible)
    {
        if (key == 13)
        {
            continueHelpPressed = true;
        }
        else if (key == 'h')
        {
            skipIntroPressed = true;
        }
        return;
    }
    if (worldMap)
    {
        if (key == 'm' || key == 27)
        {
            worldMapTogglePressed = true;
        }
        return;
    }
    if (key == 'h' && !paused)
    {
        helpPressed = true;
        return;
    }
    if ((key == 'i' || key == '\t') && !paused)
    {
        inventoryTogglePressed = true;
        return;
    }
    if (statsPanel)
    {
        if (key == 27)
        {
            inventoryClosePressed = true;
        }
        if (key == 'e' || key == 13)
        {
            inventoryUsePressed = true;
        }
        if (key == 'q')
        {
            potionPressed = true;
        }
        if (key == 'a')
        {
            inventoryMovePressed = -1;
        }
        if (key == 'd')
        {
            inventoryMovePressed = 1;
        }
        if (key == 'w')
        {
            inventoryMovePressed = -Inventory::Columns;
        }
        if (key == 's')
        {
            inventoryMovePressed = Inventory::Columns;
        }
        if (key >= '1' && key <= '3')
        {
            attributePressed = key - '0';
        }
        return;
    }
    if (journalPanel)
    {
        if (key == 'j' || key == 27)
        {
            journalTogglePressed = true;
        }
        return;
    }
    if (key == 27)
    {
        paused = !paused;
    }
    else if (key == 'j' && !paused)
    {
        journalTogglePressed = true;
    }
    else if (key == 'm' && !paused)
    {
        worldMapTogglePressed = true;
    }
    else if (!paused)
    {
        if (key == 'e')
        {
            const Actor* prompt = firstLevel.Scene().Find(promptId);
            interactionTarget = prompt && prompt->IsVisible() ? prompt->ParentId() : InvalidActorId;
            interactionPressed = true;
        }
        if (key == 't')
        {
            tradeInputTarget = nearbyTradeTarget;
            tradePressed = true;
        }
        if (key == 'f')
        {
            siteInputTarget = nearbySiteTarget;
            sitePressed = true;
        }
        if (key == 'r')
        {
            revealPressed = true;
        }
        if (key == 'q')
        {
            potionPressed = true;
        }
    }
}

void KeyUp(unsigned char key)
{
    if (key >= 'A' && key <= 'Z')
    {
        key += 32;
    }
    keys[key] = false;
}

void InventorySpecialKey(int key)
{
    if (harbor.Trading().Active())
    {
        if (key == GLFW_KEY_UP)
        {
            tradeMovePressed = -1;
        }
        if (key == GLFW_KEY_DOWN)
        {
            tradeMovePressed = 1;
        }
        if (key == GLFW_KEY_LEFT)
        {
            tradeQuantityPressed = -1;
        }
        if (key == GLFW_KEY_RIGHT)
        {
            tradeQuantityPressed = 1;
        }
        return;
    }
    if (!statsPanel)
    {
        return;
    }
    if (key == GLFW_KEY_LEFT)
    {
        inventoryMovePressed = -1;
    }
    if (key == GLFW_KEY_RIGHT)
    {
        inventoryMovePressed = 1;
    }
    if (key == GLFW_KEY_UP)
    {
        inventoryMovePressed = -Inventory::Columns;
    }
    if (key == GLFW_KEY_DOWN)
    {
        inventoryMovePressed = Inventory::Columns;
    }
}

void FocusChanged(GLFWwindow*, int focused)
{
    Perf::Count(Perf::Counter::WindowFocusEvents);
    if (!focused)
    {
        ClearGameplayInput();
    }
}

void Reshape(GLFWwindow*, int width, int height)
{
    outputWidth = width;
    outputHeight = height;
    Perf::Count(Perf::Counter::WindowResizeEvents);
}

void WindowSizeChanged(GLFWwindow*, int width, int height)
{
    inputWidth = width;
    inputHeight = height;
}

void WindowKey(GLFWwindow*, int key, int, int action, int)
{
    Perf::Count(Perf::Counter::WindowKeyEvents);
    if (journalPanel && !loadConfirmation && (key == GLFW_KEY_UP || key == GLFW_KEY_DOWN))
    {
        if (action == GLFW_PRESS || action == GLFW_REPEAT)
        {
            journalScrollPressed += key == GLFW_KEY_UP ? -1 : 1;
        }
        return;
    }
    if (action == GLFW_REPEAT)
    {
        return;
    }
    if (key == GLFW_KEY_F8)
    {
        if (action == GLFW_PRESS)
        {
            audioTogglePressed = !audioTogglePressed;
        }
        return;
    }
    if (titleVisible)
    {
        if (action != GLFW_PRESS)
        {
            return;
        }
        switch (key)
        {
        case GLFW_KEY_UP:
        case GLFW_KEY_W:
            titleMovePressed = -1;
            break;
        case GLFW_KEY_DOWN:
        case GLFW_KEY_S:
            titleMovePressed = 1;
            break;
        case GLFW_KEY_LEFT:
        case GLFW_KEY_A:
            titleVolumePressed = -1;
            break;
        case GLFW_KEY_RIGHT:
        case GLFW_KEY_D:
            titleVolumePressed = 1;
            break;
        case GLFW_KEY_ENTER:
        case GLFW_KEY_KP_ENTER:
            titleConfirmPressed = true;
            break;
        case GLFW_KEY_ESCAPE:
            titleBackPressed = true;
            break;
        case GLFW_KEY_F9:
            if (!titleSettings)
            {
                titleSelection = int(TitleMenuItem::Continue);
                titleConfirmPressed = true;
            }
            break;
        default:
            break;
        }
        return;
    }
    if (key == GLFW_KEY_LEFT && harbor.Conversation().Active())
    {
        if (action == GLFW_PRESS)
        {
            dialoguePreviousPressed = true;
        }
        return;
    }
    if (key == GLFW_KEY_LEFT_SHIFT || key == GLFW_KEY_RIGHT_SHIFT)
    {
        if (action == GLFW_PRESS && !WorldPaused())
        {
            const MovementInput movement = ReadMovementInput();
            dodgeInput = movement.x != 0 || movement.y != 0
                             ? movement
                             : MovementInput{firstLevel.facingX, firstLevel.facingY};
        }
        return;
    }
    if (key == GLFW_KEY_F5 || key == GLFW_KEY_F9)
    {
        if (action == GLFW_PRESS && !loadConfirmation)
        {
            checkpointRequest = key == GLFW_KEY_F5 ? CheckpointRequest::Save : CheckpointRequest::Load;
        }
        return;
    }
    const unsigned char command = WindowInput::CommandKey(key);
    if (command)
    {
        if (action == GLFW_PRESS)
        {
            KeyDown(command);
        }
        else if (action == GLFW_RELEASE)
        {
            KeyUp(command);
        }
    }
    else if (action == GLFW_PRESS)
    {
        InventorySpecialKey(key);
    }
}

void WindowMouse(GLFWwindow* window, int button, int action, int)
{
    Perf::Count(Perf::Counter::WindowMouseEvents);
    const bool trading = harbor.Trading().Active();
    const bool inDialogue = harbor.Conversation().Active();
    if (loadConfirmation || button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS ||
        (!titleVisible && !inDialogue && !worldMap && !trading && !statsPanel))
    {
        return;
    }

    const auto viewport = Renderer::FitViewport(outputWidth, outputHeight, ScreenWidth, ScreenHeight);
    if (inputWidth <= 0 || inputHeight <= 0 || viewport.width <= 0 || viewport.height <= 0)
    {
        return;
    }
    double x = 0, y = 0;
    glfwGetCursorPos(window, &x, &y);
    const int viewportTop = outputHeight - viewport.bottom - viewport.height;
    const double localX = x * outputWidth / inputWidth - viewport.left;
    const double localY = y * outputHeight / inputHeight - viewportTop;
    if (localX < 0 || localY < 0 || localX >= viewport.width || localY >= viewport.height)
    {
        return;
    }

    const float logicalX = float(localX * ScreenWidth / viewport.width);
    const float logicalY = float(localY * ScreenHeight / viewport.height);
    if (titleVisible)
    {
        titleClick = std::array{logicalX, logicalY};
    }
    else if (inDialogue)
    {
        dialogueClickX = logicalX;
        dialogueClickY = logicalY;
        dialogueClickPressed = true;
    }
    else if (worldMap)
    {
        worldMapClickX = logicalX;
        worldMapClickY = logicalY;
        worldMapClickPressed = true;
    }
    else if (trading)
    {
        tradeClickX = logicalX;
        tradeClickY = logicalY;
        tradeClickPressed = true;
    }
    else
    {
        inventoryClickX = logicalX;
        inventoryClickY = logicalY;
        inventoryClickPressed = true;
    }
}

void WindowScroll(GLFWwindow*, double, double y)
{
    Perf::Count(Perf::Counter::WindowMouseEvents);
    if (journalPanel && !loadConfirmation && y != 0)
    {
        journalScrollPressed += y > 0 ? -3 : 3;
    }
}

void WindowError(int code, const char* message)
{
    std::cerr << "[window] error_code=" << code << " message=" << (message ? message : "") << '\n';
}

void Close()
{
    // Stop the reader and release every GL resource while the GLFW context is still current.
    if (gameWindow)
    {
        glfwMakeContextCurrent(gameWindow);
    }
    worldMonitor.Stop();
    if (volumesChanged)
    {
        gameAudio.SaveVolumes();
    }
    gameAudio.Shutdown();
    Perf::Profiler::Get().Shutdown();
    delete renderer;
    renderer = nullptr;
    titleFont.Shutdown();
    koreanFont.Shutdown();
    fontDC = nullptr;
    fontHandle = nullptr;
    if (gameWindow)
    {
        glfwDestroyWindow(gameWindow);
        gameWindow = nullptr;
    }
    glfwTerminate();
}

int main()
{
    {
        Perf::Scope windowInit(Perf::Cpu::WindowInit);
        glfwSetErrorCallback(WindowError);
        if (!glfwInit())
        {
            return 1;
        }
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);
        glfwWindowHint(GLFW_DOUBLEBUFFER, GLFW_TRUE);
        glfwWindowHint(GLFW_RED_BITS, 8);
        glfwWindowHint(GLFW_GREEN_BITS, 8);
        glfwWindowHint(GLFW_BLUE_BITS, 8);
        glfwWindowHint(GLFW_ALPHA_BITS, 0);
        glfwWindowHint(GLFW_DEPTH_BITS, 0);
        glfwWindowHint(GLFW_STENCIL_BITS, 0);
        glfwWindowHint(GLFW_SAMPLES, 0);
        glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_FALSE);
        glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_FALSE);
        gameWindow =
            glfwCreateWindow(ScreenWidth, ScreenHeight, u8"\uccad\ud608\uc758 \uae38", nullptr, nullptr);
        if (!gameWindow)
        {
            Close();
            return 1;
        }
        glfwMakeContextCurrent(gameWindow);
        glewExperimental = GL_TRUE;
        const GLenum loader = glewInit();
        if (loader != GLEW_OK || !glewIsSupported("GL_VERSION_3_3"))
        {
            std::cerr << "[window] OpenGL_3_3_required; glew_status=" << loader << '\n';
            Close();
            return 1;
        }
        // Preserve the continuously rendered loop; opt into vsync with SIMPLEGAME_VSYNC=1.
        char vsync[8]{};
        GetEnvironmentVariableA("SIMPLEGAME_VSYNC", vsync, sizeof(vsync));
        glfwSwapInterval(vsync[0] == '1' ? 1 : 0);
        glfwGetWindowSize(gameWindow, &inputWidth, &inputHeight);
        glfwGetFramebufferSize(gameWindow, &outputWidth, &outputHeight);
        glfwSetWindowSizeCallback(gameWindow, WindowSizeChanged);
        glfwSetFramebufferSizeCallback(gameWindow, Reshape);
        glfwSetKeyCallback(gameWindow, WindowKey);
        glfwSetMouseButtonCallback(gameWindow, WindowMouse);
        glfwSetScrollCallback(gameWindow, WindowScroll);
        glfwSetWindowFocusCallback(gameWindow, FocusChanged);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        Perf::Profiler::Get().Initialize(vsync[0] == '1' ? 1 : 0);
        Perf::Profiler::Get().BeginFrame();
    }
    {
        Perf::Scope scope(Perf::Cpu::RendererInit);
        renderer = new Renderer(ScreenWidth, ScreenHeight);
    }
    if (!renderer->IsInitialized() || !InitializeKoreanFont())
    {
        Close();
        return 1;
    }
    std::random_device random;
    firstLevel.Generate(random());
    if (!firstLevel.AllWalkableConnected())
    {
        std::cerr << "Generated world failed connectivity validation.\n";
        Close();
        return 1;
    }
    if (!InitializeModels())
    {
        std::cerr << "Resource atlas missing or invalid. Rebuild to deploy Resources assets.\n";
        Close();
        return 1;
    }
    harbor.Initialize();
    InitializeSceneActors();
    UpdatePromptActor();
    worldMonitor.Start();
    gameAudio.Initialize();
    Perf::Profiler::Get().EndFrame("startup");
    while (!glfwWindowShouldClose(gameWindow))
    {
        if (glfwGetWindowAttrib(gameWindow, GLFW_ICONIFIED) || outputWidth <= 0 || outputHeight <= 0)
        {
            gameAudio.SetSuspended(true);
            glfwWaitEventsTimeout(.05);
            previousTime = std::chrono::steady_clock::now();
            Perf::Profiler::Get().ResetFrameClock();
            worldMonitor.Tick(harbor, true, .05);
            continue;
        }
        RenderScene();
    }
    Close();
    return 0;
}
