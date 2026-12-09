# The pavilions of the Jardins des Champs-Élysées

Builder: `src/render/landmarks/paris/audit/champs-pavilions.ts`. Entries: `public/landmarks/paris/audit.json`. Made by claude-opus-5-5, 2026-12-07.

| Entry | OSM | Builder | Lidar (MNS − MNT) | Front |
|---|---|---|---|---|
| Pavillon Gabriel | way/67028579 | `pavillonGabriel` | 8–9 m body, 10–11 m at the east part | 206 (avenue) |
| Théâtre de la Concorde (ex Espace Cardin) | way/67028565 | `theatreConcorde` | 10 m hall, 6–7 m on the garden side | 206; portico on +z (Av. Gabriel) |
| Pavillon Ledoyen | way/108191689 | `pavillonLedoyen` | 10 m core, 4 m verandas in a U | 26 (avenue, from the south) |
| Pavillon Laurent | way/67028566 | `pavillonLaurent` | 9–11 m core, 4 m round ends | 206; LAURENT on +z (Av. Gabriel) |
| Pavillon Élysée Lenôtre | way/67028576 | `pavillonLenotre` | 11 m core, 4 m round west end | 206 |

Théâtre Marigny (way/67028573) is already modelled: `marigny` in batch6/fronts.ts.

How they are built: the ground storey is drawn on OSM's outline (`fit.ring`), with windows or a glass veranda on each edge. A rectangular core sits inside it and rises to the lidar eaves. It has first-floor windows, pilasters, a cornice, and either a flat roof with a balustrade or a low slate hip roof. Each pavilion then gets its own signature element:

- Gabriel: the pedimented centre over a four-column porch.
- Concorde: the square-pier portico.
- Laurent: a pediment on each side.
- Lenôtre: urns and the domed turret.

Sources:
- The IGN LiDAR HD MNS from tools/ign-mns.ts, at radius 40 around each centroid.
- The IGN HR ortho.
- Commons photos: "Pavillon Ledoyen, Paris 29 April 2017 01", "Pavillon Gabriel, Paris July 2014", "Pavillon Lenôtre", "Pavillon Élysée", "Restaurant Laurent, Paris 25 October 2014", "Espace Cardin - Avenue Gabriel à Paris".

Guessed:
- Window rhythm everywhere.
- The core rectangles' exact positions, read from world-oriented lidar grids on rotated buildings, so a few metres either way.
- Which edges are glazed.
- Lenôtre's turret position. The 17–19 m lidar patch north of it is tree canopy in the ortho.
- Concorde's pier count.
