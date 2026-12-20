"""Verifica di entrambi i versi e dei casi da scartare."""

from prossimita import Radar, INGOMBRI
from struct import pack_into


def prova(modelli, disturbi=None):
    a = bytearray(208)
    b = bytearray(208)
    r = Radar()
    limite = sum(INGOMBRI[m][2] for m in modelli)
    segnali = []
    for j, z in enumerate(
        [150, limite, 40, 0, -40, -limite, -limite - 1, -150, 0, 150]
    ):
        pack_into("<iii", b, 0, 64 * 70, 0, 64 * z)
        pack_into("<h", b, 24, 0)
        b[200] = b[201] = 0
        if j == 3:
            if disturbi == "ponte":
                pack_into("<i", b, 4, 64 * 55)
            if disturbi == "inverso":
                pack_into("<h", b, 24, 512)
            if disturbi == "contatto":
                b[200] = 1
            if disturbi == "fine":
                b[201] = 3
        segnali.append(r.aggiorna(a, b, modelli, j == 3 and disturbi == "salto"))
    assert segnali == [0] * 6 + [0 if disturbi else -1, 0, 0, 1], (
        modelli,
        disturbi,
        segnali,
    )
    assert r.passaggi == [int(not disturbi), 1]


for a in INGOMBRI:
    for b in INGOMBRI:
        for evento in [None, "ponte", "inverso", "contatto", "fine", "salto"]:
            prova((a, b), evento)
print(len(INGOMBRI) ** 2 * 6, "OK")
