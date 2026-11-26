// App members for the roguelike run (docs/roguelike.md): starting and resuming a run, the deploy and
// shop screens, resolving a stage, the run summary and saving. The stage itself is an ordinary game_
// in rogue mode, played by the code in app.cpp; this file only sets it up and watches it end.
#include <raylib.h>
#include <raymath.h>

#include <algorithm>
#include <climits>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "app/app.hpp"
#include "net/net.hpp"

namespace {

const char* const kSaveKey = "chess3d:rogue";
const char* const kBestKey = "chess3d:rogue-best";

constexpr float kBadge = 28, kBadgeStep = 32;
constexpr float kHeaderBadgesY = 66;
constexpr float kShopBarH = 96;
constexpr float kPad = 12;
const Color kBackdrop{22, 22, 28, 255};

int badgesPerRow(float w) { return std::max(1, static_cast<int>((w + 4) / kBadgeStep)); }
int badgeRows(size_t n, float w) { return n == 0 ? 0 : static_cast<int>((n + badgesPerRow(w) - 1) / badgesPerRow(w)); }

// Two-word names use their initials, one-word names their first two letters.
std::string badgeText(const char* name) {
    const std::string n = name;
    const size_t space = n.find(' ');
    if (space == std::string::npos) return n.substr(0, 2);
    return std::string{n[0], n[space + 1]};
}

char pieceLetter(int type) { return type == KNIGHT ? 'N' : battle::statsOf(type).name[0]; }

std::vector<std::string> wrap(const std::string& text, int size, float width) {
    std::vector<std::string> lines;
    std::string line;
    size_t i = 0;
    while (i < text.size()) {
        size_t j = text.find(' ', i);
        if (j == std::string::npos) j = text.size();
        const std::string word = text.substr(i, j - i);
        const std::string tryLine = line.empty() ? word : line + " " + word;
        if (!line.empty() && MeasureText(tryLine.c_str(), size) > width) {
            lines.push_back(line);
            line = word;
        } else {
            line = tryLine;
        }
        i = j + 1;
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

void drawButton(Rectangle r, const char* label, bool enabled, int size = 20) {
    const bool hot = enabled && CheckCollisionPointRec(cursorPosition(), r);
    DrawRectangleRec(r, enabled ? (hot ? Color{70, 70, 84, 255} : Color{44, 44, 54, 255}) : Color{34, 34, 40, 255});
    DrawRectangleLinesEx(r, 1, Fade(kPanelEdge, enabled ? 0.6f : 0.2f));
    DrawText(label, static_cast<int>(r.x + (r.width - MeasureText(label, size)) / 2), static_cast<int>(r.y + (r.height - size) / 2), size,
             Fade(RAYWHITE, enabled ? 1.0f : 0.4f));
}

// The first interactive rectangle under the point. Blockers sit in the list where they should win.
template <class Hits, class Title>
const typename Hits::value_type* hitAt(const Hits& hits, Vector2 p, Title title) {
    for (const auto& h : hits)
        if (h.what != title && CheckCollisionPointRec(p, h.rect)) return &h;
    return nullptr;
}

void drawTip(const std::vector<std::string>& lines, Vector2 at) {
    float w = 0;
    for (const std::string& l : lines) w = std::max(w, static_cast<float>(MeasureText(l.c_str(), 16)));
    const float h = lines.size() * 20.0f + 12;
    w += 20;
    Rectangle r{at.x + 14, at.y + 14, w, h};
    r.x = std::min(r.x, GetScreenWidth() - w - 4.0f);
    r.y = std::min(r.y, GetScreenHeight() - h - 4.0f);
    r.x = std::max(r.x, 4.0f);
    DrawRectangleRec(r, kPanel);
    DrawRectangleLinesEx(r, 1, kPanelEdge);
    for (size_t i = 0; i < lines.size(); ++i)
        DrawText(lines[i].c_str(), static_cast<int>(r.x + 10), static_cast<int>(r.y + 6 + i * 20), 16, i == 0 ? kSelect : RAYWHITE);
}

std::vector<std::string> statLines(int type, const battle::Mods& m, int hp, int maxHp, rogue::ItemId item) {
    const battle::Stats& st = battle::statsOf(type);
    const int atk = (st.atk + m.atk) * (100 + m.atkPct) / 100, def = (st.def + m.def) * (100 + m.defPct) / 100;
    std::vector<std::string> out = {st.name, TextFormat("HP %d/%d", hp, maxHp), TextFormat("ATK %d  DEF %d  SPD %d", atk, def, st.spd + m.spd)};
    if (item == rogue::ItemId::None) {
        out.push_back("No item");
    } else {
        out.push_back(TextFormat("Item: %s", rogue::itemInfo(item).name));
        out.push_back(rogue::itemInfo(item).effect);
    }
    return out;
}

Rectangle summaryButton() { return {GetScreenWidth() / 2.0f - 90, GetScreenHeight() - 100.0f, 180, 48}; }

}  // namespace

// ---- Save, start and leave ----

void App::refreshSavedRun() {
    rogue::SavePhase phase;
    rogue::Run run;
    savedRun_ = rogue::deserializeSave(net::load(kSaveKey), phase, run);
    rogue::deserializeBest(net::load(kBestKey), best_);
}

void App::saveRun(rogue::SavePhase phase) {
    net::save(kSaveKey, rogue::serializeSave(*run_, phase));
    savedRun_ = true;
}

// The deploy save is written before the wave is rolled, so resuming rolls the very same wave.
void App::startRun() {
    const uint64_t seed = (static_cast<uint64_t>(GetRandomValue(0, INT_MAX)) << 32) | static_cast<uint64_t>(GetRandomValue(0, INT_MAX));
    run_ = rogue::newRun(seed);
    saveRun(rogue::SavePhase::Deploy);
    enterDeploy();
}

void App::continueRun() {
    rogue::SavePhase phase;
    rogue::Run run;
    if (!rogue::deserializeSave(net::load(kSaveKey), phase, run)) {
        savedRun_ = false;
        return;
    }
    run_ = std::move(run);
    if (phase == rogue::SavePhase::Shop) enterShop();
    else enterDeploy();
}

void App::leaveRogue() {
    if (rogueScreen_ == RogueScreen::None && !run_) return;
    const bool wasStage = rogueScreen_ == RogueScreen::Stage;
    rogueScreen_ = RogueScreen::None;
    run_.reset();
    wave_.clear();
    pickedPiece_ = pickedItem_ = moveItemFrom_ = potionOffer_ = -1;
    notice_.clear();
    passNotice_.clear();
    if (wasStage || game_.rogue()) reset(false, 0);  // never leave a stage behind as a normal game
}

void App::notify(const std::string& text) {
    notice_ = text;
    noticeT_ = 2.5f;
}

// ---- Screens ----

void App::enterDeploy() {
    leaveRoom();
    vsAi_ = true;
    human_ = White;
    menuOpen_ = false;
    gameStarted_ = true;
    wave_ = rogue::makeWave(*run_);
    reset(true, 0);
    rogueScreen_ = RogueScreen::Deploy;
    pickedPiece_ = pickedItem_ = moveItemFrom_ = -1;
    notice_.clear();
    passNotice_.clear();
    yaw_ = targetYaw_ = 0;
}

void App::enterShop() {
    leaveRoom();
    vsAi_ = true;
    human_ = White;
    menuOpen_ = false;
    gameStarted_ = true;
    rogueScreen_ = RogueScreen::Shop;
    shopScroll_ = 0;
    potionOffer_ = -1;
    notice_.clear();
    passNotice_.clear();
}

void App::startStage() {
    battle::Units units;
    const Position start = rogue::stagePosition(*run_, wave_, units);
    // Derived without advancing the run's rng, so the save stays valid whatever happens in the stage.
    const uint32_t seed = static_cast<uint32_t>(run_->rng.state ^ static_cast<uint64_t>(run_->stage));
    game_.resetRogue(start, units, rogue::rulesFor(*run_), seed);
    boardPopups_.clear();
    boardFx_.clear();
    arenaFx_.clear();
    endT_ = 0;
    battle_.reset();
    clearSelection();
    animT_ = 1;
    searcher_.cancel();
    aiStarted_ = false;
    rogueScreen_ = RogueScreen::Stage;
    stageResolved_ = false;
    passesSeen_ = 0;
    passNotice_.clear();
    pickedPiece_ = pickedItem_ = moveItemFrom_ = -1;
    camera_.target = {0, 0, 0};
    faceSideToMove();
}

// Called every frame of a stage, even under the menu, so a finished stage is always resolved and saved.
void App::watchStage(float dt) {
    noticeT_ = std::max(0.0f, noticeT_ - dt);
    passNoticeT_ = std::max(0.0f, passNoticeT_ - dt);
    const std::vector<Move>& moves = game_.moves();
    for (; passesSeen_ < moves.size(); ++passesSeen_) {
        if (!game::isPass(moves[passesSeen_])) continue;
        passNotice_ = game_.history()[passesSeen_].side == White ? "White passes" : "Black passes";
        passNoticeT_ = 2.5f;
    }
    if (game_.over() && !battle_ && !stageResolved_) resolveStage();
}

void App::resolveStage() {
    stageResolved_ = true;
    const int duels = rogue::duelsWon(game_);
    const int battlesBefore = run_->stats.battlesWon, goldBefore = run_->gold;
    rogue::applyStageResult(*run_, game_);
    if (game_.winner() == White) {
        rogue::onStageCleared(*run_, game_.kills());
        run_->stats.battlesWon = battlesBefore + duels;  // the game record counts duels; onStageCleared only knows the stage
        stageGold_ = run_->gold - goldBefore;
        saveRun(rogue::SavePhase::Shop);
    } else {
        run_->stats.battlesWon = battlesBefore + duels;
        endRun();
    }
}

void App::endRun() {
    rogue::BestRun best;
    rogue::deserializeBest(net::load(kBestKey), best);
    newBest_ = rogue::beats(run_->stats, best);
    if (newBest_) {
        best = {run_->stats.stagesCleared, run_->stats.battlesWon};
        net::save(kBestKey, rogue::serializeBest(best));
    }
    best_ = best;
    net::save(kSaveKey, "");
    savedRun_ = false;
}

void App::updateRogueScreen(float dt) {
    noticeT_ = std::max(0.0f, noticeT_ - dt);
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_R)) {
        pickedPiece_ = pickedItem_ = moveItemFrom_ = potionOffer_ = -1;
        menuOpen_ = true;
        return;
    }
    switch (rogueScreen_) {
        case RogueScreen::Deploy: updateDeploy(); break;
        case RogueScreen::Shop: updateShop(dt); break;
        case RogueScreen::Summary:
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(cursorPosition(), summaryButton())) {
                leaveRogue();
                reset(false, 0);
                gameStarted_ = false;
                menuOpen_ = true;
            }
            break;
        default: break;
    }
}

