#include "stdafx.h"
#include "LevelOne.h"
#include "Profiler.h"
#include "CharacterPresentation.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <utility>

namespace Level
{
    namespace
    {
        constexpr float HalfTileWidth = 48.0f;
        constexpr float HalfTileHeight = 24.0f;
        constexpr float BodyRadius = 0.18f;
        const Position Camp = WorldLayout::VillageSpawn();

        float Distance(const Position& a, const Position& b)
        {
            return std::hypot(a.x - b.x, a.y - b.y);
        }

        bool InCamp(int x, int y)
        {
            return WorldLayout::InVillage({float(x), float(y), 0});
        }
    } // namespace

    int Stats::RequiredExperience() const
    {
        return 60 + (level - 1) * 40;
    }

    int Stats::MaxHealth() const
    {
        return 100 + (level - 1) * 20 + vitality * VitalityBonus;
    }

    int Stats::Attack() const
    {
        return 18 + (level - 1) * 4 + strength * StrengthBonus;
    }

    int Stats::Defense() const
    {
        return 2 + (level - 1) + resilience * ResilienceBonus;
    }

    int Stats::PotionHealing() const
    {
        return 45 + (std::min)(vitality, PotionVitalityLimit) * PotionVitalityBonus;
    }

    void Stats::GainExperience(int amount)
    {
        totalExperience += amount;
        if (level >= MaximumLevel)
        {
            return;
        }

        experience += amount;
        while (level < MaximumLevel && experience >= RequiredExperience())
        {
            experience -= RequiredExperience();
            ++level;
            points += 2;
            health = MaxHealth();
        }
        if (level == MaximumLevel)
        {
            experience = 0;
        }
    }

    bool Stats::Allocate(int attribute)
    {
        if (points <= 0 || attribute < 1 || attribute > 3)
        {
            return false;
        }
        --points;
        if (attribute == 1)
        {
            ++strength;
        }
        if (attribute == 2)
        {
            ++vitality;
            health += VitalityBonus;
        }
        if (attribute == 3)
        {
            ++resilience;
        }
        return true;
    }

    FirstLevel::FirstLevel()
    {
        InitializeScene();
    }

    void FirstLevel::InitializeScene()
    {
        Actor& world = scene.Create(scene.Root().Id(), "World");
        terrainRoot = scene.Create(world.Id(), "Terrain").Id();
        propRoot = scene.Create(world.Id(), "Scenery").Id();
        Actor& characters = scene.Create(world.Id(), "Characters");
        npcRoot = scene.Create(characters.Id(), "Villagers").Id();
        enemyRoot = scene.Create(characters.Id(), "Beasts").Id();
        lootRoot = scene.Create(world.Id(), "Loot").Id();
        overlayRoot = scene.Create(scene.Root().Id(), "UI").Id();
        impactRoot = scene.Create(world.Id(), "HitFeedback").Id();
        Actor& hero = scene.Create(characters.Id(), "Player", ActorKind::Player);
        playerId = hero.Id();
        hero.SetLocalPosition(Camp);
        hero.drawable = true;
        hero.model = "hero_idle";
        hero.shadowWidth = 30;
        hero.shadowHeight = 65;
        hero.visualHeight = WorldLayout::CharacterVisualHeight;
        for (auto effect : {ActorEffect::SwordTrail, ActorEffect::PlayerHurt})
        {
            Actor& child = scene.Create(hero.Id(), "PlayerEffect", ActorKind::Effect);
            child.pass = ScenePass::Effects;
            child.drawable = true;
            child.variant = int(effect);
        }
    }

    void FirstLevel::RefreshActorObstacles() const
    {
        if (generating || collisionRevision == scene.CollisionRevision())
        {
            return;
        }
        Perf::Scope scope(Perf::Cpu::CollisionRebuild);
        // Rebuild collision from placed Actors, so moving/removing a node changes gameplay too.
        for (auto& tile : tiles)
        {
            tile = {Terrain::Water, false};
        }
        for (ActorId id : scene.FindByKind(ActorKind::Terrain))
        {
            const Actor& actor = scene.Get(id);
            Position p = ToGrid(actor.WorldPosition());
            int x = int(std::floor(p.x)), y = int(std::floor(p.y));
            if (x >= 0 && y >= 0 && x < MapSize && y < MapSize)
            {
                tiles[y * MapSize + x].terrain = actor.variant == 5   ? Terrain::Water
                                                 : actor.variant == 4 ? Terrain::Road
                                                                      : Terrain::Grass;
            }
        }
        for (ActorId id : scene.FindByKind(ActorKind::Prop))
        {
            const Actor& actor = scene.Get(id);
            if (!actor.BlocksMovement())
            {
                continue;
            }
            Position p = ToGrid(actor.WorldPosition());
            int x = int(std::floor(p.x)), y = int(std::floor(p.y));
            if (x >= 0 && y >= 0 && x < MapSize && y < MapSize)
            {
                tiles[y * MapSize + x].blocked = true;
            }
        }
        collisionRevision = scene.CollisionRevision();
    }

    void FirstLevel::AddProp(const Position& position, int kind, bool blocksMovement)
    {
        int cx = int(position.x) / WorldLayout::ChunkSize;
        int cy = int(position.y) / WorldLayout::ChunkSize;
        ActorId parent = propChunks[cy * WorldLayout::ChunksPerSide + cx];
        Actor& prop = scene.Create(parent ? parent : propRoot, "Prop", ActorKind::Prop);
        prop.SetWorldPosition(ToWorld(position));
        prop.variant = kind;
        prop.drawable = true;
        prop.model = "prop" + std::to_string(kind);
        const bool house = kind <= 1 || kind == 19;
        const bool tree = kind == 7 || kind == 16 || kind == 17;
        prop.shadowWidth = house ? 112.0f : tree ? 65.0f : kind == 8 || kind == 15 ? 0.0f : 34.0f;
        prop.shadowHeight = house ? 190.0f : tree ? 112.0f : 30.0f;
        if (kind == 15)
        {
            prop.pass = ScenePass::Ground;
        }
        if (house)
        {
            Actor& light = scene.Create(prop.Id(), "WindowLight", ActorKind::Effect);
            light.drawable = true;
            light.pass = ScenePass::Effects;
            light.variant = int(ActorEffect::WarmLight);
            light.SetLocalPosition({-.15f, .15f, 58});
        }
        prop.SetBlocksMovement(blocksMovement);
        if (house || kind == 5)
        {
            Actor& effect = scene.Create(prop.Id(), kind == 5 ? "Flame" : "ChimneySmoke", ActorKind::Effect);
            effect.drawable = true;
            effect.pass = ScenePass::Effects;
            effect.variant = int(kind == 5 ? ActorEffect::Flame : ActorEffect::Smoke);
            effect.SetLocalPosition(kind == 5 ? Position{0, 0, 74} : Position{.416667f, -.416667f, 184});
        }
    }

    Loot& FirstLevel::AddLoot(const Position& position, LootKind kind, int amount)
    {
        Loot& loot = scene.Create<Loot>(lootRoot, "Drop", ActorKind::Loot);
        loot.SetWorldPosition(position);
        loot.kind = kind;
        loot.amount = amount;
        loot.drawable = true;
        loot.model = "loot" + std::to_string(int(kind));
        loot.shadowWidth = 20;
        return loot;
    }

    void FirstLevel::UpdateActorModels(const std::vector<Enemy*>& enemies)
    {
        Perf::Scope scope(Perf::Cpu::Animation);
        using namespace CharacterPresentation;
        if (attackAnimation > 0)
        {
            SetPose(Player(),
                    "hero_attack",
                    SamplePose(Clamp01(1 - attackAnimation / AttackDuration), AttackFrames, false));
        }
        else if (moving)
        {
            SetPose(Player(), "hero", SamplePose(walkPhase * WalkFrames / 6.2831853f, WalkFrames, true));
        }
        else
        {
            SetIdle(Player(), "hero_idle");
        }
        for (Enemy* enemy : enemies)
        {
            const std::string prefix = "beast" + std::to_string(enemy->kind) + "_";
            if (enemy->attackTime >= 0)
            {
                SetPose(*enemy,
                        prefix + "attack",
                        SamplePose(
                            enemy->attackTime / BeastAttackDuration(enemy->kind), BeastAttackFrames, false));
            }
            else if (enemy->moving)
            {
                SetPose(*enemy,
                        prefix + (enemy->running ? "run" : ""),
                        SamplePose(enemy->locomotionPhase * WalkFrames / 6.2831853f, WalkFrames, true));
            }
            else
            {
                SetIdle(*enemy, prefix + "idle");
            }
        }
    }

    Position FirstLevel::ToGrid(const Position& world) const
    {
        Position origin = scene.Get(terrainRoot).WorldPosition();
        return {world.x - origin.x, world.y - origin.y, world.z - origin.z};
    }

    Position FirstLevel::ToWorld(const Position& grid) const
    {
        Position origin = scene.Get(terrainRoot).WorldPosition();
        return {grid.x + origin.x, grid.y + origin.y, grid.z + origin.z};
    }

