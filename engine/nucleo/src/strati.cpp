#include "nucleo/strati.hpp"

#include <cstdlib>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <sstream>
#include <stdexcept>

#include "toml.hpp"

namespace fs = std::filesystem;

namespace nucleo {
namespace {
std::string minuscolo(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32); return s; }
std::vector<int> numeri(const std::string& v) {
  std::vector<int> n;
  std::istringstream i(v);
  std::string p;
  while (std::getline(i, p, '.')) n.push_back(std::atoi(p.c_str()));
  while (!n.empty() && n.back() == 0) n.pop_back();
  return n;
}
}  // namespace

Strati Strati::con_ambiente(std::string base) {
  Strati t(std::move(base));
  if (const char* v = std::getenv("STUNTS_STRATI")) { std::istringstream l(v); for (std::string c; std::getline(l, c, ':');) if (!c.empty()) t.sopra(std::filesystem::path(c).filename().string(), c); }
  return t;
}
std::string Strati::file(const std::string& r) const {
  std::error_code e;
  for (auto i = s_.rbegin(); i != s_.rend(); ++i) if (const std::string f = i->cartella + "/" + r; fs::is_regular_file(f, e)) return f;
  return s_.empty() ? r : s_.front().cartella + "/" + r;
}
std::string Strati::di(const std::string& r) const {
  std::error_code e;
  for (auto i = s_.rbegin(); i != s_.rend(); ++i) if (fs::is_regular_file(i->cartella + "/" + r, e)) return i->id;
  return "";
}
bool Strati::ha(const std::string& r) const {
  std::error_code e;
  return std::any_of(s_.begin(), s_.end(), [&](const Strato& q) { return fs::is_regular_file(q.cartella + "/" + r, e); });
}
std::vector<Strati::File> Strati::elenco(const std::string& cartella, const std::string& estensione) const {
  std::map<std::string, File> m;
  for (const auto& q : s_) {
    std::error_code e;
    for (fs::directory_iterator i(q.cartella + "/" + cartella, e), fine; !e && i != fine; i.increment(e)) {
      if (!i->is_regular_file(e) || minuscolo(i->path().extension().string()) != estensione) continue;
      const std::string n = i->path().stem().string();
      m[n] = {n, i->path().string(), q.id};
    }
  }
  std::vector<File> v;
  for (auto& [k, f] : m) v.push_back(std::move(f));
  return v;
}

bool sigla_mod(const std::string& s) {
  return s.size() >= 2 && s.size() <= 32 && s.front() != '-' && s.back() != '-' && std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'; });
}
bool versione_valida(const std::string& v) {
  int cifre = 0, punti = 0;
  for (const char c : v) {
    if (c >= '0' && c <= '9') { if (++cifre > 6) return false; }
    else if (c == '.') { if (!cifre || ++punti > 3) return false; cifre = 0; }
    else return false;
  }
  return cifre > 0;
}
int confronta_versioni(const std::string& a, const std::string& b) { const auto x = numeri(a), y = numeri(b); return x < y ? -1 : y < x ? 1 : 0; }

