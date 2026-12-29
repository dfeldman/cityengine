// Babylon with every mesh's material swapped for one plain lit StandardMaterial (no textures), the counterpart of the
// Godot spike's stand-in materials: how much of Babylon's GPU time is its shaders?
export const phases = [
  { name: 'real materials', on: '', off: '' },
  { name: 'plain materials', on: `
    W.__orig = new Map()
    const proto = s.meshes.find((m) => m.material && m.material.getClassName() === 'StandardMaterial')?.material
    const plain = proto ? proto.clone('plain') : null
    if (plain) { plain.diffuseTexture = null; plain.emissiveTexture = null; plain.bumpTexture = null; plain.specularTexture = null; plain.opacityTexture = null; plain.useVertexColors = true }
    for (const m of s.meshes) if (m.material && plain && !m.material.needAlphaBlending?.()) { W.__orig.set(m, m.material); m.material = plain }
  `, off: `for (const [m, mat] of W.__orig ?? []) m.material = mat; W.__orig = new Map()` },
]