    const Tile& FirstLevel::At(int x, int y) const
    {
        RefreshActorObstacles();
        static const Tile border = {Terrain::Water, true};
        if (x < 0 || y < 0 || x >= MapSize || y >= MapSize)
        {
            return border;
        }
        return tiles[y * MapSize + x];
    }

    Terrain FirstLevel::PlayerTerrain() const
    {
        const Position grid = ToGrid(Player().WorldPosition());
        return At(int(std::floor(grid.x)), int(std::floor(grid.y))).terrain;
    }

    bool FirstLevel::Open(int x, int y) const
    {
        const auto& tile = At(x, y);
        return x > 0 && y > 0 && x < MapSize - 1 && y < MapSize - 1 && !tile.blocked &&
               tile.terrain != Terrain::Water;
    }

    bool FirstLevel::Walkable(float x, float y) const
    {
        Perf::Count(Perf::Counter::CollisionTests);
        if (!std::isfinite(x) || !std::isfinite(y))
        {
            return false;
        }
        Position grid = ToGrid({x, y, 0});
        x = grid.x;
        y = grid.y;
        for (float dx : {-BodyRadius, BodyRadius})
        {
            for (float dy : {-BodyRadius, BodyRadius})
            {
                if (!Open(int(std::floor(x + dx)), int(std::floor(y + dy))))
                {
                    return false;
                }
            }
        }
        return true;
    }

    void FirstLevel::Carve(int x, int y)
    {
        if (x < 1 || y < 1 || x >= MapSize - 1 || y >= MapSize - 1)
        {
            return;
        }
        tiles[y * MapSize + x] = {Terrain::Road, false};
    }

    void FirstLevel::BuildNavigation(bool localOnly)
    {
        Perf::Scope scope(Perf::Cpu::Navigation);
        const Position gridPlayer = ToGrid(Player().WorldPosition());
        const int x = int(gridPlayer.x), y = int(gridPlayer.y);
        const auto revision = scene.CollisionRevision();
        const bool hasLocalField = localNavigationX >= 0;
        if (localOnly && hasLocalField && x == localNavigationX && y == localNavigationY &&
            revision == localNavigationRevision)
        {
            Perf::Count(Perf::Counter::LocalNavigationCacheHit);
            return;
        }

        size_t resetCells = navigation.size();
        if (localOnly && hasLocalField)
        {
            // Every cell written by the previous local search lies within this clipped box.
            const int left = (std::max)(1, localNavigationX - LocalNavigationRadius);
            const int right = (std::min)(MapSize - 2, localNavigationX + LocalNavigationRadius);
            const int top = (std::max)(1, localNavigationY - LocalNavigationRadius);
            const int bottom = (std::min)(MapSize - 2, localNavigationY + LocalNavigationRadius);
            const int width = right - left + 1;
            for (int row = top; row <= bottom; ++row)
            {
                std::fill_n(navigation.data() + row * MapSize + left, width, -1);
            }
            resetCells = size_t(width) * (bottom - top + 1);
        }
        else
        {
            navigation.fill(-1);
        }

        localNavigationX = -1;
        if (localOnly)
        {
            Perf::Count(Perf::Counter::LocalNavigationCacheMiss);
            Perf::Count(Perf::Counter::LocalNavigationResetBytes, resetCells * sizeof(navigation[0]));
        }

        if (!Open(x, y))
        {
            return;
        }
        if (localOnly)
        {
            localNavigationX = x;
            localNavigationY = y;
            localNavigationRevision = revision;
        }

        std::queue<int> pending;
        int start = y * MapSize + x;
        navigation[start] = 0;
        pending.push(start);
        while (!pending.empty())
        {
            int id = pending.front();
            pending.pop();
            Perf::Count(Perf::Counter::NavigationCells);
            const int dx[] = {1, -1, 0, 0};
            const int dy[] = {0, 0, 1, -1};
            for (int i = 0; i < 4; ++i)
            {
                int nx = id % MapSize + dx[i], ny = id / MapSize + dy[i];
                if (localOnly && std::abs(nx - x) + std::abs(ny - y) > LocalNavigationRadius)
                {
                    continue;
                }
                if (!Open(nx, ny))
                {
                    continue;
                }
                int next = ny * MapSize + nx;
                if (navigation[next] != -1)
                {
                    continue;
                }
                navigation[next] = navigation[id] + 1;
                pending.push(next);
            }
        }
    }

    bool FirstLevel::AllWalkableConnected() const
    {
        std::array<bool, MapSize * MapSize> visited = {};
        std::queue<int> pending;
        const int start = int(Camp.y) * MapSize + int(Camp.x);
        if (!Open(int(Camp.x), int(Camp.y)))
        {
            return false;
        }
        visited[start] = true;
        pending.push(start);
        while (!pending.empty())
        {
            int id = pending.front();
            pending.pop();
            Perf::Count(Perf::Counter::NavigationCells);
            const int dx[] = {1, -1, 0, 0}, dy[] = {0, 0, 1, -1};
            for (int k = 0; k < 4; ++k)
            {
                int x = id % MapSize + dx[k], y = id / MapSize + dy[k];
                if (!Open(x, y))
                {
                    continue;
                }
                int next = y * MapSize + x;
                if (!visited[next])
                {
                    visited[next] = true;
                    pending.push(next);
                }
            }
        }
        for (int y = 1; y < MapSize - 1; ++y)
        {
            for (int x = 1; x < MapSize - 1; ++x)
            {
                if (Open(x, y) && !visited[y * MapSize + x])
                {
                    return false;
                }
            }
        }
        return true;
    }

    void FirstLevel::ConnectGround()
    {
        // Each carved corridor joins at least one disconnected component to the camp.
        BuildNavigation(false);
        for (int y = 1; y < MapSize - 1; ++y)
        {
            for (int x = 1; x < MapSize - 1; ++x)
            {
                if (!Open(x, y) || navigation[y * MapSize + x] >= 0)
                {
                    continue;
                }
                int cx = x, cy = y;
                while (cx != int(Camp.x))
                {
                    Carve(cx, cy);
                    cx += cx < Camp.x ? 1 : -1;
                }
                while (cy != int(Camp.y))
                {
                    Carve(cx, cy);
                    cy += cy < Camp.y ? 1 : -1;
                }
                Carve(cx, cy);
                BuildNavigation(false);
            }
        }
    }

