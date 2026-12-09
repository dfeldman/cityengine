# Hôtel de Soubise (Archives nationales), main mass

Builder `hotelSoubise` (src/render/landmarks/paris/audit/soubise.ts, helpers in hotel-kit.ts); entry in public/landmarks/paris/audit.json
replaces OSM relation/3371164 (outer ring + the court as its hole, simplified to 0.9 m, plan frame at 48.86036 N 2.35759 E).
The court (soubiseCourt, an `on` entry in paris.json) is untouched and stays. Hôtel de Rohan is hotel-rohan.ts (not duplicated).

Measured: OSM outline; IGN lidar MNS (head block ridge 20-23 m, side wings 13-17 m, colonnades 5-9 m).
From photos (Commons "Hotel de Soubise cour d'honneur 1", "Courtyard, Hôtel de Soubise, Paris 9 June 2017"): stone, two tall storeys, slate roof.
Guessed: bay width, head-block depth (14.5 m), no dormers, plain street fronts (no Clisson gate).
Tunables at the top of soubise.ts.
