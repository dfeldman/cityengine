# Hôtel de la Païva and Hôtel Lambert (audit/hotels-2.ts)

Builders `hotelPaiva` (relation/1086118) and `hotelLambert` (relation/554060), entries in public/landmarks/paris/audit.json;
the generic `parisCivic` entries for both were removed from civic.json. Plan frames: metres east/north of each ring's centroid.

## Sources
- IGN lidar MNS (tools/ign-mns.ts), grids in refs/hotels-2/*-mns-grid.txt (2 m, metres above ground).
- Païva: the avenue lies on the ring's NNE edge (OSM axis ~36 m off; the deleted generic entry's front was 26 deg). Measured
  back from the ring's SSW corner: dependencies round a court at 9-12 m (0-20 m), the house at 19-21 m (20-48 m), the forecourt
  at 3 m (48-57 m). Photos: Commons "Paris - Hôtel de la Païva - 20 June 2015" (front), "25 avenue des Champs-Elysées Paris"
  (gate and piers). relation/1099685, also named Hôtel de la Païva, is the place Saint-Georges house (9e): left generic.
- Lambert: house round the court 17-22 m to the ridges, gallery 18-21 m, its bow 13-15 m, the terrace garden 3 m.
  Photos: Commons "Hôtel Lambert-2018" (gallery over the terrace wall), "Quai Anjou - Paris IV 2026-06-28 - 1".

## Guessed
Bay widths, the Païva storey heights inside the lidar envelope, its side/back windows and dormer detail; Lambert's statue count, bow radius (half the
wing's width), the garden's south edge, the portal's position (the recess in the street front).
