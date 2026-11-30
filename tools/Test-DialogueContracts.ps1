#requires -Version 7.0
# Source contracts only: no compiler, game build, execution or screen check.
$ErrorActionPreference = 'Stop'
$dialogueSourceRoot = Join-Path (Split-Path $PSScriptRoot -Parent) 'BaseProject_SE/SimpleGame'
$world = Get-Content -Raw (Join-Path $dialogueSourceRoot 'HarborWorld.cpp')
$game = Get-Content -Raw (Join-Path $dialogueSourceRoot 'SimpleGame.cpp')
$header = Get-Content -Raw (Join-Path $dialogueSourceRoot 'HarborWorld.h')

function World-Method([string]$name, [string]$next)
{
    $body = [regex]::Match($world, "(?s)void World::$name\(.*?(?=void World::$next\()")
    if (-not $body.Success) { throw "Missing dialogue method: $name" }
    return $body.Value
}

$talk = World-Method 'Talk' 'InteractSite'
foreach ($forbidden in @('briefed = true', 'returned = true', 'AwardExperience(', 'GainExperience(', 'knowledge |='))
{
    if ($talk.Contains($forbidden)) { throw "Opening E dialogue still performs action: $forbidden" }
}
if (-not $talk.Contains('BeginDialogue(npc)')) { throw 'E does not open the conversation.' }
$advance = World-Method 'AdvanceDialogue' 'ReviewPreviousDialoguePage'
if (-not $advance.Contains('!dialogue.pages[dialogue.page].choices.empty()'))
{ throw 'E/Enter can skip past a choice.' }
$choose = World-Method 'ChooseDialogue' 'BeginHideJob'
foreach ($contract in @('choice >= dialogue.pages[dialogue.page].choices.size()',
                       'selected.effect == DialogueEffect::AcceptQuest && !briefed',
                       'selected.effect == DialogueEffect::CompleteQuest',
                       'selected.effect == DialogueEffect::ShareKnowledge', 'EndDialogue()',
                       'person->health <= 0', 'source->WorldPosition()'))
{
    if (-not $choose.Contains($contract)) { throw "Missing choice safety: $contract" }
}
$review = World-Method 'ReviewPreviousDialoguePage' 'CompleteFirstQuest'
if ($review -notmatch 'if \(dialogue.Active\(\) && dialogue.HasPreviousPage\(\)\)\s*\{\s*\+\+dialogue.reviewDepth;\s*\}' -or
    $advance -notmatch 'if \(dialogue.reviewDepth > 0\)\s*\{\s*--dialogue.reviewDepth;\s*return;' -or
    $choose -notmatch 'dialogue\.reviewDepth > 0 \|\|\s*choice >=' -or
    $advance -notmatch 'visitedPages.push_back\(dialogue.page\);\s*\+\+dialogue.page;' -or
    $choose -notmatch 'visitedPages.push_back\(dialogue.page\);\s*dialogue.page = size_t\(selected.next\);' -or
    -not $header.Contains('visitedPages[visitedPages.size() - reviewDepth]'))
{ throw 'Dialogue review must follow visited pages without changing the live page or replaying choices.' }
$complete = World-Method 'CompleteFirstQuest' 'ChooseDialogue'
if (-not $complete.Contains('returned || questStep != ReportSluice') -or
    [regex]::Matches($world, 'level\.AwardExperience\(120\)').Count -ne 1)
{ throw 'First quest reward is not guarded/centralized.' }
$hideJob = World-Method 'BeginHideJob' 'BeginLedgerAccount'
foreach ($forbidden in @('hideJob =', 'level.stats.hides -=', 'level.stats.coins +='))
{
    if ($hideJob.Contains("$forbidden ")) { throw "Reading the hide order changes game state: $forbidden" }
}
foreach ($contract in @('selected.effect == DialogueEffect::AcceptHideJob && hideJob == HideJob::Offered',
                       'selected.effect == DialogueEffect::DeliverHideJob && hideJob == HideJob::Accepted',
                       'dialogue.source == sites[2] && level.stats.hides >= HideOrder',
                       'level.stats.hides -= HideOrder', 'level.stats.coins += HideOrder * HidePayPerPiece',
                       'hideJob = HideJob::Delivered',
                       'selected.effect == DialogueEffect::AcceptQuest && !briefed && hideJob == HideJob::Delivered'))
{
    if (-not $choose.Contains($contract)) { throw "Missing explicit hide order transaction: $contract" }
}
$site = World-Method 'InteractSite' 'Reveal'
if (-not $site.Contains('questStep == InspectDrain') -or
    -not $site.Contains('if (!CanInspect(target))') -or
    -not $world.Contains('artifact ? (!drainInspected || Holder(id))') -or
    $site.Contains('briefed = true') -or
    -not $world.Contains('item.SetVisible(false)'))
{ throw 'Evidence must stay hidden and uncollectable until the drainage is investigated.' }
if (-not $game.Contains('siteInputTarget = nearbySiteTarget') -or
    -not $game.Contains('harbor.InteractSite(siteInputTarget)') -or
    -not $game.Contains('harbor.InspectionLabel(nearbySiteTarget)') -or
    $site.Contains('Distance(hero,'))
{ throw 'F must inspect the indicated target without silently picking a different site.' }
$build = World-Method 'BeginDialogue' 'Talk'
foreach ($contract in @('npc->variant == 1', 'npc->variant == 2', 'npc->variant == 3', 'npc->variant == 4',
                       'Job::Hunter', 'Job::Merchant', 'Job::Raider', 'Job::Scholar',
                       'DialogueEffect::AcceptQuest', 'DialogueEffect::CompleteQuest',
                       'DialogueEffect::ShareKnowledge', 'npc->variant == 0 && returned'))
{
    if (-not $build.Contains($contract)) { throw "Missing contextual conversation: $contract" }
}
foreach ($contract in @('DialogueChoice', 'DialoguePage', 'DialogueState', 'const DialogueState& Conversation()'))
{
    if (-not $header.Contains($contract)) { throw "Missing dialogue data: $contract" }
}

