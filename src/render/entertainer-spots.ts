/**
 * Where street entertainers really work (render/street-entertainers.ts). Each spot is a rough lat/lon and the acts
 * found there; the runtime searches up to `r` metres round it for paving (grass for a slackline) clear of traffic and
 * buildings, so the points need only be close. Acts are listed in priority order; a crowded spot takes what fits.
 */
import type { Act } from './street-entertainers.ts'

/** `way`: an OSM way name to centre on instead (the mean of its points, when one by that name is on the tile or round it) */
export interface Hotspot { name: string; lat: number; lon: number; acts: Act[]; r?: number; way?: string }

export const HOTSPOTS: Record<string, Hotspot[]> = {
  paris: [
    // Montmartre: the painters' square, and the parvis of the Sacré-Cœur above the steps
    { name: 'Place du Tertre', lat: 48.88650, lon: 2.34075, acts: ['painter', 'painter', 'painter', 'painter', 'painter', 'mime'], r: 22, way: 'Place du Tertre' },
    { name: 'Sacré-Cœur parvis', lat: 48.88630, lon: 2.34300, acts: ['statue', 'juggler'], r: 25, way: 'Parvis du Sacré-Cœur' },
    // Beaubourg: the sloping piazza in front of the Centre Pompidou, the city's busiest pitch
    { name: 'Piazza Beaubourg', lat: 48.86060, lon: 2.35170, acts: ['juggler', 'mime', 'statue', 'unicycle', 'painter'], r: 40, way: 'Place Georges Pompidou' },
    // the Trocadéro esplanade facing the Eiffel Tower
    { name: 'Parvis du Trocadéro', lat: 48.86210, lon: 2.28810, acts: ['statue', 'juggler', 'mime', 'statue'], r: 40, way: 'Parvis des Droits de l\'Homme' },
    // Pont Saint-Louis between the islands: jugglers and unicyclists
    { name: 'Pont Saint-Louis', lat: 48.85270, lon: 2.35220, acts: ['juggler', 'unicycle'], r: 20, way: 'Pont Saint-Louis' },
    { name: 'Parvis Notre-Dame', lat: 48.85320, lon: 2.34840, acts: ['statue', 'mime', 'juggler'], r: 45, way: 'Parvis Notre-Dame - Place Jean-Paul II' },
    { name: 'Place Saint-Michel', lat: 48.85330, lon: 2.34390, acts: ['juggler', 'statue'], r: 25, way: 'Place Saint-Michel' },
    { name: 'Cour Napoléon', lat: 48.86100, lon: 2.33560, acts: ['statue', 'mime', 'statue'], r: 50 },
    { name: 'Pont des Arts', lat: 48.85830, lon: 2.33750, acts: ['painter', 'painter', 'juggler'], r: 25, way: 'Pont des Arts' },
    { name: 'Champ de Mars', lat: 48.85560, lon: 2.29850, acts: ['slackline', 'slackline', 'unicycle', 'juggler'], r: 70 },
    { name: 'Place des Vosges', lat: 48.85560, lon: 2.36550, acts: ['painter', 'slackline'], r: 50, way: 'Place des Vosges' },
    { name: 'Canal Saint-Martin', lat: 48.87130, lon: 2.36500, acts: ['slackline', 'juggler'], r: 40 },
    { name: 'Parvis de la Défense', lat: 48.89200, lon: 2.23800, acts: ['statue', 'juggler', 'unicycle'], r: 60 },
    { name: 'Place de la Concorde', lat: 48.86560, lon: 2.32120, acts: ['statue', 'juggler'], r: 60 },
    { name: 'Les Halles', lat: 48.86200, lon: 2.34550, acts: ['mime', 'juggler'], r: 40 },
  ],
  'san-francisco': [
    // Fisherman's Wharf: the silver and gold statues and the jugglers along Jefferson and at the Pier 39 entrance
    { name: 'Pier 39 entrance', lat: 37.80850, lon: -122.40980, acts: ['statue', 'juggler', 'statue', 'unicycle'], r: 35 },
    { name: 'Jefferson at Taylor', lat: 37.80800, lon: -122.41660, acts: ['statue', 'mime', 'painter'], r: 30 },
    { name: 'Ghirardelli Square', lat: 37.80590, lon: -122.42270, acts: ['statue', 'painter'], r: 30 },
    { name: 'Union Square', lat: 37.78800, lon: -122.40750, acts: ['statue', 'juggler', 'painter', 'mime'], r: 45 },
    { name: 'Powell turnaround', lat: 37.78470, lon: -122.40780, acts: ['mime', 'juggler', 'statue'], r: 30, way: 'Hallidie Plaza' },
    { name: 'Ferry Building plaza', lat: 37.79540, lon: -122.39380, acts: ['juggler', 'unicycle', 'statue'], r: 45 },
    { name: 'Embarcadero Plaza', lat: 37.79500, lon: -122.39620, acts: ['unicycle', 'juggler', 'slackline'], r: 50 },
    { name: 'Dolores Park', lat: 37.75960, lon: -122.42690, acts: ['slackline', 'slackline', 'juggler', 'slackline'], r: 80 },
    { name: 'Washington Square', lat: 37.80080, lon: -122.41020, acts: ['slackline', 'painter'], r: 50 },
    { name: 'Music Concourse', lat: 37.77080, lon: -122.46860, acts: ['juggler', 'unicycle', 'statue'], r: 50 },
    { name: 'Palace of Fine Arts', lat: 37.80290, lon: -122.44840, acts: ['painter', 'painter'], r: 50 },
    { name: 'Alamo Square', lat: 37.77610, lon: -122.43460, acts: ['painter', 'slackline'], r: 60 },
    { name: 'Crissy Field', lat: 37.80390, lon: -122.46360, acts: ['slackline', 'unicycle'], r: 70 },
  ],
}