CartaMod leggi_carta(const std::string& file) {
  toml::table t;
  try { t = toml::parse_file(file); } catch (const toml::parse_error& e) { throw std::runtime_error(file + ":" + std::to_string(e.source().begin.line) + ": " + std::string(e.description())); }
  const auto guaio = [&](const toml::node* n, const std::string& m) { return std::runtime_error(file + (n ? ":" + std::to_string(n->source().begin.line) : std::string()) + ": " + m); };
  const auto* m = t["mod"].as_table();
  if (!m) throw guaio(nullptr, "manca la sezione [mod]");
  CartaMod c;
  const auto testo = [&](const char* k, size_t massimo, bool serve) {
    const auto* n = m->get(k);
    if (!n) { if (serve) throw guaio(m, std::string("manca ") + k); return std::string(); }
    const auto v = n->value<std::string>();
    if (!v || !n->is_string()) throw guaio(n, std::string(k) + ": serve un testo fra virgolette");
    if ((serve && v->empty()) || v->size() > massimo) throw guaio(n, std::string(k) + ": da 1 a " + std::to_string(massimo) + " lettere");
    for (const char q : *v) if (static_cast<unsigned char>(q) < 32 && q != '\n') throw guaio(n, std::string(k) + ": contiene caratteri che non si vedono");
    return *v;
  };
  c.id = testo("id", 32, true);
  if (!sigla_mod(c.id)) throw guaio(m->get("id"), "id: solo minuscole, cifre e trattini, da 2 a 32");
  c.nome = testo("nome", 48, true); c.autore = testo("autore", 48, true); c.versione = testo("versione", 24, true); c.licenza = testo("licenza", 48, false); c.descrizione = testo("descrizione", 600, false); c.gioco = testo("gioco", 24, false);
  if (!versione_valida(c.versione)) throw guaio(m->get("versione"), "versione: numeri e punti, per esempio 1.0.2");
  if (!c.gioco.empty() && !versione_valida(c.gioco)) throw guaio(m->get("gioco"), "gioco: numeri e punti, per esempio 0.1");
  if (const auto* n = m->get("formato")) {
    const auto v = n->value<std::int64_t>();
    if (!v || *v < 1) throw guaio(n, "formato: serve un numero intero");
    if (*v > FORMATO_MOD) throw guaio(n, "formato " + std::to_string(*v) + ": è fatta per una versione più nuova del gioco");
    c.formato = static_cast<int>(*v);
  }
  if (const auto* n = m->get("esclude")) {
    const auto* a = n->as_array();
    if (!a) throw guaio(n, "esclude: serve un elenco di sigle");
    for (const auto& x : *a) { const auto v = x.value<std::string>(); if (!v || !sigla_mod(*v)) throw guaio(&x, "esclude: non è la sigla di una mod"); c.esclude.push_back(*v); }
  }
  if (const auto* n = t.get("richiede")) {
    const auto* q = n->as_table();
    if (!q) throw guaio(n, "[richiede]: ogni riga è sigla = \"versione minima\"");
    for (const auto& [k, x] : *q) {
      const auto v = x.value<std::string>();
      if (!sigla_mod(std::string(k.str())) || !v || !versione_valida(*v)) throw guaio(&x, "[richiede] " + std::string(k.str()) + ": serve sigla = \"versione minima\"");
      if (k.str() == c.id) throw guaio(&x, "[richiede]: una mod non può richiedere se stessa");
      c.richiede[std::string(k.str())] = *v;
    }
  }
  static constexpr const char* NOTE[] = {"id", "nome", "autore", "versione", "licenza", "descrizione", "gioco", "formato", "esclude"};
  for (const auto& [k, x] : *m) if (std::none_of(std::begin(NOTE), std::end(NOTE), [&](const char* q) { return k.str() == q; })) c.avvisi.push_back(file + ":" + std::to_string(x.source().begin.line) + ": non conosco \"" + std::string(k.str()) + "\"");
  for (const auto& [k, x] : t) if (k.str() != "mod" && k.str() != "richiede") c.avvisi.push_back(file + ":" + std::to_string(x.source().begin.line) + ": non conosco [" + std::string(k.str()) + "]");
  return c;
}

std::string scrivi_carta(const CartaMod& c) {
  const auto q = [](const std::string& s) { std::string o = "\""; for (const char k : s) { if (k == '"' || k == '\\') { o += '\\'; o += k; } else if (k == '\n') o += "\\n"; else if (static_cast<unsigned char>(k) >= 32) o += k; } return o + "\""; };
  std::ostringstream o;
  o << "# La carta d'identità della mod. La guida completa è in docs/MOD.md.\n[mod]\nid = " << q(c.id) << "\nnome = " << q(c.nome) << "\nautore = " << q(c.autore) << "\nversione = " << q(c.versione) << "\nlicenza = " << q(c.licenza)
    << "\ndescrizione = " << q(c.descrizione) << "\nformato = " << c.formato << "\ngioco = " << q(c.gioco.empty() ? STUNTS_VERSIONE : c.gioco) << "\n";
  if (!c.esclude.empty()) { o << "esclude = ["; for (size_t i = 0; i < c.esclude.size(); ++i) o << (i ? ", " : "") << q(c.esclude[i]); o << "]\n"; }
  if (!c.richiede.empty()) { o << "\n[richiede]\n"; for (const auto& [k, v] : c.richiede) o << k << " = " << q(v) << "\n"; }
  return o.str();
}

std::uint64_t impronta(const std::string& d, std::uint64_t h) { for (const char c : d) { h ^= static_cast<std::uint8_t>(c); h *= 1099511628211ull; } return h; }
std::string impronta_breve(const std::string& d) { const auto h = impronta(d); char b[16]; std::snprintf(b, sizeof b, "%08x", static_cast<unsigned>((h >> 32) ^ (h & 0xffffffffu))); return b; }

}  // namespace nucleo
