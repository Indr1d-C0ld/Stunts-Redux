#include "pozza.inc"
// I raggi partono dai due lati del muso, in coordinate solidali con car0.
static float proiettori(Canvas &c, P pos, P *q, float sx, float dx,
                        float portata) {
  P delta = pos - q[0];
  float z = c.dot(delta, q[3]) - 48.f;
  if (z < 0 || z >= portata)
    return 0;
  float x = c.dot(delta, q[1]), y = c.dot(delta, q[2]) - 14.f;
  float verticale = (y + .042f * z) / (18.f + .105f * z);
  float larg = 11 + .172f * z;
  float somma = 0;
  for (int l : {-1, 1}) {
    float a = (x - l * (14 + .082f * z)) / larg;
    float f = max(0.f, 1.f - a * a - verticale * verticale);
    somma += f * (l < 0 ? sx : dx);
  }
  return min(1.f, somma * 1.35f) * min(1.f, (portata - z) / (.62f * portata));
}

static void notte(Canvas &c, Instance *all, int n, float secondi,
                  const float *luci) {
  if (!n)
    return;
  int w = c.W, h = c.H;
  bool acqua = luci[0] > 3;
  float lampo = luci[4];
  P *q = all[n - 1].pose;
  vector<uint8_t> base(c.img, c.img + w * h);
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      int i = y * w + x, col = base[i], r = col >> 3, v = col & 7;
      P ray = c.cam[3] + c.cam[1] * ((x - c.cx) / c.zoom) +
              c.cam[2] * ((c.cy - y) / c.zoom);
      float retino = ((x & 1) + 2 * (y & 1)) * .25f;
      if (c.z[i] <= 0) {
        if (col >= 192) {
          int u = (672 + int(atan2f(ray.x, ray.z) * 162.97466f)) & 1023;
          int a = roundf(ray.y * 246);
          unsigned seme =
              (unsigned(u) * 71933u + unsigned(a) * 12907u) * 2654435761u;
          int m = (u + 512 - 701) & 1023;
          float luna = hypotf((m - 512) * 1.45f, a - 34.f);
          if (!acqua && luna < 9)
            c.img[i] = luna < 7 ? 247 : 245;
          else if (!acqua && a > 12 && seme % 367 == 0)
            c.img[i] = 242 + seme % 6;
          else
            c.img[i] =
                192 + min(31, int(luci[7 + col - 192] + lampo * 11 +
                                  (acqua ? 0 : max(0.f, 8 - luna * .26f))));
        } else
          c.img[i] = 160 + min(7, int(1 + retino + lampo * 4));
        continue;
      }
      float d = 65536.f / c.z[i];
      P pos = c.cam[0] + ray * d;
      float f = proiettori(c, pos, q, luci[1], luci[2], luci[3]);
      if (n > 1 && all[n - 2].pose[4].z == -1)
        f = max(f, proiettori(c, pos, all[n - 2].pose, .82f, .82f, 790.f));
      bool car = c.coverage && c.coverage[i];
      float potenza = min(1.f, f + .46f * lampo);
      if (car && (r == 14 || r == 5) && v >= 6)
        continue;
      if (car && r == 23 && v > 4) {
        c.img[i] = 255;
        continue;
      }
      if (r == 16 && !car) {
        float riflesso = 0;
        if (acqua) {
          // Riflessi interrotti dalle increspature, ancorati al piano stradale.
          int trama = int(floorf(pos.x * .29f)) + int(floorf(pos.z * .18f));
          unsigned rumore = unsigned(trama) * 2654435761u;
          P relativo = pos - q[0];
          float velo = pozza(pos.x, pos.z) * luci[71];
          if (velo > .06f) {
            float spec = (rumore % 5) * .52f + potenza * 4.f;
            c.img[i] = 240 + clamp(int(spec + (velo < .18f ? 2 : 0)), 0, 7);
            continue;
          }
          float coda = -c.dot(relativo, q[3]) - 44.f;
          if (coda > 0 && coda < 124 && abs(c.dot(relativo, q[2])) < 25) {
            float laterale = c.dot(relativo, q[1]);
            int lato = laterale < 0 ? 6 : 5;
            float alone =
                (1 - coda / 124) *
                max(0.f, 1.f - abs(abs(laterale) - 15) / (6 + coda * .046f));
            alone *= luci[lato] * (.48f + float((rumore >> 12) & 7) * .09f);
            if (alone > .12f + retino * .35f) {
              c.img[i] = 112 + min(7, 1 + int(alone * 6 + retino));
              continue;
            }
          }
          int dist = max(1, int((y - c.cy - c.cam[3].y * c.zoom) * .48f));
          int j = max(0, y - dist - int(rumore % 7)) * w +
                  clamp(x + int(rumore % 5) - 2, 0, w - 1);
          int spec = base[j];
          riflesso = ((rumore >> 12) & 7) * .033f;
          if ((spec >> 3) == 14 && (spec & 7) > 3 && rumore % 4 != 0) {
            c.img[i] = 112 + min(7, 2 + int(rumore % 5));
            continue;
          }
          if (spec >= 192 || (spec & 7) > 5)
            riflesso += .21f;
          riflesso *= .66f + .34f * sinf(pos.z * .21f + secondi * 3);
        }
        c.img[i] =
            224 +
            clamp(int(1.0f + v * .49f + potenza * 10 + riflesso * 8 + retino),
                  0, 15);
      } else if (col >= 192)
        c.img[i] = 243;
      else if (!car && potenza > .38f && (r == 1 || r == 5))
        c.img[i] = 248 + min(7, int(potenza * 6 + retino + v * .24f));
      else
        c.img[i] =
            r * 8 +
            clamp(int(v * (car ? .87f : .46f) + potenza * 4 + retino), 0, 7);
    }
}