$accounts = [regex]::Match($world, '(?s)constexpr LedgerAccount\s+LedgerAccounts\s*\[\]\s*=\s*\{(.*?)\};').Groups[1].Value
$speakers = [regex]::Matches($accounts, '\{\s*(\d+),').ForEach({ $_.Groups[1].Value }) -join ','
if ($speakers -ne '1,4,2,3') { throw 'Ledger inquiry must cover the family, guarantor, investigator and broker.' }
$accountDialogue = World-Method 'BeginLedgerAccount' 'BeginDialogue'
if (-not $accountDialogue.Contains('{account.question, 2, DialogueEffect::None}') -or
    $accountDialogue.Contains('ledgerAccountsHeard.set(') -or
    -not $choose.Contains('selected.effect == DialogueEffect::RecordLedgerAccount && questStep == HearLedgerAccounts') -or
    [regex]::Matches($world, 'ledgerAccountsHeard\.set\(index\)').Count -ne 1)
{ throw 'Hearing or leaving a dialogue cannot record an account before an explicit choice.' }
$questSpeaker = [regex]::Match($world, '(?s)Npc\* World::NearbyQuestSpeaker\(\).*?(?=void World::Talk\()').Value
if (-not $site.Contains('questStep == HearLedgerAccounts') -or
    -not $world.Contains('!CanHearFrom(Person(LedgerAccounts[index].person))') -or
    -not $world.Contains('lines.push_back(LedgerAccounts[i].journal)') -or
    -not $questSpeaker.Contains('level.Scene().Find(ObjectiveTarget())'))
{ throw 'An unavailable speaker needs a board fallback and the journal must retain recorded accounts.' }
if (-not (World-Method 'Reveal' 'Log').Contains('else if (!ledgerAccountsHeard.all())') -or
    -not (World-Method 'ChooseRecord' 'Initialize').Contains('|| !ledgerAccountsHeard.all()'))
{ throw 'Public disclosure and record disposition require all four accounts.' }
$reveal = World-Method 'Reveal' 'Log'
if ($reveal.Contains('ChooseRecord(RecordChoice::Public)') -or
    -not $reveal.Contains('DialogueEffect::PublishLedger') -or
    -not $reveal.Contains('DialogueEffect::None') -or
    -not $choose.Contains('selected.effect == DialogueEffect::PublishLedger') -or
    -not $choose.Contains('dialogue.source == sites[2] && copied && ledgerAccountsHeard.all()') -or
    -not $choose.Contains('WorldLayout::MarketAt(level.Player().WorldPosition()) == 0') -or
    -not $choose.Contains('ChooseRecord(RecordChoice::Public)'))
{ throw 'R must preview disclosure and commit only after a valid numbered choice.' }