// ---- Relic badges and piece text ----

float App::drawRelicBadges(float x, float y, float w) const {
    const Vector2 mouse = cursorPosition();
    const int perRow = badgesPerRow(w);
    const rogue::RelicInfo* hover = nullptr;
    for (size_t i = 0; i < run_->relics.size(); ++i) {
        const rogue::RelicInfo& info = rogue::relicInfo(run_->relics[i]);
        const Rectangle r{x + (i % perRow) * kBadgeStep, y + (i / perRow) * kBadgeStep, kBadge, kBadge};
        DrawRectangleRec(r, mix(kPanel, kSelect, 0.2f));
        DrawRectangleLinesEx(r, 1, kSelect);
        const std::string t = badgeText(info.name);
        DrawText(t.c_str(), static_cast<int>(r.x + (kBadge - MeasureText(t.c_str(), 14)) / 2), static_cast<int>(r.y + 7), 14, RAYWHITE);
        if (CheckCollisionPointRec(mouse, r)) hover = &info;
    }
    if (hover) drawTip({hover->name, hover->effect}, mouse);
    return y + badgeRows(run_->relics.size(), w) * kBadgeStep;
}

std::vector<std::string> App::pieceLines(int pieceId) const {
    const rogue::OwnedPiece* p = rogue::findPiece(*run_, pieceId);
    if (!p) return {};
    return statLines(p->type, rogue::modsFor(*run_, *p), rogue::hp(*run_, *p), rogue::maxHp(*run_, *p), p->item);
}

