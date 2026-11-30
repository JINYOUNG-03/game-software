#requires -Version 7.0
# Static source and geometry contracts only. This does not build or run the game.
$ErrorActionPreference = 'Stop'
$openWorldRoot = Split-Path $PSScriptRoot -Parent
$openWorldSourceRoot = Join-Path $openWorldRoot 'BaseProject_SE/SimpleGame'
$layoutSource = Get-Content -Raw (Join-Path $openWorldSourceRoot 'WorldLayout.h')
$levelSource = Get-Content -Raw (Join-Path $openWorldSourceRoot 'LevelOne.cpp')
$levelHeader = Get-Content -Raw (Join-Path $openWorldSourceRoot 'LevelOne.h')
$npcSource = Get-Content -Raw (Join-Path $openWorldSourceRoot 'HarborWorld.cpp')
$renderSource = Get-Content -Raw (Join-Path $openWorldSourceRoot 'SimpleGame.cpp')
$fontSource = Get-Content -Raw (Join-Path $openWorldSourceRoot 'KoreanFont.cpp')

# Catch accidental duplicate function prefixes independently of the geometry checks.
if ([regex]::Matches($npcSource, '\bvoid\s+World::Witness\s*\(').Count -ne 1 -or
    [regex]::IsMatch($npcSource, '\bvoid\s+World::Witness\s+void\b'))
{ throw 'World::Witness definition must have exactly one function prefix.' }

function Read-Constant([string]$name)
{
    $match = [regex]::Match($layoutSource, "\b$name\s*=\s*([0-9.]+)")
    if (-not $match.Success) { throw "Missing layout constant: $name" }
    return [double]::Parse($match.Groups[1].Value, [Globalization.CultureInfo]::InvariantCulture)
}

$mapSize = [int](Read-Constant 'MapSize')
$chunkSize = [int](Read-Constant 'ChunkSize')
$appearanceCount = [int](Read-Constant 'NpcAppearanceCount')
$townX = Read-Constant 'TownOffsetX'
$townY = Read-Constant 'TownOffsetY'
$radius = Read-Constant 'RaiderTerritoryRadius'
if ($mapSize -ne 384 -or $mapSize % $chunkSize -ne 0) { throw 'Map/chunk size contract failed.' }
$bandit = [regex]::Match($layoutSource, '(?s)RaiderCamp\(\).*?return \{([0-9.]+)f,\s*([0-9.]+)f')
if (-not $bandit.Success) { throw 'Raider camp position missing.' }
$campX = [double]::Parse($bandit.Groups[1].Value, [Globalization.CultureInfo]::InvariantCulture)
$campY = [double]::Parse($bandit.Groups[2].Value, [Globalization.CultureInfo]::InvariantCulture)
$villageEast = $townX + [int][regex]::Match($layoutSource, 'p.x <= TownOffsetX \+ (\d+)').Groups[1].Value
$villageSouth = $townY + [int][regex]::Match($layoutSource, 'p.y <= TownOffsetY \+ (\d+)').Groups[1].Value
if ($campX - $radius -le $villageEast -and $campY - $radius -le $villageSouth)
{ throw 'Village and automatic raid territory overlap.' }
if ($campX + $radius -ge $mapSize -or $campY + $radius -ge $mapSize)
{ throw 'Raid territory exceeds the world bounds.' }