$stops = [regex]::Match($world, '(?s)constexpr TrailStop\s+TrailStops\[\]\s*=\s*\{(.*?)\};').Groups[1].Value
$trailSites = [regex]::Matches($stops, '\{\s*(\d+),').ForEach({ $_.Groups[1].Value }) -join ','
if ($trailSites -ne '4,5,6,8') { throw 'Trail must visit Solbaram, Gingil, Eunsol and Deulsaem in order.' }
$trailDialogue = World-Method 'BeginTrailDialogue' 'ApplyTrailChoice'
foreach ($forbidden in @('AwardExperience(', 'GainExperience(', '++trailClues', 'trailNotice = '))
{
    if ($trailDialogue.Contains($forbidden)) { throw "Opening the trail board changes progress: $forbidden" }
}
$trailCommit = [regex]::Match($world, '(?s)void World::ApplyTrailChoice\(.*?(?=ActorId World::TrailAftermathTarget\()').Value
foreach ($contract in @('!returned || trailNotice != TrailNotice::None || board != sites[TrailStops[trailClues].site]',
                       'level.ClearLine(hero, position)', 'trailClues < TrailClueCount', '++trailClues',
                       'effect != DialogueEffect::RecordTrailClue', 'DialogueEffect::PostTrailNames',
                       'DialogueEffect::PostTrailRoute', 'UpdateQuest()'))
{
    if (-not $trailCommit.Contains($contract)) { throw "Missing trail commit guard: $contract" }
}
if (-not $choose.Contains('ApplyTrailChoice(dialogue.source, selected.effect)') -or
    [regex]::Matches($world, 'level\.AwardExperience\(40\)').Count -ne 1 -or
    [regex]::Matches($world, 'level\.AwardExperience\(100\)').Count -ne 1)
{ throw 'Trail progress and one-time rewards must be committed by explicit dialogue choice.' }
if (-not (World-Method 'InteractSite' 'Reveal').Contains('landmark.Id() == ObjectiveTarget()') -or
    $world -notmatch 'trailNotice == TrailNotice::None\s*\? sites\[TrailStops\[trailClues\]\.site\]\s*:\s*TrailAftermathTarget\(\)')
{ throw 'The marked board and interactive board must use the same route.' }