// ---- Deploy ----

// Bottom-up so the panel hugs the window's bottom edge at any size. Blockers come last: specific hits win.
std::vector<App::RogueHit> App::deployHits() const {
    const float W = static_cast<float>(GetScreenWidth()), H = static_cast<float>(GetScreenHeight());
    std::vector<RogueHit> hits;
    float y = H - kPad;
    const float bw = std::min(220.0f, W - 2 * kPad);
    hits.push_back({{(W - bw) / 2, y - 44, bw, 44}, Hit::Start, 0});
    y -= 44 + 10;
    const rogue::OwnedPiece* picked = pickedPiece_ >= 0 ? rogue::findPiece(*run_, pickedPiece_) : nullptr;
    if (picked && picked->item != rogue::ItemId::None && moveItemFrom_ < 0) {
        hits.push_back({{kPad, y - 32, std::min(260.0f, W - 2 * kPad), 32}, Hit::MoveItem, 0});
        y -= 32 + 8;
    }
    // Item stash chips wrap into rows.
    std::vector<RogueHit> chips;
    float cx = kPad, cy = 0;
    int rows = run_->stash.empty() ? 0 : 1;
    for (size_t i = 0; i < run_->stash.size(); ++i) {
        const float cw = MeasureText(rogue::itemInfo(run_->stash[i]).name, 14) + 18.0f;
        if (cx > kPad && cx + cw > W - kPad) {
            cx = kPad;
            cy += 34;
            ++rows;
        }
        chips.push_back({{cx, cy, cw, 28}, Hit::Stash, static_cast<int>(i)});
        cx += cw + 6;
    }
    y -= rows * 34;
    for (RogueHit& c : chips) {
        c.rect.y += y;
        hits.push_back(c);
    }
    hits.push_back({{kPad, y - 22, W - 2 * kPad, 20}, Hit::Title, 1});
    y -= 26 + 6;
    // Bench slots.
    const int slots = rogue::benchSlots(*run_), perRow = std::max(1, static_cast<int>((W - 2 * kPad + 6) / 54));
    const int benchRows = (slots + perRow - 1) / perRow;
    y -= benchRows * 54;
    for (int i = 0; i < slots; ++i) hits.push_back({{kPad + (i % perRow) * 54.0f, y + (i / perRow) * 54.0f, 48, 48}, Hit::Bench, i});
    hits.push_back({{kPad, y - 22, W - 2 * kPad, 20}, Hit::Title, 0});
    y -= 26;
    hits.push_back({{0, y, W, H - y}, Hit::Blocker, 0});
    const float headerBottom = kHeaderBadgesY + badgeRows(run_->relics.size(), W - 2 * kPad) * kBadgeStep;
    hits.push_back({{0, 0, W, headerBottom}, Hit::Blocker, 0});
    return hits;
}

