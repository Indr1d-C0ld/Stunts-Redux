// La veste: si scrive e si rilegge, non tocca la fisica, e i corredi dicono solo cose che si possono disegnare.
#include "doctest.h"

#include <filesystem>
#include <set>

#include "grafica/carrozzeria.hpp"
#include "grafica/corredo.hpp"
#include "grafica/livrea.hpp"
#include "nucleo/scheda.hpp"
#include "nucleo/veste.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
const std::string DATI = STUNTS_DATI;
const Strati& strati() { static const Strati s(DATI); return s; }
const std::vector<Scheda>& garage() { static const std::vector<Scheda> g = leggi_garage(strati()); return g; }
}  // namespace

TEST_CASE("veste: scritta e riletta è la stessa, e i valori strani si puliscono") {
  Veste a = veste_da_parole("tinta=#102030 livrea=strisce scritta=IL_MIO_NOME numero=007");
  CHECK(a.di("scritta") == "IL MIO NOME");
  const VesteScritta q{"Prova uno", "VETT", "una nota", a};
  const VesteScritta r = leggi_veste(scrivi_veste(q), "qui");
  CHECK(r.nome == q.nome); CHECK(r.auto_ == "VETT"); CHECK(r.nota == q.nota); CHECK(r.a == a);
  a.metti("scritta", ""); CHECK(a.di("scritta").empty()); CHECK(a.v.size() == 3);
  a.metti("Voce Strana", "x"); CHECK(a.v.size() == 3);
  a.metti("numero", std::string(500, '9')); CHECK(a.di("numero").size() <= 24);
  CHECK_THROWS(leggi_veste("ciao come va", "qui"));
  CHECK_THROWS(leggi_veste("", "qui"));
  CHECK_NOTHROW(leggi_veste("nome x\n\x01\xff\n" + std::string(30000, 'a'), "qui"));
}

TEST_CASE("veste: la fisica non la vede") {
  for (const auto& s : garage()) {
    const Scheda v = vestita(s, veste_da_parole("tinta=#ff00ff finitura=opaca livrea=tigre numero=12 pezzo.fari=1"));
    CHECK(v.impronta() == s.impronta());
    CHECK(v.colore == "#ff00ff/opaca");
    CHECK(vestita(v, {}).colore == s.colore);      // svestita, torna com'era
  }
}

TEST_CASE("veste: ogni auto ha un corredo suo, e tutto ciò che offre si disegna") {
  std::set<std::string> nomi;
  for (const auto& s : garage()) {
    INFO(s.id);
    const auto c = Corredo::di(strati(), s.corpo);
    CHECK(c->tinte.size() >= 8); CHECK(c->cerchi.size() >= 3); CHECK(c->livree.size() >= 3); CHECK(c->accessori.size() >= 2); CHECK(c->pronte.size() >= 4);
    for (const auto& p : c->pronte) {
      INFO(p.id);
      CHECK(nomi.insert(p.nome).second);           // nessuna veste pronta è uguale su due auto
      CHECK(ripulita(s, *c, p.veste).chiave() == p.veste.chiave());
      CHECK_NOTHROW(Carrozzeria(vestita(s, p.veste), DATI + "/forme/" + s.corpo + ".txt", {}, false, c));
    }
    for (const auto& l : c->livree) { INFO(l.id); Veste v; v.metti("livrea", "sua." + l.id); CHECK_NOTHROW(Carrozzeria(vestita(s, v), DATI + "/forme/" + s.corpo + ".txt", {}, false, c)); }
    for (const auto& a : c->accessori) for (const auto& p : a.posizioni) { INFO(a.id << " " << p.id); Veste v; v.metti("pezzo." + a.id, p.id); CHECK_NOTHROW(Carrozzeria(vestita(s, v), DATI + "/forme/" + s.corpo + ".txt", {}, false, c)); }
    for (const auto& k : c->cerchi) { INFO(k.id); Veste v; v.metti("cerchi", "sua." + k.id); CHECK_NOTHROW(Carrozzeria(vestita(s, v), DATI + "/forme/" + s.corpo + ".txt", {}, false, c)); }
  }
}

TEST_CASE("veste: a caso è sempre valida, e lo stesso seme dà la stessa") {
  std::set<std::string> viste;
  for (const auto& s : garage()) {
    const auto c = Corredo::di(strati(), s.corpo);
    for (unsigned n = 0; n < 40; ++n) {
      const Veste v = veste_a_caso(s, *c, n);
      CHECK(v == veste_a_caso(s, *c, n));
      CHECK(ripulita(s, *c, v) == v);
      viste.insert(s.id + v.chiave());
    }
  }
  CHECK(viste.size() > garage().size() * 36);
}

TEST_CASE("veste: livree comuni e colori") {
  for (const auto& l : livree()) CHECK(quale_livrea(l.id) >= 0);
  CHECK(quale_livrea("boh") == -1);
  for (size_t q = 1; q < livree().size(); ++q) {   // ognuna lascia un segno, da qualche parte
    int segni = 0;
    for (int d = 0; d < 4; ++d) for (double s = 0.05; s < 4; s += 0.07) for (double y = 0.15; y < 1.2; y += 0.06) {
      PuntoPelle p{static_cast<PuntoPelle::Dove>(d), s, y - 0.6, y, y - 0.7};
      const int n = strato(static_cast<int>(q), p);
      CHECK((n >= 0 && n <= 2));
      segni += n > 0;
    }
    INFO(livree()[q].id); CHECK(segni > 20);
  }
  CHECK(larga("") == 0); CHECK(larga("888") > larga("111"));
  CHECK(dal_tratto("I", larga("I") / 2, 0.5) < 0.01);
  CHECK(nome_vicino("#ff0000") == "rosso"); CHECK(nome_vicino("#f0f0f0/opaca") == "bianco"); CHECK(nome_vicino("blu") == "blu");
  CHECK(e_tinta("#12abEF")); CHECK_FALSE(e_tinta("#12abE")); CHECK_FALSE(e_tinta("rosso"));
  for (const auto& f : finiture()) CHECK_NOTHROW(Tavolozza::crea(0, "#804020/" + f.id + "/#20c080"));
}

TEST_CASE("veste: un corredo sbagliato dice dove") {
  const std::string file = (std::filesystem::temp_directory_path() / "stunts_prova_corredo.txt").string();
  const auto prova = [&](const std::string& t) { { FILE* f = std::fopen(file.c_str(), "w"); std::fputs(t.c_str(), f); std::fclose(f); } std::string e; try { Corredo::leggi(file); } catch (const std::exception& x) { e = x.what(); } return e; };
  CHECK(prova("tinta uno | #102030\n") == "");
  CHECK(prova("tinta uno | 102030\n").find(":1:") != std::string::npos);
  CHECK(prova("# x\nlivrea a | A\nlato NERO 0 0 1 1\n").find("fine") != std::string::npos);
  CHECK(prova("fine\n") != ""); CHECK(prova("accessorio a | A\nfine\n") != ""); CHECK(prova("boh 1\n").find("boh") != std::string::npos);
  CHECK(prova("numero_lato 1 2\n") != ""); CHECK(prova("seconda verdolino\n") != "");
  std::filesystem::remove(file);
}
