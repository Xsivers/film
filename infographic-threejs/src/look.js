// The look of every moment: exposure, strength of the sky, colour of the sun, haze. Linear between keys on a smooth curve
const ss = x => x * x * (3 - 2 * x);
export function key(f, ...k) { if (f <= k[0][0]) return k[0][1]; for (let i = 1; i < k.length; i++) if (f <= k[i][0]) { const a = k[i - 1], b = k[i], t = ss((f - a[0]) / (b[0] - a[0])); return Array.isArray(a[1]) ? a[1].map((x, j) => x + (b[1][j] - x) * t) : a[1] + (b[1] - a[1]) * t; } return k.at(-1)[1]; }
export function look(f) {
  return {
    exp: key(f, [0, 1.0], [262, 1.0], [272, 1.22], [284, 1.25], [292, 1.2]),
    sunK: 2.2, sunP: key(f, [0, .78], [100, .82], [150, .90], [262, .90], [276, .80]), sunR: key(f, [0, .024], [56, .022], [110, .0085]),     // the sun: strength, how much of its reddening is kept, softness of the shadows
    envK: key(f, [0, 2.2], [100, 2.1], [150, 1.85], [262, 1.85], [290, 2.0]), airK: key(f, [0, 1.75], [150, 1.55], [260, 1.55], [272, 1.05], [284, 1.15], [292, 1.7]), dust: key(f, [0, .7e-5], [262, .7e-5], [274, .45e-5]),
    cloud: key(f, [0, 1], [262, .9], [282, .75], [292, .45], [300, 0]), low: key(f, [0, 1], [262, .9], [272, .8]), cover: key(f, [0, 0], [140, 0], [255, .12], [272, .165]), front: key(f, [0, .085], [262, .085], [276, .05], [292, .03]), land: key(f, [0, 1], [254, 1], [264, 1.76], [273, 2.42], [286, 2.4], [294, 1.4]), veil: key(f, [240, 0], [266, .085], [276, .11], [284, .02], [288, 0]), sand: key(f, [258, 1], [272, .74], [279, .74], [285, 1]), moon: key(f, [0, .11], [290, .11], [297, .40], [304, .74], [314, .74], [330, .50], [350, .26], [366, .185]), stars: key(f, [0, 0], [296, .08], [318, .22], [338, .55]),
    sat: 1.10, bloom: key(f, [0, .055], [130, .045], [262, .05], [300, .07]), wb: [1.0, 1.0, 1.0],
  };
}