$people = [regex]::Match($npcSource, '(?s)const Definition people\[\] = \{(.*?)for \(int i = 0;').Groups[1].Value
$resourceReport = Get-Content -Raw (Join-Path $openWorldRoot 'resource/haedong_runtime/import_report.json') | ConvertFrom-Json
if ([regex]::Matches($people, 'Job::\w+').Count -ne $appearanceCount) { throw 'NPC/appearance count mismatch.' }
for ($look = 0; $look -lt $appearanceCount; $look++)
{
    if (-not ($resourceReport.bindings.key -contains "citizen$($look)_idle@1"))
    { throw "Missing imported NPC appearance: $look" }
}
foreach ($contract in @('attacker.job == Job::Raider', '!WorldLayout::InVillage(target.WorldPosition())',
                       'victim->variant >= 5', 'Action::Defend', 'npc.action == Action::Raid'))
{
    if (-not $npcSource.Contains($contract)) { throw "Missing combat policy: $contract" }
}
if (-not $npcSource.Contains('npc.job != Job::Raider && IsMerchant(*candidate)'))
{ throw 'Raider village trade exclusion missing.' }
if (-not $renderSource.Contains('firstLevel.MapRevision()')) { throw 'Minimap depends on visible terrain.' }
if (-not $levelSource.Contains('std::priority_queue<Visit>')) { throw 'A* navigation contract missing.' }
$routeUpdate = [regex]::Match($renderSource, '(?s)void UpdateNavigationRoute\(.*?(?=struct VillageMapLabel)').Value
$routeMap = [regex]::Match($renderSource, '(?s)void RenderMiniMap\(.*?(?=float DrawWrapped\()').Value
$routeHint = [regex]::Match($renderSource, '(?s)std::wstring RouteDirections\(.*?(?=void DrawQuestTracker\()').Value
foreach ($contract in @('route.target != target || route.revision != revision', 'frameGuide.ready',
                       'SameRouteTile(destination, route.destination)', 'FollowRoute(player)',
                       'route.refreshIn > 0', 'firstLevel.FindPath(player, destination, Level::PathPurpose::Quest)'))
{
    if (-not $routeUpdate.Contains($contract)) { throw "Missing route refresh/reuse condition: $contract" }
}
if (-not $routeHint.Contains('navigationRoute.points[navigationRoute.waypoint]') -or
    -not $routeMap.Contains('QuestRouteDots') -or
    $routeMap.IndexOf('DrawMiniMapLayer(') -ge $routeMap.IndexOf('if (navigationRoute.visible)') -or
    $routeMap.Contains('FindPath(') -or
    -not $renderSource.Contains('UpdateNavigationRoute((std::min)(dt, .05f))'))
{ throw 'The next direction and live route dots must use the updated path outside the terrain cache.' }
if (-not $levelSource.Contains('Perf::Counter::QuestRouteCells : Perf::Counter::NpcPathCells') -or
    -not $levelSource.Contains('if (!Open(x, y))'))
{ throw 'Quest and NPC searches must use shared collision with separate profiling counters.' }

$navigation = [regex]::Match($levelSource, '(?s)void FirstLevel::BuildNavigation\(.*?(?=bool FirstLevel::AllWalkableConnected)').Value
$localRadius = [int][regex]::Match($levelHeader, 'LocalNavigationRadius = (\d+)').Groups[1].Value
if ($localRadius -ne 16 -or
    $navigation -notmatch 'localOnly && hasLocalField && x == localNavigationX && y == localNavigationY\s*&&\s*revision == localNavigationRevision' -or
    -not $navigation.Contains('const auto revision = scene.CollisionRevision()') -or
    -not $navigation.Contains('localNavigationRevision = revision;') -or
    $navigation.IndexOf('LocalNavigationCacheHit') -lt 0 -or
    $navigation.IndexOf('LocalNavigationCacheHit') -gt $navigation.IndexOf('std::fill_n') -or
    $navigation -notmatch 'std::fill_n\(navigation.data\(\) \+ row \* MapSize \+ left, width, -1\)' -or
    $navigation -notmatch 'navigation.fill\(-1\);\s*\}\s*localNavigationX = -1;' -or
    -not $navigation.Contains('LocalNavigationResetBytes') -or
    -not $navigation.Contains('std::abs(nx - x) + std::abs(ny - y) > LocalNavigationRadius'))
{ throw 'Local navigation must invalidate by tile and collision version, and retain the full-field reset.' }

