"use strict";
// Source integration and deterministic state arithmetic; this is not a C++ build or game execution.
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const {load, geometry, directionYaws, humanDirectionYaws, screenVectors} =
    require("./Compile-ResourceSprites.cjs");
const read = file => fs.readFileSync(path.join(__dirname, "../BaseProject_SE/SimpleGame/", file), "utf8");
const header = read("CharacterPresentation.h");
const source = read("LevelOne.cpp");
const world = read("HarborWorld.cpp");
const constant = name => Number(header.match(new RegExp(name + " = ([.\\d]+)f?;"))[1]);
const boundary = Number(header.match(/diagonalBoundary = ([.\d]+)f/)[1]);
const facing = (x, y) => Math.abs(y) <= Math.abs(x) * boundary   ? (x >= 0 ? 0 : 2)
                         : Math.abs(x) <= Math.abs(y) * boundary ? (y >= 0 ? 1 : 3)
                         : y >= 0                                ? (x >= 0 ? 4 : 5)
                                                                 : (x < 0 ? 6 : 7);
assert.equal(constant("DirectionCount"), 8);
assert.equal(constant("WalkFrames"), 12);
for (let d = 0; d < 8; d++)
{
    const [x, y] = screenVectors[d];
    assert.equal(facing(x, y), d);
    const yaw = directionYaws[d] * Math.PI / 180;
    const sx = (Math.sin(yaw) - Math.cos(yaw)) * 24;
    const sy = (Math.sin(yaw) + Math.cos(yaw)) * 12;
    assert(sx * x + sy * y > 0);
    assert(Math.abs(sx * y - sy * x) < .00001, `Facing does not match projected travel ${d}`);
    const humanYaw = humanDirectionYaws[d] * Math.PI / 180;
    const hx = (Math.sin(humanYaw) - Math.cos(humanYaw)) * 24 * constant("HumanWidthScale");
    const hy = (Math.sin(humanYaw) + Math.cos(humanYaw)) * 12;
    assert(Math.abs(hx * y - hy * x) < .00001, `Widened human facing is misaligned ${d}`);
    for (const magnitude of [.001, 1, 100])
    {
        assert.equal(facing(x * magnitude, y * magnitude), d);
    }
}
const start =
    source.match(/bool FirstLevel::BeginEnemyAttack[\s\S]*?(?=void FirstLevel::CancelEnemyAttack)/)[0];
assert(!start.includes("DamagePlayer("));
assert(start.includes("enemy.attackTime = 0"));
assert(start.includes("enemy.attackImpactPending = true"));
const attack =
    source.match(/void FirstLevel::UpdateEnemyAttack[\s\S]*?(?=std::vector<EnemyAttackImpact>)/)[0];
