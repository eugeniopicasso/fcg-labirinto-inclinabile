#include <filesystem>
#include <iostream>
#include <queue>
#include <utility>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "check.hpp"
#include "game/level.hpp"

namespace {

using game::Cell;

// Livello minimo valido: 5 colonne, 4 righe, una buca, partenza e arrivo.
const std::string kValid = "#####\n"
                           "#S.O#\n"
                           "#..G#\n"
                           "#####\n";

game::Level parse(const std::string& text)
{
    std::istringstream in(text);
    return game::parseLevel(in);
}

// Vero se il parser rifiuta il testo con runtime_error e il messaggio contiene
// `expected` (di solito il numero di riga). Ogni altra eccezione è un fallimento.
bool rejectsWith(const std::string& text, const std::string& expected)
{
    try {
        parse(text);
    } catch (const std::runtime_error& error) {
        const std::string message = error.what();
        if (message.find(expected) != std::string::npos) {
            return true;
        }
        std::cerr << "  messaggio inatteso: " << message << '\n';
        return false;
    } catch (const std::exception& error) {
        std::cerr << "  eccezione inattesa: " << error.what() << '\n';
        return false;
    }
    return false;
}

void testValidLevel()
{
    const game::Level level = parse(kValid);
    CHECK(level.width == 5);
    CHECK(level.height == 4);
    CHECK(level.cells.size() == 20U);
    // Partenza in colonna 1, riga 1: il centro della cella è (1.5, 1.5).
    CHECK(level.start.x == 1.5F);
    CHECK(level.start.y == 1.5F);
    CHECK(level.at(0, 0) == Cell::Wall);
    CHECK(level.at(1, 1) == Cell::Start);
    CHECK(level.at(2, 1) == Cell::Floor);
    CHECK(level.at(3, 1) == Cell::Hole);
    CHECK(level.at(3, 2) == Cell::Goal);
}

void testOutsideIsWall()
{
    const game::Level level = parse(kValid);
    CHECK(level.at(-1, 1) == Cell::Wall);
    CHECK(level.at(1, -1) == Cell::Wall);
    CHECK(level.at(5, 1) == Cell::Wall);
    CHECK(level.at(1, 4) == Cell::Wall);
}

void testWindowsLineEndings()
{
    // Un file salvato su Windows ha "\r\n": il '\r' non è un carattere della griglia.
    const game::Level level = parse("#####\r\n#S.O#\r\n#..G#\r\n#####\r\n");
    CHECK(level.width == 5);
    CHECK(level.height == 4);
    CHECK(level.at(3, 2) == Cell::Goal);
}

void testMissingFinalNewline()
{
    const game::Level level = parse("#####\n#S.O#\n#..G#\n#####");
    CHECK(level.height == 4);
}

// I cinque errori del caso 2 del piano, più il file vuoto.
void testErrors()
{
    CHECK(rejectsWith("", "vuoto"));
    CHECK(rejectsWith("#####\n#S.O#\n#..G##\n#####\n", "riga 3"));    // righe diverse
    CHECK(rejectsWith("#####\n#..O#\n#..G#\n#####\n", "partenza"));   // S mancante
    CHECK(rejectsWith("#####\n#SSO#\n#..G#\n#####\n", "riga 2"));     // S doppia
    CHECK(rejectsWith("#####\n#S.O#\n#...#\n#####\n", "arrivo"));     // G mancante
    CHECK(rejectsWith("#####\n#SGO#\n#..G#\n#####\n", "riga 3"));     // G doppia
    CHECK(rejectsWith("#####\n#S.x#\n#..G#\n#####\n", "riga 2"));     // carattere ignoto
    CHECK(rejectsWith("#####\n.S.O#\n#..G#\n#####\n", "riga 2"));     // bordo sinistro aperto
    CHECK(rejectsWith("#####\n#S.O#\n#..G#\n##.##\n", "riga 4"));     // bordo inferiore aperto
}

// Ricerca in ampiezza dalla partenza su celle adiacenti (4 direzioni), senza
// entrare in muri né buche: vero se l'arrivo si raggiunge. I corridoi sono
// larghi almeno una cella e la biglia ha raggio 0.3, quindi un percorso di
// celle libere è percorribile anche dalla biglia.
bool goalReachable(const game::Level& level)
{
    const int startC = static_cast<int>(level.start.x);
    const int startR = static_cast<int>(level.start.y);
    std::vector<bool> seen(level.cells.size(), false);
    std::queue<std::pair<int, int>> open;
    open.push({startC, startR});
    seen[startR * level.width + startC] = true;
    const int dc[] = {1, -1, 0, 0};
    const int dr[] = {0, 0, 1, -1};
    while (!open.empty()) {
        const auto [c, r] = open.front();
        open.pop();
        if (level.at(c, r) == Cell::Goal) {
            return true;
        }
        for (int i = 0; i < 4; ++i) {
            const int nc = c + dc[i];
            const int nr = r + dr[i];
            const Cell cell = level.at(nc, nr); // fuori griglia = Wall
            if (cell == Cell::Wall || cell == Cell::Hole || seen[nr * level.width + nc]) {
                continue;
            }
            seen[nr * level.width + nc] = true;
            open.push({nc, nr});
        }
    }
    return false;
}

void testGoalReachable()
{
    CHECK(goalReachable(parse(kValid)));
    // Arrivo chiuso da una fila di buche: non raggiungibile.
    CHECK(!goalReachable(parse("#####\n#S.O#\n#OOO#\n#..G#\n#####\n")));
}

// I livelli del gioco devono essere validi: un errore lì si vedrebbe solo all'avvio.
void testResourceLevels()
{
    const std::filesystem::path dir = LABIRINTO_RESOURCES_DIR "/levels";
    int count = 0;
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        try {
            const game::Level level = game::loadLevel(entry.path());
            CHECK(level.width > 0 && level.height > 0);
            if (!goalReachable(level)) {
                std::cerr << "  arrivo irraggiungibile: " << entry.path() << '\n';
                CHECK(false);
            }
            ++count;
        } catch (const std::exception& error) {
            std::cerr << "  " << error.what() << '\n';
            CHECK(false);
        }
    }
    // Il gioco carica level1..level3: un file in più o in meno va notato.
    CHECK(count == 3);
}

void testMissingFile()
{
    bool threw = false;
    try {
        game::loadLevel("non-esiste.txt");
    } catch (const std::runtime_error& error) {
        threw = std::string(error.what()).find("non-esiste.txt") != std::string::npos;
    }
    CHECK(threw);
}

} // namespace

int main()
{
    testValidLevel();
    testOutsideIsWall();
    testWindowsLineEndings();
    testMissingFinalNewline();
    testErrors();
    testGoalReachable();
    testResourceLevels();
    testMissingFile();
    return checkResult();
}