# Probe the exact local-field reset bounds at interior, corner, and edge positions.
$navigationResetProbes = 0
foreach ($center in @(@(1, 1), @(1, 64), @(32, 1), @(192, 192), @(($mapSize - 2), ($mapSize - 2))))
{
    $cx, $cy = $center
    $left = [Math]::Max(1, $cx - $localRadius)
    $right = [Math]::Min($mapSize - 2, $cx + $localRadius)
    $top = [Math]::Max(1, $cy - $localRadius)
    $bottom = [Math]::Min($mapSize - 2, $cy + $localRadius)
    $width = $right - $left + 1
    $resetCells = $width * ($bottom - $top + 1)
    if ($resetCells -le 0 -or $resetCells -gt [Math]::Pow(2 * $localRadius + 1, 2))
    { throw 'Navigation reset range must stay within the clipped local box.' }
    for ($dy = -$localRadius; $dy -le $localRadius; $dy++)
    {
        $reach = $localRadius - [Math]::Abs($dy)
        for ($dx = -$reach; $dx -le $reach; $dx++)
        {
            $x = $cx + $dx
            $y = $cy + $dy
            if ($x -lt 1 -or $x -ge $mapSize - 1 -or $y -lt 1 -or $y -ge $mapSize - 1) { continue }
            $rowStart = $y * $mapSize + $left
            $cell = $y * $mapSize + $x
            if ($y -lt $top -or $y -gt $bottom -or $cell -lt $rowStart -or $cell -ge $rowStart + $width)
            { throw "Stale navigation distance could survive at $x,$y." }
            $navigationResetProbes++
        }
    }
}

if ($npcSource.Contains('const int departures[]')) { throw 'Story still progresses by an automatic departure clock.' }
$npcStep = [regex]::Match($npcSource, '(?s)void World::Step\(.*?(?=void World::Update\()').Value
if ($npcStep.Contains('Disclose(&npc)') -or $npcStep.Contains('Transfer(artifact, npc.Id())'))
{ throw 'NPC can still make the player record choice or take unassigned evidence.' }
foreach ($contract in @('World::Objective()', 'World::ObjectiveTarget()', 'World::UpdateQuest()',
                       'ChooseRecord(RecordChoice::Public)', 'recordChoice == RecordChoice::Authority',
                       'recordChoice == RecordChoice::Sold', 'level.DrainFloodedLane()',
                       'level.AwardExperience(120)', 'level.AwardExperience(40)'))
{
    if (-not $npcSource.Contains($contract)) { throw "Missing player progression contract: $contract" }
}
foreach ($contract in @('const int span = wholeWorld ? MapSize : 64', 'renderer->TextWidth(',
                       'ReserveWorldLabel(', 'UiPart::QuestMarker', 'worldMap = !worldMap'))
{
    if (-not $renderSource.Contains($contract)) { throw "Missing readable UI contract: $contract" }
}
$mapRenderer = Get-Content -Raw (Join-Path $openWorldSourceRoot 'RendererBatch.cpp')
foreach ($contract in @('Renderer::WorldMapExtent', 'WorldLayout::VillageCount', 'WorldLayout::VillageMarket(village)',
                        'WorldLayout::VillageName(village)', 'frameGuide.destination.c_str()'))
{
    if (-not $routeMap.Contains($contract)) { throw "Missing whole-world map presentation: $contract" }
}
if (-not $mapRenderer.Contains('wholeWorld ? m_WorldMap : m_MiniMap') -or
    -not $mapRenderer.Contains('glViewport(0, 0, width, height)') -or
    -not $mapRenderer.Contains('QueueRect(cx, cy, float(width), float(height), color, 11, layer.texture)'))
{ throw 'The large and local maps must reuse their own correctly sized terrain textures.' }
$mapUpdate = [regex]::Match($renderSource, '(?s)if \(worldMapTogglePressed\).*?(?=elapsed \+= dt)').Value
if (-not $mapUpdate.Contains('ClearGameplayInput()') -or -not $mapUpdate.Contains('if (worldMap)') -or
    -not $renderSource.Contains("key == 'm' || key == 27") -or
    -not $renderSource.Contains('UiPart::WorldMap'))
{ throw 'The world map must be modal, dismissible by M/ESC and managed by SceneGraph.' }
$mapClick = [regex]::Match($renderSource, '(?s)void UpdateWorldMapInput\(.*?(?=void UpdateCheckpoint\()').Value
if (-not $mapUpdate.Contains('UpdateWorldMapInput()') -or
    -not $renderSource.Contains('worldMapClickX = logicalX') -or
    -not $renderSource.Contains('worldMapClickY = logicalY') -or
    -not $mapClick.Contains('worldMapClickX - origin.x') -or
    -not $mapClick.Contains('worldMapClickY - origin.y') -or
    -not $mapClick.Contains('VillageLabel(village)') -or -not $routeMap.Contains('VillageLabel(village)') -or
    -not $mapClick.Contains('if (onLabel || onMarker)') -or -not $mapClick.Contains('SetWaypointVillage(village)') -or
    -not $mapClick.Contains('SetWaypointVillage(-1)') -or
    -not $routeUpdate.Contains('SetWaypointVillage(-1)') -or
    -not $routeUpdate.Contains('personal ? WorldLayout::VillageMarket(waypointVillage)') -or
    -not $routeMap.Contains('Find(frameGuide.target)'))
{ throw 'Map clicks must match the drawn village, set or clear the walking route and keep the quest marker.' }
if (-not $levelSource.Contains('tile.SetVariant(4)')) { throw 'Sluice changes visuals but not shared terrain.' }
$think = [regex]::Match($npcSource, '(?s)void World::Think\(.*?(?=bool World::RaidAllowed\()').Value
if ($think.Contains('Position gathering') -or $think.Contains('delegated || gateOpen') -or
    -not $think.Contains('gateOpen && (npc.variant == 0 || npc.variant == 4)') -or
    -not $think.Contains('std::fmod(float(minutes) + float(npc.variant * 7 % 34), 34.0f)') -or
    -not $think.Contains('npc.pathRevision == level.Scene().CollisionRevision()'))
{ throw 'Residents must keep staggered routines and respond to the new path grid after the sluice opens.' }

