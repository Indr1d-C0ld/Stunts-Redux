"""Apre la ricognizione durante il replay DOS e verifica la sospensione."""

import tempfile, os, sys

with tempfile.TemporaryDirectory() as tmp:
    os.environ.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", STUNTS_TEST=tmp)
    import gioco, ricognizione

    pg = gioco.pg
    sys.argv = ["gioco.py", "--it"]
    live = []
    states = []
    init = gioco.Gioco.__init__

    def start(self, it):
        init(self, it)
        live.append(self)

    gioco.Gioco.__init__ = start
    draw = ricognizione.Volo.frame

    def capture(self, dt):
        states.append((self.nome, live[0].strumenti.last))
        return draw(self, dt)

    ricognizione.Volo.frame = capture

    def keys():
        g = live[0]
        for i in range(5000):
            if i in (250, 254):
                g.key(13, i == 250)
            g.frame()
            if g.strumenti.draw() and g.strumenti.last[0] >= 3:
                break
        assert g.strumenti.last
        for k in (pg.K_F1, pg.K_r, pg.K_g, pg.K_ESCAPE, pg.K_F9, pg.K_ESCAPE):
            yield [pg.event.Event(pg.KEYDOWN, key=k)]
        yield [pg.event.Event(pg.QUIT)]

    pg.event.get = keys().__next__
    gioco.main()
    assert len(states) == 3 and states[0][0] == "HELL5" and len(set(states)) == 1, (
        states
    )
    print(states[0])
