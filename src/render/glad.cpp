// Il loader glad è header-only: l'implementazione va generata in una sola
// unità di traduzione, questa. Opzioni: gl:core=4.1 (vedi external/glad/gl.h).
// Sta in un file a parte perché la sezione di implementazione di gl.h non è
// protetta da una doppia inclusione: main.cpp include anche shader.hpp e
// mesh.hpp, che a loro volta includono gl.h.
#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>
