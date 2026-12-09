# Le Grand Hôtel and the Café de la Paix (audit, 2026-12-07)

Builder `grandHotel` in src/render/landmarks/paris/audit/grand-hotel.ts; entry in public/landmarks/paris/audit.json (OSM relation/1085372).

- Plan: the OSM outer ring and its four courts, metres east/north of 48.8708 N 2.33071 E (plan frame, rotateDeg 0, as hotelSoubise).
- Heights: IGN lidar MNS (tools/ign-mns.ts, radius 75; grid in refs/grand-hotel/lidar-grid.txt): cornice 23-24 m, mansard deck 27-28 m all
  round, courts open, no corner pavilion higher than the rest (so none is drawn taller).
- Photos (Commons): "Grand Hôtel & Café de la Paix 1", "Paris 75009 Place de l'Opéra no 005 Café de la Paix".
- Drawn: glazed ground floor, arched entresol, balconies at 8.9 and 20 m with gold name panels on the café/Place fronts, three storeys of
  windows between pilasters, attic, zinc mansard (roofs.ts buildRoofAroundCourts), the glass dome over the court (claims way/607300506, a D at 9-15 m, lidar 8-20) with a dormer per bay and chimneys, green café awnings and
  a glass terrace screen on faces east of x 38 that do not face north.
- Guessed: bay width (4.1 m), dormer form, the café's reach along the boulevard, plain court walls.
