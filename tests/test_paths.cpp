#include <filesystem>

#include "check.hpp"
#include "core/paths.hpp"

int main()
{
    namespace fs = std::filesystem;
    using core::resourceRootFor;

    // Base assoluta su ogni sistema (su Windows "/progetto" non lo è: manca l'unità).
    const fs::path base = fs::current_path() / "progetto";

    // Percorso assoluto dell'eseguibile: la cartella di lavoro non conta.
    CHECK(resourceRootFor(base / "build" / "labirinto", base / "altrove") ==
          base / "build" / "resources");

    // Percorso relativo (lancio da terminale come build/labirinto): si
    // risolve rispetto alla cartella di lavoro del momento del lancio.
    CHECK(resourceRootFor(fs::path("build") / "labirinto", base) == base / "build" / "resources");
    CHECK(resourceRootFor(fs::path(".") / "labirinto", base / "build") ==
          base / "build" / "resources");

    // Le risorse stanno accanto all'eseguibile, quindi la radice è assoluta.
    CHECK(resourceRootFor(fs::path("labirinto"), base).is_absolute());

    // resourcePath compone la radice impostata con il percorso relativo.
    core::initResourceRoot((base / "build" / "labirinto").string().c_str());
    CHECK(core::resourcePath(fs::path("shaders") / "a.vert") ==
          base / "build" / "resources" / "shaders" / "a.vert");

    return checkResult();
}