    void FirstLevel::Generate(std::uint32_t nextSeed)
    {
        Perf::Scope scope(Perf::Cpu::WorldGenerate);
        seed = nextSeed;
        random.seed(seed);
        tiles.fill(Tile{});
        generating = true;
        scene.DestroyChildren(terrainRoot);
        scene.DestroyChildren(propRoot);
        scene.DestroyChildren(enemyRoot);
        scene.DestroyChildren(lootRoot);
        scene.DestroyChildren(impactRoot);
        feedbackTime = cameraImpulse = 0;
        nextImpact = 0;
        impactCount = impactActors.size();
        Player().hitFlashUntil = 0;
        for (size_t i = 0; i < impactCount; ++i)
        {
            HitImpact& impact = scene.Create<HitImpact>(impactRoot, "HitImpact", ActorKind::Effect);
            impactActors[i] = impact.Id();
            impact.pass = ScenePass::Effects;
            impact.variant = int(ActorEffect::HitImpact);
            impact.drawable = true;
            impact.SetActive(false);
        }
        for (int cy = 0; cy < WorldLayout::ChunksPerSide; ++cy)
        {
            for (int cx = 0; cx < WorldLayout::ChunksPerSide; ++cx)
            {
                int index = cy * WorldLayout::ChunksPerSide + cx;
                terrainChunks[index] = scene.Create(terrainRoot, "TerrainChunk").Id();
                propChunks[index] = scene.Create(propRoot, "SceneryChunk").Id();
            }
        }
        Player().SetWorldPosition(ToWorld(Camp));
        moving = false;
        attackAnimation = 0;
        attackImpactPending = false;
        attackImpact = PlayerStrike::None;
        attackCooldown = 0;
        dodgeRemaining = dodgeCooldown = 0;
        enemyAttackImpacts.clear();
        playerDamaged = playerRecovered = false;
        invulnerability = 2;
        navigationTime = 0;
        hurtFlash = 0;
        levelUpNoticeTime = 0;
        stats.health = stats.MaxHealth();

        std::uniform_int_distribution<int> coordinate(3, MapSize - 4);
        const std::array<Position, 5> destinations = {WorldLayout::HunterCamp(),
                                                      WorldLayout::Waystation(),
                                                      WorldLayout::OldShrine(),
                                                      WorldLayout::VillageCenter(4),
                                                      WorldLayout::RaiderCamp()};
        for (int lake = 0; lake < 56; ++lake)
        {
            float cx = float(coordinate(random)), cy = float(coordinate(random));
            float rx = 3.5f + float(random() % 65) / 10.0f;
            float ry = 3.5f + float(random() % 65) / 10.0f;
            int minX = (std::max)(1, int(cx - rx - 1)), maxX = (std::min)(MapSize - 2, int(cx + rx + 1));
            int minY = (std::max)(1, int(cy - ry - 1)), maxY = (std::min)(MapSize - 2, int(cy + ry + 1));
            for (int y = minY; y <= maxY; ++y)
            {
                for (int x = minX; x <= maxX; ++x)
                {
                    Position p = {x + .5f, y + .5f, 0};
                    bool reserved = WorldLayout::InStoryDistrict(p) || WorldLayout::InVillage(p);
                    for (const Position& destination : destinations)
                    {
                        reserved = reserved || Distance(p, destination) < 8;
                    }
                    float dx = (x - cx) / rx, dy = (y - cy) / ry;
                    float shoreline = 1.0f + .09f * std::sin(float(x) * .61f + float(lake)) +
                                      .07f * std::cos(float(y) * .73f - float(lake) * .9f);
                    if (!reserved && dx * dx + dy * dy < shoreline)
                    {
                        tiles[y * MapSize + x].terrain = Terrain::Water;
                    }
                }
            }
        }

        for (int y = 6; y <= 27; ++y)
        {
            for (int x = 26; x <= 38; ++x)
            {
                tiles[(y + WorldLayout::TownOffsetY) * MapSize + x + WorldLayout::TownOffsetX].terrain =
                    Terrain::Water;
            }
        }
        auto road = [&](Position from, Position to)
        {
            int x = int(from.x), y = int(from.y), tx = int(to.x), ty = int(to.y);
            while (x != tx || y != ty)
            {
                Carve(x, y);
                Carve(x + 1, y);
                Carve(x, y + 1);
                if (x != tx)
                {
                    x += x < tx ? 1 : -1;
                }
                else
                {
                    y += y < ty ? 1 : -1;
                }
            }
            Carve(x, y);
            Carve(x + 1, y);
            Carve(x, y + 1);
        };
        for (const auto& destination : destinations)
        {
            road(Camp, destination);
        }
        for (const Position& destination : {Position{24.5f, 28.5f, 0},
                                            Position{24.5f, 232.5f, 0},
                                            Position{232.5f, 35.5f, 0},
                                            Position{232.5f, 232.5f, 0}})
        {
            road(Camp, destination);
        }
        road(WorldLayout::HunterCamp(), WorldLayout::OldShrine());
        road(WorldLayout::OldShrine(), WorldLayout::RaiderCamp());
        for (int village = 0; village < WorldLayout::VillageCount; ++village)
        {
            Position c = WorldLayout::VillageCenter(village);
            road(c, WorldLayout::VillageCenter(WorldLayout::VillageNeighbour(village)));
            if (village == 0)
            {
                continue;
            }
            for (int offset = -12; offset <= 12; offset += 6)
            {
                road({c.x - 15, c.y + float(offset), 0}, {c.x + 15, c.y + float(offset), 0});
                road({c.x + float(offset), c.y - 15, 0}, {c.x + float(offset), c.y + 15, 0});
            }
        }
        for (int route = 0; route < 20; ++route)
        {
            road(Camp, {float(coordinate(random)), float(coordinate(random)), 0});
        }
        for (int y = 5; y <= 33; y += 6)
        {
            road(WorldLayout::Town(5, float(y)), WorldLayout::Town(30, float(y)));
        }
        for (int x = 5; x <= 23; x += 6)
        {
            road(WorldLayout::Town(float(x), 5), WorldLayout::Town(float(x), 33));
        }
        road(WorldLayout::Town(13, 12), WorldLayout::Town(25, 12));
        road(WorldLayout::Town(23, 7), WorldLayout::Town(23, 29));
        road(WorldLayout::Town(19, 24), WorldLayout::Town(25, 24));
        road(WorldLayout::Town(21, 17), WorldLayout::Town(30, 17));
        ConnectGround();

        // Removing a tile whose eight-neighbour ring is open cannot disconnect the ground.
        // This local invariant avoids a whole-world flood fill for every tree.
        auto addBlock = [&](int x, int y, int kind)
        {
            if (!Open(x, y) || At(x, y).terrain == Terrain::Road)
            {
                return;
            }
            for (int dy = -1; dy <= 1; ++dy)
            {
                for (int dx = -1; dx <= 1; ++dx)
                {
                    if (!Open(x + dx, y + dy))
                    {
                        return;
                    }
                }
            }
            tiles[y * MapSize + x].blocked = true;
            AddProp({x + .5f, y + .5f, 0}, kind, true);
            Perf::Count(Perf::Counter::WorldPropsAdded);
        };
        for (int x = 8; x <= 23; x += 5)
        {
            for (int y = 8; y <= 32; y += 6)
            {
                addBlock(x + WorldLayout::TownOffsetX,
                         y + WorldLayout::TownOffsetY,
                         x == 8 && y == 8 ? 19 : int(random() % 2));
            }
        }
        for (Position p : {WorldLayout::Town(12, 9), WorldLayout::Town(14, 9), WorldLayout::Town(18, 15)})
        {
            AddProp(p, 2);
        }
        AddProp(WorldLayout::Town(12, 4), 3);
        AddProp(WorldLayout::Town(14, 4), 3);
        AddProp(WorldLayout::Town(16, 21), 4);
        for (int y = 7; y <= 31; y += 6)
        {
            AddProp(WorldLayout::Town(14, float(y)), 5);
        }
        for (const Position& destination : destinations)
        {
            AddProp({destination.x - 3, destination.y - 2, 0}, 1);
            AddProp({destination.x + 3, destination.y - 2, 0}, 1);
            AddProp({destination.x, destination.y + 2, 0}, 5);
            AddProp({destination.x - 3, destination.y + 3, 0}, 6);
            AddProp({destination.x + 3, destination.y + 3, 0}, 6);
        }
        for (int village = 1; village < WorldLayout::VillageCount; ++village)
        {
            Position c = WorldLayout::VillageCenter(village);
            for (int y = -9; y <= 9; y += 6)
            {
                for (int x = -9; x <= 9; x += 6)
                {
                    addBlock(int(c.x) + x,
                             int(c.y) + y,
                             x == -9 && y == -9           ? 19
                             : (x + y + village) % 3 == 0 ? 0
                                                          : 1);
                }
            }
            AddProp({c.x - 5, c.y - 3, 0}, 2);
            AddProp({c.x + 5, c.y - 3, 0}, 2);
            AddProp({c.x, c.y + 5, 0}, 6);
            AddProp({c.x - 15, c.y, 0}, 3);
            AddProp({c.x + 15, c.y, 0}, 3);
            for (int offset : {-12, 0, 12})
            {
                AddProp({c.x + float(offset), c.y + 2, 0}, 5);
                AddProp({c.x + float(offset), c.y - 5, 0}, 11);
            }
        }
        for (int village = 0; village < WorldLayout::VillageCount; ++village)
        {
            const Position c = WorldLayout::VillageCenter(village);
            // Farm cattle and rice cargo are scenery, not hostile respawning wildlife.
            if (Open(int(c.x) + 11, int(c.y) + 13))
            {
                AddProp({c.x + 11, c.y + 13, 0}, 18);
            }
            if (Open(int(c.x) + 9, int(c.y) + 13))
            {
                AddProp({c.x + 9, c.y + 13, 0}, 13);
            }
        }
        for (int attempt = 0; attempt < 19500; ++attempt)
        {
            int x = coordinate(random), y = coordinate(random);
            Position p = {x + .5f, y + .5f, 0};
            bool reserved = WorldLayout::InStoryDistrict(p) || WorldLayout::InVillage(p);
            for (const Position& destination : destinations)
            {
                reserved = reserved || Distance(p, destination) < 7;
            }
            if (!reserved)
            {
                int tree = (x * 13 + y * 7) % 5;
                addBlock(x, y, tree < 2 ? 7 : tree < 4 ? 16 : 17);
            }
        }

        // Keep a spawn list of valid centers. No unbounded rejection loops.
        spawnCandidates.clear();
        for (int y = 2; y < MapSize - 2; ++y)
        {
            for (int x = 2; x < MapSize - 2; ++x)
            {
                Position p = ToWorld({x + .5f, y + .5f, 0});
                if (WorldLayout::BetweenVillages(p) && Walkable(p.x, p.y))
                {
                    spawnCandidates.push_back(p);
                }
            }
        }
        std::shuffle(spawnCandidates.begin(), spawnCandidates.end(), random);
        std::vector<Position> beastHomes;
        const auto spawnBeast = [&](const Position& p, int kind)
        {
            Enemy& enemy = scene.Create<Enemy>(enemyRoot, "Beast", ActorKind::Enemy);
            enemy.SetWorldPosition(p);
            enemy.home = enemy.LocalPosition();
            beastHomes.push_back(p);
            enemy.drawable = true;
            enemy.shadowWidth = 30;
            Actor& status = scene.Create(enemy.Id(), "HealthAndHit", ActorKind::Effect);
            status.drawable = true;
            status.pass = ScenePass::Effects;
            status.variant = int(ActorEffect::EnemyStatus);
            enemy.kind = kind;
            enemy.health = enemy.maxHealth = 42 + enemy.kind * 18;
            enemy.phase = float(random() % 100) / 10;
        };

        // The main road is carved before obstacles, so every world has nearby low-tier prey.
        const Position hunt = WorldLayout::OpeningHunt();
        for (float offset : {-13.0f, -8.0f, -3.0f, 3.0f, 8.0f, 13.0f})
        {
            const Position home = ToWorld({hunt.x + offset, hunt.y + 1.0f, hunt.z});
            if (Walkable(home.x, home.y))
            {
                spawnBeast(home, 0);
            }
        }

        for (const auto& p : spawnCandidates)
        {
            bool crowded = false;
            for (const Position& home : beastHomes)
            {
                if (Distance(home, p) < 3.8f)
                {
                    crowded = true;
                    break;
                }
            }
            if (crowded)
            {
                continue;
            }
            spawnBeast(p, int(random() % 3));
            if (beastHomes.size() == WorldLayout::MonsterCount)
            {
                break;
            }
        }

        for (int y = 0; y < MapSize; ++y)
        {
            for (int x = 0; x < MapSize; ++x)
            {
                int chunk =
                    (y / WorldLayout::ChunkSize) * WorldLayout::ChunksPerSide + x / WorldLayout::ChunkSize;
                Actor& tile = scene.Create(terrainChunks[chunk], "Tile", ActorKind::Terrain);
                tile.SetLocalPosition({x + .5f, y + .5f, 0});
                tile.pass = ScenePass::Ground;
                tile.drawable = true;
                Terrain terrain = At(x, y).terrain;
                tile.variant = terrain == Terrain::Water  ? 5
                               : terrain == Terrain::Road ? 4
                                                          : (x * 17 + y * 31) % 4;
                tile.model = "tile" + std::to_string(tile.variant);
            }
        }
        BuildHarborScenery();
        generating = false;
        RefreshActorObstacles();
        RefreshTerrainAppearance();
        UpdateVisibleChunks();
        UpdateActorModels(scene.Actors<Enemy>(ActorKind::Enemy));
        BuildNavigation();
        Notify(
            L"\uc0ac\ub0e5\ud130\uc5d0 \ub3c4\ucc29\ud588\ub2e4. \uc9d0\uc2b9\uc744 \uc7a1\uace0, \uc804\ub9ac\ud488\uc744 \ucc59\uae30\uba70 \ubab8\uc744 \ub2e8\ub828\ud574 \ubcf4\uc790.");
    }

