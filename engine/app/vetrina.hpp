#pragma once
// L'auto in mostra nei menu, nel deserto vuoto. Serve a gioco.cpp e a gioco_cielo.cpp.
#include <chrono>
#include <future>
#include <map>

#include "cornici.hpp"
#include "gioco.hpp"
#include "grafica/abitacolo.hpp"
#include "grafica/carrozzeria.hpp"

struct Gioco::Vetrina {
  using Pronta = std::unique_ptr<grafica::Carrozzeria>;
  nucleo::Pista pista;
  nucleo::Percorso via;
  std::unique_ptr<grafica::Scena> scena;
  std::map<std::string, Pronta> auto_;
  std::map<std::string, std::string> fatte;        // con che ali, che pezzi e che veste: se cambiano si rifà
  std::map<std::string, grafica::Tavolozza> tav;
  std::string quale;
  Vetrina() {
    std::vector<std::uint8_t> trk(1802, 0);        // nessuna strada, solo deserto
    pista = nucleo::Pista::costruisci(trk, "vetrina");
  }
  // in_mostra: nella tavolozza restano libere le caselle per i campioni di colore. piano: chi sceglie non aspetta, l'auto si vernicia in
  // sottofondo e intanto si vede quella di prima. Falso se non è ancora pronta.
  bool scegli(const nucleo::Scheda& s, const nucleo::Strati& dati, bool in_mostra = false, bool piano = false) {
    std::string come = cornici::virgola(s.reg.ala[0], 4) + " " + cornici::virgola(s.reg.ala[1], 4);
    for (const auto& [id, n] : s.reg.montate) come += " " + id + std::to_string(n);
    come += " " + s.veste.chiave(false);
    if (arriva.valid() && arriva.wait_for(std::chrono::seconds(0)) == std::future_status::ready) { auto k = arriva.get(); if (k) { auto_[arriva_id] = std::move(k); fatte[arriva_id] = arriva_come; } }
    const auto costruisci = [](const nucleo::Scheda& a, const nucleo::Strati& d) { return std::make_unique<grafica::Carrozzeria>(a, d.file("forme/" + a.corpo + ".txt"), grafica::Livrea{}, false, grafica::Corredo::di(d, a.corpo)); };
    if (!auto_.count(s.id) || (fatte[s.id] != come && !piano)) { auto_[s.id] = costruisci(s, dati); fatte[s.id] = come; }
    else if (fatte[s.id] != come && !arriva.valid()) {
      arriva_id = s.id; arriva_come = come;
      arriva = std::async(std::launch::async, [costruisci, s, dati]() -> Pronta { try { return costruisci(s, dati); } catch (const std::exception&) { return nullptr; } });
    }
    auto_[s.id]->regola(s);                        // altezze e angoli: basta spostare i pezzi
    quale = s.id;
    const bool fatta = fatte[s.id] == come;
    const std::string colore = s.colore + (in_mostra ? "+" : "");
    if (colore == messo) return fatta;
    // rifare la tavolozza costa: mentre una tinta si trascina si aspetta che si fermi. Il colore nuovo lo mostra già chi disegna i campioni
    const auto adesso = std::chrono::steady_clock::now();
    if (piano && !messo.empty() && (messo.back() == '+') == in_mostra) {
      if (colore != voluto) { voluto = colore; voluto_da = adesso; return fatta; }
      if (adesso - voluto_da < std::chrono::milliseconds(140)) return fatta;
    }
    if (tav.size() > 40) tav.clear();
    if (!tav.count(colore)) tav[colore] = grafica::Tavolozza::crea(pista.scenario, s.colore, {}, in_mostra);
    if (!scena) scena = std::make_unique<grafica::Scena>(pista, via, tav[colore]);
    scena->ridipingi(tav[colore]);
    messo = voluto = colore;
    return fatta;
  }
  // il posto di guida, con la plancia, il volante e i guanti scelti
  const grafica::Abitacolo& cruscotto(const nucleo::Scheda& s, const nucleo::Strati& dati, const grafica::Caratteri& f) {
    std::string come = s.id;
    for (const char* k : {"interno", "volante", "guanti", "tuta"}) come += "/" + s.veste.di(k);
    if (come != dentro_come) { dentro = std::make_unique<grafica::Abitacolo>(s, dati.file("cruscotti/" + s.plancia + ".txt"), f); dentro_come = come; }
    return *dentro;
  }

 private:
  std::unique_ptr<grafica::Abitacolo> dentro;
  std::string dentro_come, messo, voluto, arriva_id, arriva_come;
  std::chrono::steady_clock::time_point voluto_da{};
  std::future<Pronta> arriva;                      // per ultima: chi distrugge aspetta che abbia finito
};
