// Сам фильм. Здесь серые кубики: время и композиция. Камера лежит отдельно, в camera.csv. Когда она понравилась, вместо кубиков ставим настоящие предметы и свет.
import * as THREE from 'three';
const FPS = 30;
let ren, scene, cam, hero, path;                                        // path: строки camera.csv, их делает camera.mjs
async function init({ width, height }) {
  const r = await fetch('/camera.csv'); if (!r.ok) throw new Error('нет файла camera.csv: сначала выполни node camera.mjs');
  path = (await r.text()).trim().split('\n').slice(1).map(l => l.split(',').map(Number));
  ren = new THREE.WebGLRenderer({ antialias: true, powerPreference: 'high-performance', preserveDrawingBuffer: true });
  ren.setPixelRatio(1); ren.setSize(width, height); ren.shadowMap.enabled = true; ren.toneMapping = THREE.ACESFilmicToneMapping; document.body.append(ren.domElement);
  ren.domElement.addEventListener('webglcontextlost', () => console.log('error: видеокарта сбросила страницу'));
  scene = new THREE.Scene(); scene.background = new THREE.Color('#c9d2da'); scene.fog = new THREE.Fog('#c9d2da', 40, 120); cam = new THREE.PerspectiveCamera(36, width / height, 0.05, 400);
  const sun = new THREE.DirectionalLight('#fff1dc', 3.2); sun.position.set(14, 22, 10); sun.castShadow = true; sun.shadow.mapSize.set(2048, 2048);
  Object.assign(sun.shadow.camera, { left: -34, right: 34, top: 34, bottom: -34, near: 1, far: 90 }); scene.add(sun, new THREE.HemisphereLight('#dfe9f5', '#8d8478', 1.1));
  const grey = c => new THREE.MeshStandardMaterial({ color: c, roughness: 0.9 });
  const floor = new THREE.Mesh(new THREE.PlaneGeometry(400, 400), grey('#b9bcc0')); floor.rotation.x = -Math.PI / 2; floor.receiveShadow = true; scene.add(floor);
  hero = new THREE.Mesh(new THREE.BoxGeometry(0.5, 1.7, 0.35), grey('#f2b530')); hero.castShadow = true; scene.add(hero);
  const N = 900, crowd = new THREE.InstancedMesh(new THREE.BoxGeometry(0.5, 1, 0.35), grey('#8c939c'), N), m = new THREE.Matrix4();   // толпа: одна форма, 900 копий за один вызов
  for (let i = 0; i < N; i++) { const x = (i % 30 - 14.5) * 0.9, z = -1.4 - Math.floor(i / 30) * 0.9, h = 1.5 + 0.35 * noise(i); m.makeScale(1, h, 1).setPosition(x + 0.2 * noise(i + 7), h / 2, z); crowd.setMatrixAt(i, m); }
  crowd.castShadow = crowd.receiveShadow = true; scene.add(crowd);
  const gl = ren.getContext(), e = gl.getExtension('WEBGL_debug_renderer_info'); return e ? gl.getParameter(e.UNMASKED_RENDERER_WEBGL) : gl.getParameter(gl.RENDERER);
}
const noise = i => { const s = Math.sin(i * 127.1 + 311.7) * 43758.5453; return s - Math.floor(s); };       // случайность только от номера предмета
async function render(f) {                                             // всё зависит только от номера кадра: ни часов, ни прошлого кадра
  const t = f / FPS; if (!path[f]) throw new Error('в camera.csv нет кадра ' + f);
  const [, x, y, z, ax, ay, az, fov] = path[f]; cam.position.set(x, y, z); cam.fov = fov; cam.updateProjectionMatrix(); cam.lookAt(ax, ay, az);
  hero.position.y = 0.85 + Math.max(0, Math.sin(t * Math.PI * 2)) * 0.12; ren.render(scene, cam);
  return new Promise(ok => ren.domElement.toBlob(ok, 'image/png'));
}
window.api = { init, render };