// The deploy camera: the normal orbit camera, backed off until the whole board (frame, plus the tallest pieces on
// the enemy's back rank) fits between the header strip and the bottom panel. Per distance, target.z is chosen to
// centre the board in that gap. Returned by value so nothing leaks into other screens.
Camera3D App::deployCamera() const {
    float panelTop = static_cast<float>(GetScreenHeight()), headerBottom = 0;
    for (const RogueHit& h : deployHits()) {
        if (h.what != Hit::Blocker) continue;
        if (h.rect.y > 0) panelTop = std::min(panelTop, h.rect.y);
        else headerBottom = std::max(headerBottom, h.rect.height);
    }
    const float nearLimit = panelTop - 8, farLimit = headerBottom + 8;
    const Vector3 nearPts[2] = {{-4.5f, 0, 4.5f}, {4.5f, 0, 4.5f}};
    const Vector3 farPts[4] = {{-4.5f, 0, -4.5f}, {4.5f, 0, -4.5f}, {-0.5f, 2.0f, -3.5f}, {0.5f, 2.0f, -3.5f}};
    Camera3D cam = camera_;
    const Vector3 base = cam.position;
    for (float back = 1.0f; back <= 3.5f; back += 0.05f) {
        cam.position = Vector3Scale(base, back);
        bool found = false;
        float bestTz = 0, bestScore = 1e9f;
        for (float tz = -1.0f; tz <= 3.0f; tz += 0.1f) {
            cam.target = {0, 0, tz};
            float nearSlack = 1e9f, farSlack = 1e9f;
            for (const Vector3& v : nearPts) nearSlack = std::min(nearSlack, nearLimit - GetWorldToScreen(v, cam).y);
            for (const Vector3& v : farPts) farSlack = std::min(farSlack, GetWorldToScreen(v, cam).y - farLimit);
            if (nearSlack < 0 || farSlack < 0) continue;
            const float score = std::fabs(nearSlack - farSlack);
            if (score < bestScore) found = true, bestScore = score, bestTz = tz;
        }
        if (found) {
            cam.target = {0, 0, bestTz};
            return cam;
        }
    }
    cam.position = base;
    cam.target = {0, 0, 1.2f};
    return cam;
}

void App::updateDeploy() {
    const std::vector<RogueHit> hits = deployHits();
    const Vector2 mouse = cursorPosition();
    const RogueHit* over = hitAt(hits, mouse, Hit::Title);
    const bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    const Ray ray = GetScreenToWorldRay(mouse, deployCamera());
    if (!over && ray.direction.y < -1e-4f) {
        const float t = -ray.position.y / ray.direction.y;
        hovered_ = squareAt(Vector3Add(ray.position, Vector3Scale(ray.direction, t)));
    }
    if (!click) return;

    auto clearPicks = [&] { pickedPiece_ = pickedItem_ = moveItemFrom_ = -1; };
    auto pieceOnSquare = [&](int sq) -> const rogue::OwnedPiece* {
        for (const rogue::OwnedPiece& p : run_->pieces)
            if (p.square == sq) return &p;
        return nullptr;
    };
    auto benchPiece = [&](int slot) -> const rogue::OwnedPiece* {
        int n = 0;
        for (const rogue::OwnedPiece& p : run_->pieces)
            if (p.square < 0 && n++ == slot) return &p;
        return nullptr;
    };

    if (over && over->what == Hit::Blocker) return;
    if (over && over->what == Hit::Start) {
        if (rogue::boardCount(*run_) < 1) notify("Place at least one piece on the board");
        else startStage();
        return;
    }
    if (over && over->what == Hit::Stash) {
        pickedItem_ = pickedItem_ == over->index ? -1 : over->index;
        pickedPiece_ = moveItemFrom_ = -1;
        return;
    }
    if (over && over->what == Hit::MoveItem) {
        moveItemFrom_ = pickedPiece_;
        pickedItem_ = -1;
        notify("Click the piece to receive the item (costs 1 gold)");
        return;
    }

    // From here the click is on a board square or a bench slot (or empty space, which cancels).
    const bool onBench = over && over->what == Hit::Bench;
    const bool onBoard = !over && hovered_ >= 0 && hovered_ < 16;
    if (!onBench && !onBoard) {
        clearPicks();
        return;
    }
    const rogue::OwnedPiece* target = onBench ? benchPiece(over->index) : pieceOnSquare(hovered_);
    const int targetId = target ? target->id : -1;

    if (moveItemFrom_ >= 0) {
        if (targetId >= 0 && targetId != moveItemFrom_) {
            if (rogue::moveItem(*run_, moveItemFrom_, targetId)) clearPicks();
            else notify("Moving an item costs 1 gold");
        } else {
            clearPicks();
        }
    } else if (pickedItem_ >= 0) {
        if (targetId >= 0) rogue::attachItem(*run_, pickedItem_, targetId);
        clearPicks();
    } else if (pickedPiece_ >= 0) {
        const rogue::OwnedPiece* picked = rogue::findPiece(*run_, pickedPiece_);
        bool ok = true;
        if (targetId == pickedPiece_) {
            // Clicking the piece again just puts it down.
        } else if (!picked) {
            ok = false;
        } else if (onBoard) {
            ok = rogue::place(*run_, pickedPiece_, hovered_);
            if (!ok) notify("Deploy cap reached");
        } else if (target) {
            // A piece on another bench slot swaps with the picked one only if the picked one stands on the board.
            if (picked->square >= 0) ok = rogue::place(*run_, targetId, picked->square);
        } else if (picked->square >= 0) {
            ok = rogue::toBench(*run_, pickedPiece_);
            if (!ok) notify("The bench is full");
        }
        clearPicks();
    } else if (targetId >= 0) {
        pickedPiece_ = targetId;
    }
}

