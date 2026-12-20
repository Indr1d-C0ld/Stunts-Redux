// Coordinate della pista, stesse unità dei punti di appoggio MCGA.
// Una depressione irregolare per cella, con bordo asciutto fra celle.
extern "C" float pozza(float x, float z) {
  int a = int(floorf((x + 128) / 256)), b = int(floorf((z + 128) / 256));
  unsigned seme = (unsigned(a) * 73856093u ^ unsigned(b) * 19349663u);
  seme ^= seme >> 13;
  if ((seme & 7) < 3)
    return 0;
  float u = x - a * 256.f - float(int(seme >> 5 & 63) - 31);
  float v = z - b * 256.f - float(int(seme >> 13 & 63) - 31);
  if (seme & 8)
    swap(u, v);
  float t = u / (39 + (seme >> 21 & 31)), r = v / (66 + (seme >> 9 & 15));
  float d = 1 - t * t - r * r;
  if (d < -.1f)
    return 0;
  return clamp(d + .08f * sinf(.15f * u + .04f * v) + .06f * cosf(.19f * v),
               0.f, 1.f);
}
