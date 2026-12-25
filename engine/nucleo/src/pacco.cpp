#include "nucleo/pacco.hpp"

#include <algorithm>
#include <array>
#include <set>
#include <stdexcept>

namespace nucleo {
namespace {
[[noreturn]] void male(const std::string& s) { throw std::runtime_error("pacco: " + s); }
std::string minuscolo(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32); return s; }

// ---- deflate, lettura ----
struct Bit {
  const std::string& d; size_t p, fine; std::uint32_t acc = 0; int n = 0;
  int uno() { return static_cast<int>(presi(1)); }
  std::uint32_t presi(int k) {
    while (n < k) { if (p >= fine) male("dati compressi troncati"); acc |= static_cast<std::uint32_t>(static_cast<std::uint8_t>(d[p++])) << n; n += 8; }
    const std::uint32_t v = acc & ((1u << k) - 1);
    acc >>= k; n -= k;
    return v;
  }
};
struct Albero {                                    // codici canonici: quanti per ogni lunghezza, e i simboli in ordine
  std::array<std::uint16_t, 16> quanti{};
  std::vector<std::uint16_t> simboli;
  Albero(const std::uint8_t* lung, size_t n) {
    for (size_t i = 0; i < n; ++i) ++quanti[lung[i]];
    int resta = 1;
    for (size_t l = 1; l < 16; ++l) { resta = resta * 2 - quanti[l]; if (resta < 0) male("tabella dei codici impossibile"); }
    std::array<std::uint16_t, 16> da{};
    for (size_t l = 1; l < 15; ++l) da[l + 1] = static_cast<std::uint16_t>(da[l] + quanti[l]);
    simboli.assign(n, 0);
    for (size_t i = 0; i < n; ++i) if (lung[i]) simboli[da[lung[i]]++] = static_cast<std::uint16_t>(i);
    quanti[0] = 0;
  }
  size_t leggi(Bit& b) const {
    int codice = 0, primo = 0, indice = 0;
    for (size_t l = 1; l < 16; ++l) {
      codice |= b.uno();
      const int q = quanti[l];
      if (codice - primo < q) return simboli[static_cast<size_t>(indice + codice - primo)];
      indice += q; primo = (primo + q) << 1; codice <<= 1;
    }
    male("codice sconosciuto nei dati compressi");
  }
};
constexpr std::array<std::uint16_t, 29> LUNGA = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
constexpr std::array<std::uint8_t, 29> LUNGA_B = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
constexpr std::array<std::uint16_t, 30> LONTANO = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
constexpr std::array<std::uint8_t, 30> LONTANO_B = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
}  // namespace