$aftermathRows = [regex]::Match($world, '(?s)constexpr AftermathBeat TrailAftermath\[\] = \{(.*?)\};').Groups[1].Value
$aftermathTargets = [regex]::Matches($aftermathRows, '\{\s*(-?\d+),').ForEach({ $_.Groups[1].Value }) -join ','
if ($aftermathTargets -ne '0,-1,1,0')
{ throw 'The named notice must lead to Junchi and the board, the route-only notice to Sodam and Junchi.' }
$aftermathTarget = [regex]::Match($world, '(?s)ActorId World::TrailAftermathTarget\(.*?(?=void World::BeginTrailAftermathDialogue\()').Value
$aftermathDialogue = World-Method 'BeginTrailAftermathDialogue' 'ApplyTrailAftermathChoice'
$aftermathCommit = [regex]::Match($world, '(?s)void World::ApplyTrailAftermathChoice\(.*?(?=Npc\* World::NearbyQuestSpeaker\()').Value
if (-not $aftermathTarget.Contains('trailAftermathStep >= TrailAftermathStepCount') -or
    -not $aftermathTarget.Contains('CanHearFrom(person) && person->IsVisible()') -or
    -not $aftermathTarget.Contains('return sites[TrailStops[TrailClueCount].site]') -or
    -not $aftermathDialogue.Contains('readNote ? beat.note : beat.text') -or
    $aftermathDialogue.Contains('++trailAftermathStep') -or
    -not $choose.Contains('ApplyTrailAftermathChoice(dialogue.source)') -or
    -not $aftermathCommit.Contains('source != TrailAftermathTarget()') -or
    -not $aftermathCommit.Contains('++trailAftermathStep'))
{ throw 'The aftermath must retain a board fallback and progress only by confirming the current target.' }
if (-not $build.Contains('npc->knowledge & (Knowledge::TrailNames | Knowledge::TrailRoute)') -or
    -not (World-Method 'SpreadRumors' 'UpdateVillageStatistics').Contains('level.ClearLine(npc->WorldPosition(), board)'))
{ throw 'Posted rumors must start in sight of the board and drive NPC dialogue through NPC knowledge.' }