    void FirstLevel::DrainFloodedLane()
    {
        Perf::Scope scope(Perf::Cpu::StoryUpdate);
        // Change shared terrain Actors once, not a render-only overlay or a second tile map.
        for (ActorId id : scene.FindByKind(ActorKind::Terrain))
        {
            Actor& tile = scene.Get(id);
            Position p = tile.WorldPosition();
            float x = p.x - WorldLayout::TownOffsetX;
            float y = p.y - WorldLayout::TownOffsetY;
            if (tile.variant == 5 && x >= 26 && x < 31 && y >= 19 && y < 27)
            {
                tile.SetVariant(4);
                tile.model = "tile4";
                Perf::Count(Perf::Counter::TerrainTilesChanged);
            }
        }
        RefreshActorObstacles();
        RefreshTerrainAppearance();
        navigationTime = 0;
    }

    void FirstLevel::RefreshTerrainAppearance()
    {
        Perf::Scope scope(Perf::Cpu::TerrainAppearance);
        // Rebuild only after generation or a terrain mutation, never from the render loop.
        const auto water = [&](int x, int y)
        {
            return x >= 0 && y >= 0 && x < MapSize && y < MapSize && At(x, y).terrain == Terrain::Water;
        };
        const auto road = [&](int x, int y)
        {
            return x >= 0 && y >= 0 && x < MapSize && y < MapSize && At(x, y).terrain == Terrain::Road;
        };
        for (ActorId id : scene.FindByKind(ActorKind::Terrain, false))
        {
            Actor& tile = scene.Get(id);
            Position p = ToGrid(tile.WorldPosition());
            int x = int(std::floor(p.x)), y = int(std::floor(p.y));
            bool isWater = water(x, y), isRoad = road(x, y);
            int waterMask = 0, roadMask = 0;
            const int dx[] = {-1, 1, 0, 0};
            const int dy[] = {0, 0, -1, 1};
            for (int edge = 0; edge < 4; ++edge)
            {
                if (water(x + dx[edge], y + dy[edge]) != isWater)
                {
                    waterMask |= 1 << edge;
                }
                if (road(x + dx[edge], y + dy[edge]) != isRoad)
                {
                    roadMask |= 1 << edge;
                }
            }
            float depth = 0;
            if (isWater)
            {
                int distance = 4;
                for (int yy = -3; yy <= 3; ++yy)
                {
                    for (int xx = -3; xx <= 3; ++xx)
                    {
                        if (!water(x + xx, y + yy))
                        {
                            distance = (std::min)(distance, std::abs(xx) + std::abs(yy));
                        }
                    }
                }
                depth = float(distance) * .25f;
                if (waterMask)
                {
                    Perf::Count(Perf::Counter::ShorelineTiles);
                }
            }
            bool wetLane = x >= WorldLayout::TownOffsetX + 26 && x < WorldLayout::TownOffsetX + 31 &&
                           y >= WorldLayout::TownOffsetY + 19 && y < WorldLayout::TownOffsetY + 27;
            tile.surfaceData = {{float(waterMask), float(roadMask), depth, wetLane ? 1.0f : 0.0f}};
            Perf::Count(Perf::Counter::TerrainAppearanceTiles);
        }
    }

    void FirstLevel::BuildHarborScenery()
    {
        Perf::Scope scope(Perf::Cpu::SceneryBuild);
        // Decoration never changes collision, road connectivity or navigation fields.
        const auto place = [&](const Position& position, int kind)
        {
            AddProp(position, kind);
            Perf::Count(Perf::Counter::SceneryProps);
        };
        for (int y = 2; y < MapSize - 2; ++y)
        {
            for (int x = 2; x < MapSize - 2; ++x)
            {
                if (At(x, y).terrain != Terrain::Grass || At(x, y).blocked)
                {
                    continue;
                }
                bool shore = At(x - 1, y).terrain == Terrain::Water ||
                             At(x + 1, y).terrain == Terrain::Water ||
                             At(x, y - 1).terrain == Terrain::Water || At(x, y + 1).terrain == Terrain::Water;
                unsigned pattern = (unsigned(x) * 73856093u) ^ (unsigned(y) * 19349663u) ^ seed;
                if (shore && pattern % 4 == 0)
                {
                    place({x + .5f, y + .5f, 0}, pattern % 3 == 0 ? 9 : 8);
                }
            }
        }
        for (const Position& p : {WorldLayout::Town(10.5f, 8.5f),
                                  WorldLayout::Town(20.5f, 14.5f),
                                  WorldLayout::Town(9.5f, 26.5f)})
        {
            place(p, 11); // herb drying frames
        }
        place(WorldLayout::Town(17.5f, 8.5f), 12);
        place(WorldLayout::Town(11.5f, 20.5f), 12);
        place(WorldLayout::Town(17.5f, 9.5f), 13);
        place(WorldLayout::Town(24.5f, 19.5f), 13);
        place(WorldLayout::Town(12.5f, 8.5f), 14);
        place(WorldLayout::Town(25.5f, 24.5f), 9);
        for (int x = 25; x <= 30; ++x)
        {
            if (At(x + WorldLayout::TownOffsetX, 17 + WorldLayout::TownOffsetY).terrain == Terrain::Road)
            {
                place(WorldLayout::Town(x + .5f, 17.5f), 15);
            }
        }
        // A moored boat remains a water prop, not a false walkable platform.
        const Position boat = WorldLayout::Town(34.5f, 22.5f);
        if (At(int(boat.x), int(boat.y)).terrain == Terrain::Water)
        {
            place(boat, 10);
        }
        for (const Position& p : {WorldLayout::Town(29.5f, 10.5f),
                                  WorldLayout::Town(34.5f, 25.5f),
                                  WorldLayout::HunterCamp(),
                                  WorldLayout::OldShrine()})
        {
            int cx = int(p.x) / WorldLayout::ChunkSize, cy = int(p.y) / WorldLayout::ChunkSize;
            Actor& mist = scene.Create(
                propChunks[cy * WorldLayout::ChunksPerSide + cx], "HarborMist", ActorKind::Effect);
            mist.drawable = true;
            mist.pass = ScenePass::Effects;
            mist.variant = int(ActorEffect::HarborMist);
            mist.SetWorldPosition({p.x, p.y, 18});
        }
    }

    void FirstLevel::UpdateVisibleChunks()
    {
        UpdateVisibleChunks(Player().WorldPosition());
    }