void App::drawDeploy() {
    const float W = static_cast<float>(GetScreenWidth());
    const std::vector<RogueHit> hits = deployHits();
    const Vector2 mouse = cursorPosition();
    const RogueHit* over = hitAt(hits, mouse, Hit::Title);

    // The 3D board: own pieces on ranks 1-2, the wave on ranks 7-8.
    const Camera3D normalCamera = camera_;
    camera_ = deployCamera();  // drawLabels and the overlays below read camera_
    SetShaderValue(shader_, viewPosLoc_, &camera_.position, SHADER_UNIFORM_VEC3);
    BeginMode3D(camera_);
    drawBoard();
    for (const rogue::OwnedPiece& p : run_->pieces) {
        if (p.square < 0) continue;
        Vector3 at = squareCenter(p.square);
        if (p.id == pickedPiece_) at.y += 0.12f;
        drawPiece(p.type, at, 0.0f, kWhitePiece);
    }
    for (const rogue::WaveUnit& w : wave_) drawPiece(w.type, squareCenter(w.square), PI, kBlackPiece);
    EndMode3D();
    drawLabels();
    for (const rogue::OwnedPiece& p : run_->pieces) {
        if (p.square < 0) continue;
        Vector3 at = squareCenter(p.square);
        at.y = 1.5f;
        const Vector2 s = GetWorldToScreen(at, camera_);
        if (p.dmg > 0) drawHpBar(s.x - 20, s.y, 40, 6, rogue::hp(*run_, p), rogue::maxHp(*run_, p));
        if (p.item != rogue::ItemId::None) DrawText("+", static_cast<int>(s.x) - 4, static_cast<int>(s.y) - 16, 16, SKYBLUE);
    }

    // Header.
    const float headerBottom = kHeaderBadgesY + badgeRows(run_->relics.size(), W - 2 * kPad) * kBadgeStep;
    DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(headerBottom), Fade(BLACK, 0.6f));
    DrawText(TextFormat("Stage %d   Gold %d", run_->stage, run_->gold), 12, 8, 22, RAYWHITE);
    DrawText(TextFormat("Deployed %d/%d", rogue::boardCount(*run_), rogue::deployCap(*run_)), 12, 36, 18, kSelect);
    drawRelicBadges(kPad, kHeaderBadgesY, W - 2 * kPad);

    // Bottom panel.
    const RogueHit* panel = nullptr;
    for (const RogueHit& h : hits)
        if (h.what == Hit::Blocker && h.rect.y > 0) panel = &h;
    if (panel) DrawRectangleRec(panel->rect, Fade(BLACK, 0.6f));
    std::vector<const rogue::OwnedPiece*> bench;
    for (const rogue::OwnedPiece& p : run_->pieces)
        if (p.square < 0) bench.push_back(&p);
    std::vector<std::string> tip;
    for (const RogueHit& h : hits) {
        switch (h.what) {
            case Hit::Title: {
                const char* label = h.index == 0 ? TextFormat("Bench (%d/%d)", rogue::benchCount(*run_), rogue::benchSlots(*run_))
                                    : run_->stash.empty() ? "Items: none (buy some in the shop)"
                                                          : "Items: click one, then a piece";
                DrawText(label, static_cast<int>(h.rect.x), static_cast<int>(h.rect.y + 2), 16, Fade(RAYWHITE, 0.7f));
                break;
            }
            case Hit::Bench: {
                const rogue::OwnedPiece* p = h.index < static_cast<int>(bench.size()) ? bench[h.index] : nullptr;
                const bool picked = p && p->id == pickedPiece_;
                DrawRectangleRec(h.rect, picked ? mix(kPanel, kSelect, 0.4f) : Color{44, 44, 54, 255});
                DrawRectangleLinesEx(h.rect, 1, picked ? kSelect : Fade(kPanelEdge, 0.4f));
                if (!p) break;
                const char letter[2] = {pieceLetter(p->type), 0};
                DrawText(letter, static_cast<int>(h.rect.x + (h.rect.width - MeasureText(letter, 26)) / 2), static_cast<int>(h.rect.y + 6), 26, kWhitePiece);
                if (p->dmg > 0) drawHpBar(h.rect.x + 4, h.rect.y + h.rect.height - 9, h.rect.width - 8, 5, rogue::hp(*run_, *p), rogue::maxHp(*run_, *p));
                if (p->item != rogue::ItemId::None) DrawText("+", static_cast<int>(h.rect.x + h.rect.width - 12), static_cast<int>(h.rect.y + 2), 16, SKYBLUE);
                if (over == &h) tip = pieceLines(p->id);
                break;
            }
            case Hit::Stash: {
                const rogue::ItemInfo& info = rogue::itemInfo(run_->stash[h.index]);
                const bool picked = h.index == pickedItem_;
                DrawRectangleRec(h.rect, picked ? mix(kPanel, kSelect, 0.4f) : Color{44, 44, 54, 255});
                DrawRectangleLinesEx(h.rect, 1, picked ? kSelect : Fade(kPanelEdge, 0.4f));
                DrawText(info.name, static_cast<int>(h.rect.x + 9), static_cast<int>(h.rect.y + 7), 14, RAYWHITE);
                if (over == &h) tip = {info.name, info.effect};
                break;
            }
            case Hit::MoveItem: drawButton(h.rect, "Move item here (1 gold)", run_->gold >= 1, 16); break;
            case Hit::Start: drawButton(h.rect, "Start stage", rogue::boardCount(*run_) >= 1, 22); break;
            default: break;
        }
    }

    // Hover over the board: own pieces and the wave.
    if (tip.empty() && !over && hovered_ >= 0) {
        for (const rogue::OwnedPiece& p : run_->pieces)
            if (p.square == hovered_) tip = pieceLines(p.id);
        for (const rogue::WaveUnit& w : wave_) {
            if (w.square != hovered_) continue;
            const battle::Mods m = rogue::enemyMods(w.item);
            const int mx = battle::maxHp(w.type, m);
            tip = statLines(w.type, m, mx, mx, w.item);
            tip[0] = std::string("Enemy ") + tip[0];
        }
    }
    if (!tip.empty()) drawTip(tip, mouse);
    camera_ = normalCamera;
}

