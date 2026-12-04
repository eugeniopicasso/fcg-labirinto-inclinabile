#pragma once

#include <filesystem>
#include <istream>
#include <vector>

#include <glm/vec2.hpp>

namespace game {

// Contenuto di una cella del labirinto, come nei file di livello:
// '#' muro, '.' pavimento, 'O' buca, 'S' partenza, 'G' arrivo.
enum class Cell { Wall, Floor, Hole, Start, Goal };

// Griglia del livello in coordinate della tavola: x = colonna, y = riga,
// celle di lato 1. Nessuna dipendenza grafica, quindi testabile da sola.
struct Level {
    int width = 0;
    int height = 0;
    std::vector<Cell> cells; // per righe: la cella (c, r) è cells[r * width + c]
    glm::vec2 start{0.0F};   // centro della cella di partenza

    // Fuori dalla griglia restituisce Wall: chi chiede una cella vicina al
    // bordo (le collisioni della tappa 08) non deve controllare i limiti.
    Cell at(int c, int r) const;
};

// Legge un livello da testo. Un file errato (righe di lunghezza diversa,
// partenza o arrivo mancanti o doppi, carattere sconosciuto, bordo non chiuso
// da muri) produce std::runtime_error con il numero di riga, mai un crash.
Level parseLevel(std::istream& in);

// Apre il file e lo legge con parseLevel; il messaggio d'errore indica il file.
Level loadLevel(const std::filesystem::path& file);

} // namespace game