    void FirstLevel::UpdateVisibleChunks(const Position& camera)
    {
        Perf::Scope scope(Perf::Cpu::ChunkVisibility);
        const Position center = ToGrid(camera);
        for (int cy = 0; cy < WorldLayout::ChunksPerSide; ++cy)
        {
            for (int cx = 0; cx < WorldLayout::ChunksPerSide; ++cx)
            {
                // Project the chunk bounds into the same fixed 1280x800 camera as the renderer.
                // Include tall scenery and the movement margin, not only tile centers.
                float minX = static_cast<float>(cx * WorldLayout::ChunkSize);
                float maxX = minX + WorldLayout::ChunkSize;
                float minY = static_cast<float>(cy * WorldLayout::ChunkSize);
                float maxY = minY + WorldLayout::ChunkSize;
                float left = ((minX - maxY) - (center.x - center.y)) * HalfTileWidth;
                float right = ((maxX - minY) - (center.x - center.y)) * HalfTileWidth;
                float top = ((minX + minY) - (center.x + center.y)) * HalfTileHeight;
                float bottom = ((maxX + maxY) - (center.x + center.y)) * HalfTileHeight;
                bool visible = right > -900 && left < 900 && bottom > -650 && top < 920;
                int index = cy * WorldLayout::ChunksPerSide + cx;
                scene.Get(terrainChunks[index]).SetVisible(visible);
                scene.Get(propChunks[index]).SetVisible(visible);
                if (visible)
                {
                    Perf::Count(Perf::Counter::ChunksVisible);
                }
            }
        }
    }

    void FirstLevel::Move(Actor& actor, float dx, float dy)
    {
        Position position = actor.WorldPosition();
        int steps = (std::max)(1, int(std::ceil((std::max)(std::abs(dx), std::abs(dy)) / .1f)));
        dx /= steps;
        dy /= steps;
        for (int i = 0; i < steps; ++i)
        {
            if (Walkable(position.x + dx, position.y))
            {
                position.x += dx;
            }
            if (Walkable(position.x, position.y + dy))
            {
                position.y += dy;
            }
        }
        actor.SetWorldPosition(position);
    }

    bool FirstLevel::BeginDodge(float sx, float sy)
    {
        if (!CanDodge())
        {
            return false;
        }

        const float length = std::hypot(sx, sy);
        dodgeX = length > 0 ? sx / length : facingX;
        dodgeY = length > 0 ? sy / length : facingY;
        dodgeRemaining = DodgeDuration;
        dodgeCooldown = DodgeCooldown;
        return true;
    }

    void FirstLevel::MovePlayer(float sx, float sy, float dt)
    {
        Perf::Scope scope(Perf::Cpu::Movement);
        moving = false;
        if (!Player().IsActive())
        {
            return;
        }
        const bool dodging = Dodging();
        if (dodging)
        {
            sx = dodgeX;
            sy = dodgeY;
        }
        const float length = std::hypot(sx, sy);
        if (length <= 0)
        {
            return;
        }
        if (attackAnimation <= 0)
        {
            facingX = sx / length;
            facingY = sy / length;
            Player().visualDirection = CharacterPresentation::ScreenDirection(facingX, facingY);
            if (std::abs(facingX) > .1f)
            {
                Player().mirrorModel = facingX < 0;
            }
        }
        Position before = Player().WorldPosition();
        // Travel still follows WASD while the current swing keeps its original direction.
        float moveX = sx / length, moveY = sy / length;
        const float moveTime = dodging ? (std::min)(dt, dodgeRemaining) : dt;
        const float speed = MoveSpeed * (dodging ? DodgeSpeedScale : 1.0f);
        float dx = (moveX / 96 + moveY / 48) * speed * moveTime;
        float dy = (moveY / 48 - moveX / 96) * speed * moveTime;
        Move(Player(), dx, dy);
        moving = Distance(before, Player().WorldPosition()) > .0001f;
        if (moving)
        {
            walkPhase += moveTime * (dodging ? 24.0f : 10.0f);
            if (!dodging && attackAnimation <= 0)
            {
                const Position after = Player().WorldPosition();
                const float actualX = ((after.x - before.x) - (after.y - before.y)) * HalfTileWidth;
                const float actualY = ((after.x - before.x) + (after.y - before.y)) * HalfTileHeight;
                const float actualLength = std::hypot(actualX, actualY);
                facingX = actualX / actualLength;
                facingY = actualY / actualLength;
                Player().visualDirection = CharacterPresentation::ScreenDirection(facingX, facingY);
            }
        }
    }

    bool FirstLevel::ClearLine(const Position& from, const Position& to) const
    {
        Position start = ToGrid(from);
        Position finish = ToGrid(to);
        int steps = (std::max)(1, int(std::ceil(Distance(from, to) * 10)));
        for (int i = 0; i <= steps; ++i)
        {
            float t = float(i) / steps;
            if (!Open(int(std::floor(start.x + (finish.x - start.x) * t)),
                      int(std::floor(start.y + (finish.y - start.y) * t))))
            {
                return false;
            }
        }
        return true;
    }

    void FirstLevel::AwardExperience(int amount)
    {
        const int previousLevel = stats.level;
        stats.GainExperience(amount);
        if (stats.level > previousLevel)
        {
            levelUpNoticeTime = 6;
        }
    }

    void FirstLevel::Kill(Enemy& enemy, bool playerCredit)
    {
        CancelEnemyAttack(enemy);
        enemy.health = 0;
        enemy.respawn = WorldLayout::RespawnDelaySeconds;
        enemy.deathPosition = enemy.WorldPosition();
        enemy.moving = false;
        enemy.SetVisible(false);
        if (!playerCredit)
        {
            return;
        }
        ++stats.kills;
        const int reward = 25 + enemy.kind * 10;
        AwardExperience(reward);

        // Kill state changes before rewards; a held attack cannot award XP twice.
        auto existing = scene.FindByKind(ActorKind::Loot, false);
        if (existing.size() > 180)
        {
            for (size_t i = 0; i < 30; ++i)
            {
                scene.Destroy(existing[i]);
            }
        }
        AddLoot(enemy.WorldPosition(), LootKind::Coins, 3 + enemy.kind * 2);
        const LootKind material = enemy.kind != 0 && random() % 3 == 0 ? LootKind::Potion : LootKind::Hide;
        AddLoot(enemy.WorldPosition(), material, 1);
        Notify(L"\uacbd\ud5d8\uce58 +" + std::to_wstring(reward) +
               L" \u00b7 \ub5a8\uc5b4\uc9c4 \uc804\ub9ac\ud488\uc740 E\ub85c \ucc59\uae30\uc790.");
    }

    bool FirstLevel::RespawnEnemy(Enemy& enemy,
                                  const std::vector<Enemy*>& enemies,
                                  std::optional<std::vector<Actor*>>& people)
    {
        Perf::Scope scope(Perf::Cpu::EnemyRespawn);
        if (spawnCandidates.empty())
        {
            return false;
        }
        Perf::Count(Perf::Counter::EnemyListReuses);
        if (people)
        {
            Perf::Count(Perf::Counter::NpcListReuses);
        }
        else
        {
            people.emplace(scene.Actors<Actor>(ActorKind::Npc));
        }
        size_t start = size_t(random()) % spawnCandidates.size();
        for (size_t attempt = 0; attempt < 128 && attempt < spawnCandidates.size(); ++attempt)
        {
            const Position& p = spawnCandidates[(start + attempt) % spawnCandidates.size()];
            Perf::Count(Perf::Counter::RespawnCandidates);
            if (!WorldLayout::BetweenVillages(p) || !Walkable(p.x, p.y) ||
                Distance(p, enemy.deathPosition) < 12 || Distance(p, Player().WorldPosition()) < 20)
            {
                continue;
            }
            bool occupied = false;
            for (const Enemy* other : enemies)
            {
                occupied = occupied || (other != &enemy && other->health > 0 &&
                                        Distance(p, other->WorldPosition()) < 2.5f);
            }
            for (const Actor* person : *people)
            {
                occupied = occupied || Distance(p, person->WorldPosition()) < 3;
            }
            if (occupied)
            {
                continue;
            }
            enemy.SetWorldPosition(p);
            enemy.home = enemy.LocalPosition();
            enemy.SetVisible(true);
            enemy.health = enemy.maxHealth;
            enemy.cooldown = 1;
            CancelEnemyAttack(enemy);
            enemy.locomotionPhase = 0;
            enemy.running = false;
            enemy.moving = false;
            Perf::Count(Perf::Counter::EnemyRespawns);
            return true;
        }
        return false;
    }

    bool FirstLevel::Attack()
    {
        Perf::Scope scope(Perf::Cpu::Combat);
        if (!Player().IsActive() || attackCooldown > 0 || Dodging())
        {
            return false;
        }
        attackCooldown = .48f;
        attackAnimation = CharacterPresentation::AttackDuration;
        attackImpactPending = true;
        attackImpact = PlayerStrike::None;
        UpdateActorModels(scene.Actors<Enemy>(ActorKind::Enemy));
        return true;
    }

    PlayerStrike FirstLevel::ConsumeAttackImpact()
    {
        return std::exchange(attackImpact, PlayerStrike::None);
    }