// ---- Shop ----

// Content-space layout (scrolled by shopScroll_) under a sticky bar. The bar's buttons and blocker
// come first so they win over cards scrolled beneath them.
std::vector<App::RogueHit> App::shopHits(float& contentH, float& rosterY) const {
    const float W = static_cast<float>(GetScreenWidth());
    std::vector<RogueHit> hits;
    const float bw = (W - 2 * kPad - 8) / 2;
    hits.push_back({{kPad, 48, bw, 40}, Hit::Reroll, 0});
    hits.push_back({{kPad + bw + 8, 48, bw, 40}, Hit::Continue, 0});
    hits.push_back({{0, 0, W, kShopBarH}, Hit::Blocker, 0});

    const float top = kShopBarH + 8 - shopScroll_;
    float y = 0;
    auto title = [&](int section, float h) {
        hits.push_back({{kPad, top + y, W - 2 * kPad, h}, Hit::Title, section});
        y += h + 6;
    };
    const int cols = std::max(1, static_cast<int>((W - 2 * kPad + 8) / 188));
    const float cw = std::min(240.0f, (W - 2 * kPad - (cols - 1) * 8) / cols), ch = 116;
    auto cards = [&](Hit what, size_t n) {
        for (size_t i = 0; i < n; ++i) {
            hits.push_back({{kPad + (i % cols) * (cw + 8), top + y + (i / cols) * (ch + 8), cw, ch}, what, static_cast<int>(i)});
        }
        y += ((n + cols - 1) / cols) * (ch + 8);
    };
    title(0, 22);
    cards(Hit::PieceOffer, run_->shop.pieces.size());
    title(1, 22);
    cards(Hit::ItemOffer, run_->shop.items.size());
    title(2, 22);
    cards(Hit::RelicOffer, run_->shop.relics.size());
    y += 4;
    rosterY = y;
    title(3, 22);
    for (const rogue::OwnedPiece& p : run_->pieces) {
        const Rectangle row{kPad, top + y, W - 2 * kPad, 36};
        hits.push_back({{row.x + row.width - 96, row.y + 4, 92, 28}, Hit::Sell, p.id});
        hits.push_back({row, Hit::Roster, p.id});
        y += 42;
    }
    y += 6;
    if (!run_->relics.empty()) {
        title(4, 22);
        const float h = badgeRows(run_->relics.size(), W - 2 * kPad) * kBadgeStep;
        hits.push_back({{kPad, top + y, W - 2 * kPad, h}, Hit::Title, 5});
        y += h + 6;
    }
    contentH = y;
    return hits;
}

void App::updateShop(float dt) {
    float contentH = 0, rosterY = 0;
    const float H = static_cast<float>(GetScreenHeight());
    // Clamp first: selling shrinks the content, so the offset from last frame may be too large.
    shopHits(contentH, rosterY);
    const float maxScroll = std::max(0.0f, contentH + kShopBarH + 8 + kPad - H);
    shopScroll_ -= GetMouseWheelMove() * 48;
    if (IsKeyDown(KEY_DOWN)) shopScroll_ += 500 * dt;
    if (IsKeyDown(KEY_UP)) shopScroll_ -= 500 * dt;
    shopScroll_ = Clamp(shopScroll_, 0, maxScroll);

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;
    const std::vector<RogueHit> hits = shopHits(contentH, rosterY);
    const RogueHit* over = hitAt(hits, cursorPosition(), Hit::Title);
    if (!over || over->what == Hit::Blocker) return;

    const bool potionClick = over->what == Hit::ItemOffer && run_->shop.items[over->index].item == rogue::ItemId::HealingPotion &&
                             !run_->shop.items[over->index].sold;
    const bool rosterClick = over->what == Hit::Roster;
    if (potionOffer_ >= 0 && !potionClick && !rosterClick) potionOffer_ = -1;

    switch (over->what) {
        case Hit::Reroll:
            potionOffer_ = -1;
            if (!rogue::reroll(*run_)) notify("Not enough gold to reroll");
            break;
        case Hit::Continue:
            saveRun(rogue::SavePhase::Deploy);
            enterDeploy();
            break;
        case Hit::PieceOffer: {
            const rogue::PieceOffer& o = run_->shop.pieces[over->index];
            if (o.sold) break;
            if (!rogue::buyPiece(*run_, over->index)) notify(run_->gold < rogue::pieceInfo(o.type).price ? "Not enough gold" : "The bench is full");
            break;
        }
        case Hit::ItemOffer: {
            const rogue::ItemOffer& o = run_->shop.items[over->index];
            if (o.sold) break;
            if (potionClick) {
                if (potionOffer_ == over->index) potionOffer_ = -1;
                else if (run_->gold < rogue::itemInfo(o.item).price) notify("Not enough gold");
                else {
                    potionOffer_ = over->index;
                    notify("Pick a wounded piece to heal");
                }
            } else if (!rogue::buyItem(*run_, over->index)) {
                notify("Not enough gold");
            }
            break;
        }
        case Hit::RelicOffer: {
            const rogue::RelicOffer& o = run_->shop.relics[over->index];
            if (!o.sold && !rogue::buyRelic(*run_, over->index)) notify("Not enough gold");
            break;
        }
        case Hit::Sell:
            potionOffer_ = -1;
            rogue::sellPiece(*run_, over->index);
            break;
        case Hit::Roster: {
            if (potionOffer_ < 0) break;
            const rogue::OwnedPiece* p = rogue::findPiece(*run_, over->index);
            if (!p || rogue::hp(*run_, *p) >= rogue::maxHp(*run_, *p)) {
                notify("That piece is unhurt");
            } else if (rogue::buyPotion(*run_, potionOffer_, over->index)) {
                potionOffer_ = -1;
            } else {
                notify("Not enough gold");
            }
            break;
        }
        default: break;
    }
}

