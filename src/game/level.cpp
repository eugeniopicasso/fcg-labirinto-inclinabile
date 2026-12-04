#include "game/level.hpp"

#include <cstddef>
#include <fstream>
#include <stdexcept>
#include <string>

namespace game {

namespace {

// Errore legato a una riga del file (numerata da 1, come in un editor).
[[noreturn]] void failAt(std::size_t line, const std::string& what)
{
    throw std::runtime_error("riga " + std::to_string(line) + ": " + what);
}

// Errore legato a una cella: riga e colonna numerate da 1.
[[noreturn]] void failAt(std::size_t line, std::size_t column, const std::string& what)
{
    throw std::runtime_error("riga " + std::to_string(line) + ", colonna " +
                             std::to_string(column) + ": " + what);
}

Cell toCell(char symbol, std::size_t line, std::size_t column)
{
    switch (symbol) {
    case '#': return Cell::Wall;
    case '.': return Cell::Floor;
    case 'O': return Cell::Hole;
    case 'S': return Cell::Start;
    case 'G': return Cell::Goal;
    default: failAt(line, column, std::string("carattere '") + symbol + "' non valido");
    }
}

} // namespace

Cell Level::at(int c, int r) const
{
    if (c < 0 || r < 0 || c >= width || r >= height) {
        return Cell::Wall;
    }
    return cells[static_cast<std::size_t>(r * width + c)];
}

Level parseLevel(std::istream& in)
{
    // Prima si leggono tutte le righe: serve sapere quale è l'ultima per
    // controllare il bordo inferiore.
    std::vector<std::string> lines;
    for (std::string line; std::getline(in, line);) {
        // Un file salvato su Windows termina le righe con "\r\n".
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
    }
    // Le righe vuote in fondo (un a capo di troppo) non fanno parte della griglia.
    while (!lines.empty() && lines.back().empty()) {
        lines.pop_back();
    }
    if (lines.empty()) {
        throw std::runtime_error("file di livello vuoto");
    }

    Level level;
    level.width = static_cast<int>(lines.front().size());
    level.height = static_cast<int>(lines.size());
    level.cells.reserve(lines.size() * lines.front().size());

    bool hasStart = false;
    bool hasGoal = false;
    for (std::size_t r = 0; r < lines.size(); ++r) {
        const std::string& line = lines[r];
        const std::size_t lineNumber = r + 1;
        if (line.size() != lines.front().size()) {
            failAt(lineNumber, "lunga " + std::to_string(line.size()) + " caratteri, attesi " +
                                   std::to_string(lines.front().size()) + " come la prima");
        }
        for (std::size_t c = 0; c < line.size(); ++c) {
            const Cell cell = toCell(line[c], lineNumber, c + 1);
            // Il bordo deve essere tutto muro: la biglia non può uscire dalla tavola.
            const bool onBorder = r == 0 || r + 1 == lines.size() || c == 0 || c + 1 == line.size();
            if (onBorder && cell != Cell::Wall) {
                failAt(lineNumber, c + 1, "il bordo deve essere chiuso da muri '#'");
            }
            if (cell == Cell::Start) {
                if (hasStart) {
                    failAt(lineNumber, c + 1, "seconda partenza 'S'");
                }
                hasStart = true;
                level.start = glm::vec2(static_cast<float>(c) + 0.5F, static_cast<float>(r) + 0.5F);
            } else if (cell == Cell::Goal) {
                if (hasGoal) {
                    failAt(lineNumber, c + 1, "secondo arrivo 'G'");
                }
                hasGoal = true;
            }
            level.cells.push_back(cell);
        }
    }
    if (!hasStart) {
        throw std::runtime_error("manca la partenza 'S'");
    }
    if (!hasGoal) {
        throw std::runtime_error("manca l'arrivo 'G'");
    }
    return level;
}

Level loadLevel(const std::filesystem::path& file)
{
    std::ifstream in(file);
    if (!in) {
        throw std::runtime_error("impossibile aprire il livello " + file.string());
    }
    try {
        return parseLevel(in);
    } catch (const std::runtime_error& error) {
        // Con più livelli il messaggio deve dire quale file è errato.
        throw std::runtime_error(file.string() + ", " + error.what());
    }
}

} // namespace game