    PlayerStrike FirstLevel::CheckPlayerStrike(const Actor& target) const
    {
        constexpr float attackRange = 78;
        constexpr float hintRange = 112;
        const Position hero = Player().WorldPosition(), position = target.WorldPosition();
        const float dx = position.x - hero.x, dy = position.y - hero.y;
        const float sx = (dx - dy) * HalfTileWidth, sy = (dx + dy) * HalfTileHeight;
        const float distance = std::hypot(sx, sy);
        if (distance > hintRange)
        {
            return PlayerStrike::NoTarget;
        }

        const bool inFront = distance <= 12 || (sx * facingX + sy * facingY) / distance >= .1f;
        if (distance > attackRange)
        {
            return inFront ? PlayerStrike::OutOfRange : PlayerStrike::NoTarget;
        }
        if (!inFront)
        {
            return PlayerStrike::WrongDirection;
        }
        return ClearLine(hero, position) ? PlayerStrike::Hit : PlayerStrike::Obstructed;
    }

    PlayerStrike FirstLevel::ResolveAttackImpact(const std::vector<Enemy*>& enemies)
    {
        Perf::Scope scope(Perf::Cpu::Combat);
        Perf::Count(Perf::Counter::EnemyListReuses);
        PlayerStrike result = PlayerStrike::NoTarget;
        for (Enemy* enemy : enemies)
        {
            if (enemy->health <= 0)
            {
                continue;
            }
            const PlayerStrike strike = CheckPlayerStrike(*enemy);
            if (strike == PlayerStrike::Hit)
            {
                DamageEnemy(*enemy, stats.Attack(), true);
            }
            result = (std::max)(result, strike);
        }
        return result;
    }

    bool FirstLevel::DamageEnemy(Enemy& enemy, int damage, bool playerCredit, ActorId source)
    {
        if (enemy.health <= 0 || !enemy.IsActive() || damage <= 0)
        {
            return false;
        }
        const int appliedDamage = (std::min)(enemy.health, damage);
        enemy.health -= damage;
        ReportHit(enemy, appliedDamage, playerCredit ? Player().Id() : source);
        enemy.flash = .18f;
        if (enemy.health <= 0)
        {
            Kill(enemy, playerCredit);
            return true;
        }
        return false;
    }

    float FirstLevel::HitFlash(const Actor& actor) const
    {
        return (std::max)(0.0f, (std::min)(1.0f, (actor.hitFlashUntil - feedbackTime) / .13f));
    }

    Position FirstLevel::HitCameraOffset() const
    {
        const float sx = std::sin(feedbackTime * 91) * cameraImpulse;
        const float sy = std::cos(feedbackTime * 77) * cameraImpulse * .45f;
        return {sx / 96 + sy / 48, sy / 48 - sx / 96, 0};
    }

    void FirstLevel::ReportHit(Actor& target, int damage, ActorId source)
    {
        Perf::Scope scope(Perf::Cpu::HitFeedbackSpawn);
        if (damage <= 0 || impactCount == 0)
        {
            return;
        }
        target.hitFlashUntil = feedbackTime + .13f;
        const bool outgoing = source == Player().Id();
        const bool incoming = target.Id() == Player().Id();
        if (!outgoing && !incoming && Distance(target.WorldPosition(), Player().WorldPosition()) > 30)
        {
            Perf::Count(Perf::Counter::HitEffectsSkipped);
            return;
        }
        HitImpact& impact = static_cast<HitImpact&>(scene.Get(impactActors[nextImpact]));
        nextImpact = (nextImpact + 1) % impactCount;
        if (impact.IsActive())
        {
            Perf::Count(Perf::Counter::HitEffectsOverwritten);
        }
        Position p = target.WorldPosition();
        p.z += (std::max)(24.0f, target.visualHeight * .48f);
        impact.SetWorldPosition(p);
        impact.age = 0;
        impact.damage = damage;
        impact.outgoing = outgoing;
        impact.incoming = incoming;
        if (const Actor* attacker = scene.Find(source))
        {
            const Position from = attacker->WorldPosition(), to = target.WorldPosition();
            float dx = ((to.x - from.x) - (to.y - from.y)) * HalfTileWidth;
            float dy = ((to.x - from.x) + (to.y - from.y)) * HalfTileHeight;
            float length = std::hypot(dx, dy);
            impact.directionX = length > .001f ? dx / length : 1.0f;
            impact.directionY = length > .001f ? dy / length : 0.0f;
        }
        else
        {
            impact.directionX = 1;
            impact.directionY = 0;
        }
        impact.SetActive(true);
        if (outgoing || incoming)
        {
            cameraImpulse = (std::max)(cameraImpulse, incoming ? 4.0f : 2.6f);
        }
        Perf::Count(Perf::Counter::HitEffectsSpawned);
    }

    void FirstLevel::UpdateHitFeedback(float dt)
    {
        Perf::Scope scope(Perf::Cpu::HitFeedbackUpdate);
        feedbackTime += dt;
        cameraImpulse *= std::exp(-24.0f * dt);
        for (size_t i = 0; i < impactCount; ++i)
        {
            HitImpact& impact = static_cast<HitImpact&>(scene.Get(impactActors[i]));
            if (!impact.IsActive())
            {
                continue;
            }
            Perf::Count(Perf::Counter::HitEffectsActive);
            impact.age += dt;
            if (impact.age >= impact.duration)
            {
                impact.SetActive(false);
            }
        }
    }

    bool FirstLevel::BeginEnemyAttack(Enemy& enemy, ActorId targetId)
    {
        Perf::Scope scope(Perf::Cpu::EnemyCombat);
        Actor* target = scene.Find(targetId);
        if (enemy.health <= 0 || enemy.cooldown > 0 || enemy.attackTime >= 0 || !target ||
            !target->IsActive() ||
            Distance(enemy.WorldPosition(), target->WorldPosition()) >
                CharacterPresentation::BeastAttackRange ||
            !ClearLine(enemy.WorldPosition(), target->WorldPosition()))
        {
            return false;
        }
        Position from = enemy.WorldPosition(), to = target->WorldPosition();
        float dx = to.x - from.x, dy = to.y - from.y, length = std::hypot(dx, dy);
        if (length < .001f)
        {
            return false;
        }
        enemy.attackForward = {dx / length, dy / length, 0};
        enemy.visualDirection =
            CharacterPresentation::ScreenDirection((dx - dy) * HalfTileWidth, (dx + dy) * HalfTileHeight);
        enemy.attackTarget = targetId;
        enemy.attackTime = 0;
        enemy.attackImpactPending = true;
        enemy.cooldown = CharacterPresentation::BeastAttackDuration(enemy.kind) + .35f;
        enemy.moving = enemy.running = false;
        enemy.model = "beast" + std::to_string(enemy.kind) + "_attack0";
        Perf::Count(Perf::Counter::EnemyAttacksStarted);
        return true;
    }

    void FirstLevel::CancelEnemyAttack(Enemy& enemy)
    {
        if (enemy.attackTime >= 0)
        {
            Perf::Count(Perf::Counter::EnemyAttacksCanceled);
        }
        enemy.attackTime = -1;
        enemy.attackTarget = InvalidActorId;
        enemy.attackImpactPending = false;
        enemy.moving = enemy.running = false;
        enemy.model = "beast" + std::to_string(enemy.kind) + "_idle";
    }

    void FirstLevel::CancelEnemyAttacksTargeting(ActorId target)
    {
        // May be called inside enemy_combat on player death; avoid nesting the same CPU key.
        Perf::Scope scope(Perf::Cpu::Combat);
        for (Enemy* enemy : scene.Actors<Enemy>(ActorKind::Enemy))
        {
            if (enemy->attackTarget == target)
            {
                CancelEnemyAttack(*enemy);
            }
        }
    }

    void FirstLevel::UpdateEnemyAttack(Enemy& enemy, float dt)
    {
        Perf::Scope scope(Perf::Cpu::EnemyCombat);
        Perf::Count(Perf::Counter::EnemyAttackUpdates);
        enemy.moving = enemy.running = false;
        Actor* target = scene.Find(enemy.attackTarget);
        if (!target || !target->IsActive())
        {
            CancelEnemyAttack(enemy);
            return;
        }
        const float duration = CharacterPresentation::BeastAttackDuration(enemy.kind);
        enemy.attackTime = (std::min)(duration, enemy.attackTime + dt);
        if (enemy.attackImpactPending &&
            enemy.attackTime >= duration * CharacterPresentation::BeastImpactFraction)
        {
            enemy.attackImpactPending = false;
            Perf::Count(Perf::Counter::EnemyAttackImpacts);
            const Position from = enemy.WorldPosition(), to = target->WorldPosition();
            const float dx = to.x - from.x, dy = to.y - from.y, distance = std::hypot(dx, dy);
            const bool inFront =
                distance < .001f || (dx * enemy.attackForward.x + dy * enemy.attackForward.y) / distance >=
                                        CharacterPresentation::BeastAttackConeDot;
            const Position gridTarget = ToGrid(to);
            const bool safe = target->Id() == Player().Id() && InCamp(int(gridTarget.x), int(gridTarget.y));
            if (distance <= CharacterPresentation::BeastAttackRange && inFront && !safe &&
                ClearLine(from, to))
            {
                if (target->Id() == Player().Id())
                {
                    Perf::Count(DamagePlayer(11 + enemy.kind * 3, enemy.Id())
                                    ? Perf::Counter::EnemyAttackHits
                                    : Perf::Counter::EnemyAttackMisses);
                }
                else
                {
                    // Harbor owns NPC health and consumes this one-shot impact before NPC movement.
                    enemyAttackImpacts.push_back({enemy.Id(), target->Id(), 5 + enemy.kind * 2});
                }
            }
            else
            {
                Perf::Count(Perf::Counter::EnemyAttackMisses);
            }
        }
        if (enemy.attackTime >= duration)
        {
            enemy.attackTime = -1;
            enemy.attackTarget = InvalidActorId;
            enemy.attackImpactPending = false;
        }
    }

