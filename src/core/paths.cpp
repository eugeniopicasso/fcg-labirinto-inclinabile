#include "core/paths.hpp"

namespace core {

namespace {

// Radice impostata una volta da initResourceRoot; vuota finché non viene chiamata.
std::filesystem::path& resourceRoot()
{
    static std::filesystem::path root;
    return root;
}

} // namespace

std::filesystem::path resourceRootFor(const std::filesystem::path& executable,
                                      const std::filesystem::path& workingDir)
{
    // Un argv[0] relativo vale rispetto alla cartella del lancio; uno assoluto
    // la ignora (l'operatore / restituisce il secondo operando se è assoluto).
    const std::filesystem::path absolute = workingDir / executable;
    // lexically_normal toglie i "." e i ".." senza accedere al disco.
    return (absolute.parent_path() / "resources").lexically_normal();
}

void initResourceRoot(const char* argv0)
{
    // argv[0] può mancare (argc == 0): in quel caso si usa la cartella di lavoro.
    const std::filesystem::path executable = (argv0 != nullptr && *argv0 != '\0')
                                                 ? std::filesystem::path(argv0)
                                                 : std::filesystem::path("labirinto");
    resourceRoot() = resourceRootFor(executable, std::filesystem::current_path());
}

std::filesystem::path resourcePath(const std::filesystem::path& relative)
{
    return resourceRoot() / relative;
}

} // namespace core