$hunt = [regex]::Match($layoutSource, '(?s)OpeningHunt\(\).*?return \{([0-9.]+)f,\s*([0-9.]+)f')
$solbaram = [regex]::Match($layoutSource, '(?s)HunterCamp\(\).*?return \{([0-9.]+)f,\s*([0-9.]+)f')
if (-not $hunt.Success -or -not $solbaram.Success -or $hunt.Groups[2].Value -ne $solbaram.Groups[2].Value)
{ throw 'Opening hunting ground must be on the road to Solbaram.' }
$huntX = [double]::Parse($hunt.Groups[1].Value, [Globalization.CultureInfo]::InvariantCulture)
$solbaramX = [double]::Parse($solbaram.Groups[1].Value, [Globalization.CultureInfo]::InvariantCulture)
if ($huntX - 13 -le $villageEast -or $huntX + 13 -ge $solbaramX - (Read-Constant 'VillageRadius') -or
    -not $levelSource.Contains('spawnBeast(home, 0)') -or
    -not $levelSource.Contains('enemy.kind != 0 && random() % 3 == 0 ? LootKind::Potion : LootKind::Hide'))
{ throw 'Opening deer must spawn outside the villages and reliably drop hides.' }

$nameDistance = [regex]::Match($renderSource, 'NpcNameDistance\s*=\s*([0-9.]+)f').Groups[1].Value
if ($nameDistance -ne '2.5') { throw 'NPC name visibility distance must be 2.5 tiles.' }
foreach ($contract in @('bool helpVisible = true', 'UiPart::GuideHelp', 'continueHelpPressed',
                       'if (paused || helpVisible)', 'npc->Id() != focusedNpcId', 'QuestMarkerPosition(',
                       'guide.destination', 'guide.interactionKey', 'TravelHint(guide)'))
{
    if (-not $renderSource.Contains($contract)) { throw "Missing first-time guidance contract: $contract" }
}
if (-not $npcSource.Contains('ObjectiveGuide World::Guide() const') -or
    -not $renderSource.Contains('harbor.NearbyQuestSpeaker()'))
{ throw 'Contextual objective guide or quest-giver interaction priority missing.' }

# Keep onboarding readable without reclaiming the large gameplay-covering panels.
foreach ($dimension in @(@('UiFontHeight', 15), @('TextLineHeight', 21),
                         @('QuestPanelWidth', 740), @('QuestPanelHeight', 88),
                         @('HelpPanelWidth', 720), @('HelpPanelHeight', 360)))
{
    $actual = [regex]::Match($renderSource, "\b$($dimension[0])\s*=\s*([0-9.]+)")
    if (-not $actual.Success -or [double]$actual.Groups[1].Value -ne $dimension[1])
    { throw "Compact UI dimension mismatch: $($dimension[0])" }
}
$trackerSource = [regex]::Match($renderSource,
    '(?s)void DrawQuestTracker\(\).*?(?=void DrawGuideHelp\()').Value
