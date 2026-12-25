#pragma once
// Caratteri bitmap della guida di stile (dossier 10 §7.2): GOST 2.304, fosforo 5×7, macchina da scrivere, stampino.
// File FNT2 di tools/stile/esporta_motore.py. Stesse regole di tools/stile/caratteri.py: y è la sommità delle
// maiuscole; avanzamento = monospazio, oppure larghezza del glifo + spaziatura; le minuscole che mancano si scrivono maiuscole, gli altri glifi mancanti diventano «?».

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace grafica {

class Tela;

enum class Allinea { sinistra, centro, destra };

class Carattere {
public:
    static Carattere carica(const std::string& percorso);   // lancia std::runtime_error

    // Scrive una riga (UTF-8); restituisce la x dopo l'ultimo carattere. `ombra`: incisione di 1 px in basso a destra.
    int disegna(Tela& t, int x, int y, std::string_view testo, std::uint8_t colore, Allinea a = Allinea::sinistra,
                std::optional<std::uint8_t> ombra = std::nullopt) const;
    int misura(std::string_view testo) const;
    // L'inchiostro di una riga scritta con la x a sinistra e la y data (0.83.1): scostamento dall'origine e misure del rettangolo che contiene tutti
    // i punti accesi, accenti e discendenti compresi. Vuoto ({0, 0, 0, 0}) se la riga non accende niente
    struct Ingombro {
        int dx = 0, dy = 0, w = 0, h = 0;
    };
    Ingombro ingombro(std::string_view testo) const;
    int altezza() const { return altezza_; }
    int interlinea() const { return interlinea_; }
    bool ha(char32_t c) const { return glifi_.contains(c); }

private:
    struct Glifo {
        int w = 0, h = 0, riga = 0;
        std::vector<std::uint8_t> bit;   // per riga ceil(w / 8) byte, bit 7 = colonna 0
        bool acceso(int x, int y) const { return bit[static_cast<std::size_t>(y) * ((w + 7) / 8) + x / 8] & (0x80 >> (x % 8)); }
    };
    const Glifo* glifo(char32_t c) const;
    int avanzamento(char32_t c) const;

    int altezza_ = 0, interlinea_ = 0, spazio_ = 0, spaziatura_ = 0, monospazio_ = 0;
    std::unordered_map<char32_t, Glifo> glifi_;
};

std::vector<char32_t> decodifica_utf8(std::string_view s);

}  // namespace grafica
