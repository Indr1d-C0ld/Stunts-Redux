#include "nucleo/pilota.hpp"

namespace nucleo {

namespace {
std::shared_ptr<const Andatura> senz_acqua(const Meteo& m, const Percorso& p, const Scheda& s, double margine, const Stile* t = nullptr, unsigned seme = 0) {
  return m.cambia() ? std::make_shared<const Andatura>(calcola_andatura(p, s, margine, t, seme)) : nullptr;
}
}  // namespace

Pilota::Pilota(const Percorso& p, const Scheda& s, double margine, const Meteo& m)
    : p_(&p), a_(std::make_shared<const Andatura>(calcola_andatura(p, s, margine, nullptr, 0, m))), asciutta_(senz_acqua(m, p, s, margine)), film_(m.peggio().film) {}
void Pilota::guarda_il_cielo(const Veicolo& v) { bagna_ = film_ > 0 ? satura(v.clima.film / std::min(film_, 0.5)) : 1; }

Pilota::Pilota(const Percorso& p, const Scheda& s, const Stile& t, unsigned seme, const Meteo& m)
    : p_(&p), a_(std::make_shared<const Andatura>(calcola_andatura(p, s, t.margine, &t, seme, m))), asciutta_(senz_acqua(m, p, s, t.margine, &t, seme)), film_(m.peggio().film), stile_(true), costanza_(t.costanza), corpo_(t.corpo_a_corpo), difesa_(t.difesa), piede_(t.piede()), seme_(seme) {
  const size_t n = p.via.size();
  zona_.assign(n, 0);
  const auto segna = [&](size_t da, size_t quanti, std::uint8_t z) { for (size_t k = 0; k < quanti; ++k) { auto& q = zona_[(da + k) % n]; q = std::max(q, z); } };
  for (const Salto& z : p.salti) segna((z.stacco + n - 9) % n, (z.arrivo + n - z.stacco) % n + 15, 1);
  for (size_t i = 0; i < n; ++i) {
    const auto& q = p.via[i];
    // dove la strada utile è stretta si passa uno alla volta: ci si mette in fila cinquanta metri prima
    if ((!q.volo && q.dx - q.sx < 4.5) || q.tipo == Tipo::slalom || q.tipo == Tipo::tubo_ostruito) segna((i + n - 25) % n, 26, 2);
  }
}

double Pilota::tattica(const Veicolo& v, size_t i, double vel, const Vicino& o) {
  const auto& q = p_->via[i];
  const std::uint8_t zona = zona_[i];
  double meta = 0, tetto = 1e9;
  // la mano non è un righello: chi è meno costante serpeggia un poco attorno alla sua linea
  if (zona == 0) { const double x = static_cast<double>(i) * PASSO_VIA; meta = (1 - costanza_) * 0.55 * (std::sin(x / 31 + seme_ % 97) + 0.7 * std::sin(x / 13.7 + seme_ % 61)); }
  if (o.presente && std::fabs(o.avanti) < 160) {
    lato_visto_ += (o.lato - lato_visto_) * PASSO / 0.12;                               // un decimo di secondo per accorgersi di uno scarto
    const double mio = dot(v.pos - q.c, q.d), corpi = (v.scheda().dim.lunghezza + o.lunghezza) / 2, fianchi = (v.scheda().dim.larghezza + o.larghezza) / 2;
    const double luce = std::fabs(o.avanti) - corpi;                                    // m fra i paraurti; negativi se le auto sono affiancate
    const double largo = fianchi + mescola(0.95, 0.12, corpo_), chiude = vel - o.velocita;
    const bool davanti = o.avanti > 0, accanto = luce < 0.8;
    const double linea = q.n + meta;
    const bool sulla_stessa = std::fabs(mio - lato_visto_) < fianchi + 0.25;
    if (davanti || accanto) {
      const double obiettivo = massima(i);
      const bool raggiunge = luce < std::max(14.0, chiude * 2.8 + 8) && (obiettivo > o.velocita + 0.8 || chiude > 0.5);
      if (zona != 2 && (raggiunge || accanto)) {
        // da che parte: dove resta più posto; una volta scelta, la parte non cambia finché non è passato
        if (parte_ == 0 || (luce > 25 && !accanto)) {
          const double a_destra = q.dx - (lato_visto_ + largo), a_sinistra = (lato_visto_ - largo) - q.sx;
          parte_ = accanto ? (mio > lato_visto_ ? 1 : -1) : a_destra + (linea > lato_visto_ ? 0.8 : -0.8) > a_sinistra ? 1 : -1;
        }
        const double confine = lato_visto_ + parte_ * largo;
        if (parte_ * (linea - confine) < 0 || (accanto && corpo_ > 0.8)) meta = confine - q.n;
      } else if (zona == 2) parte_ = 0;
      // chi è dietro e ha ancora l'altro davanti al muso non lo tampona: rallenta quanto serve
      // davanti a un avvitamento o a un giro della morte la strada porta tutti al centro: lo spazio serve anche a chi si era affacciato di lato
      const bool imbocco = zona == 2 && minima(i) <= 0 && minima((i + 25) % p_->via.size()) > 0;
      if (davanti && (sulla_stessa || imbocco)) {
        double riserva = zona == 2 ? 9.0 : mescola(3.2, 0.6, corpo_);
        // chi frena in salita a testa in giù cade: lo spazio si lascia prima di entrare, e dentro si alza il piede solo per non tamponare
        if (zona == 2 && minima(i) > 0) riserva = 2.5;
        else if (imbocco) riserva = 9.0 + 0.35 * vel;
        tetto = o.velocita + (luce > riserva ? std::sqrt(2 * 5.5 * (luce - riserva)) : (luce - riserva) * 0.9);
      }
      // verso una strettoia affiancati: cede chi è dietro
      if (zona == 2 && accanto && davanti) tetto = std::min(tetto, o.velocita - 3);
    } else {
      parte_ = 0;
      // difendersi: una sola idea, mettersi dove sta arrivando l'altro
      if (difesa_ > 0 && zona == 0 && luce < 16 && o.velocita > vel - 1.5) meta += (limita(lato_visto_, q.sx, q.dx) - linea) * difesa_ * 0.8 * satura((luce - 0.8) / 3);
    }
  } else {
    parte_ = 0;
    lato_visto_ = o.lato;
  }
  if (zona == 1) meta = scarto_;                                                         // in volo e subito prima si tiene la linea che si ha
  if (zona != 1) meta = limita(q.n + meta, std::min(q.sx, q.n), std::max(q.dx, q.n)) - q.n;
  const double passo = (std::fabs(meta) > std::fabs(scarto_) ? 3.4 : 2.0) * satura(vel / 12) * PASSO;
  scarto_ += limita(meta - scarto_, -passo, passo);
  return tetto;
}

Comandi Pilota::guida(const Veicolo& v, size_t i, const Vicino& altro) {
  const auto& via = p_->via;
  const size_t n = via.size();
  const double vel = std::max(0.0, v.velocita());
  if (asciutta_) guarda_il_cielo(v);
  Comandi c;
  // inseguimento di un punto sulla linea ideale, più lontano quanto più si va forte
  double avanti = limita(4.5 + 0.38 * vel, 6, 30);
  const Tipo t = via[i].tipo;
  if (t == Tipo::avvitamento || t == Tipo::giro_della_morte || t == Tipo::tubo_ostruito) avanti = limita(4 + 0.16 * vel, 5, 9);
  const size_t j = (i + static_cast<size_t>(avanti / PASSO_VIA) + 1) % n;
  const double tetto = stile_ ? tattica(v, i, vel, altro) : 1e9;
  Vec3 mira = via[j].linea;
  if (scarto_ != 0) mira += via[j].d * (limita(via[j].n + scarto_, std::min(via[j].sx, via[j].n), std::max(via[j].dx, via[j].n)) - via[j].n);
  const Vec3 r = v.q.antiruota(mira - v.pos);
  const double d2 = std::max(4.0, r.x * r.x + r.z * r.z);
  double delta = std::atan(v.scheda().dim.passo * 2 * r.x / d2);
  const double voluto = 2 * r.x / d2 * vel;                      // velocità d'imbardata corrispondente
  // fra le mani e la strada ci sono scatola, boccole e gomme: chi guida lo sa, gira un poco di più quanto più la curva carica l'auto, e corregge sull'imbardata che vede
  delta += limita((voluto - v.rot.y) * 0.12, -0.06, 0.06) + 0.003 * voluto * vel / GRAVITA;
  if (r.z < 0) delta = segno(r.x) * v.scheda().angolo_sterzo;
  // in volo, o su un asse solo appena atterrati, le ruote restano dritte lungo la traiettoria e non si frena: si corregge da posati
  const bool posata = (v.ruote[0].contatto || v.ruote[1].contatto) && (v.ruote[2].contatto || v.ruote[3].contatto);
  const bool acrobazia = t == Tipo::avvitamento || t == Tipo::giro_della_morte || t == Tipo::tubo || t == Tipo::tubo_ostruito;     // lì una ruota alzata è normale
  if (!posata && !acrobazia && vel > 5) { const Vec3 u = v.q.antiruota(v.vel); delta = std::atan2(u.x, std::max(1.0, u.z)); }
  const double s = limita(delta / v.scheda().angolo_sterzo, -1, 1);
  sterzo_ += limita(s - sterzo_, -7 * PASSO, 7 * PASSO);
  c.sterzo = sterzo_;

  const Vec3 fuori = v.pos - via[i].c;
  const bool lontano = std::fabs(dot(fuori, via[i].d)) > via[i].m + 5 || (!via[i].volo && std::fabs(dot(fuori, via[i].a)) > 4);
  perso_ = lontano || dot(v.avanti(), via[i].v) < -0.3 ? perso_ + PASSO : std::max(0.0, perso_ - PASSO);
  // bloccato contro qualcosa: retromarcia con lo sterzo al contrario, poi si riprova
  if (manovra_ > 0) {
    manovra_ -= PASSO;
    c.sterzo = -segno(r.x) * 0.8;
    c.freno = 0.8;
    if (manovra_ <= 0 || v.velocita() < -7) { manovra_ = 0; fermo_ = -1; }
    return c;
  }
  fermo_ = std::fabs(v.velocita()) < 0.8 && v.appoggi() > 1 ? fermo_ + PASSO : std::min(fermo_, 0.0) + (fermo_ < 0 ? PASSO : 0);
  if (fermo_ > 4) { fermo_ = 0; manovra_ = 3.0; }

  // velocità: il profilo guardato un po' avanti, per compensare i ritardi
  const size_t k = (i + 1 + static_cast<size_t>(vel * 0.10 / PASSO_VIA)) % n;
  double obiettivo = std::min(massima(i), massima(k)) * v.danni.prudenza();       // con un'auto ferita si va più piano; il minimo delle acrobazie resta
  obiettivo = std::max(obiettivo * 0.985, std::min(minima(i) * 1.06, massima(i)));
  if (stile_) {                                      // fuori dalla propria linea si gira più stretti: si va un po' più piano
    if (via[k].tipo != Tipo::rampa && minima(k) <= 0) obiettivo *= 1 - 0.012 * std::min(4.0, std::fabs(scarto_));
    obiettivo = std::min(obiettivo, tetto);
  }
  const double e = obiettivo - vel;
  if (v.appoggi() == 0) {
    // in volo il muso si governa coi pedali: le ruote che accelerano lo alzano, quelle che frenano lo abbassano. Si cerca di arrivare paralleli alla strada
    c.gas = 0.25;
    if (acrobazia) return c;
    size_t g = (i + static_cast<size_t>(vel * 0.35 / PASSO_VIA)) % n;
    for (int passi = 0; passi < 40 && via[g].volo; ++passi) g = (g + 1) % n;
    const double basso = std::asin(limita(via[g].v.y, -1, 1)) - std::asin(limita(v.avanti().y, -1, 1)) + v.rot.x * 0.5;      // rad di cui il muso sarà troppo basso fra mezzo secondo
    c.gas = basso > 0.02 ? 1.0 : basso < -0.02 ? 0.0 : 0.25;
    if (basso < -0.05 && (via[i].volo || dot(v.pos - via[i].c, via[i].a) > 1.2)) c.freno = 0.6;                              // ma si tocca terra con le ruote libere
    return c;
  }
  // se il retrotreno sta già scivolando si alza il piede, qualunque cosa dica il profilo
  const double slitta = std::max(v.ruote[2].rho, v.ruote[3].rho);
  if (e > 0) c.gas = satura(e * 0.6 + 0.12) * (1 - 0.9 * satura((slitta - 0.9) / 0.5) * satura((vel - 3) / 4)); else if (e < -0.4 && (posata || acrobazia)) c.freno = satura(-e * 0.22);
  // il piede di chi non si fida: sul veloce non va mai a fondo, se non per prendere slancio
  if (stile_ && vel > 28 && minima(k) <= 0 && minima((k + 30) % n) <= 0) c.gas = std::min(c.gas, piede_);
  return c;
}

double accompagna(const Percorso& p, const Veicolo& v, size_t i, double sterzo) {
  const auto& via = p.via;
  const size_t n = via.size();
  if (!v.aiuti.sterzo_assistito || i >= n || (via[i].tipo != Tipo::avvitamento && via[(i + 3) % n].tipo != Tipo::avvitamento)) return sterzo;     // da sei metri prima
  const double vel = v.velocita();
  const Vec3 fuori = v.pos - via[i].c;
  // solo a chi la sta percorrendo davvero: nel verso giusto, sulla strada e non caduto lì sotto
  if (vel < 2 || dot(v.avanti(), via[i].v) < 0.5 || std::fabs(dot(fuori, via[i].d)) > via[i].m + 0.5 || std::fabs(dot(fuori, via[i].a) - 0.5) > 1.5) return sterzo;
  const size_t j = (i + static_cast<size_t>(limita(4 + 0.16 * vel, 5, 9) / PASSO_VIA) + 1) % n;
  const Vec3 r = v.q.antiruota(via[j].c + via[j].d * (limita(sterzo, -1, 1) * 1.2) - v.pos);
  if (r.z <= 0) return sterzo;
  const double curva = 2 * r.x / std::max(4.0, r.x * r.x + r.z * r.z);
  const double delta = std::atan(v.scheda().dim.passo * curva) + limita((curva * vel - v.rot.y) * 0.06, -0.06, 0.06);
  return limita(delta / v.scheda().angolo_sterzo, -1, 1);
}

}  // namespace nucleo
