// Genera resources/meshes/sphere.off: icosfera di raggio 1 centrata
// nell'origine. Si parte dall'icosaedro regolare e si divide ogni triangolo
// in quattro, portando i nuovi vertici (punti medi) sulla sfera.
// Uso: make_icosphere [suddivisioni] > resources/meshes/sphere.off

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <map>
#include <utility>
#include <vector>

#include <glm/ext/vector_uint3.hpp>
#include <glm/geometric.hpp>
#include <glm/vec3.hpp>

namespace {

struct Sphere {
    std::vector<glm::vec3> vertices;
    std::vector<glm::uvec3> triangles;
};

Sphere icosahedron()
{
    // Vertici sui tre rettangoli aurei ortogonali (t = sezione aurea).
    const float t = (1.0F + std::sqrt(5.0F)) / 2.0F;
    Sphere s;
    s.vertices = {{-1, t, 0}, {1, t, 0},  {-1, -t, 0}, {1, -t, 0}, {0, -1, t},  {0, 1, t},
                  {0, -1, -t}, {0, 1, -t}, {t, 0, -1},  {t, 0, 1},  {-t, 0, -1}, {-t, 0, 1}};
    for (glm::vec3& v : s.vertices) {
        v = glm::normalize(v);
    }
    // Ordine antiorario visto dall'esterno.
    s.triangles = {{0, 11, 5}, {0, 5, 1},  {0, 1, 7},   {0, 7, 10}, {0, 10, 11},
                   {1, 5, 9},  {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
                   {3, 9, 4},  {3, 4, 2},  {3, 2, 6},   {3, 6, 8},  {3, 8, 9},
                   {4, 9, 5},  {2, 4, 11}, {6, 2, 10},  {8, 6, 7},  {9, 8, 1}};
    return s;
}

// Ogni triangolo diventa quattro. Il punto medio di uno spigolo è condiviso
// dai due triangoli adiacenti: la mappa evita di crearlo due volte.
Sphere subdivide(const Sphere& in)
{
    Sphere out;
    out.vertices = in.vertices;
    std::map<std::pair<unsigned, unsigned>, unsigned> midpoints;

    auto midpoint = [&](unsigned a, unsigned b) {
        const std::pair<unsigned, unsigned> key = a < b ? std::pair{a, b} : std::pair{b, a};
        const auto found = midpoints.find(key);
        if (found != midpoints.end()) {
            return found->second;
        }
        out.vertices.push_back(glm::normalize(out.vertices[a] + out.vertices[b]));
        const auto index = static_cast<unsigned>(out.vertices.size() - 1);
        midpoints.emplace(key, index);
        return index;
    };

    for (const glm::uvec3& t : in.triangles) {
        const unsigned ab = midpoint(t[0], t[1]);
        const unsigned bc = midpoint(t[1], t[2]);
        const unsigned ca = midpoint(t[2], t[0]);
        out.triangles.push_back({t[0], ab, ca});
        out.triangles.push_back({t[1], bc, ab});
        out.triangles.push_back({t[2], ca, bc});
        out.triangles.push_back({ab, bc, ca});
    }
    return out;
}

} // namespace

int main(int argc, char* argv[])
{
    const int levels = argc > 1 ? std::atoi(argv[1]) : 2;

    Sphere sphere = icosahedron();
    for (int i = 0; i < levels; ++i) {
        sphere = subdivide(sphere);
    }

    std::cout << "OFF\n";
    std::cout << "# Icosfera di raggio 1, " << levels
              << " suddivisioni, generata da tools/make_icosphere.cpp\n";
    std::cout << sphere.vertices.size() << ' ' << sphere.triangles.size() << " 0\n";
    for (const glm::vec3& v : sphere.vertices) {
        std::cout << v.x << ' ' << v.y << ' ' << v.z << '\n';
    }
    for (const glm::uvec3& t : sphere.triangles) {
        std::cout << "3 " << t[0] << ' ' << t[1] << ' ' << t[2] << '\n';
    }
    return 0;
}
