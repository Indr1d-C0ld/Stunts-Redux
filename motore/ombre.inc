// Mappa solare in coordinate mondo. Il centro scatta alla griglia per
// mantenere ferme le penombre durante le rotazioni della telecamera.
struct Sole {
  int n;
  float cell, x0, z0;
  vector<float> top;
  P luce(P a) const {
    return {(a.x + .74f * a.y) / cell, a.y, (a.z - .46f * a.y) / cell};
  }
  Sole(P center, int side, float step)
      : n(side), cell(step), top(n * n, -1e6f) {
    P o = luce(center);
    x0 = floorf(o.x) - n / 2;
    z0 = floorf(o.z) - n / 2;
  }
  P uv(P a) const { return luce(a) - P{x0, 0, z0}; }
  void tri(P a, P b, P c) {
    int xl = max(0, int(ceilf(min({a.x, b.x, c.x})))),
        xh = min(n - 1, int(floorf(max({a.x, b.x, c.x}))));
    int zl = max(0, int(ceilf(min({a.z, b.z, c.z})))),
        zh = min(n - 1, int(floorf(max({a.z, b.z, c.z}))));
    b = b - a;
    c = c - a;
    float det = b.x * c.z - b.z * c.x;
    if (abs(det) < .0001f)
      return;
    for (int y = zl; y <= zh; y++)
      for (int x = xl; x <= xh; x++) {
        float u = ((x - a.x) * c.z - (y - a.z) * c.x) / det,
              v = ((y - a.z) * b.x - (x - a.x) * b.z) / det;
        if (u >= 0 && v >= 0 && u + v <= 1) {
          float &t = top[y * n + x];
          t = max(t, a.y + u * b.y + v * c.y);
        }
      }
  }
  void cast(Instance &a, P *pts) {
    for (int i = 0; i < a.nf; i++) {
      int *f = a.faces + 16 * i, m = f[0];
      if (m < 3 || m > 12)
        continue;
      P p[12];
      for (int j = 0; j < m; j++) {
        int k = (f[4 + j] & 255) | ((f[4 + j] >> 8) & 256);
        if (k >= a.count)
          return;
        p[j] = pts[k];
      }
      if (f[1] == 12 && m == 6) {
        P u = p[1] - p[0], v = (p[3] - p[0]).cross(u).unit() * u.len();
        P last = u;
        for (int k = 1; k <= 12; k++) {
          float t = k * .52359878f;
          P r = u * cosf(t) + v * sinf(t);
          P A = uv(p[0] + last), B = uv(p[0] + r), C = uv(p[3] + last),
            D = uv(p[3] + r);
          tri(A, B, C);
          tri(B, C, D);
          tri(A, B, uv(p[0]));
          tri(C, D, uv(p[3]));
          last = r;
        }
      } else
        for (int j = 2; j < m; j++)
          tri(uv(p[0]), uv(p[j - 1]), uv(p[j]));
    }
  }
  void apply(Canvas &c, P *car = nullptr) {
    P *cam = c.cam;
    for (int y = 0; y < c.H; y++) {
      P ray = cam[3] + cam[2] * ((c.cy - y) / c.zoom);
      for (int x = 0; x < c.W; x++) {
        int i = y * c.W + x;
        if (c.z[i] <= 0)
          continue;
        P world = cam[0] +
                  (ray + cam[1] * ((x - c.cx) / c.zoom)) * (65536.f / c.z[i]);
        P p = uv(world);
        int u = roundf(p.x), v = roundf(p.z);
        int edge = min({u, v, n - 1 - u, n - 1 - v});
        if (edge < 4)
          continue;
        int idx = v * n + u;
        float gap = top[idx] - p.y;
        int step = cell == 1 ? clamp(int(gap * .025f), 1, 4) : 1;
        float shade = 0;
        for (int j = -1; j <= 1; j++)
          for (int k = -1; k <= 1; k++) {
            float d = top[idx + step * (j * n + k)] - p.y;
            if (d > cell * 1.35f)
              shade += cell == 1 ? max(.7f, 3.8f / (1 + d * .008f)) : 2.4f;
          }
        // Occlusione sotto il pianale, attenuata dal distacco dal suolo.
        if (car) {
          P r = world - car[0];
          float h = abs(c.dot(r, car[2]));
          if (h < 18) {
            float a = c.dot(r, car[1]) / 24, b = c.dot(r, car[3]) / 53;
            float footprint =
                clamp(2.f - 1.6f * (a * a * a * a + b * b * b * b), 0.f, 1.f);
            shade = max(shade, 38 * footprint * (1 - h / 18));
          }
        }
        if (shade == 0)
          continue;
        int level = c.img[i] & 7;
        float noise = ((x & 1) * 2 + ((x ^ y) & 1)) * .25f;
        int dim = int(shade * (1.f / 9) * min(1.f, (edge - 3) * .07f) + noise);
        if (car && c.img[i] / 8 == 16 && dim >= 2 && level - dim <= 1)
          c.img[i] = max(1, level - dim + 2);
        else
          c.img[i] -= min(dim, level);
      }
    }
  }
};
