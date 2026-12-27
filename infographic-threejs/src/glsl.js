// Tiny GLSL loader: "#include name" pulls shaders/name.glsl once
const cache = {};
async function raw(n) { if (!(n in cache)) { const r = await fetch('/shaders/' + n + '.glsl'); if (!r.ok) throw new Error('no shader ' + n); cache[n] = await r.text(); } return cache[n]; }
export async function glsl(name, defines = {}) {
  const seen = new Set();
  async function go(n) {
    if (seen.has(n)) return ''; seen.add(n);
    const out = []; for (const l of (await raw(n)).split('\n')) { const m = l.match(/^\s*#include\s+(\w+)/); out.push(m ? await go(m[1]) : l); } return out.join('\n');
  }
  const body = await go(name);
  return Object.entries(defines).map(([k, v]) => `#define ${k} ${v}`).join('\n') + '\n' + body;
}