    std::vector<EnemyAttackImpact> FirstLevel::ConsumeEnemyAttackImpacts()
    {
        std::vector<EnemyAttackImpact> impacts;
        impacts.swap(enemyAttackImpacts);
        return impacts;
    }

    bool FirstLevel::DamagePlayer(int damage, ActorId source)
    {
        if (invulnerability > 0 || !Player().IsActive() || damage <= 0)
        {
            return false;
        }
        if (dodgeRemaining > DodgeDuration - DodgeProtection)
        {
            return false;
        }
        const int appliedDamage = (std::min)(stats.health, (std::max)(1, damage - stats.Defense()));
        stats.health -= appliedDamage;
        ReportHit(Player(), appliedDamage, source);
        playerDamaged = true;
        invulnerability = .6f;
        hurtFlash = .22f;
        if (stats.health <= 0)
        {
            RecoverPlayer();
        }
        return true;
    }

    void FirstLevel::RecoverPlayer()
    {
        Actor& hero = Player();
        const Position fallenAt = hero.WorldPosition();
        Position recoveryPoint = fallenAt;
        int recoveryVillage = -1;
        float closest = std::numeric_limits<float>::infinity();
        for (int village = 0; village < WorldLayout::VillageCount; ++village)
        {
            const Position market = ToWorld(WorldLayout::VillageMarket(village));
            const float distance = Distance(fallenAt, market);
            if (distance < closest && Walkable(market.x, market.y))
            {
                closest = distance;
                recoveryPoint = market;
                recoveryVillage = village;
            }
        }

        CancelEnemyAttacksTargeting(hero.Id());
        moving = false;
        attackAnimation = attackCooldown = 0;
        dodgeRemaining = dodgeCooldown = 0;
        attackImpactPending = false;
        attackImpact = PlayerStrike::None;
        hero.SetWorldPosition(recoveryPoint);
        stats.health = stats.MaxHealth();
        invulnerability = 3;
        hurtFlash = cameraImpulse = 0;
        navigationTime = 0;
        playerRecovered = true;

        if (recoveryVillage >= 0)
        {
            Notify(
                std::wstring(WorldLayout::VillageName(recoveryVillage)) +
                L" \uc7a5\ud130\uc5d0\uc11c \ub208\uc744 \ub5b4\ub2e4. \uccb4\ub825\uc744 \ud68c\ubcf5\ud588\ub2e4.");
        }
        else
        {
            Notify(
                L"\uc4f0\ub7ec\uc84c\ub2e4\uac00 \ub2e4\uc2dc \uc77c\uc5b4\uc130\ub2e4. \uccb4\ub825\uc744 \ud68c\ubcf5\ud588\ub2e4.");
        }
    }

    bool FirstLevel::ConsumePlayerDamage()
    {
        return std::exchange(playerDamaged, false);
    }

    bool FirstLevel::ConsumePlayerRecovery()
    {
        const bool recovered = playerRecovered;
        playerRecovered = false;
        return recovered;
    }

    void FirstLevel::MoveActor(Actor& actor, float dx, float dy)
    {
        Move(actor, dx, dy);
    }

    std::vector<Position> FirstLevel::FindPath(const Position& from,
                                               const Position& to,
                                               PathPurpose purpose) const
    {
        const bool quest = purpose == PathPurpose::Quest;
        Perf::Scope scope(quest ? Perf::Cpu::QuestRouteSearch : Perf::Cpu::NpcNavigation);
        const auto visited = quest ? Perf::Counter::QuestRouteCells : Perf::Counter::NpcPathCells;
        Position a = ToGrid(from), b = ToGrid(to);
        int sx = int(std::floor(a.x)), sy = int(std::floor(a.y));
        int tx = int(std::floor(b.x)), ty = int(std::floor(b.y));
        if (!Open(sx, sy) || !Open(tx, ty))
        {
            return {};
        }
        if (pathStamp.size() != MapSize * MapSize)
        {
            pathStamp.assign(MapSize * MapSize, 0);
            pathCost.resize(MapSize * MapSize);
            pathParent.resize(MapSize * MapSize);
        }
        if (++pathSearch == 0)
        {
            std::fill(pathStamp.begin(), pathStamp.end(), 0);
            pathSearch = 1;
        }

        struct Visit
        {
            int cell, cost, estimate, tie;

            bool operator<(const Visit& other) const
            {
                return estimate == other.estimate ? tie > other.tie : estimate > other.estimate;
            }
        };

        std::priority_queue<Visit> pending;
        int start = sy * MapSize + sx, goal = ty * MapSize + tx;
        auto estimate = [&](int cell)
        {
            return std::abs(cell % MapSize - tx) + std::abs(cell / MapSize - ty);
        };
        pathCost[start] = 0;
        pathParent[start] = start;
        pathStamp[start] = pathSearch;
        pending.push({start, 0, estimate(start), 0});
        bool found = false;
        while (!pending.empty())
        {
            Visit visit = pending.top();
            pending.pop();
            int cell = visit.cell;
            if (visit.cost != pathCost[cell])
            {
                continue;
            }
            Perf::Count(visited);
            if (cell == goal)
            {
                found = true;
                break;
            }
            const int dx[] = {1, -1, 0, 0}, dy[] = {0, 0, 1, -1};
            for (int k = 0; k < 4; ++k)
            {
                int x = cell % MapSize + dx[k], y = cell / MapSize + dy[k];
                if (!Open(x, y))
                {
                    continue;
                }
                int next = y * MapSize + x, cost = visit.cost + 1;
                if (pathStamp[next] != pathSearch || cost < pathCost[next])
                {
                    pathStamp[next] = pathSearch;
                    pathCost[next] = cost;
                    pathParent[next] = cell;
                    const int remaining = estimate(next);
                    pending.push({next, cost, cost + remaining, quest ? remaining : 0});
                }
            }
        }
        if (!found)
        {
            return {};
        }
        std::vector<Position> path;
        for (int cell = goal; cell != start; cell = pathParent[cell])
        {
            path.push_back(ToWorld({cell % MapSize + .5f, cell / MapSize + .5f, 0}));
        }
        std::reverse(path.begin(), path.end());
        Position center = ToWorld({sx + .5f, sy + .5f, 0});
        if (quest)
        {
            path.insert(path.begin(), center);
            return path;
        }
        if (Distance(from, center) > .12f)
        {
            path.insert(path.begin(), center);
        }
        path.push_back(to);
        return path;
    }

    std::wstring DescribeLoot(LootKind kind, int amount)
    {
        const std::wstring quantity = std::to_wstring(amount);
        switch (kind)
        {
        case LootKind::Coins:
            return L"\uc5fd\uc804 " + quantity + L"\ub0e5";
        case LootKind::Potion:
            return L"\ud68c\ubcf5\uc57d " + quantity + L"\ubcd1";
        case LootKind::Hide:
            return L"\uac00\uc8fd " + quantity + L"\uc7a5";
        }
        return {};
    }

    bool FirstLevel::CanPickUp(const Loot& loot) const
    {
        const Position player = Player().WorldPosition(), location = loot.WorldPosition();
        return loot.IsActive() && loot.IsVisible() && Distance(player, location) <= 1.3f &&
               ClearLine(player, location);
    }

    bool FirstLevel::PickUp(ActorId target)
    {
        Perf::Scope scope(Perf::Cpu::Loot);
        const auto* selected = dynamic_cast<const Loot*>(scene.Find(target));
        if (!selected || !CanPickUp(*selected))
        {
            return false;
        }

        int coins = 0;
        int hides = 0;
        int potions = 0;
        for (ActorId id : scene.FindByKind(ActorKind::Loot))
        {
            Loot* loot = dynamic_cast<Loot*>(scene.Find(id));
            if (!loot || !CanPickUp(*loot))
            {
                continue;
            }
            if (loot->kind == LootKind::Coins)
            {
                coins += loot->amount;
            }
            if (loot->kind == LootKind::Hide)
            {
                hides += loot->amount;
            }
            if (loot->kind == LootKind::Potion)
            {
                potions += loot->amount;
            }
            scene.Destroy(loot->Id());
        }
        if (coins == 0 && hides == 0 && potions == 0)
        {
            return false;
        }

        stats.coins += coins;
        stats.hides += hides;
        stats.potions += potions;
        std::wstring summary;
        const auto append = [&](LootKind kind, int amount)
        {
            if (amount > 0)
            {
                if (!summary.empty())
                {
                    summary += L" \u00b7 ";
                }
                summary += DescribeLoot(kind, amount);
            }
        };
        append(LootKind::Hide, hides);
        append(LootKind::Coins, coins);
        append(LootKind::Potion, potions);
        Notify(L"\ud68d\ub4dd \u00b7 " + summary);
        return true;
    }

