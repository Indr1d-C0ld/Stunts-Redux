#include "grafica/caratteri.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "grafica/tela.hpp"
#include "grafica/testi.hpp"

namespace grafica {

std::vector<char32_t> decodifica_utf8(std::string_view s) {
    std::vector<char32_t> out;
    for (std::size_t i = 0; i < s.size();) {
        const auto b = static_cast<unsigned char>(s[i]);
        int n = b < 0x80 ? 0 : (b >> 5) == 0x6 ? 1 : (b >> 4) == 0xe ? 2 : (b >> 3) == 0x1e ? 3 : -1;
        if (n < 0 || i + static_cast<std::size_t>(n) >= s.size() + (n == 0 ? 1 : 0)) {   // byte non valido: «?»
            out.push_back(U'?');
            ++i;
            continue;
        }
        char32_t c = n == 0 ? b : static_cast<char32_t>(b & (0x3f >> n));
        for (int k = 1; k <= n; ++k) c = (c << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3f);
        out.push_back(c);
        i += static_cast<std::size_t>(n) + 1;
    }
    return out;
}

Carattere Carattere::carica(const std::string& percorso) {
    std::ifstream f(percorso, std::ios::binary);
    if (!f) throw std::runtime_error("impossibile aprire " + percorso);
    const std::vector<std::uint8_t> b{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    std::size_t p = 0;
    auto serve = [&](std::size_t n) {
        if (p + n > b.size()) throw std::runtime_error(percorso + ": file troncato");
    };
    serve(11);
    if (b[0] != 'F' || b[1] != 'N' || b[2] != 'T' || b[3] != '2') throw std::runtime_error(percorso + ": non è FNT2");
    Carattere c;
    c.altezza_ = b[4];
    c.interlinea_ = b[5];
    c.spazio_ = b[6];
    c.spaziatura_ = b[7];
    c.monospazio_ = b[8];
    const int n = b[9] | (b[10] << 8);
    p = 11;
    for (int i = 0; i < n; ++i) {
        serve(7);
        const char32_t cp = static_cast<char32_t>(b[p] | (b[p + 1] << 8) | (b[p + 2] << 16) | (b[p + 3] << 24));
        Glifo g;
        g.w = b[p + 4];
        g.h = b[p + 5];
        g.riga = static_cast<std::int8_t>(b[p + 6]);
        p += 7;
        const std::size_t byte = static_cast<std::size_t>((g.w + 7) / 8) * static_cast<std::size_t>(g.h);
        serve(byte);
        g.bit.assign(b.begin() + static_cast<std::ptrdiff_t>(p), b.begin() + static_cast<std::ptrdiff_t>(p + byte));
        p += byte;
        c.glifi_.emplace(cp, std::move(g));
    }
    return c;
}

// le lettere cirilliche che hanno una sorella latina uguale: dove il carattere non le ha si scrivono con quella (0.76, le sigle russe della cabina)
static char32_t latina_uguale(char32_t c) {
    switch (c) {
        case U'А': return U'A'; case U'В': return U'B'; case U'Е': return U'E'; case U'К': return U'K'; case U'М': return U'M';
        case U'Н': return U'H'; case U'О': return U'O'; case U'Р': return U'P'; case U'С': return U'C'; case U'Т': return U'T';
        case U'У': return U'Y'; case U'Х': return U'X';
        default: return 0;
    }
}

const Carattere::Glifo* Carattere::glifo(char32_t c) const {
    if (const auto it = glifi_.find(c); it != glifi_.end()) return &it->second;
    if (const char32_t l = latina_uguale(c))
        if (const auto it = glifi_.find(l); it != glifi_.end()) return &it->second;
    // i caratteri da titolo hanno solo le maiuscole: le minuscole, accentate comprese, si scrivono con quelle
    if ((c >= U'a' && c <= U'z') || (c >= 0xe0 && c <= 0xfe && c != 0xf7))
        if (const auto it = glifi_.find(c - 32); it != glifi_.end()) return &it->second;
    if (const auto it = glifi_.find(U'?'); it != glifi_.end()) return &it->second;
    return nullptr;
}

int Carattere::avanzamento(char32_t c) const {
    if (c == U' ') return monospazio_ ? monospazio_ : spazio_;
    if (monospazio_) return monospazio_;
    const Glifo* g = glifo(c);
    return g ? g->w + spaziatura_ : spazio_;
}

int Carattere::misura(std::string_view originale) const {
    const std::string testo = Testi::di(std::string(originale));
    int w = 0;
    for (const char32_t c : decodifica_utf8(testo)) w += avanzamento(c);
    return testo.empty() || monospazio_ ? w : w - spaziatura_;
}

Carattere::Ingombro Carattere::ingombro(std::string_view originale) const {
    const std::string testo = Testi::di(std::string(originale));
    int x = 0, x0 = 0, x1 = -1, y0 = 0, y1 = -1;
    for (const char32_t c : decodifica_utf8(testo)) {
        if (c != U' ')
            if (const Glifo* g = glifo(c)) {
                const int dx = monospazio_ ? (monospazio_ - g->w) / 2 : 0;
                for (int yy = 0; yy < g->h; ++yy)
                    for (int xx = 0; xx < g->w; ++xx)
                        if (g->acceso(xx, yy)) {
                            const int px = x + dx + xx, py = g->riga + yy;
                            if (x1 < x0) x0 = x1 = px, y0 = y1 = py;
                            x0 = std::min(x0, px), x1 = std::max(x1, px), y0 = std::min(y0, py), y1 = std::max(y1, py);
                        }
            }
        x += avanzamento(c);
    }
    if (x1 < x0) return {};
    return {x0, y0, x1 - x0 + 1, y1 - y0 + 1};
}

int Carattere::disegna(Tela& t, int x, int y, std::string_view originale, std::uint8_t colore, Allinea a,
                       std::optional<std::uint8_t> ombra) const {
    const std::string testo = Testi::di(std::string(originale));
    if (a == Allinea::destra) x -= misura(originale);
    else if (a == Allinea::centro) x -= misura(originale) / 2;
    for (const char32_t c : decodifica_utf8(testo)) {
        if (c != U' ') {
            if (const Glifo* g = glifo(c)) {
                const int dx = monospazio_ ? (monospazio_ - g->w) / 2 : 0;
                for (int pass = ombra ? 0 : 1; pass < 2; ++pass) {
                    const int o = pass == 0 ? 1 : 0;
                    const std::uint8_t col = pass == 0 ? *ombra : colore;
                    for (int yy = 0; yy < g->h; ++yy)
                        for (int xx = 0; xx < g->w; ++xx)
                            if (g->acceso(xx, yy)) t.pixel(x + dx + xx + o, y + g->riga + yy + o, col);
                }
            }
        }
        x += avanzamento(c);
    }
    return x;
}

}  // namespace grafica
