// Genere des grésillements radio (parasites de brouillage) en WAV 16 bits mono 44,1 kHz.
// Usage : node genstatic.js <dossier de sortie>
// Bruit blanc filtre en bande radio (400 - 3200 Hz), hache par un "flutter" aleatoire,
// avec des craquements (impulsions breves) ; fondu d'entree / sortie.
const fs = require('fs'), path = require('path');
const out = process.argv[2] || '.';
const RATE = 44100;

// Generateur aleatoire reproductible (memes fichiers a chaque execution)
let seed = 12345;
const rnd = () => { seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 4294967296; };

// Filtre biquad (RBJ)
function biquad(type, f0, q) {
  const w = 2 * Math.PI * f0 / RATE, c = Math.cos(w), a = Math.sin(w) / (2 * q);
  let b0, b1, b2;
  if (type === 'lp') { b0 = (1 - c) / 2; b1 = 1 - c; b2 = (1 - c) / 2; }
  else { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = (1 + c) / 2; }
  const a0 = 1 + a, a1 = -2 * c, a2 = 1 - a;
  let x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  return x => { const y = (b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2) / a0; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; };
}

function generate(seconds, crackleRate, flutterHz) {
  const n = Math.round(seconds * RATE), s = new Float32Array(n);
  const hp1 = biquad('hp', 400, 0.7), hp2 = biquad('hp', 400, 0.7);
  const lp1 = biquad('lp', 3200, 0.7), lp2 = biquad('lp', 3200, 0.7);
  let gate = 1, gateTarget = 1, crack = 0;
  for (let i = 0; i < n; i++) {
    // flutter : le niveau saute aleatoirement (signal qui "accroche" puis decroche)
    if (rnd() < flutterHz / RATE) gateTarget = 0.25 + rnd() * 0.75;
    gate += (gateTarget - gate) * 0.004;
    // craquements : impulsion qui decroit vite
    if (rnd() < crackleRate / RATE) crack = (rnd() < 0.5 ? -1 : 1) * (0.6 + rnd() * 0.4);
    crack *= 0.985;
    const noise = rnd() * 2 - 1;
    s[i] = lp2(lp1(hp2(hp1(noise * gate + crack * 2.5))));
  }
  // fondus
  const fin = Math.round(0.015 * RATE), fout = Math.round(0.08 * RATE);
  for (let i = 0; i < fin; i++) s[i] *= i / fin;
  for (let i = 0; i < fout; i++) s[n - 1 - i] *= i / fout;
  // normalisation a -3 dBFS crete
  let peak = 0; for (const v of s) peak = Math.max(peak, Math.abs(v));
  const g = 0.707 / peak;
  const buf = Buffer.alloc(44 + n * 2);
  buf.write('RIFF', 0); buf.writeUInt32LE(36 + n * 2, 4); buf.write('WAVE', 8);
  buf.write('fmt ', 12); buf.writeUInt32LE(16, 16); buf.writeUInt16LE(1, 20); buf.writeUInt16LE(1, 22);
  buf.writeUInt32LE(RATE, 24); buf.writeUInt32LE(RATE * 2, 28); buf.writeUInt16LE(2, 32); buf.writeUInt16LE(16, 34);
  buf.write('data', 36); buf.writeUInt32LE(n * 2, 40);
  for (let i = 0; i < n; i++) buf.writeInt16LE(Math.round(Math.max(-1, Math.min(1, s[i] * g)) * 32767), 44 + i * 2);
  return buf;
}

fs.mkdirSync(out, { recursive: true });
const variants = [[0.45, 25, 18], [0.7, 15, 12], [1.0, 35, 25]];
variants.forEach(([sec, crackle, flutter], i) => {
  const file = path.join(out, `JAM_Static_0${i + 1}.wav`);
  fs.writeFileSync(file, generate(sec, crackle, flutter));
  console.log(file);
});
