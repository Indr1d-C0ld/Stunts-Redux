// Scan conversion of DOS polygons into a private indexed framebuffer.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
using namespace std;
struct P {
  float x, y, z;
  P operator+(P b) const { return {x + b.x, y + b.y, z + b.z}; }
  P operator-(P b) const { return {x - b.x, y - b.y, z - b.z}; }
  P operator*(float t) const { return {x * t, y * t, z * t}; }
  float len() const { return sqrtf(x * x + y * y + z * z); }
  P unit() const { return *this * (1.f / max(.000001f, len())); }
  P cross(P b) const {
    return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x};
  }
};
struct V {
  P s, w;
  float damage = 0;
  V at(V b, float t) const {
    return {s + (b.s - s) * t, w + (b.w - w) * t,
            damage + (b.damage - damage) * t};
  }
};
struct Canvas {
  int W, H;
  uint8_t *img;
  vector<float> z;
  float sn, cs, sp, cp, scale, cx, cy, phase;
  // Optional perspective camera. Coordinates sent to project() are world units.
  uint8_t *coverage = nullptr;
  P *cam = nullptr;
  P *obj = nullptr;
  float zoom = 1;
  float dot(P a, P b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
  float depth(P p) { return dot(p - cam[0], cam[3]); }
  V project(P a) {
    if (cam) {
      P d = a - cam[0];
      float q = 1.f / max(12.f, dot(d, cam[3]));
      P w = a - obj[0];
      float r = 65536.f * q;
      return {
          {cx + zoom * q * dot(d, cam[1]), cy - zoom * q * dot(d, cam[2]), r},
          P{dot(w, obj[1]), dot(w, obj[2]), dot(w, obj[3])} * (r / obj[4].x)};
    }
    float d = a.z * cs - a.x * sn;
    return {{cx + scale * (a.x * cs + a.z * sn),
             cy + scale * (d * sp - a.y * cp), scale * (d * cp + a.y * sp)},
            a};
  }
  void pixel(int x, int y, float d, int col) {
    if (x < 0 || x >= W || y < 0 || y >= H)
      return;
    // Fantasma di coppa: retino VGA anche su cerchi e sospensioni.
    if (cam && obj && obj[4].z == -3) {
      if ((x + y) & 1)
        return;
      col = 19 * 8 + (col & 7);
    }
    int i = y * W + x;
    if (d + .001f >= z[i]) {
      if (coverage)
        coverage[i] = 1;
      z[i] = d;
      img[i] = max(1, col);
    }
  }
  void line(V a, V b, int color, bool onda = false) {
    int steps = 1 + (int)max(abs(a.s.x - b.s.x), abs(a.s.y - b.s.y));
    for (int j = 0; j <= steps; j++) {
      P p = a.at(b, float(j) / steps).s;
      int x = roundf(p.x), y = roundf(p.y);
      // Le creste restano sul blu dell'acqua, senza attraversare la riva.
      if (onda &&
          (x < 0 || y < 0 || x >= W || y >= H || img[y * W + x] / 8 != 17))
        continue;
      pixel(x, y, p.z + .22f, color);
    }
  }
  void face(P *p, int n, int ramp, int kind, int tone = 0,
            const float *wear = nullptr) {
    int sporco = (kind >> 12) & 15;
    int motivo = (kind >> 8) & 15;
    kind &= 255;
    // Fanali sovrapposti a pannelli complanari nelle scocche originali.
    if (kind == 31) {
      P offset = cam ? obj[3] * 1.3f : P{0, 0, .026f};
      for (int j = 0; j < n; j++)
        p[j] = p[j] - offset;
    }
    P centroOlio{};
    float raggioOlio = 0;
    if (kind == 35 && n == 4) {
      centroOlio = (p[0] + p[2]) * .5f;
      raggioOlio = (p[1] - p[0]).len() * .5f;
    }
    float values[24] = {}, next[24];
    if (wear)
      copy_n(wear, n, values);
    P clipped[24];
    if (cam) {
      int m = 0;
      for (int j = 0; j < n; j++) {
        P a = p[j], b = p[(j + 1) % n];
        // Keep the banner and central corkscrew divider out of the camera boom.
        float nearClip = (kind == 18 || kind == 20) ? 176.f : 12.f;
        float az = depth(a) - nearClip, bz = depth(b) - nearClip;
        if (az >= 0) {
          next[m] = values[j];
          clipped[m++] = a;
        }
        if ((az >= 0) != (bz >= 0) && (n > 2 || j == 0)) {
          float t = az / (az - bz);
          next[m] = values[j] + t * (values[(j + 1) % n] - values[j]);
          clipped[m++] = a + (b - a) * t;
        }
      }
      if (m < min(3, n))
        return;
      copy_n(next, m, values);
      p = clipped;
      n = m;
    }
    V f[24];
    float lo = H, hi = 0;
    for (int j = 0; j < n; j++) {
      f[j] = project(p[j]);
      f[j].damage = values[j] * (cam ? f[j].s.z : 1.f);
      lo = min(lo, f[j].s.y);
      hi = max(hi, f[j].s.y);
    }
    if (cam) {
      bool left = true, right = true;
      for (int j = 0; j < n; j++) {
        left &= f[j].s.x < 0;
        right &= f[j].s.x >= W;
      }
      if (left || right || hi < 0 || lo >= H)
        return;
    }
    if (n <= 2) {
      line(f[0], f[n - 1], ramp * 8 + 5);
      return;
    }
    P N = (f[1].s - f[0].s).cross(f[2].s - f[0].s).unit();
    if (cam) {
      P normal = (p[1] - p[0]).cross(p[2] - p[0]).unit();
      if (dot(normal, cam[0] - p[0]) < 0)
        normal = normal * (-1);
      N = {normal.x, -normal.y, normal.z};
    }
    if (N.z < 0 && !cam)
      N = N * (-1);
    float l = 3.0f + tone - 1.6f * N.x - 2.6f * N.y + N.z * .5f;
    for (int y = max(0, (int)ceilf(lo)); y <= min(H - 1, (int)floorf(hi));
         y++) {
      V cut[24];
      int count = 0;
      for (int j = 0; j < n; j++) {
        V a = f[j], b = f[(j + 1) % n];
        if ((a.s.y > y) != (b.s.y > y))
          cut[count++] = a.at(b, (y - a.s.y) / (b.s.y - a.s.y));
      }
      sort(cut, cut + count, [](V a, V b) { return a.s.x < b.s.x; });
      for (int j = 1; j < count; j += 2) {
        V a = cut[j - 1], b = cut[j];
        float inv = 1.f / max(.00001f, b.s.x - a.s.x);
        for (int x = max(0, (int)ceilf(a.s.x));
             x <= min(W - 1, (int)floorf(b.s.x)); x++) {
          V v = a.at(b, (x - a.s.x) * inv);
          if (cam && (kind == 29 || kind == 30 || kind == 35)) {
            // Impronte sulla superficie visibile. Non modificare la profondità
            // usata da ombre, veicoli e particelle nelle passate successive.
            int idx = y * W + x;
            if (z[idx] <= 0 || abs(65536.f / z[idx] - 65536.f / v.s.z) > 13.f)
              continue;
            P local = v.w * (obj[4].x / v.s.z) + obj[0];
            unsigned grain = (unsigned(int(floorf(local.x))) * 73856093u ^
                              unsigned(int(floorf(local.z))) * 19349663u);
            if (int((grain >> 6) & 15) >= ramp)
              continue;
            int base = img[idx] / 8, lvl = img[idx] & 7;
            if (kind == 35) {
              float dist = (local - centroOlio).len();
              if (dist < raggioOlio * (.86f + .012f * (grain % 19))) {
                img[idx] = (grain % 11 == 0)
                               ? 25 + (grain % 3)
                               : (grain % 5 == 1 ? 9 : 1 + grain % 3);
              }
            } else if (kind == 30) {
              if (base == 20 || base == 16)
                img[idx] = base * 8 + max(0, lvl - 2 - int(grain & 1));
            } else if (base == 16 || base == 13 || base == 1 || base == 14) {
              img[idx] = 1 + min(4, lvl / 2 + int(grain & 1));
            }
            continue;
          }
          if (v.s.z + .001f < z[y * W + x])
            continue;
          if (cam)
            v.w = v.w * (1.f / v.s.z);
          int u = floorf((v.w.x + .37f * v.w.z) * 120),
              w = floorf((v.w.y + .23f * v.w.z) * 120);
          int hash =
              ((uint32_t(u) * 73856093u) ^ (uint32_t(w) * 19349663u)) % 31;
          float light = l;
          int r = ramp;
          switch (kind) {
          case 36:
            light = 7;
            break;
          case 33:   // lente incrinata
          case 34: { // corpo ottico scoperto
            bool rotto = kind == 34;
            if (rotto) {
              r = hash < 4 ? 1 : 0;
              light = hash < 4 ? 4 : hash % 3;
            } else if (abs(remainderf(u + 1.7f * w, 7.f)) < .8f) {
              r = 1;
              light = 6;
            } else {
              light -= 1.5f;
            }
            break;
          }
          case 32: // luce centrale aggiunta alla monoposto sotto l'ala
            if (abs(v.w.x) > .075f ||
                abs(v.w.y - (cam ? .064f : -.106f)) > .047f) {
              r = 6;
              light = 2;
              break;
            }
            [[fallthrough]];
          case 31: {
            float danno = v.damage / (cam ? v.s.z : 1.f);
            bool acceso = ramp && danno < .78f;
            r = 14;
            light = acceso ? (ramp == 2 ? 5.f : 6.8f) : 2.f;
            if (acceso && ramp == 1 && (w & 3) == 0) {
              r = 5;
              light = 6;
            }
            if (danno > .42f && hash < danno * 19) {
              r = 0;
              light = 2;
            }
            break;
          }
          case 24: { // catarifrangenti e piedini della barriera
            float h = v.w.y * obj[4].x, a = abs(v.w.x) * obj[4].x;
            r = (int((a + h * .72f) / 9) & 1) ? 14 : 1;
            light = 5 + (hash < 4 ? .45f : 0);
            if (h < 4 || h > 22) {
              r = 0;
              light = 3;
            }
            if (abs(h - 18) < 2 && (abs(a - 30) < 3 || abs(a - 90) < 3)) {
              r = 5;
              light = 7;
            }
            break;
          }
          case 25: { // tavole, cardini e doppio portone
            float h = v.w.y * obj[4].x, a = v.w.x * obj[4].x,
                  b = v.w.z * obj[4].x;
            float u = abs(a) > 149.9f ? b : a;
            r = 14;
            light = 3 + (int(floorf(u / 12)) & 1) * .65f + (hash < 4 ? .5f : 0);
            if (fmodf(u + 240, 12) < 1.4f)
              light -= 1.6f;
            if (b < -149 && h < 180 && abs(a) < 90) {
              light -= 1;
              if (abs(a) < 2 || abs(abs(a) - 88) < 3 || abs(h - 176) < 3 ||
                  abs(abs(a) - abs(h - 90)) < 3) {
                r = 1;
                light = 6;
              }
              if (abs(abs(a) - 80) < 9 &&
                  (abs(h - 35) < 3 || abs(h - 144) < 3)) {
                r = 0;
                light = 2;
              }
            }
            if (h < 10) {
              r = 13;
              light = 2;
            }
            break;
          }
          case 26: { // piloni in cemento con segnalazione al piede
            float h = v.w.y * obj[4].x, z = abs(v.w.z) * obj[4].x;
            r = 1;
            light = 2.3f + (hash < 5 ? .45f : 0);
            if (fmodf(h, 38) < 2)
              light -= 1.2f;
            if (h < 75) {
              r = (int((h + z * .55f) / 10) & 1) ? 5 : 0;
              light = r ? 6 : 1;
            }
            if (h < 9 || abs(h - 78) < 3) {
              r = 0;
              light = 3;
            }
            break;
          }
          case 27: { // vetrine con riflessi e montanti
            float a = v.w.x * obj[4].x, h = v.w.y * obj[4].x;
            float p = fmodf(a + 512.f, 32.f);
            r = 3;
            light = 2 + fmodf(a + h * .68f + 512.f, 65.f) * .043f;
            if (p < 2 || abs(h - 88) < 1.5f) {
              r = 0;
              light = 4;
            } else if (fmodf(a + h * .68f + 512.f, 65.f) < 4)
              light = 6;
            break;
          }
          case 28: { // corteccia
            r = 11;
            light = 2 + (hash < 6 ? .9f : 0) + (u & 3) * .44f;
            break;
          }
          case 21: { // galleria, pannelli in cemento e plafoniere
            float h = v.w.y * obj[4].x, a = abs(v.w.x * obj[4].x);
            float z = fmodf(v.w.z * obj[4].x + 1008.f, 168.f);
            bool ceiling = h > 143.7f;
            float b = ceiling ? a : h;
            float lamp = abs(z - 84);
            r = 1;
            light = 1.6f + min(2.f, h / 58.f) + (hash < 4 ? .45f : 0);
            if (ceiling)
              light = 1.7f + (hash < 5 ? .45f : 0);
            if (fmodf(b, 24.f) < 1.2f || z < 2.f)
              light -= 1.4f;
            if (ceiling && a > 66 && a < 85 && lamp < 40) {
              light = 0;
              if (a > 69 && a < 82 && lamp < 36) {
                r = 3;
                light = lamp < 33 ? 7 : 4;
              }
            }
            if (!ceiling) {
              if (h < 12) {
                r = 0;
                light = 3;
              }
              if (h > 15 && h < 25) {
                r = 17;
                light = 4;
              }
              if (h > 34 && h < 40) {
                r = 5;
                light = 6;
              }
              if (h > 44 && h < 63 && lamp < 12) {
                r = 0;
                light = 2;
                if (abs(lamp - abs(h - 53) * .75f) < 2.8f) {
                  r = 5;
                  light = 7;
                }
              }
              if (h > 96 && h < 110 && lamp < 32) {
                r = 3;
                light = (lamp < 28 && h > 99 && h < 107) ? 7 : 2;
              }
              if (h > 112 && h < 116)
                light = 0;
            }
            break;
          }
          case 22: { // imbocco a bande di pericolo
            float h = v.w.y * obj[4].x, a = abs(v.w.x * obj[4].x);
            r = 1;
            light = 3 + (hash < 4 ? .8f : 0);
            if (a < 151) {
              r = (int((h + a) / 15) & 1) ? 5 : 0;
              light = r ? 6 : 1;
            }
            break;
          }
          case 23: { // strisce di vernice asportata, solidali con la scocca
            float t = abs(v.w.x);
            int stripe = int(floorf(v.w.y * 185.f + v.w.z * 2.7f));
            if (t > .18f && ((stripe & 7) == 2 || (stripe & 15) == 6) &&
                hash > 5) {
              r = 1;
              light = hash > 12 ? 6 : 2;
            }
            break;
          }
          case 15: // terrain
            light = 3 + N.x * 1.6f - N.z * .7f + ((w >> 4 ^ u >> 4) & 1) * .5f +
                    (hash < 2 ? .7f : 0);
            break;
          case 16:
            light = 3;
            break;
          case 17: { // road, stripes and alternating kerb sections
            float edge = abs(v.w.x) * obj[4].x;
            if (edge > 112) {
              r = (int(floorf(v.w.z * obj[4].x / 38.f)) & 1) ? 14 : 1;
              light = 5;
            } else if (edge > 108) {
              r = 1;
              light = 6;
            } else {
              light = 3.f + (hash < 2 ? -.7f : 0);
              if (edge > 38 && edge < 72)
                light -= .4f;
            }
            break;
          }
          case 18: { // finish line
            int tx = int(floorf((v.w.x * obj[4].x + 132) / 11.0f));
            int ty = int(floorf((v.w.y * obj[4].x - 86) / 11.67f));
            r = ((tx + ty) & 1) ? 0 : 1;
            light = r ? 7 : 2;
            break;
          }
          case 19: { // facades
            float fy = v.w.y * obj[4].x;
            float fx = (abs(v.w.x) > abs(v.w.z) ? v.w.z : v.w.x) * obj[4].x;
            int k = int(floorf((fx + 200) / 50.f));
            int h = int(floorf(fy / 60.f));
            if (fy > 58 && fmodf(fy, 60.f) > 18 && fmodf(fx + 200, 50.f) > 10) {
              bool lit = ((k * 11 + h * 7 + int(obj[0].x / 1024)) % 7) < 2;
              r = lit ? 2 : 3;
              light = lit ? 6 : 1 + (k + h) % 3;
            } else {
              r = 13;
              light = 2 + ((h + k) & 1);
            }
            break;
          }
          case 14: // automotive paint, trim in local vehicle coordinates
            if (abs(v.w.x) > .23f && abs(v.w.z) < .44f &&
                abs(v.w.y + .055f) < .0075f) {
              r = 0;
              light = 3;
              break;
            }
            if (v.w.z > .853f && abs(v.w.x) > .152f && abs(v.w.x) < .283f &&
                abs(v.w.y + .058f) < .023f) {
              r = 23;
              light = v.w.y < -.062f ? 4 : 7;
              break;
            }
            [[fallthrough]];
          case 1: { // lacquer
            float band = abs(v.s.y - cy + scale * (.15f + .1f * N.x));
            if (band < scale * .025f)
              light += 2.1f;
            if (N.z > .8f && N.y < -.17f)
              light += .9f;
            break;
          }
          case 2: { // glass
            float a = (x - cx + (y - cy) * .73f) / scale + N.x * .8f;
            light = 2.7f - 2 * N.y + 1.6f * N.x +
                    (abs(a) < .08f           ? 2.5f
                     : abs(a - .13f) < .016f ? 1.8f
                                             : 0);
            break;
          }
          case 3:
            light += (hash < 4 ? -1 : hash > 28 ? 1 : 0);
            break;
          case 4:
            light += ((w & 7) == 0 ? -.95f : 0) + (hash < 3 ? -.7f : 0);
            break;
          case 5:
            light += ((u & 7) == 0 ? -1.7f : (u & 7) == 1 ? .7f : 0);
            break;
          case 6:
            light += hash % 3 - 1;
            break;
          case 7:
            light = 6;
            break;
          case 8:
            light += ((w & 3) == 0 ? -2 : 0);
            break;
          case 9:
            light = (hash % 7 == 0 ? 6 : 2);
            break;
          case 10:
            if (cam) {
              if ((x + y) & 1)
                continue;
              light = 3 + ((u / 5) & 1);
              break;
            }
            if (((u + w) & 3) && ((u - w) & 3))
              continue;
            light += .7f;
            break;
          case 11:
            light += 1.35f * sinf(w * 1.1f + phase * .6f) +
                     .6f * cosf(u * .34f + phase);
            break;
          case 12:
            light += (hash > 22 ? 1 : 0);
            if ((w & 15) < 2)
              light -= 1.4f;
            break;
          case 13:
            if ((w & 7) > 0 && (u & 7) > 0)
              continue;
            light = 5;
            break;
          }
          // Livrea in coordinate locali, sotto graffi e pieghe.
          if (motivo && (kind == 1 || kind == 14)) {
            float lato = abs(v.w.x), lung = v.w.z;
            int contrasto = ramp == 1 || ramp == 5 ? 0 : 1;
            bool banda = false, bordo = false;
            if (motivo == 1) {
              banda = lato > .018f && lato < .089f;
              bordo = lato >= .089f && lato < .105f;
            } else if (motivo == 2) {
              float taglio = abs(lung - .66f * lato + .12f);
              banda = taglio < .098f;
              bordo = taglio > .128f && taglio < .163f;
            } else if (motivo == 3 && lato > .13f && lato < .29f) {
              int j = int(floorf(lung * 16)) + int(floorf((lato - .13f) * 25));
              banda = (j & 1) == 0;
              bordo = lato > .276f;
            }
            if (motivo == 4) {
              float d = abs(lato - .19f - .10f * sinf(9 * lung));
              banda = d < .044f;
              bordo = d >= .044f && d < .06f;
            } else if (motivo == 5) {
              float d = abs(lung + .92f * lato - .18f);
              banda = d < .085f || abs(d - .21f) < .035f;
              bordo = lato < .021f;
            } else if (motivo == 6) {
              float d = abs(lato - .19f);
              banda = d < .12f && cosf(18 * lung + 13 * lato) > .12f;
              bordo = d >= .12f && d < .14f;
            } else if (motivo == 7) {
              float d = abs(lung - .055f * cosf(26 * lato));
              banda = d < .14f || lato < .042f;
              bordo = d > .17f && d < .21f;
            }
            if (banda || bordo) {
              r = bordo ? 5 : contrasto;
              light = clamp(light + (bordo ? 2.f : 1.f), 2.f, 7.f);
            }
          }
          if (sporco && (kind == 1 || kind == 14)) {
            // Le chiazze sono solidali alle fiancate e al bordo dei passaruota.
            float fascia =
                clamp(.65f - 3.2f * (cam ? v.w.y : -v.w.y), .08f, 1.f);
            float spruzzo =
                clamp(abs(v.w.x) * 3.2f + abs(v.w.z) * .38f, .25f, 1.f);
            if (hash < sporco * 1.85f * fascia * spruzzo) {
              r = 11;
              light = 1 + ((u ^ w) & 3);
            }
          }
          // Segni solidali alla lamiera anche in prospettiva.
          float d = v.damage / (cam ? v.s.z : 1.f);
          if (d > .04f) {
            if (kind == 1 || kind == 14) {
              float t = w + .14f * u + 2 * sinf(.084f * u);
              float fold = sinf(t * .43f + .7f * sinf(.16f * u));
              light += d * (2.25f * fold - 1.3f);
              float scratch = abs(remainderf(t, 11.f));
              if (scratch < 1.6f * d && hash < 12 + 19 * d) {
                r = 1;
                light = fold > 0 ? 6.6f : 2;
              } else if (d > .47f && fold < -.68f && hash < 24 * d) {
                r = 0;
                light = hash % 4;
              }
            } else if (kind == 2) {
              float dx = 120 * v.w.x + 12,
                    dy = 120 * (v.w.y - .55f * v.w.z) - (cam ? 25 : 1);
              float dist = sqrtf(dx * dx + dy * dy);
              float angle = atan2f(dy, dx);
              float line = abs(
                  sinf(5 * angle + .22f * sinf(dist * .64f) + dist * .042f));
              if (dist < 8 + 46 * d &&
                  (dist < 3 || line * dist < 1.6f ||
                   (dist < 29 * d &&
                    abs(remainderf(dist + sinf(angle * 7) * 2, 9.f)) < .75f))) {
                r = 1;
                light = hash < 4 ? 3 : 7;
              } else
                light -= d * .85f;
            } else if (kind == 7 && d > .55f)
              light = hash % 4;
          }
          if (cam && obj[5].z > 0) {
            // Le crepe si calcolano in coordinate locali, anche nelle viste
            // oblique.
            P p = v.w * obj[4].x;
            float dx = p.x - obj[5].x, dz = p.z - obj[5].y;
            float radius = 14 + obj[5].z * 55;
            float h = p.y - 19;
            if (dx * dx + dz * dz + h * h < radius * radius * 1.6f) {
              float u = dx * obj[6].y - dz * obj[6].x;
              float dist = sqrtf(u * u + h * h) / radius;
              float a = atan2f(h, u);
              float crack =
                  abs(sinf(a * 5 + dist * 1.6f + sinf(dist * 25) * .21f));
              if (dist < .34f + hash * .006f) {
                r = hash < 8 ? 13 : 0;
                light = hash % 5;
              } else if (dist < 1.f && crack < .1f + .04f * cosf(dist * 10)) {
                r = 0;
                light = 1;
              } else if (dist < .82f && crack < .19f) {
                r = 1;
                light = 6;
              } else if (dist < .63f)
                light -= 1.4f;
            }
          }
          light += ((x & 1) + 2 * (y & 1)) * .22f;
          pixel(x, y, v.s.z, r * 8 + clamp(int(light), 0, 7));
        }
      }
    }
    if ((!cam || obj[4].x < 110) &&
        (kind == 2 || kind == 5 || kind == 10 || kind == 9)) {
      for (int j = 0; j < n; j++) {
        V a = f[j], b = f[(j + 1) % n];
        if ((a.s - b.s).len() > scale * .07f)
          line(a, b,
               kind == 9 ? 21
                         : ramp * 8 +
                               clamp(int(l) + (a.s.y + b.s.y < 2 * cy ? 1 : -1),
                                     1, 7));
      }
    }
  }
  void sospensione(P *p, int *data, P *pts, int count) {
    // Gli attacchi seguono i vertici deformati del telaio, il mozzo segue la
    // ruota.
    unsigned code = data[15];
    int slot = (code >> 24) & 7;
    if (data[10] != 1 || slot < 1 || slot > 5)
      return;
    int a = code & 255, b = (code >> 8) & 255, c = (code >> 16) & 255;
    if (max({a, b, c}) >= count)
      return;
    P top = pts[c], base = (pts[a] + pts[b]) * .5f;
    P hub = (p[0] + p[3]) * .5f;
    P inside = (code & (1u << 27)) ? p[0] : p[3];
    P joint = inside * .88f + hub * .12f;
    float r = (p[1] - p[0]).len();
    if (slot >= 2 && count >= 4) {
      P center = pts[count - 4 + slot - 2];
      P up = cam ? obj[2] : P{0, 1, 0}, forward = cam ? obj[3] : P{0, 0, 1};
      P arch[11];
      for (int k = 0; k <= 10; k++) {
        float angle = k * .31415927f;
        arch[k] = center + forward * (1.2f * r * cosf(angle)) +
                  up * (1.24f * r * sinf(angle) - .10f * r);
      }
      face(arch, 11, 0, 0, -2);
    }
    auto barra = [&](P x, P y, float rad, int metal) {
      P d = (y - x).unit();
      P u =
          d.cross(abs(d.y) < .9f ? P{0, 1, 0} : P{1, 0, 0}).unit() * (r * rad);
      P v = d.cross(u);
      P corners[] = {u, v, u * -1.f, v * -1.f, u};
      for (int k = 0; k < 4; k++) {
        P f[] = {x + corners[k], x + corners[k + 1], y + corners[k + 1],
                 y + corners[k]};
        face(f, 4, metal, 0, metal ? -2 : 0);
      }
    };
    P mount = top * .72f + base * .28f;
    barra(pts[a], joint, .085f, 1);
    barra(pts[b], joint, .085f, 1);
    barra(base, hub, .125f, 0);
    barra(top, mount, .15f, 0);
    barra(joint, mount, .095f, 1);
    barra(mount, mount * .35f + joint * .65f, .18f, 0);
  }
  void wheel(P *p, int *data, P *pts, int count) {
    if (cam && depth(p[0]) < 35)
      return;
    sospensione(p, data, pts, count);
    P a = p[0], b = p[3], ax = (b - a).unit(), u = p[1] - a;
    P v = ax.cross(u).unit() * u.len();
    unsigned stato = data[10] == 1 ? unsigned(data[12]) : 0;
    float perdita = ((stato >> 8) & 255) * .01f,
          piega = ((stato >> 16) & 255) * .01f;
    float angle = data[10] == 1 ? data[11] * .0001f : phase;
    P su = cam ? obj[2] : P{0, 1, 0};
    auto point = [&](P c, float t, float radius) {
      P dir = u * cosf(t) + v * sinf(t);
      float giro = t - angle;
      if (radius >= 1 && perdita > 0) {
        float rottura = clamp((perdita - .8f) * 5, 0.f, 1.f);
        float r =
            radius - perdita * .08f - rottura * (.12f + .07f * cosf(7 * giro));
        P p = dir * r;
        float basso = dot(p, su) / u.len();
        float bordo = .29f * perdita - 1;
        if (basso < bordo)
          p = p + su * ((bordo - basso) * u.len());
        float verso = dot(c - (a + b) * .5f, ax) > 0 ? 1.f : -1.f;
        return c + p +
               ax *
                   (verso * u.len() * perdita * max(0.f, -basso - .38f) * .38f);
      }
      if (radius > .55f && radius < 1 && piega > 0) {
        float ammacco = max(0.f, cosf(giro - .65f) * 4 - 3);
        radius -= piega * .155f * ammacco;
        c = c + ax * (piega * u.len() * (.09f * sinf(giro) + .08f * ammacco));
      }
      return c + dir * radius;
    };
    bool montata = data[10] == 1 && (unsigned(data[15]) >> 24) > 0 &&
                   (data[15] & 255) < count;
    bool internoA = (data[15] & (1 << 27)) != 0;

    bool nudo = stato & (1u << 24);
    int heat = stato & 255;
    float blur = data[10] == 1 ? clamp((data[13] - 12) / 38.f, 0.f, 1.f) : 0.f;
    for (int j = 0; j < 20; j++) {
      float t = angle + j * .31415927f, q = t + .31415927f;
      if (nudo) {
        P canale[] = {point(a, t, .67f), point(a, q, .67f), point(b, q, .67f),
                      point(b, t, .67f)};
        face(canale, 4, 1, 0, (j % 4) ? -2 : 1);
      } else {
        P tire[] = {point(a, t, 1), point(a, q, 1), point(b, q, 1),
                    point(b, t, 1)};
        face(tire, 4, 0, 0, (j & 1) ? -2 : -1);
        if (blur < .7f && (j % 2 == 0)) {
          P m = (a + b) * .5f;
          line(project(point(a, t, 1)), project(point(m, t + .12f, 1.015f)), 3);
          line(project(point(b, t, 1)), project(point(m, t + .12f, 1.015f)), 3);
        }
      }
      for (int side : {-1, 1}) {
        P c = side < 0 ? a : b;
        P edge[] = {c, point(c, t, 1), point(c, q, 1)};
        if (!nudo)
          face(edge, 3, 0, 0, -1);
        c = c + ax * (u.len() * .035f * side);
        if (montata && (side < 0) == internoA) {
          P disco[] = {c, point(c, t, .52f), point(c, q, .52f)};
          face(disco, 3, 0, 0, 1);
          continue;
        }
        P rim[] = {c, point(c, t, .67f), point(c, q, .67f)};
        face(rim, 3, heat > 65 ? (heat > 86 ? 5 : 14) : 1, 0,
             heat > 65 ? 0 : -2);
        line(project(rim[1]), project(rim[2]), 15);
        // Disco, canale e pinza. La pinza non segue la fase delle razze.
        line(project(point(c, t, .48f)), project(point(c, q, .48f)),
             heat > 65 ? 45 : 9);
        if (j == 0) {
          float lato = data[10] == 1 && data[14] < 0 ? -1.f : 1.f;
          line(project(point(c, lato * 1.05f, .39f)),
               project(point(c, lato * 1.95f, .39f)), heat > 65 ? 46 : 115);
        }
        if (j % 4 == 0) {
          P spoke[] = {c, point(c, t, .63f), point(c, q, .63f)};
          face(spoke, 3, 1, 0, 2 - int(blur * 3));
          if (blur < .85f)
            line(project(c), project(spoke[1]), 15 - int(blur * 4));
        }
        if (j % 4 == 1)
          line(project(c), project(point(c, t, .15f)), 21);
      }
    }
  }
};
static void primitives(Canvas &c, P *pts, int count, int *faces, int nf) {
  float scale = c.scale;
  for (int i = 0; i < nf; i++, faces += 16) {
    int n = faces[0], type = faces[1];
    P p[12];
    float wear[12];
    if (n < 1 || n > 12)
      continue;
    for (int k = 0; k < n; k++) {
      int id = (faces[4 + k] & 255) | ((faces[4 + k] >> 8) & 256);
      wear[k] = float((faces[4 + k] >> 8) & 255) / 255;
      if (id < 0 || id >= count)
        return;
      p[k] = pts[id];
    }
    if (c.cam && n == 2 && (type == 13 || type == 14)) {
      if (c.depth(p[0]) < 24 || c.depth(p[1]) < 24)
        continue;
      V a = c.project(p[0]);
      if (type == 13) {
        c.line(a, c.project(p[1]), faces[2], faces[3] == 2);
        if (faces[3] == 1)
          c.pixel(roundf(a.s.x), roundf(a.s.y), a.s.z + .3f, 15);
      } else {
        static const int bayer[] = {0, 8,  2, 10, 12, 4, 14, 6,
                                    3, 11, 1, 9,  15, 7, 13, 5};
        int r = clamp(int((p[1] - p[0]).len() * c.zoom / c.depth(p[0])), 1, 32);
        for (int y = -r; y <= r; ++y)
          for (int x = -r; x <= r; ++x) {
            int d = x * x + y * y;
            if (d > r * r)
              continue;
            int u = roundf(a.s.x) + x, v = roundf(a.s.y) + y;
            if (bayer[(u & 3) + 4 * (v & 3)] <
                faces[3] * (1.f - .7f * d / (r * r)))
              c.pixel(u, v, a.s.z, faces[2] - (y > 0) + (y < -r / 2));
          }
      }
    } else if (type == 12)
      c.wheel(p, faces, pts, count);
    else if (type == 11) {
      float r = (p[1] - p[0]).len();
      V a = c.project(p[0]);
      if (c.cam && c.depth(p[0]) < 12)
        continue;
      int radius = ceilf(r * (c.cam ? c.zoom / c.depth(p[0]) : scale));
      for (int y = -radius; y <= radius; y++)
        for (int x = -radius; x <= radius; x++) {
          int d = radius * radius - x * x - y * y;
          if (d >= 0) {
            // PMIN: spherical helmet, visor attached to the local forward axis.
            float z = sqrtf(d), up = (-y * c.cp + z * c.sp) / radius;
            float forward = (x * c.sn + (y * c.sp + z * c.cp) * c.cs) / radius;
            int color =
                8 + clamp(int(4 + (.6f * z - .35f * x - .85f * y) * 3 / radius),
                          0, 7);
            if (up > -.05f && up < .47f && forward > .22f)
              color = 24 + clamp(int(2 + 4 * up - x * 3.f / radius), 0, 7);
            else if (up < -.14f && up > -.32f)
              color = 116;
            if (x * x + y * y > radius * radius * .92f)
              color = 4;
            c.pixel(a.s.x + x, a.s.y + y, a.s.z + z, color);
          }
        }
    } else
      c.face(p, n, faces[2], faces[3], 0, wear);
  }
}

extern "C" void draw(uint8_t *img, int width, int height, P *pts, int count,
                     int *faces, int nf, float yaw, float pitch, float scale,
                     float cx, float cy, float phase) {
  Canvas c = {
      width,     height,    img,         vector<float>(width * height, -1e8f),
      sinf(yaw), cosf(yaw), sinf(pitch), cosf(pitch),
      scale,     cx,        cy,          phase};
  primitives(c, pts, count, faces, nf);
}

#include "circuito.inc"

// Shade solid MCGA surfaces from the unmodified viewport, preserving
// silhouettes.
extern "C" void environment(uint32_t *p, int stride, int w, int h, int theme) {
  const uint32_t metal[][4] = {{0x673046, 0xac5143, 0xe68c54, 0xffd18a},
                               {0x262950, 0x535377, 0x9993aa, 0xffc7a6},
                               {0x202747, 0x424d76, 0x748ebe, 0xc3ebff},
                               {0x261939, 0x563466, 0x90508a, 0xff9a94},
                               {0x43344b, 0x825455, 0xc18a6b, 0xffde98}};
  if (theme < 0 || theme >= 5 || w < 3 || h < 3 || stride < w)
    return;
  auto m = metal[theme];
  vector<uint32_t> orig(w * h);
  for (int y = 0; y < h; y++)
    copy_n(p + y * stride, w, orig.data() + w * y);
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      int i = y * w + x;
      uint32_t c = orig[i], n = y ? orig[i - w] : c,
               s = y < h - 1 ? orig[i + w] : c, l = x ? orig[i - 1] : c,
               r = x < w - 1 ? orig[i + 1] : c;
      uint32_t &out = p[y * stride + x];
      if (c == 0xc3926d || c == 0xe7c7ae || c == 0x9e6538) {
        int tone = c == 0xc3926d ? 1 : c == 0xe7c7ae ? 2 : 0;
        if (n != c || l != c)
          tone++;
        else if (s != c || r != c)
          tone--;
        else if (y >= 2 && orig[i - w * 2] != c && tone > 0)
          tone--;
        out = m[clamp(tone, 0, 3)];
      } else if (c == 0xff41ff)
        out = theme == 3 ? 0xff7b9b : m[3];
      else if (c == 0x494949) {
        if (l == 0x246920 || r == 0x246920)
          out = m[2];
        else if (n == 0x246920 || s == 0x246920)
          out = m[1];
      } else if (c == 0x0000d3 && n != c)
        out = 0x519cff;
      else if (c == 0x00007d && s != c)
        out = 0x15244d;
    }
}
