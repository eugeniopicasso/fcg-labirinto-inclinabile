#pragma once

#include <filesystem>

namespace core {

// Cartella delle risorse per un eseguibile lanciato come `executable` dalla
// cartella di lavoro `workingDir`: <cartella dell'eseguibile>/resources.
// Funzione pura, separata da initResourceRoot per poterla testare.
std::filesystem::path resourceRootFor(const std::filesystem::path& executable,
                                      const std::filesystem::path& workingDir);

// Da chiamare all'inizio di main con argv[0], prima di cambiare cartella di
// lavoro: argv[0] può essere relativo alla cartella del lancio.
void initResourceRoot(const char* argv0);

// Percorso assoluto di una risorsa, es. resourcePath("shaders/basic.vert").
std::filesystem::path resourcePath(const std::filesystem::path& relative);

} // namespace core
