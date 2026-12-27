// node camera.mjs     Путь камеры: из ключей делает camera.csv, одна строка на кадр. Фильм читает только camera.csv.
// Камера ошиблась: поправь ключ здесь и запусти снова, сцену трогать не надо.
import fs from 'node:fs';
const LAST = 449;                                                       // последний кадр: 15 секунд по 30 кадров
// кадр | где стоит: x, y вверх, z | куда смотрит: x, y, z | угол объектива
const KEYS = [
  [0, 0.6, 1.5, 3.2, 0, 1.0, 0, 36],
  [120, 3.5, 2.2, 6.5, 0, 1.0, 0, 36],
  [290, 14, 9, 20, 0, 2, -6, 36],
  [449, 30, 34, 44, 0, 0, -12, 36],
];
// Кривая через все ключи без перелёта. Скорость в ключе общая для соседних отрезков, поэтому на стыке нет рывка. В начале и в конце камера трогается и встаёт мягко.
function curve(c) {
  const X = KEYS.map(k => k[0]), Y = KEYS.map(k => k[c]), n = X.length, D = X.slice(1).map((x, i) => (Y[i + 1] - Y[i]) / (x - X[i])), M = Array(n).fill(0);
  for (let i = 1; i < n - 1; i++) if (D[i - 1] * D[i] > 0) { const a = X[i] - X[i - 1], b = X[i + 1] - X[i]; M[i] = 3 * (a + b) / ((2 * b + a) / D[i - 1] + (b + 2 * a) / D[i]); }
  return f => {
    if (f <= X[0]) return Y[0]; if (f >= X[n - 1]) return Y[n - 1];
    let i = 0; while (f > X[i + 1]) i++; const L = X[i + 1] - X[i], t = (f - X[i]) / L, u = t * t, v = u * t;
    return (2 * v - 3 * u + 1) * Y[i] + (v - 2 * u + t) * L * M[i] + (3 * u - 2 * v) * Y[i + 1] + (v - u) * L * M[i + 1];
  };
}
// и лёгкое сглаживание поверх: смягчает переломы, первый и последний кадр остаются на месте
const SOFT = 5, W = Array.from({ length: 6 * SOFT + 1 }, (_, i) => Math.exp(-(((i - 3 * SOFT) / SOFT) ** 2) / 2)), SUM = W.reduce((a, b) => a + b);
const columns = [1, 2, 3, 4, 5, 6, 7].map(c => { const y = curve(c); return f => W.reduce((s, w, i) => s + w * y(f + i - 3 * SOFT), 0) / SUM; });
const rows = Array.from({ length: LAST + 1 }, (_, f) => columns.map(y => y(f)));
fs.writeFileSync(new URL('camera.csv', import.meta.url), 'frame,x,y,z,aim_x,aim_y,aim_z,fov\n' + rows.map((r, f) => [f, ...r.map(v => v.toFixed(5))].join(',')).join('\n') + '\n');
// проверка: где скорость меняется резче всего
const V = rows.slice(1).map((r, f) => Math.hypot(...[0, 1, 2].map(k => r[k] - rows[f][k])));
const jump = V.slice(1).map((v, f) => { const near = V.slice(Math.max(0, f - 15), f + 17), mean = near.reduce((a, b) => a + b) / near.length; return [f + 1, mean > 1e-9 ? 100 * Math.abs(v - V[f]) / mean : 0]; }).sort((a, b) => b[1] - a[1]);
console.log(`camera.csv готов, строк ${rows.length}. Самый резкий перелом скорости: кадр ${jump[0][0]}, ${jump[0][1].toFixed(0)} % за кадр.${jump[0][1] > 20 ? ' Это рывок: раздвинь ключи рядом или добавь ещё один.' : ' Рывков нет.'}`);