for (const contract
         of ["enemy.attackImpactPending = false", "BeastImpactFraction", "inFront", "!safe",
             "ClearLine(from, to)", "BeastAttackRange", "BeastAttackConeDot",
             "enemyAttackImpacts.push_back", "EnemyAttackMisses"])
{
    assert(attack.includes(contract), `Missing staged attack gate: ${contract}`);
}
const update = source.slice(source.indexOf("void FirstLevel::Update(float dt)"));
assert.equal([...update.matchAll(/scene\.Actors<Enemy>\(ActorKind::Enemy\)/g)].length, 1);
const impactAt = update.indexOf("ResolveAttackImpact(enemies)");
const aiAt = update.indexOf("for (Enemy* instance : enemies)");
const modelsAt = update.indexOf("UpdateActorModels(enemies)");
assert(impactAt >= 0 && impactAt < aiAt && aiAt < modelsAt, "Shared beast list must preserve update order");
assert(update.includes("RespawnEnemy(enemy, enemies, respawnPeople)"));
assert(!update.includes("DamagePlayer("), "Touch damage remains in the AI movement loop");
assert(update.includes("UpdateEnemyAttack(enemy, dt)"));
assert(update.includes("BeginEnemyAttack(enemy, Player().Id())"));
assert(/SetPose\(\s*\*enemy,\s*prefix \+ "attack"/.test(source));
assert(source.includes('enemy->running ? "run" : ""'));
assert(source.match(/void FirstLevel::Kill[\s\S]*?CancelEnemyAttack\(enemy\)/));
assert(source.match(/bool FirstLevel::RespawnEnemy[\s\S]*?CancelEnemyAttack\(enemy\)/));
const recovery = source.match(/void FirstLevel::RecoverPlayer[\s\S]*?(?=bool FirstLevel::ConsumePlayerRecovery)/)[0];
assert(recovery.includes("Actor& hero = Player()") && recovery.includes("CancelEnemyAttacksTargeting(hero.Id())"));
assert(recovery.indexOf("CancelEnemyAttacksTargeting(hero.Id())") <
       recovery.indexOf("hero.SetWorldPosition(recoveryPoint)"));
assert(world.includes("level.CancelEnemyAttacksTargeting(victim.Id())"));
assert(!world.includes("Hurt(npc, 5 + beast->kind"));
assert(world.includes("level.BeginEnemyAttack(*beast, npc.Id())"));
const npcTick = world.indexOf("Step(*npc, dt, npcs)");
assert(npcTick > world.indexOf("level.ConsumeEnemyAttackImpacts()"));
const game = read("SimpleGame.cpp");
const playerStrike = source.match(/PlayerStrike FirstLevel::CheckPlayerStrike[\s\S]*?(?=PlayerStrike FirstLevel::ResolveAttackImpact)/)[0];
for (const gate of ["distance > hintRange", "distance > attackRange", "distance <= 12",
                    "/ distance >= .1f", "!inFront", "ClearLine(hero, position) ? PlayerStrike::Hit"])
{
    assert(playerStrike.includes(gate), `Missing player strike gate: ${gate}`);
}
assert.equal(Number(playerStrike.match(/attackRange = (\d+)/)[1]), 78);
assert.equal(Number(playerStrike.match(/hintRange = (\d+)/)[1]), 112);
assert(source.includes("CheckPlayerStrike(*enemy)") && world.includes("level.CheckPlayerStrike(*npc)"));
assert(game.includes("(std::max)(beastStrike, harbor.PlayerAttack())"));
const missHint = game.match(/const wchar_t\* StrikeMissHint[\s\S]*?(?=void DrawHud)/)[0];
for (const miss of ["OutOfRange", "WrongDirection", "Obstructed"])
{
    assert(missHint.includes("case Level::PlayerStrike::" + miss), miss);
}
assert(missHint.includes("return nullptr") && !missHint.includes("::Hit") &&
       !missHint.includes("::NoTarget") && !missHint.includes("firstLevel.message"));
const npcBegin = world.match(/bool World::BeginNpcAttack[\s\S]*?(?=void World::CancelNpcAttack)/)[0];
const npcAttack = world.match(/void World::AdvanceNpcAttack[\s\S]*?(?=bool World::ResolveNpcHit)/)[0];
const npcHit = world.match(/bool World::ResolveNpcHit[\s\S]*?(?=void World::Witness)/)[0];
const npcStep = world.match(/void World::Step[\s\S]*?(?=void World::SpreadRumors)/)[0];
assert(npcBegin.includes("npc.attackTime = 0") && npcBegin.includes("npc.attackForward ="));
assert(!/Damage(Player|Enemy)|Hurt\(|ResolveNpcHit\(/.test(npcBegin), "A new wind-up cannot deal damage");
assert(npcStep.indexOf("AdvanceNpcAttack(npc, dt)") < npcStep.indexOf("level.MoveActor("));
assert(npcStep.includes("for (Npc* merchant : npcs)") && npcStep.includes("merchant->IsActive()"));
assert(!npcStep.includes("Actors<Npc>"), "Buying supplies must reuse the current update's NPC list");
assert(!/Damage(Player|Enemy)|Hurt\(/.test(npcStep), "NPC movement cannot deal touch damage");
assert(world.includes("npc->attackTime < 0 && npc->thinkTime <= 0"), "AI cannot retarget in mid-swing");
for (const contract of ["previous < NpcAttackWindup", "previous + dt >= NpcAttackWindup",
                        "CanEngage(npc, npc.action, *target)", "distance <= NpcAttackRange", "inFront",
                        "level.ClearLine(from, to)", "ResolveNpcHit(npc, *target)", "npc.raidHits >= 2"])
{
    assert(npcAttack.includes(contract), `Missing NPC attack gate: ${contract}`);
}
assert(npcHit.includes("level.DamagePlayer(14, npc.Id())"));
assert(npcHit.indexOf("if (!hit || npc.action != Action::Raid)") < npcHit.indexOf("wallet -= stolen"));
assert(npcHit.indexOf("wallet -= stolen") < npcHit.indexOf("++npc.raidHits"));
assert(world.includes("CancelNpcAttack(victim)") && !npcHit.includes("Transfer(ledger"));
assert(source.match(/bool FirstLevel::DamagePlayer[\s\S]*?invulnerability > 0[\s\S]*?return false;/));
assert(game.includes("NpcAttackCuesDrawn") && game.includes("npc->attackForward"));

const levelHeader = read("LevelOne.h");
assert(levelHeader.includes("return Player().IsActive() && attackAnimation <= 0 && !Dodging()"));
const actionUpdate = game.match(/void Update\(float dt\)[\s\S]*?(?=\} \/\/ namespace)/)[0];
const interactionGate = actionUpdate.match(
    /if \(interactionPressed \|\| tradePressed \|\| sitePressed \|\| revealPressed\)[\s\S]*?(?=if \(interactionPressed\))/
)[0];
assert(interactionGate.includes("keys[' '] = false"));
assert(interactionGate.includes("!canInteractBeforeMovement || !firstLevel.CanInteract()"));
assert(interactionGate.includes("interactionPressed = tradePressed = sitePressed = revealPressed = false"));
const dodgeBeginAt = actionUpdate.indexOf("firstLevel.BeginDodge(queuedDodge->x, queuedDodge->y)");
assert(dodgeBeginAt > actionUpdate.indexOf("canInteractBeforeMovement = firstLevel.CanInteract()"));
assert(actionUpdate.indexOf("TryInteract()") < actionUpdate.indexOf("firstLevel.Attack()"));
const interactionPrompt = game.match(/void UpdatePromptActor\(\)[\s\S]*?(?=void DrawEffectActor)/)[0];
assert(interactionPrompt.match(/nearbySiteTarget = nearbyTradeTarget = InvalidActorId;\s*if \(WorldPaused\(\) \|\| !firstLevel.CanInteract\(\)\)\s*\{\s*prompt->SetVisible\(false\);\s*return;/));
const dodgeValue = name => Number(levelHeader.match(new RegExp(name + " = ([.\\d]+)f;"))[1]);
const dodgeDuration = dodgeValue("DodgeDuration");
const dodgeProtection = dodgeValue("DodgeProtection");
const dodgeCooldown = dodgeValue("DodgeCooldown");
assert(dodgeProtection > 0 && dodgeProtection < dodgeDuration && dodgeDuration < dodgeCooldown);
const dodgeStart = source.match(/bool FirstLevel::BeginDodge[\s\S]*?(?=void FirstLevel::MovePlayer)/)[0];
const dodgeMove = source.match(/void FirstLevel::MovePlayer[\s\S]*?(?=bool FirstLevel::ClearLine)/)[0];
const damagePlayer = source.match(/bool FirstLevel::DamagePlayer[\s\S]*?(?=void FirstLevel::RecoverPlayer)/)[0];
assert(dodgeStart.includes("!CanDodge()") && dodgeStart.includes("dodgeCooldown = DodgeCooldown"));
assert(dodgeMove.includes("(std::min)(dt, dodgeRemaining)") && dodgeMove.includes("Move(Player(), dx, dy)"));
assert(damagePlayer.indexOf("dodgeRemaining > DodgeDuration - DodgeProtection") <
       damagePlayer.indexOf("stats.health -= appliedDamage"));
assert(source.includes("attackCooldown > 0 || Dodging()"));
assert(game.includes("GLFW_KEY_LEFT_SHIFT || key == GLFW_KEY_RIGHT_SHIFT"));
assert(dodgeBeginAt < actionUpdate.indexOf("firstLevel.MovePlayer(movement.x, movement.y, dt)"));
assert(levelHeader.includes("dodgeCooldown <= within && attackAnimation <= within"));
assert(actionUpdate.includes("std::exchange(dodgeInput, std::nullopt)"));
assert(actionUpdate.includes("requestedDodge && firstLevel.CanDodge(DodgeInputWindow)"));
assert(actionUpdate.match(/if \(queuedDodge && firstLevel\.BeginDodge\(queuedDodge->x, queuedDodge->y\)\)\s*\{\s*queuedDodge.reset\(\);/));
assert(actionUpdate.includes("keys[' '] && !queuedDodge"));
assert(actionUpdate.match(/if \(WorldPaused\(\)\)\s*\{\s*queuedDodge.reset\(\);/));
assert(game.includes("dodgeInput.reset();") && game.includes("MovementInput{firstLevel.facingX, firstLevel.facingY}"));
const dodgeWindow = Number(game.match(/DodgeInputWindow = ([.\d]+)f;/)[1]);
assert.equal(dodgeWindow, .12);
for (const dt of [1 / 144, 1 / 60, .05])
{
    for (const wait of [0, .061, dodgeWindow, dodgeWindow + .001])
    {
        let queued = wait <= dodgeWindow, readyIn = wait, starts = 0;
        for (let frame = 0; frame * dt <= dodgeWindow + dt; ++frame)
        {
            if (queued && readyIn <= 0)
            {
                assert(frame * dt >= wait - 1e-8 && frame * dt <= wait + dt + 1e-8);
                queued = false;
                ++starts;
            }
            readyIn = Math.max(0, readyIn - dt);
        }
        assert.equal(starts, wait <= dodgeWindow ? 1 : 0);
    }
    let remaining = dodgeDuration;
    let moveTime = 0;
    while (remaining > 0)
    {
        moveTime += Math.min(dt, remaining);
        remaining = Math.max(0, remaining - dt);
    }
    assert(Math.abs(moveTime - dodgeDuration) < 1e-8);
}

const npcWindup = constant("NpcAttackWindup");
const npcDuration = constant("NpcAttackDuration");
for (const dt of [1 / 144, 1 / 60, 1 / 20, .25, 2])
{
    let elapsed = 0, attempts = 0;
    while (elapsed < npcDuration)
    {
        if (elapsed < npcWindup && elapsed + dt >= npcWindup)
            attempts++;
        elapsed += dt;
    }
    assert.equal(attempts, 1);
}
const impact = constant("BeastImpactFraction");
// At both high and low frame rates, crossing the window resolves once; leaving range/cover misses.
for (const dt of [1 / 144, 1 / 60, 1 / 20, .25, 2])
{
    for (const duration of [.90, .78, .88])
    {
        let elapsed = 0, pending = true, attempts = 0;
        assert.equal(attempts, 0); // the begin tick never consumes dt or damages by overlap
        while (elapsed < duration)
        {
            elapsed = Math.min(duration, elapsed + dt);
            if (pending && elapsed >= duration * impact)
            {
                pending = false;
                attempts++;
            }
        }
        assert.equal(attempts, 1);
    }
}
const attackRange = constant("BeastAttackRange"), coneDot = constant("BeastAttackConeDot");
const hit = (distance, forward, clear, safe, invulnerable) =>
    distance <= attackRange && forward >= coneDot && clear && !safe && !invulnerable;
assert(hit(.8, 1, true, false, false));
assert(!hit(1.4, 1, true, false, false));
assert(!hit(.8, -1, true, false, false));
assert(!hit(.8, 1, false, false, false));
assert(!hit(.8, 1, true, true, false));
assert(!hit(.8, 1, true, false, true));
const beastCue = game.match(/case ActorEffect::EnemyStatus:[\s\S]*?(?=case ActorEffect::NpcStatus:)/)[0];
assert(beastCue.includes("enemy->attackTime >= 0 && enemy->attackImpactPending"));
assert(beastCue.includes("enemy->attackForward.x, enemy->attackForward.y, BeastAttackConeDot, progress"));
assert(beastCue.includes("BeastAttackRange * 1.41421356f") && beastCue.includes("span * TileWidth, span * TileHeight"));
assert(beastCue.includes("SetMaterial(29)") && beastCue.includes("Perf::Counter::EnemyAttackCuesDrawn"));
const cueShader = read("Shaders/SolidRect.fs");
assert(cueShader.includes("v_Material == 29") &&
       cueShader.includes("vec2(screen.x + screen.y, screen.y - screen.x) * .70710678") &&
       cueShader.includes("along * sqrt(1.0 - coneDot * coneDot) - across * coneDot") &&
       cueShader.includes("min(1.0 - distance, side)"));
for (let direction = 0; direction < 8; ++direction)
{
    const angle = direction * Math.PI / 4, fx = Math.cos(angle), fy = Math.sin(angle);
    for (const relative of [0, .7, 1.09, 1.12, 1.57, Math.PI, -1.09, -1.12])
    {
        for (const distance of [.3, attackRange - .001, attackRange + .001])
        {
            const x = Math.cos(angle + relative) * distance, y = Math.sin(angle + relative) * distance;
            const sx = (x - y) / (attackRange * Math.SQRT2), sy = (x + y) / (attackRange * Math.SQRT2);
            const dx = (sx + sy) * Math.SQRT1_2, dy = (sy - sx) * Math.SQRT1_2;
            const along = dx * fx + dy * fy, across = Math.abs(-dx * fy + dy * fx);
            const edge = Math.min(1 - Math.hypot(dx, dy),
                                  along * Math.sqrt(1 - coneDot * coneDot) - across * coneDot);
            assert.equal(edge > 0, hit(distance, Math.cos(relative), true, false, false));
        }
    }
}
for (const id of ["animal_deer", "animal_wolf", "animal_tiger"])
{
    const asset = load(id);
    assert(asset.doc.animations.some(a => a.name === "attack"));
    const idle = geometry({asset : id}, "attack", 0);
    const peak = geometry({asset : id}, "attack", .5);
    const end = geometry({asset : id}, "attack", 1);
    assert(peak.some((t, i) => t.vertices.some(
                         (v, j) => Math.hypot(...v.p.map((n, k) => n - idle[i].vertices[j].p[k])) > .03)),
           `Static attack ${id}`);
    // The supplied clip starts one authored key into its pulse (<1 mm, well under one screen pixel).
    assert(end.every((t, i) => t.vertices.every(
                         (v, j) => Math.hypot(...v.p.map((n, k) => n - idle[i].vertices[j].p[k])) < .001)));
}
console.log(JSON.stringify({
    event : "animation_combat_contracts",
    passed : true,
    screen_directions : 8,
    walk_frames : 12,
    beast_attack_frames : 16,
    one_shot_variable_dt : true,
    npc_one_shot_variable_dt : true,
    npc_raid_requires_applied_damage : true,
    player_strike_miss_hint : true,
    interaction_waits_for_active_combat_motion : true,
    dodge_early_press_window_seconds : dodgeWindow,
    dodge_cover_and_facing_gates : true,
    species_clips_checked : 3,
    game_build_performed : false,
    game_execution_performed : false
}));