$helpSource = [regex]::Match($renderSource,
    '(?s)void DrawGuideHelp\(\).*?(?=void DrawHud\()').Value
if ($trackerSource.Contains('guide.reason') -or -not $helpSource.Contains('guide.reason') -or
    -not $trackerSource.Contains('guide.action') -or -not $trackerSource.Contains('TravelHint(guide)'))
{ throw 'Compact tracker must retain action/navigation and leave detail in H help.' }
if (-not $renderSource.Contains('koreanFont.Initialize(UiFontHeight)') -or
    -not $fontSource.Contains('CreateFontW(-height,') -or
    -not $trackerSource.Contains('QuestPanelWidth, QuestPanelHeight') -or
    -not $helpSource.Contains('HelpPanelWidth, HelpPanelHeight'))
{ throw 'Compact UI dimensions are not used by drawing code.' }
if (-not $renderSource.Contains('DrawSolidRect(430, 672, 820, 80,') -or
    -not $renderSource.Contains('DrawWrapped(32, 650, firstLevel.message, 796, 3)'))
{ throw 'Result message panel must align with the left HUD margin.' }

$bounds = [regex]::Match($levelSource,
    'bool visible = right > -(\d+) && left < (\d+) && bottom > -(\d+) && top < (\d+)')
if (-not $bounds.Success) { throw 'Chunk view bounds missing.' }
$chunksPerSide = $mapSize / $chunkSize
$probes = 0
foreach ($camera in @(@(53.5,68.5), @($campX,$campY), @(31.5,32.5), @(128.5,128.5), @(249.5,249.5)))
{
    for ($y = 0; $y -lt $mapSize; $y++)
    {
        for ($x = 0; $x -lt $mapSize; $x++)
        {
            $screenX = (($x - $y) - ($camera[0] - $camera[1])) * 48
            $screenY = (($x + $y + 1) - ($camera[0] + $camera[1])) * 24
            # Include imported roofs and chimney effects, not just ground centres.
            $isVisible = $screenX -gt -900 -and $screenX -lt 900 -and
                         $screenY -gt -516 -and $screenY -lt (644 + 220)
            if (-not $isVisible) { continue }
            $minX = [Math]::Floor($x / $chunkSize) * $chunkSize
            $minY = [Math]::Floor($y / $chunkSize) * $chunkSize
            $maxX = $minX + $chunkSize
            $maxY = $minY + $chunkSize
            $left = (($minX - $maxY) - ($camera[0] - $camera[1])) * 48
            $right = (($maxX - $minY) - ($camera[0] - $camera[1])) * 48
            $top = (($minX + $minY) - ($camera[0] + $camera[1])) * 24
            $bottom = (($maxX + $maxY) - ($camera[0] + $camera[1])) * 24
            if (-not ($right -gt -[int]$bounds.Groups[1].Value -and $left -lt [int]$bounds.Groups[2].Value -and
                      $bottom -gt -[int]$bounds.Groups[3].Value -and $top -lt [int]$bounds.Groups[4].Value))
            { throw "Visible tile/effect culled with its chunk: $x,$y" }
            $probes++
        }
    }
}
if ($probes -eq 0) { throw 'No visible chunk coverage samples.' }
[pscustomobject]@{
    event = 'open_world_static_contracts'; passed = $true; map_size_tiles = $mapSize
    area_ratio_from_48 = [Math]::Pow($mapSize / 48, 2); chunk_groups = $chunksPerSide * $chunksPerSide
    npc_appearance_count = $appearanceCount; raid_territory_separated = $true
    visible_chunk_probes = $probes; player_driven_story_contracts = $true; readable_ui_contracts = $true
    local_navigation_reset_probes = $navigationResetProbes
    first_time_guidance_contracts = $true; npc_name_distance_tiles = [double]$nameDistance
    quest_route_reuse_and_invalidation = $true; quest_route_on_minimap = $true
    full_world_map_with_named_villages = $true
    personal_village_waypoint = $true
    compact_ui_contracts = $true; ui_font_height_pixels = 15; result_panel_left_pixels = 20
    quest_panel_pixels = @(740, 88); help_panel_pixels = @(720, 360)
    game_build_performed = $false; game_execution_performed = $false
} | ConvertTo-Json