void App::drawShop() {
    const float W = static_cast<float>(GetScreenWidth()), H = static_cast<float>(GetScreenHeight());
    float contentH = 0, rosterY = 0;
    const std::vector<RogueHit> hits = shopHits(contentH, rosterY);
    const Vector2 mouse = cursorPosition();
    const RogueHit* over = hitAt(hits, mouse, Hit::Title);

    BeginScissorMode(0, static_cast<int>(kShopBarH), static_cast<int>(W), static_cast<int>(H - kShopBarH));
    for (const RogueHit& h : hits) {
        if (h.what == Hit::Blocker || h.what == Hit::Reroll || h.what == Hit::Continue) continue;
        switch (h.what) {
            case Hit::Title: {
                static const char* const names[] = {"Pieces", "Items", "Relics", "Your army", "Your relics"};
                if (h.index < 5) DrawText(names[h.index], static_cast<int>(h.rect.x), static_cast<int>(h.rect.y + 2), 18, kSelect);
                else drawRelicBadges(h.rect.x, h.rect.y, h.rect.width);
                break;
            }
            case Hit::PieceOffer:
            case Hit::ItemOffer:
            case Hit::RelicOffer: {
                std::string name, effect;
                int price = 0;
                bool sold = false;
                if (h.what == Hit::PieceOffer) {
                    const rogue::PieceOffer& o = run_->shop.pieces[h.index];
                    const battle::Stats& st = battle::statsOf(o.type);
                    name = st.name;
                    price = rogue::pieceInfo(o.type).price;
                    sold = o.sold;
                    effect = TextFormat("HP %d  ATK %d  DEF %d  SPD %d", st.hp, st.atk, st.def, st.spd);
                } else if (h.what == Hit::ItemOffer) {
                    const rogue::ItemOffer& o = run_->shop.items[h.index];
                    const rogue::ItemInfo& info = rogue::itemInfo(o.item);
                    name = info.name;
                    price = info.price;
                    sold = o.sold;
                    effect = info.effect;
                } else {
                    const rogue::RelicOffer& o = run_->shop.relics[h.index];
                    const rogue::RelicInfo& info = rogue::relicInfo(o.relic);
                    name = info.name;
                    price = info.price;
                    sold = o.sold;
                    effect = info.effect;
                }
                const bool affordable = run_->gold >= price;
                const bool picking = h.what == Hit::ItemOffer && h.index == potionOffer_;
                const float fade = sold ? 0.35f : affordable ? 1.0f : 0.5f;
                DrawRectangleRec(h.rect, picking ? mix(kPanel, kHeal, 0.35f) : kPanel);
                DrawRectangleLinesEx(h.rect, picking || (over == &h && !sold && affordable) ? 2.0f : 1.0f, Fade(picking ? kHeal : kPanelEdge, 0.7f * fade + 0.2f));
                DrawText(name.c_str(), static_cast<int>(h.rect.x + 8), static_cast<int>(h.rect.y + 6), 18, Fade(RAYWHITE, fade));
                const char* cost = sold ? "SOLD" : TextFormat("%dg", price);
                DrawText(cost, static_cast<int>(h.rect.x + h.rect.width - 8 - MeasureText(cost, 18)), static_cast<int>(h.rect.y + 6), 18,
                         sold ? Fade(kCheck, 0.8f) : Fade(affordable ? kSelect : kCheck, fade));
                const std::vector<std::string> lines = wrap(effect, 14, h.rect.width - 16);
                for (size_t i = 0; i < lines.size() && i < 5; ++i)
                    DrawText(lines[i].c_str(), static_cast<int>(h.rect.x + 8), static_cast<int>(h.rect.y + 32 + i * 16), 14, Fade(RAYWHITE, 0.8f * fade));
                break;
            }
            case Hit::Roster: {
                const rogue::OwnedPiece* p = rogue::findPiece(*run_, h.index);
                if (!p) break;
                const bool wounded = rogue::hp(*run_, *p) < rogue::maxHp(*run_, *p);
                const bool pick = potionOffer_ >= 0 && wounded;
                DrawRectangleRec(h.rect, pick ? mix(kPanel, kHeal, 0.25f) : kPanel);
                DrawRectangleLinesEx(h.rect, 1, Fade(pick ? kHeal : kPanelEdge, 0.5f));
                std::string text = TextFormat("%s %d/%d%s", battle::statsOf(p->type).name, rogue::hp(*run_, *p), rogue::maxHp(*run_, *p), p->square < 0 ? " (bench)" : "");
                const float room = h.rect.width - 110;
                if (p->item != rogue::ItemId::None) {
                    const std::string with = text + "  " + rogue::itemInfo(p->item).name;
                    if (MeasureText(with.c_str(), 15) <= room) text = with;
                }
                DrawText(text.c_str(), static_cast<int>(h.rect.x + 8), static_cast<int>(h.rect.y + 10), 15, RAYWHITE);
                break;
            }
            default: break;
        }
    }
    // Sell hits precede their Roster row for hit-test priority, so draw them last or the row's panel paints over them.
    for (const RogueHit& h : hits) {
        if (h.what != Hit::Sell) continue;
        const rogue::OwnedPiece* p = rogue::findPiece(*run_, h.index);
        if (p) drawButton(h.rect, TextFormat("Sell +%d", rogue::pieceInfo(p->type).price / 2), true, 15);
    }
    EndScissorMode();

    DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(kShopBarH), kBackdrop);
    DrawLine(0, static_cast<int>(kShopBarH), static_cast<int>(W), static_cast<int>(kShopBarH), Fade(kPanelEdge, 0.4f));
    DrawText(TextFormat("Shop - stage %d", run_->stage), 12, 10, 24, RAYWHITE);
    const char* gold = TextFormat("Gold %d", run_->gold);
    DrawText(gold, static_cast<int>(W) - 12 - MeasureText(gold, 24), 10, 24, kSelect);
    DrawText(TextFormat("Cap %d", rogue::deployCap(*run_)), 12, 34, 14, Fade(RAYWHITE, 0.6f));
    for (const RogueHit& h : hits) {
        if (h.what == Hit::Reroll) drawButton(h.rect, TextFormat("Reroll (%dg)", rogue::rerollCost(*run_)), run_->gold >= rogue::rerollCost(*run_), 18);
        if (h.what == Hit::Continue) drawButton(h.rect, "Continue", true, 18);
    }
    if (noticeT_ > 0)
        DrawText(notice_.c_str(), static_cast<int>((W - MeasureText(notice_.c_str(), 18)) / 2), static_cast<int>(H) - 34, 18, kSelect);
}

