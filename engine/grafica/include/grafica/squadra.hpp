#pragma once
// Una squadra di thread fissa per il disegno (0.72.3): si apre una volta, e a ogni chiamata fa i lavori 0…n−1, uno alla volta a chi è libero, e torna
// quando sono finiti tutti. Lavora anche chi chiama. Aprire e chiudere venti thread a ogni fascia e a ogni elenco di modelli costava più del lavoro,
// sulla macchina carica. I lavori devono essere indipendenti: l'ordine in cui si fanno non si sa. Se la squadra è già occupata (una chiamata da dentro
// un lavoro, o da un altro thread) il lavoro si fa sul posto, uno dopo l'altro: niente attese incrociate.

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace grafica {

class Squadra {
public:
    explicit Squadra(int operai = static_cast<int>(std::thread::hardware_concurrency()) - 1) {
        for (int i = 0; i < std::clamp(operai, 0, 11); ++i) operai_.emplace_back([this] { lavora(); });
    }
    ~Squadra() {
        {
            std::lock_guard l(m_);
            fine_ = true;
        }
        cv_.notify_all();
    }   // i jthread si aspettano da soli
    Squadra(const Squadra&) = delete;
    Squadra& operator=(const Squadra&) = delete;

    int operai() const { return static_cast<int>(operai_.size()); }
    // f(0) … f(n−1), poi torna
    void esegui(int n, const std::function<void(int)>& f) {
        if (n <= 0) return;
        std::unique_lock occupata(chiamata_, std::try_to_lock);
        if (n == 1 || operai_.empty() || !occupata.owns_lock()) {
            for (int i = 0; i < n; ++i) f(i);
            return;
        }
        auto j = std::make_shared<Lavoro>();
        j->f = &f, j->n = n;
        {
            std::lock_guard l(m_);
            lavoro_ = j;
            ++giro_;
        }
        cv_.notify_all();
        prendi(*j);
        std::unique_lock l(m_);
        finito_.wait(l, [&] { return j->fatti.load() == n; });
        lavoro_.reset();
    }

private:
    struct Lavoro {
        const std::function<void(int)>* f = nullptr;
        int n = 0;
        std::atomic<int> prossimo{0}, fatti{0};
    };
    void prendi(Lavoro& j) {
        for (;;) {
            const int i = j.prossimo.fetch_add(1);
            if (i >= j.n) return;
            (*j.f)(i);
            if (j.fatti.fetch_add(1) + 1 == j.n) {
                std::lock_guard l(m_);
                finito_.notify_all();
            }
        }
    }
    void lavora() {
        std::uint64_t visto = 0;
        for (;;) {
            std::shared_ptr<Lavoro> j;
            {
                std::unique_lock l(m_);
                cv_.wait(l, [&] { return fine_ || (lavoro_ && giro_ != visto); });
                if (fine_) return;
                visto = giro_;
                j = lavoro_;
            }
            prendi(*j);
        }
    }

    std::mutex m_, chiamata_;
    std::condition_variable cv_, finito_;
    std::shared_ptr<Lavoro> lavoro_;
    std::uint64_t giro_ = 0;
    bool fine_ = false;
    std::vector<std::jthread> operai_;   // per ultimi: si chiudono prima del resto
};

// quella del disegno: una per programma
inline Squadra& squadra_disegno() {
    static Squadra s;
    return s;
}

// quella che vernicia le auto: lavora in sottofondo mentre l'altra disegna, e nessuna delle due deve aspettare
inline Squadra& squadra_vernice() {
    static Squadra s(6);
    return s;
}

}  // namespace grafica