    bool FirstLevel::UsePotion()
    {
        if (stats.potions <= 0)
        {
            Notify(
                L"\ud68c\ubcf5\uc57d\uc774 \uc5c6\ub2e4. \uc7a5\ud130\uc5d0\uc11c \uad6c\ud574 \ubcf4\uc790.");
            return false;
        }
        const int maxHealth = stats.MaxHealth();
        if (stats.health >= maxHealth)
        {
            Notify(L"\uccb4\ub825\uc774 \uc774\ubbf8 \uac00\ub4dd \ucc3c\ub2e4.");
            return false;
        }
        const int healed = (std::min)(stats.PotionHealing(), maxHealth - stats.health);
        --stats.potions;
        stats.health += healed;
        Notify(L"\ud68c\ubcf5\uc57d \uc0ac\uc6a9 \u00b7 \uccb4\ub825 +" + std::to_wstring(healed));
        return true;
    }

    std::wstring DescribeAttributeChange(const Stats& before, const Stats& after, int attribute)
    {
        const auto describe = [](const wchar_t* label, int current, int next)
        {
            std::wstring text = label + std::to_wstring(current);
            if (current != next)
            {
                text += L" \u2192 " + std::to_wstring(next);
            }
            return text;
        };

        switch (attribute)
        {
        case 1:
            return describe(L"\uacf5\uaca9\ub825 ", before.Attack(), after.Attack());
        case 2:
            return describe(L"\ucd5c\ub300 \uccb4\ub825 ", before.MaxHealth(), after.MaxHealth());
        case 3:
            return describe(L"\ubc29\uc5b4\ub825 ", before.Defense(), after.Defense());
        default:
            return {};
        }
    }

    void FirstLevel::Allocate(int attribute)
    {
        const Stats before = stats;
        if (stats.Allocate(attribute))
        {
            std::wstring change = DescribeAttributeChange(before, stats, attribute);
            if (before.PotionHealing() != stats.PotionHealing())
            {
                change += L" \u00b7 \ud68c\ubcf5\uc57d " + std::to_wstring(before.PotionHealing()) +
                          L" \u2192 " + std::to_wstring(stats.PotionHealing());
            }
            Notify(change + L" \u00b7 \ub0a8\uc740 \uc810\uc218 " + std::to_wstring(stats.points));
        }
        else
        {
            Notify(
                L"\uc544\uc9c1 \uc4f8 \uc218 \uc788\ub294 \ub2a5\ub825\uce58 \uc810\uc218\uac00 \uc5c6\ub2e4. \uacbd\ud5d8\uce58\ub97c \ub354 \uc313\uc544\ubcf4\uc790.");
        }
    }

    void FirstLevel::Notify(const std::wstring& text)
    {
        message = text;
        messageTime = 6;
    }

    void FirstLevel::Update(float dt)
    {
        Perf::Scope scope(Perf::Cpu::WorldUpdate);
        // These phases change beast state in place. Membership stays fixed during this update.
        const auto enemies = scene.Actors<Enemy>(ActorKind::Enemy);
        UpdateHitFeedback(dt);
        dodgeRemaining = (std::max)(0.0f, dodgeRemaining - dt);
        dodgeCooldown = (std::max)(0.0f, dodgeCooldown - dt);
        attackCooldown = (std::max)(0.0f, attackCooldown - dt);
        attackAnimation = (std::max)(0.0f, attackAnimation - dt);
        if (attackImpactPending && attackAnimation <= CharacterPresentation::AttackDuration -
                                                          CharacterPresentation::AttackImpactTime)
        {
            attackImpactPending = false;
            if (Player().IsActive())
            {
                attackImpact = ResolveAttackImpact(enemies);
            }
        }
        hurtFlash = (std::max)(0.0f, hurtFlash - dt);
        invulnerability = (std::max)(0.0f, invulnerability - dt);
        messageTime -= dt;
        levelUpNoticeTime = (std::max)(0.0f, levelUpNoticeTime - dt);
        navigationTime -= dt;
        if (navigationTime <= 0)
        {
            BuildNavigation();
            navigationTime = .35f;
        }

        for (ActorId id : scene.FindByKind(ActorKind::Loot))
        {
            Loot* loot = dynamic_cast<Loot*>(scene.Find(id));
            if (!loot)
            {
                continue;
            }
            Perf::Count(Perf::Counter::LootUpdated);
            loot->lifetime -= dt;
            if (loot->lifetime <= 0)
            {
                scene.Destroy(loot->Id());
            }
        }

        {
            Perf::Scope aiScope(Perf::Cpu::AI);
            std::optional<std::vector<Actor*>> respawnPeople;
            for (Enemy* instance : enemies)
            {
                Enemy& enemy = *instance;
                Perf::Count(Perf::Counter::EnemiesUpdated);
                enemy.phase += dt;
                enemy.flash = (std::max)(0.0f, enemy.flash - dt);
                enemy.cooldown = (std::max)(0.0f, enemy.cooldown - dt);
                if (enemy.health <= 0)
                {
                    enemy.respawn -= dt;
                    if (enemy.respawn <= 0 && !RespawnEnemy(enemy, enemies, respawnPeople))
                    {
                        // Retry cheaply rather than forcing a spawn in a village or on a character.
                        enemy.respawn = .5f;
                    }
                    continue;
                }

                if (enemy.attackTime >= 0)
                {
                    UpdateEnemyAttack(enemy, dt);
                    continue;
                }

                float distance = Distance(Player().WorldPosition(), enemy.WorldPosition());
                Position target = enemy.HomePosition();
                bool chasing =
                    distance < 6 && Player().IsActive() &&
                    !InCamp(int(ToGrid(Player().WorldPosition()).x), int(ToGrid(Player().WorldPosition()).y));
                if (chasing && distance <= CharacterPresentation::BeastAttackStartRange &&
                    BeginEnemyAttack(enemy, Player().Id()))
                {
                    // Do not consume this frame's dt: the first rendered pose is the wind-up.
                    continue;
                }
                if (chasing)
                {
                    if (ClearLine(enemy.WorldPosition(), Player().WorldPosition()))
                    {
                        target = Player().WorldPosition();
                    }
                    else
                    {
                        Position gridEnemy = ToGrid(enemy.WorldPosition());
                        int x = int(std::floor(gridEnemy.x)), y = int(std::floor(gridEnemy.y));
                        int best =
                            x >= 0 && y >= 0 && x < MapSize && y < MapSize ? navigation[y * MapSize + x] : -1;
                        target = enemy.WorldPosition();
                        const int dx[] = {1, -1, 0, 0}, dy[] = {0, 0, 1, -1};
                        for (int k = 0; k < 4; ++k)
                        {
                            if (!Open(x + dx[k], y + dy[k]))
                            {
                                continue;
                            }
                            int value = navigation[(y + dy[k]) * MapSize + x + dx[k]];
                            if (value >= 0 && (best < 0 || value < best))
                            {
                                best = value;
                                target = ToWorld({x + dx[k] + .5f, y + dy[k] + .5f, 0});
                            }
                        }
                    }
                }
                else
                {
                    Position home = enemy.HomePosition();
                    Position wander = {
                        home.x + std::sin(enemy.phase * .3f), home.y + std::cos(enemy.phase * .27f), home.z};
                    if (Walkable(wander.x, wander.y))
                    {
                        target = wander;
                    }
                }

                float dx = target.x - enemy.WorldPosition().x, dy = target.y - enemy.WorldPosition().y;
                float length = std::hypot(dx, dy);
                Position before = enemy.WorldPosition();
                if (length > .15f && (!chasing || distance > .55f))
                {
                    float speed = chasing ? 1.15f + enemy.kind * .12f : .35f;
                    float amount = (std::min)(speed * dt, length);
                    Move(enemy, dx / length * amount, dy / length * amount);
                }
                enemy.moving = Distance(before, enemy.WorldPosition()) > .0001f;
                enemy.running = chasing && enemy.moving;
                if (enemy.moving)
                {
                    enemy.locomotionPhase +=
                        Distance(before, enemy.WorldPosition()) * (enemy.running ? 9.0f : 18.0f);
                    const Position after = enemy.WorldPosition();
                    enemy.visualDirection = CharacterPresentation::ScreenDirection(
                        ((after.x - before.x) - (after.y - before.y)) * HalfTileWidth,
                        ((after.x - before.x) + (after.y - before.y)) * HalfTileHeight);
                }
            }
        }
        Perf::Count(Perf::Counter::EnemyListReuses);
        UpdateActorModels(enemies);
    }
} // namespace Level