// ---- Summary and HUD ----

void App::drawSummary() {
    const float W = static_cast<float>(GetScreenWidth());
    const int cx = static_cast<int>(W / 2);
    auto centered = [cx](const char* text, int y, int size, Color c) { DrawText(text, cx - MeasureText(text, size) / 2, y, size, c); };
    const int top = std::max(24, GetScreenHeight() / 2 - 190);
    centered("RUN OVER", top, 48, kCheck);
    const rogue::RunStats& s = run_->stats;
    centered(TextFormat("Stages cleared  %d", s.stagesCleared), top + 80, 24, RAYWHITE);
    centered(TextFormat("Battles won  %d", s.battlesWon), top + 114, 24, RAYWHITE);
    centered(TextFormat("Pieces lost  %d", s.piecesLost), top + 148, 24, RAYWHITE);
    centered(TextFormat("Gold earned  %d", s.goldEarned), top + 182, 24, RAYWHITE);
    centered(TextFormat("Best run: %d stages, %d battles", best_.stages, best_.battles), top + 232, 20, Fade(RAYWHITE, 0.7f));
    if (newBest_) centered("New best run!", top + 262, 22, kSelect);
    drawButton(summaryButton(), "Main menu", true, 22);
}

void App::drawRogueHud() {
    const float W = static_cast<float>(GetScreenWidth());
    DrawText(TextFormat("Stage %d   Gold %d   Cap %d", run_->stage, run_->gold, rogue::deployCap(*run_)), 24, 62, 18, Fade(RAYWHITE, 0.8f));
    drawRelicBadges(kPad, 90, W - 2 * kPad);
    if (passNoticeT_ > 0) {
        const int size = 28, y = 150;
        DrawText(passNotice_.c_str(), static_cast<int>((W - MeasureText(passNotice_.c_str(), size)) / 2), y, size, Fade(kSelect, std::min(1.0f, passNoticeT_)));
    }
}

void App::drawRogueScreen() {
    ClearBackground(kBackdrop);
    switch (rogueScreen_) {
        case RogueScreen::Deploy: drawDeploy(); break;
        case RogueScreen::Shop: drawShop(); break;
        case RogueScreen::Summary: drawSummary(); break;
        default: break;
    }
    if (rogueScreen_ == RogueScreen::Deploy && noticeT_ > 0) {
        const float below = kHeaderBadgesY + badgeRows(run_->relics.size(), GetScreenWidth() - 2 * kPad) * kBadgeStep + 8;
        DrawText(notice_.c_str(), (GetScreenWidth() - MeasureText(notice_.c_str(), 18)) / 2, static_cast<int>(below), 18, kSelect);
    }
}
