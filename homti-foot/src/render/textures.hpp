// Homti Engine — procedural surface textures.
//
// Every texture here is generated at boot from a fixed seed: no image files
// to ship, no licence to track (they are ours — see docs/ASSETS.md), and the
// bytes are identical on every platform, which keeps screenshots comparable.
// Colours are authored in the same linear space as Material::albedo.
#pragma once

#include "render/mesh.hpp"

namespace homti::render {

/// Paved street: aggregate speckle, blotches, hairline cracks and one
/// repair seam so a long road does not read as flat grey.
Texture makeAsphaltTexture(int size = 256);

/// One residential window bay (wall, frame, glass, sill, floor bands).
/// Tile it ~18x across a 44 m block and ~3x up its 8 m height.
/// `lit` swaps the dusk-blue glass for a warm interior (curtains + TV).
Texture makeFacadeTexture(int size = 256, bool lit = false);

/// Kerbs and plain concrete: mottled render with stains and pits.
Texture makeConcreteTexture(int size = 256);

/// Dry dirt / dust at the street edges: brown noise with small stones.
Texture makeDirtTexture(int size = 256);

/// Append the box-filtered mip chain used for minification. Every generator
/// calls this before returning; power-of-two square sizes only.
void buildMips(Texture& tex);

} // namespace homti::render
