"""Step `surfaces`: plazas, holes, decks and tunnels in one list, post/surfaces.bin (runtime/SURFACES.md). The report goes to post/surfaces-report.json."""
from surf import bin, lists, plazas, tiles


def run(ctx):
    tl = tiles.Tiles(ctx)
    flat, rep = plazas.build(tl, lists.authored(ctx))
    rest = {"hole": lists.holes(ctx, tl), "deck": lists.decks(ctx, tl), "tunnel": lists.tunnels(ctx, tl)}
    rep.update({k: len(v) for k, v in rest.items()})
    rep = {k: round(v) if isinstance(v, float) else v for k, v in rep.items()}
    ctx.write("surfaces.bin", bin.pack(flat + sum(rest.values(), []), tl.T))
    ctx.write("surfaces-report.json", rep)
    print(f"{ctx.city}: " + ", ".join(f"{k} {v}" for k, v in rep.items() if k != "worst"))
