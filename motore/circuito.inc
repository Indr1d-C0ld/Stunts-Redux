// Instances hold references to immutable vertex and face arrays in Python.
struct Instance {
  P *points;
  int *faces;
  int count, nf;
  P pose[7]; // origin, three local axes, texture scale / bounding radius /
             // animation, local damage centre and energy, impact direction and
             // phase
};
#include "notte.inc"
#include "ombre.inc"
extern "C" int circuit_weather(uint8_t *img, int w, int h, P *cam,
                               Instance *all, int n, float focal, float seconds,
                               float spin, uint8_t *sky, const uint8_t *fog,
                               float density, const float *luci) {
  Canvas c = {w,  h,       img,     vector<float>(w * h, 0),
              0,  1,       .4f,     .9165f,
              60, w * .5f, h * .5f, spin};
  vector<uint8_t> mask(w * h);
  c.cam = cam;
  c.zoom = focal;
  // Rays above and below the far horizon.
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      P ray = cam[3] + cam[1] * ((x - c.cx) / focal) +
              cam[2] * ((c.cy - y) / focal);
      if (ray.y < -.006f)
        img[y * w + x] = 163;
      else {
        int u = (672 + int(atan2f(ray.x, ray.z) * 162.97466f)) & 1023;
        int v = clamp(216 - int(170 * ray.y), 0, 255);
        img[y * w + x] = sky[v * 1024 + u];
      }
    }
  Sole ambiente(cam[0], 448, 12);
  for (int j = 0; j < n; j++) {
    Instance &a = all[j];
    P *q = a.pose;
    P rel = q[0] - cam[0];
    float z = c.dot(rel, cam[3]), r = q[4].y;
    bool fuori = (z + r < 12 || z - r > 7300 ||
                  abs(c.dot(rel, cam[1])) > z * c.cx / focal + 1.6f * r ||
                  abs(c.dot(rel, cam[2])) > z * c.cy / focal + 1.6f * r);
    bool caster = q[4].z > 0 && abs(rel.x) < 3500 + r && abs(rel.z) < 3500 + r;
    if (fuori && !caster)
      continue;
    if (a.count < 1 || a.count > 512)
      continue;
    P pts[512];
    for (int k = 0; k < a.count; k++) {
      P p = a.points[k];
      if (q[4].z == 1 && k >= 93) {
        float t = seconds * 1.9f;
        p = {p.x * cosf(t) - (p.y - 360) * sinf(t),
             360 + p.x * sinf(t) + (p.y - 360) * cosf(t), p.z};
      } else if (q[4].z == 2 && p.y > 120)
        p.x += sinf(seconds * 2.7f + p.z * .03f + q[0].x) * p.y * .035f;
      else if (q[4].z == 3)
        p.y += sinf(seconds * 2.1f) * p.x * .04f;
      if (q[6].z >= 1) {
        float t = (q[6].z - floorf(q[6].z)) / .99f;
        P d = P{q[6].x, 0, q[6].y}.unit();
        if (q[6].z >= 2) {
          // Il tronco ruota attorno alla base. Il fogliame rimane solidale.
          float angle = 1.38f * t * t;
          float along = c.dot(p, d), h = p.y;
          p = p + d * (h * sinf(angle) + along * (cosf(angle) - 1));
          p.y = max(0.f, h * cosf(angle) - along * sinf(angle));
        } else if (p.z * q[5].y > 0) {
          // Solo il tratto di barriera colpito.
          float s = 1 - powf(1 - t, 3.f);
          float curl = max(0.f, 1.f - abs(p.x - q[5].x) / 68.f);
          p = p + d * (s * (15 + 24 * curl + p.y * .9f));
          p.y = p.y * (1 - .82f * s) + s * curl * 4 +
                10.f * sinf(t * 3.14159265f);
        }
      }
      pts[k] = q[0] + q[1] * p.x + q[2] * p.y + q[3] * p.z;
    }
    if (caster)
      ambiente.cast(a, pts);
    if (fuori)
      continue;
    if (q[4].z == -1) {
      Sole auto_ombra(q[0], 192, 1);
      auto_ombra.cast(a, pts);
      auto_ombra.apply(c, q);
    }
    c.obj = q;
    c.phase = q[4].x < 110 ? spin : seconds * 4.5f;
    if (j == n - 1)
      c.coverage = mask.data();
    primitives(c, pts, a.count, a.faces, a.nf);
  }
  ambiente.apply(c);
  if (luci)
    notte(c, all, n, seconds, luci);
  else if (fog) {
    for (int i = 0; i < w * h; ++i) {
      float dist = 65536.f / max(c.z[i], 1.f);
      float haze = max(0.f, dist - 240.f) * density;
      float dither = ((i % w & 1) + 2 * (i / w & 1)) * .25f;
      int level = min(7, int(haze + dither));
      if (density < .002f && img[i] / 8 == 16 && dist < 2400 && !mask[i]) {
        // Velo d'acqua diurno sui materiali asfaltati. Campione sopra il piano.
        int x = i % w, y = i / w;
        unsigned grana = (unsigned(x / 4) + unsigned(y) * 911u) * 2654435761u;
        int offset = max(1, int((y - c.cy - cam[3].y * focal) * .54f));
        int j = max(0, y - offset - int(grana % 5)) * w +
                clamp(x + int(grana % 3) - 1, 0, w - 1);
        int spec = img[j];
        P punto = cam[0] + (cam[3] + cam[1] * ((x - c.cx) / focal) +
                            cam[2] * ((c.cy - y) / focal)) *
                               dist;
        float acqua = pozza(punto.x, punto.z);
        if (acqua > .05f) {
          img[i] = uint8_t(152 +
                           clamp(int(1 + acqua * 2 + ((grana >> 3) & 3) * .65f +
                                     (acqua < .18f ? 3 : 0)),
                                 1, 7));
          continue;
        }
        if ((spec >> 3) == 14 && (spec & 7) > 3 && grana % 3 == 0)
          img[i] = 114 + grana % 4;
        else if (grana % 5 == 1 || (spec >= 192 && grana % 3 == 0))
          level = min(6, level + 1);
      }
      img[i] = fog[level * 256 + img[i]];
    }
  }
  return count(mask.begin(), mask.end(), uint8_t(1));
}

extern "C" int circuit(uint8_t *img, int w, int h, P *cam, Instance *all, int n,
                       float focal, float seconds, float spin, uint8_t *sky) {
  return circuit_weather(img, w, h, cam, all, n, focal, seconds, spin, sky,
                         nullptr, 0, nullptr);
}