foreach ($contract in @('UiPart::Dialogue', 'void DrawStoryIntro()', 'introPage < 2', 'skipIntroPressed',
                       'void DrawDialogue()', 'DrawWrapped(32, 584, page.text, 796, 3)',
                       "key >= '1' && key <= '3'", "key == 'e' || key == 13", 'dialogueClosePressed',
                       'ClearGameplayInput()', 'harbor.Conversation().Active()',
                       'worldMonitor.Tick(harbor, WorldPaused(), dt)'))
{
    if (-not $game.Contains($contract)) { throw "Missing dialogue UI/input behavior: $contract" }
}
$journal = [regex]::Match($world, '(?s)World::Journal\(\) const.*?(?=void World::Log\()').Value
$dialogueDraw = [regex]::Match($game, '(?s)void DrawDialogue\(\).*?(?=void DrawGuideHelp\()').Value
$dialogueClick = [regex]::Match($game, '(?s)void ReadDialogueClick\(\).*?(?=void Update\(float dt\))').Value
$chapter = [regex]::Match($world, '(?s)World::ChapterSummary\(\) const.*?(?=Npc\* World::NearbyQuestSpeaker\()').Value
if ($choose -notmatch 'ApplyTrailAftermathChoice\(dialogue.source\);\s*return;' -or
    $aftermathCommit -notmatch '\+\+trailAftermathStep;\s*ReactToPlayer\(beat.result\);\s*UpdateQuest\(\);\s*if \(trailAftermathStep == TrailAftermathStepCount\)\s*\{\s*dialogue.chapterSummary = true;' -or
    -not $aftermathCommit.Contains('dialogue.pages.push_back({ChapterTitle, ChapterSummary(), {}})') -or
    $aftermathCommit -match '(?:AwardExperience|GainExperience)\(' -or
    -not $chapter.Contains('recordChoice == RecordChoice::Public') -or
    -not $chapter.Contains('recordChoice == RecordChoice::Authority') -or
    -not $chapter.Contains('AftermathFor(trailNotice, TrailAftermathStepCount - 1).result') -or
    $journal -notmatch 'if \(trailAftermathStep == TrailAftermathStepCount\)\s*\{[^}]*lines.push_back\(ChapterSummary\(\)\);')
{ throw 'Only the final confirmed action may open the chapter summary, and the journal must use the same saved choices.' }
if ($dialogueDraw -notmatch 'if \(dialogue.chapterSummary\)\s*\{\s*DrawChapterSummary\(page\);\s*return;' -or
    $dialogueClick -notmatch 'if \(dialogue.chapterSummary\)\s*\{\s*dialogueNextPressed = x >= ChapterContinueLeft &&\s*x < ChapterContinueLeft \+ ChapterContinueWidth &&\s*y >= ChapterContinueTop &&\s*y < ChapterContinueTop \+ ChapterContinueHeight;\s*return;')
{ throw 'The centered summary must use the chapter button and the existing modal dialogue close path.' }
if (-not $dialogueDraw.Contains('dialogue.DisplayedPage()') -or
    -not $dialogueClick.Contains('dialogue.DisplayedPage()') -or
    -not $dialogueDraw.Contains('if (reviewing || page.choices.empty())') -or
    -not $dialogueClick.Contains('if (dialogue.reviewDepth > 0 || page.choices.empty())') -or
    -not $game.Contains('harbor.ReviewPreviousDialoguePage()'))
{ throw 'Review pages must show and accept navigation controls without offering choices.' }
if (-not $dialogueDraw.Contains('DialogueChoiceTop(i)') -or
    -not $dialogueClick.Contains('DialogueChoiceTop(i)') -or
    -not $dialogueClick.Contains('page.choices.size() && i < DialogueChoiceLimit') -or
    -not $dialogueClick.Contains('y >= top && y < top + DialogueRowHeight') -or
    -not $dialogueClick.Contains('dialogueClickX - origin.x, y = dialogueClickY - origin.y') -or
    -not $dialogueClick.Contains('y >= DialogueNextTop && y < DialogueNextTop + DialogueNextHeight') -or
    $dialogueClick -match 'harbor\.(?:ChooseDialogue|AdvanceDialogue)\(' -or
    $game -notmatch 'ReadDialogueClick\(\);\s*dialogueClickPressed = false;\s*if \(dialogueClosePressed\)')
{ throw 'Dialogue clicks must target a visible button and use the existing single-action update path.' }
foreach ($contract in @('if (copied)', 'if (ledgerAccountsHeard[i])', 'LedgerAccounts[i].journal',
                       'i < trailClues', 'TrailStops[i].text', 'history.begin(), history.end()'))
{
    if (-not $journal.Contains($contract)) { throw "Missing recorded journal content: $contract" }
}
if ($journal.Contains('copied && !returned')) { throw 'Recorded testimony must remain readable after reporting.' }
$journalInput = [regex]::Match($game, '(?s)if \(journalTogglePressed &&.*?(?=elapsed \+= dt)').Value
if (-not $journalInput.Contains('BuildJournalRows()') -or
    -not $journalInput.Contains('std::clamp(journalFirstRow + journalScrollPressed, 0, last)') -or
    -not $game.Contains('return journalPanel || paused') -or
    -not $game.Contains('glfwSetScrollCallback(gameWindow, WindowScroll)') -or
    -not $game.Contains('row = journalFirstRow; row < end'))
{ throw 'The journal must wrap on open, scroll within the recorded rows and pause world updates.' }
foreach ($source in @($game, $world))
{
    if ([regex]::IsMatch($source, '[^\x00-\x7f]'))
    { throw 'Korean C++ text must use Unicode escapes to remain source-code-page independent.' }
}
[pscustomobject]@{
    event = 'dialogue_static_contracts'; passed = $true; intro_pages = 3
    e_opens_without_quest_commit = $true; explicit_accept_and_reward = $true
    contextual_main_npcs = 5; dialogue_is_actor_panel = $true
    hide_order_is_explicit = $true; drain_discovery_is_separate = $true
    ledger_accounts = 4; ledger_disposition_requires_accounts = $true
    ledger_disclosure_requires_confirmation = $true
    trail_boards_in_order = 4; trail_notice_choices = 2
    journal_scroll_and_recorded_evidence = $true
    dialogue_clickable_choices = $true
    review_visited_dialogue_pages = $true
    final_chapter_summary_and_journal = $true
    game_build_performed = $false; game_execution_performed = $false
} | ConvertTo-Json
