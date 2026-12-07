#include <cmath>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "check.hpp"
#include "game/collision.hpp"
#include "game/level.hpp"
#include "game/rules.hpp"
#include "game/session.hpp"

namespace {

game::Level makeLevel(const std::string& text)
{
    std::istringstream in(text);
    return game::parseLevel(in);
}

// Partenza in (1.5, 1.5), buca in (2.5, 1.5).
const char* const kHoleLevel = "######\n"
                               "#SO.G#\n"
                               "######\n";

// Corridoio dritto dalla partenza (1.5, 1.5) all'arrivo (3.5, 1.5).
const char* const kGoalLevel = "#####\n"
                               "#S.G#\n"
                               "#####\n";

// Secondo livello, riconoscibile dalla partenza in (2.5, 1.5).
const char* const kSecondLevel = "#####\n"
                                 "#.SG#\n"
                                 "#####\n";

constexpr float kFrame = 1.0F / 60.0F;

bool isZero(glm::vec2 v)
{
    return v.x == 0.0F && v.y == 0.0F;
}

// Centro entro il raggio: cade; appena fuori: non cade.
void testHoleRadius()
{
    const game::Level level = makeLevel(kHoleLevel);
    const glm::vec2 hole(2.5F, 1.5F);
    CHECK(game::isInHole({.position = hole}, level));
    CHECK(game::isInHole({.position = hole + glm::vec2(game::kHoleRadius - 0.01F, 0.0F)}, level));
    CHECK(!game::isInHole({.position = hole + glm::vec2(game::kHoleRadius + 0.01F, 0.0F)}, level));
    // Diagonale: conta la distanza, non le singole coordinate.
    const float d = (game::kHoleRadius + 0.01F) / std::sqrt(2.0F);
    CHECK(!game::isInHole({.position = hole + glm::vec2(d, d)}, level));
    CHECK(!game::isInHole({.position = {1.5F, 1.5F}}, level)); // partenza
}

// Sfiorare il bordo della cella: la biglia, nella cella accanto, copre già
// parte della cella della buca (raggio 0.3), ma il centro resta fuori dal raggio.
void testGrazingDoesNotFall()
{
    const game::Level level = makeLevel(kHoleLevel);
    const game::Ball grazing{.position = {2.0F - 0.01F, 1.5F}}; // centro nella cella della partenza
    CHECK(!game::isInHole(grazing, level));
    const game::Ball onEdge{.position = {2.01F, 1.5F}}; // centro appena dentro la cella della buca
    CHECK(!game::isInHole(onEdge, level));
}

void testGoalRadius()
{
    const game::Level level = makeLevel(kGoalLevel);
    CHECK(game::isOnGoal({.position = {3.5F, 1.5F}}, level));
    CHECK(game::isOnGoal({.position = {3.5F, 1.5F + game::kGoalRadius - 0.01F}}, level));
    CHECK(!game::isOnGoal({.position = {3.5F - game::kGoalRadius - 0.01F, 1.5F}}, level));
    CHECK(!game::isOnGoal({.position = {1.5F, 1.5F}}, level));
    // Fuori dalla griglia at() dà Wall: nessun arrivo, nessuna buca.
    CHECK(!game::isOnGoal({.position = {-5.0F, -5.0F}}, level));
    CHECK(!game::isInHole({.position = {-5.0F, -5.0F}}, level));
}

void testEmptySessionThrows()
{
    bool thrown = false;
    try {
        const game::Session session({});
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    CHECK(thrown);
}

void testStartsOnStart()
{
    const game::Session session({makeLevel(kGoalLevel)});
    CHECK(session.ball().position == glm::vec2(1.5F, 1.5F));
    CHECK(isZero(session.ball().velocity));
    CHECK(session.tilt().x == 0.0F && session.tilt().y == 0.0F);
    CHECK(session.status() == game::Status::Playing);
    CHECK(session.levelIndex() == 0);
    CHECK(session.levelCount() == 1);
    CHECK(session.elapsedSeconds() == 0.0F);
}

// Rotolando verso la buca, nel frame della caduta la biglia torna sulla
// partenza con velocità e inclinazione nulle.
void testFallRestartsLevel()
{
    game::Session session({makeLevel(kHoleLevel)});
    const glm::vec2 start = session.level().start;
    bool moved = false;
    bool fell = false;
    for (int frame = 0; frame < 600 && !fell; ++frame) {
        session.update({1.0F, 0.0F}, kFrame);
        if (session.ball().position.x > start.x + 0.5F) {
            moved = true;
        } else if (moved && session.ball().position == start) {
            fell = true;
            CHECK(isZero(session.ball().velocity));
            CHECK(session.tilt().x == 0.0F && session.tilt().y == 0.0F);
        }
    }
    CHECK(fell);
    CHECK(session.status() == game::Status::Playing);
}

void testRestartLevel()
{
    game::Session session({makeLevel(kGoalLevel)});
    for (int frame = 0; frame < 20; ++frame) {
        session.update({1.0F, 0.0F}, kFrame);
    }
    CHECK(session.ball().position.x > 1.5F);
    session.restartLevel();
    CHECK(session.ball().position == glm::vec2(1.5F, 1.5F));
    CHECK(isZero(session.ball().velocity));
    CHECK(session.tilt().x == 0.0F && session.tilt().y == 0.0F);
}

// Arrivo: si passa al livello successivo, dalla sua partenza e con la tavola piana.
void testGoalLoadsNextLevel()
{
    game::Session session({makeLevel(kGoalLevel), makeLevel(kSecondLevel)});
    bool changed = false;
    for (int frame = 0; frame < 600 && !changed; ++frame) {
        session.update({1.0F, 0.0F}, kFrame);
        changed = session.level().start == glm::vec2(2.5F, 1.5F);
    }
    CHECK(changed);
    CHECK(session.levelIndex() == 1);
    CHECK(session.ball().position == glm::vec2(2.5F, 1.5F));
    CHECK(isZero(session.ball().velocity));
    CHECK(session.tilt().x == 0.0F && session.tilt().y == 0.0F);
    CHECK(session.status() == game::Status::Playing);
}

// Fa rotolare la biglia verso destra finché la partita non è completata.
void playUntilCompleted(game::Session& session)
{
    for (int frame = 0; frame < 2000 && session.status() != game::Status::Completed; ++frame) {
        session.update({1.0F, 0.0F}, kFrame);
    }
}

// Dopo l'ultimo arrivo la partita è completata: biglia, inclinazione e tempo
// restano fermi, e la pausa non ha effetto.
void testLastGoalCompletes()
{
    game::Session session({makeLevel(kGoalLevel), makeLevel(kSecondLevel)});
    playUntilCompleted(session);
    CHECK(session.status() == game::Status::Completed);
    CHECK(session.levelIndex() == 1);
    CHECK(game::isOnGoal(session.ball(), session.level()));
    const game::Ball before = session.ball();
    const game::Tilt tiltBefore = session.tilt();
    const float timeBefore = session.elapsedSeconds();
    CHECK(timeBefore > 0.0F);
    for (int frame = 0; frame < 60; ++frame) {
        session.update({-1.0F, 0.0F}, kFrame);
    }
    CHECK(session.ball().position == before.position);
    CHECK(session.tilt().x == tiltBefore.x);
    CHECK(session.elapsedSeconds() == timeBefore);
    session.togglePause();
    CHECK(session.status() == game::Status::Completed);
}

// A partita completata R ricomincia da capo: primo livello, tempo azzerato.
void testRestartAfterCompletion()
{
    game::Session session({makeLevel(kGoalLevel), makeLevel(kSecondLevel)});
    playUntilCompleted(session);
    session.restartLevel();
    CHECK(session.status() == game::Status::Playing);
    CHECK(session.levelIndex() == 0);
    CHECK(session.elapsedSeconds() == 0.0F);
    CHECK(session.ball().position == glm::vec2(1.5F, 1.5F));
}

// In pausa nulla cambia: né biglia, né inclinazione, né tempo.
void testPauseFreezes()
{
    game::Session session({makeLevel(kGoalLevel)});
    for (int frame = 0; frame < 10; ++frame) {
        session.update({1.0F, 0.0F}, kFrame);
    }
    session.togglePause();
    CHECK(session.status() == game::Status::Paused);
    const game::Ball before = session.ball();
    const float tiltBefore = session.tilt().x;
    const float timeBefore = session.elapsedSeconds();
    for (int frame = 0; frame < 60; ++frame) {
        session.update({1.0F, 0.0F}, kFrame);
    }
    CHECK(session.ball().position == before.position);
    CHECK(session.ball().velocity == before.velocity);
    CHECK(session.tilt().x == tiltBefore);
    CHECK(session.elapsedSeconds() == timeBefore);
    session.togglePause();
    CHECK(session.status() == game::Status::Playing);
    session.update({1.0F, 0.0F}, kFrame);
    CHECK(session.elapsedSeconds() > timeBefore);
}

// Il tempo è quello della partita: R e le cadute non lo azzerano.
void testTimeIsTotal()
{
    game::Session session({makeLevel(kHoleLevel)});
    for (int frame = 0; frame < 30; ++frame) {
        session.update({0.0F, 0.0F}, kFrame);
    }
    CHECK(std::abs(session.elapsedSeconds() - 30.0F * kFrame) < 1e-4F);
    session.restartLevel();
    CHECK(std::abs(session.elapsedSeconds() - 30.0F * kFrame) < 1e-4F);
    // Fino alla caduta e oltre: il tempo cresce frame dopo frame.
    float previous = session.elapsedSeconds();
    for (int frame = 0; frame < 300; ++frame) {
        session.update({1.0F, 0.0F}, kFrame);
        CHECK(session.elapsedSeconds() > previous);
        previous = session.elapsedSeconds();
    }
}

// Un dt anomalo non deve far correre il tempo né l'inclinazione: un frame
// lungo vale kMaxFrame, un dt nullo, negativo o non numerico non conta.
void testAbnormalDt()
{
    game::Session session({makeLevel(kHoleLevel)});
    session.update({0.0F, 0.0F}, 10.0F);
    CHECK(session.elapsedSeconds() == game::kMaxFrame);
    const float before = session.elapsedSeconds();
    session.update({1.0F, 0.0F}, -1.0F);
    session.update({1.0F, 0.0F}, 0.0F);
    session.update({1.0F, 0.0F}, std::nanf(""));
    session.update({1.0F, 0.0F}, INFINITY);
    CHECK(session.elapsedSeconds() == before);
    CHECK(session.tilt().x == 0.0F && session.tilt().y == 0.0F);
}

void testFormatTime()
{
    CHECK(game::formatTime(0.0F) == "00:00");
    CHECK(game::formatTime(12.7F) == "00:12");
    CHECK(game::formatTime(75.9F) == "01:15");
    CHECK(game::formatTime(3600.0F) == "60:00");
}

void testWindowTitle()
{
    game::Session session({makeLevel(kGoalLevel), makeLevel(kSecondLevel), makeLevel(kGoalLevel)});
    CHECK(game::windowTitle(session) == "Labirinto - Livello 1/3 - 00:00 - In gioco");
    session.togglePause();
    CHECK(game::windowTitle(session) == "Labirinto - Livello 1/3 - 00:00 - In pausa");
    session.togglePause();
    playUntilCompleted(session);
    CHECK(game::windowTitle(session).starts_with("Labirinto - Livello 3/3 - "));
    CHECK(game::windowTitle(session).ends_with(" - Completato"));
}

} // namespace

int main()
{
    testHoleRadius();
    testGrazingDoesNotFall();
    testGoalRadius();
    testEmptySessionThrows();
    testStartsOnStart();
    testFallRestartsLevel();
    testRestartLevel();
    testGoalLoadsNextLevel();
    testLastGoalCompletes();
    testRestartAfterCompletion();
    testPauseFreezes();
    testTimeIsTotal();
    testAbnormalDt();
    testFormatTime();
    testWindowTitle();
    return checkResult();
}