std::string sgonfia(const std::string& dati, size_t da, size_t quanti, size_t attesi) {
  if (da > dati.size() || quanti > dati.size() - da) male("dati compressi troncati");
  Bit b{dati, da, da + quanti};
  std::string o;
  o.reserve(std::min<size_t>(attesi, 1u << 20));
  for (bool ultimo = false; !ultimo;) {
    ultimo = b.uno() != 0;
    const auto tipo = b.presi(2);
    if (tipo == 0) {                               // blocco non compresso
      b.acc = 0; b.n = 0;
      if (b.fine - b.p < 4) male("dati compressi troncati");
      const auto u = [&](size_t k) { return static_cast<std::uint8_t>(dati[b.p + k]); };
      const size_t n = u(0) | (u(1) << 8), c = u(2) | (u(3) << 8);
      if ((n ^ c) != 0xffff) male("blocco rovinato");
      b.p += 4;
      if (b.fine - b.p < n || o.size() + n > attesi) male("un file è più grande di quanto dichiara");
      o.append(dati, b.p, n); b.p += n;
      continue;
    }
    if (tipo == 3) male("compressione sconosciuta");
    std::array<std::uint8_t, 320> l{};
    size_t nl = 288, nd = 30;
    if (tipo == 1) { for (size_t i = 0; i < 288; ++i) l[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; for (size_t i = 0; i < 30; ++i) l[288 + i] = 5; }
    else {
      nl = b.presi(5) + 257; nd = b.presi(5) + 1;
      const size_t nc = b.presi(4) + 4;
      if (nl > 286 || nd > 30) male("tabella dei codici impossibile");
      static constexpr std::array<std::uint8_t, 19> ORD = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
      std::array<std::uint8_t, 19> c{};
      for (size_t i = 0; i < nc; ++i) c[ORD[i]] = static_cast<std::uint8_t>(b.presi(3));
      const Albero ac(c.data(), 19);
      for (size_t i = 0; i < nl + nd;) {
        const size_t s = ac.leggi(b);
        if (s < 16) { l[i++] = static_cast<std::uint8_t>(s); continue; }
        std::uint8_t v = 0; size_t n;
        if (s == 16) { if (!i) male("tabella dei codici impossibile"); v = l[i - 1]; n = 3 + b.presi(2); } else n = s == 17 ? 3 + b.presi(3) : 11 + b.presi(7);
        if (i + n > nl + nd) male("tabella dei codici impossibile");
        while (n--) l[i++] = v;
      }
      if (!l[256]) male("tabella dei codici impossibile");
    }
    const Albero al(l.data(), nl), ad(l.data() + nl, nd);
    for (;;) {
      const size_t s = al.leggi(b);
      if (s == 256) break;
      if (s < 256) { if (o.size() >= attesi) male("un file è più grande di quanto dichiara"); o += static_cast<char>(s); continue; }
      if (s - 257 >= LUNGA.size()) male("codice sconosciuto nei dati compressi");
      const size_t n = LUNGA[s - 257] + b.presi(LUNGA_B[s - 257]), q = ad.leggi(b);
      if (q >= LONTANO.size()) male("codice sconosciuto nei dati compressi");
      const size_t d = LONTANO[q] + b.presi(LONTANO_B[q]);
      if (d > o.size()) male("dati compressi rovinati");
      if (o.size() + n > attesi) male("un file è più grande di quanto dichiara");
      for (size_t i = 0; i < n; ++i) o += o[o.size() - d];
    }
  }
  if (o.size() != attesi) male("un file è più corto di quanto dichiara");
  return o;
}

std::string gonfia(const std::string& d) {
  std::string o;
  std::uint32_t acc = 0; int n = 0;
  const auto metti = [&](std::uint32_t v, int k) { acc |= v << n; n += k; while (n >= 8) { o += static_cast<char>(acc & 255); acc >>= 8; n -= 8; } };
  const auto codice = [&](std::uint32_t c, int k) { std::uint32_t r = 0; for (int i = 0; i < k; ++i) r |= ((c >> i) & 1) << (k - 1 - i); metti(r, k); };      // i codici vanno al contrario
  const auto lettera = [&](size_t s) { const auto u = static_cast<std::uint32_t>(s); if (u < 144) codice(0x30 + u, 8); else if (u < 256) codice(0x190 + u - 144, 9); else if (u < 280) codice(u - 256, 7); else codice(0xC0 + u - 280, 8); };
  metti(1, 1); metti(1, 2);
  constexpr size_t TESTE = 1u << 15, FINESTRA = 32768;
  std::vector<std::int64_t> testa(TESTE, -1), prima(d.size(), -1);
  const auto u = [&](size_t i) { return static_cast<std::uint32_t>(static_cast<std::uint8_t>(d[i])); };
  const auto chiave = [&](size_t i) { return ((u(i) << 10) ^ (u(i + 1) << 5) ^ u(i + 2)) & (TESTE - 1); };
  const auto segna = [&](size_t i) { if (i + 2 < d.size()) { const auto k = chiave(i); prima[i] = testa[k]; testa[k] = static_cast<std::int64_t>(i); } };
  for (size_t i = 0; i < d.size();) {
    size_t lungo = 0, dietro = 0;
    if (i + 2 < d.size()) {
      int prove = 64;
      for (std::int64_t j = testa[chiave(i)]; j >= 0 && i - static_cast<size_t>(j) <= FINESTRA && prove--; j = prima[static_cast<size_t>(j)]) {
        size_t k = 0;
        while (k < 258 && i + k < d.size() && d[static_cast<size_t>(j) + k] == d[i + k]) ++k;
        if (k > lungo) { lungo = k; dietro = i - static_cast<size_t>(j); if (k == 258) break; }
      }
    }
    if (lungo < 3) { lettera(u(i)); segna(i++); continue; }
    const size_t a = static_cast<size_t>(std::upper_bound(LUNGA.begin(), LUNGA.end(), lungo) - LUNGA.begin()) - 1, b = static_cast<size_t>(std::upper_bound(LONTANO.begin(), LONTANO.end(), dietro) - LONTANO.begin()) - 1;
    lettera(257 + a); metti(static_cast<std::uint32_t>(lungo - LUNGA[a]), LUNGA_B[a]);
    codice(static_cast<std::uint32_t>(b), 5); metti(static_cast<std::uint32_t>(dietro - LONTANO[b]), LONTANO_B[b]);
    for (size_t k = 0; k < lungo; ++k) segna(i++);
  }
  lettera(256);
  if (n) metti(0, 8 - n);
  return o;
}

std::uint32_t crc32(const std::string& d) {
  static const auto T = [] { std::array<std::uint32_t, 256> t{}; for (std::uint32_t i = 0; i < 256; ++i) { std::uint32_t c = i; for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; t[i] = c; } return t; }();
  std::uint32_t c = 0xffffffffu;
  for (const char q : d) c = T[(c ^ static_cast<std::uint8_t>(q)) & 255] ^ (c >> 8);
  return c ^ 0xffffffffu;
}

bool percorso_sicuro(const std::string& n) {
  if (n.empty() || n.size() > 200 || n.front() == '/' || n.back() == '/') return false;
  size_t da = 0;
  while (da <= n.size()) {
    const size_t a = std::min(n.find('/', da), n.size());
    const std::string p = n.substr(da, a - da);
    if (p.empty() || p == "." || p == ".." || p.size() > 100 || p.back() == '.' || p.back() == ' ' || p.front() == ' ') return false;
    for (const char c : p) if (static_cast<unsigned char>(c) < 32 || c == 127 || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') return false;
    const std::string r = minuscolo(p.substr(0, p.find('.')));
    for (const char* k : {"con", "prn", "aux", "nul"}) if (r == k) return false;
    if (r.size() == 4 && (r.rfind("com", 0) == 0 || r.rfind("lpt", 0) == 0) && r[3] >= '0' && r[3] <= '9') return false;
    da = a + 1;
  }
  return true;
}

Pacco Pacco::apri(const std::string& z) { return apri(z, Limiti{}); }
Pacco Pacco::apri(const std::string& z, const Limiti& lim, const std::string& solo) {
  const auto u16 = [&](size_t o) { if (o + 2 > z.size()) male("troncato"); return static_cast<std::uint32_t>(static_cast<std::uint8_t>(z[o]) | (static_cast<std::uint8_t>(z[o + 1]) << 8)); };
  const auto u32 = [&](size_t o) { return u16(o) | (u16(o + 2) << 16); };
  if (z.size() < 22 || z.compare(0, 2, "PK") != 0) male("non è un archivio ZIP");
  size_t f = z.size() - 22;                        // la fine dell'elenco sta in fondo, prima di un eventuale commento
  const size_t minimo = z.size() > 22 + 65535 ? z.size() - 22 - 65535 : 0;
  while (u32(f) != 0x06054b50u) { if (f == minimo) male("manca l'elenco dei file: è troncato"); --f; }
  const size_t n = u16(f + 10);
  size_t p = u32(f + 16);
  if (u16(f + 4) || u16(f + 6) || n == 0xffff || p == 0xffffffffu) male("archivi divisi o ZIP64: non si leggono");
  if (n > lim.file) male("troppi file: " + std::to_string(n) + ", il massimo è " + std::to_string(lim.file));
  Pacco q;
  std::set<std::string> visti;
  size_t tutti = 0;
  for (size_t i = 0; i < n; ++i) {
    if (u32(p) != 0x02014b50u) male("elenco dei file rovinato");
    const auto fatto = u16(p + 4) >> 8, bandiere = u16(p + 8), metodo = u16(p + 10), crc = u32(p + 16), piccolo = u32(p + 20), grande = u32(p + 24), nn = u16(p + 28), ne = u16(p + 30), nc = u16(p + 32), fuori = u32(p + 38), locale = u32(p + 42);
    if (p + 46 + nn > z.size()) male("elenco dei file rovinato");
    std::string nome = z.substr(p + 46, nn);
    p += 46 + static_cast<size_t>(nn) + ne + nc;
    std::replace(nome.begin(), nome.end(), '\\', '/');       // certi programmi di Windows scrivono le barre al contrario
    if (!nome.empty() && nome.back() == '/') continue;       // una cartella
    if (!percorso_sicuro(nome)) male("nome di file non ammesso: " + nome.substr(0, 60));
    if (fatto == 3 && ((fuori >> 16) & 0170000) == 0120000) male(nome + ": è un collegamento, non un file");
    if (bandiere & 1) male("è protetto da parola d'ordine");
    if (!visti.insert(minuscolo(nome)).second) male(nome + ": c'è due volte");
    if (grande > lim.uno) male(nome + ": è troppo grande, il massimo è " + std::to_string(lim.uno >> 20) + " MB");
    if ((tutti += grande) > lim.tutti) male("è troppo grande, il massimo è " + std::to_string(lim.tutti >> 20) + " MB");
    if (metodo != 0 && metodo != 8) male(nome + ": compressione sconosciuta");
    if (!solo.empty() && nome != solo) continue;
    if (u32(locale) != 0x04034b50u) male(nome + ": intestazione rovinata");
    const size_t da = static_cast<size_t>(locale) + 30 + u16(locale + 26) + u16(locale + 28);
    if (da > z.size() || piccolo > z.size() - da) male(nome + ": troncato");
    Voce v{nome, metodo ? sgonfia(z, da, piccolo, grande) : z.substr(da, piccolo)};
    if (v.dati.size() != grande || crc32(v.dati) != crc) male(nome + ": è rovinato, la somma di controllo non torna");
    q.voci.push_back(std::move(v));
  }
  return q;
}

std::string Pacco::zip() const {
  std::string o, e;
  const auto s16 = [](std::string& d, std::uint32_t v) { d += static_cast<char>(v & 255); d += static_cast<char>((v >> 8) & 255); };
  const auto s32 = [&](std::string& d, std::uint32_t v) { s16(d, v & 0xffff); s16(d, v >> 16); };
  std::vector<const Voce*> v;
  for (const auto& q : voci) v.push_back(&q);
  std::sort(v.begin(), v.end(), [](const Voce* a, const Voce* b) { return a->nome < b->nome; });
  for (const Voce* q : v) {
    const std::string c = gonfia(q->dati);
    const bool stretto = c.size() < q->dati.size();
    const auto testa = [&](std::string& d) { s16(d, 20); s16(d, 0x0800); s16(d, stretto ? 8 : 0); s16(d, 0); s16(d, 0x5C21); s32(d, crc32(q->dati)); s32(d, static_cast<std::uint32_t>(stretto ? c.size() : q->dati.size())); s32(d, static_cast<std::uint32_t>(q->dati.size())); s16(d, static_cast<std::uint32_t>(q->nome.size())); s16(d, 0); };
    const auto dove = static_cast<std::uint32_t>(o.size());
    s32(o, 0x04034b50u); testa(o); o += q->nome; o += stretto ? c : q->dati;
    s32(e, 0x02014b50u); s16(e, 20); testa(e); s16(e, 0); s16(e, 0); s16(e, 0); s32(e, 0); s32(e, dove); e += q->nome;
  }
  const auto dove = static_cast<std::uint32_t>(o.size()), n = static_cast<std::uint32_t>(v.size());
  o += e;
  s32(o, 0x06054b50u); s16(o, 0); s16(o, 0); s16(o, n); s16(o, n); s32(o, static_cast<std::uint32_t>(e.size())); s32(o, dove); s16(o, 0);
  return o;
}

}  // namespace nucleo
