/**
 * 14 unique Points of Interest placed across the 4096x4096m island,
 * plus the major river spline, lake, road network, and full railway line.
 * Pure data shared by TerrainMath, terrainWorker, navWorker, BuildingKit, PropsSystem, and MinimapRenderer.
 */

export const POIS = Object.freeze([
  {
    id: 'downtown', name: 'DOWNTOWN CORE', kind: 'city', tier: 3,
    x: -140, z: 80, radius: 220, targetHeight: 15.0, blendRadius: 110,
    color: '#e7e2d5', description: 'Dense multi-story city skyline with rooftop sniping',
  },
  {
    id: 'military', name: 'FORT VALKYRIE', kind: 'military', tier: 3,
    x: -880, z: -760, radius: 210, targetHeight: 21.0, blendRadius: 120,
    color: '#9db08a', description: 'Fortified military base with barracks, bunkers, watchtowers',
  },
  {
    id: 'airfield', name: 'IRONWING AIRFIELD', kind: 'airfield', tier: 3,
    x: 920, z: -860, radius: 290, targetHeight: 16.5, blendRadius: 130,
    color: '#c9b88e', description: 'Long asphalt runway, massive hangars, ATC tower',
  },
  {
    id: 'port', name: 'HARBOR PORT', kind: 'port', tier: 3,
    x: -1240, z: 980, radius: 230, targetHeight: 4.5, blendRadius: 100,
    color: '#6ca0b8', description: 'Shipping container maze, gantry cranes, warehouses',
  },
  {
    id: 'suburb', name: 'OAKRIDGE SUBURB', kind: 'suburb', tier: 2,
    x: 420, z: 460, radius: 195, targetHeight: 14.0, blendRadius: 95,
    color: '#c8d6a8', description: 'Two-story houses, garages, cul-de-sac streets',
  },
  {
    id: 'farm', name: 'REDWOOD FARM', kind: 'farm', tier: 1,
    x: -760, z: 120, radius: 165, targetHeight: 13.5, blendRadius: 90,
    color: '#d9c273', description: 'Red barns, silos, hay bales, crop fields',
  },
  {
    id: 'radio_tower', name: 'SENTINEL PEAK', kind: 'radio', tier: 3,
    x: 680, z: -130, radius: 95, targetHeight: 88.0, blendRadius: 165,
    color: '#dce4ec', description: 'Tall steel broadcast mast overlooking the valley',
  },
  {
    id: 'power_plant', name: 'REACTOR GRID', kind: 'powerplant', tier: 2,
    x: 1080, z: 620, radius: 190, targetHeight: 14.5, blendRadius: 105,
    color: '#c48d68', description: 'Twin hyperbolic cooling towers, turbine hall, switchyard',
  },
  {
    id: 'quarry', name: 'BASALT QUARRY', kind: 'quarry', tier: 2,
    x: -1280, z: -180, radius: 175, targetHeight: 24.0, blendRadius: 115,
    color: '#a89f93', description: 'Stepped excavation pit, conveyors, crusher tower',
  },
  {
    id: 'ruins', name: 'ASHEN RUINS', kind: 'ruins', tier: 2,
    x: 110, z: -1160, radius: 155, targetHeight: 38.0, blendRadius: 120,
    color: '#a3897a', description: 'Crumbling stone village, broken walls, central chapel',
  },
  {
    id: 'lighthouse', name: 'CAPE BEACON', kind: 'lighthouse', tier: 1,
    x: 1430, z: 1290, radius: 115, targetHeight: 10.5, blendRadius: 85,
    color: '#f2e8cf', description: 'Coastal lighthouse tower, stone pier, boathouses',
  },
  {
    id: 'train_station', name: 'GRAND DEPOT', kind: 'station', tier: 2,
    x: -310, z: 860, radius: 165, targetHeight: 10.0, blendRadius: 90,
    color: '#c7a480', description: 'Rail hub with platforms, cargo cars, ticket hall',
  },
  {
    id: 'lumber_mill', name: 'TIMBER MILL', kind: 'lumber', tier: 1,
    x: -410, z: -480, radius: 130, targetHeight: 18.0, blendRadius: 85,
    color: '#b58d63', description: 'Sawmill shed, log stacks, river loading dock',
  },
  {
    id: 'observatory', name: 'CANYON ARRAY', kind: 'observatory', tier: 2,
    x: 1240, z: -160, radius: 125, targetHeight: 44.0, blendRadius: 110,
    color: '#e0b796', description: 'Desert canyon radar domes & research outpost',
  },
]);

// Central lake carved into the map (south-east of Downtown)
export const LAKE_DEF = Object.freeze({
  x: 190,
  z: 1080,
  rx: 250,
  rz: 175,
  depth: 11.5,
});

// Winding river crossing from the northern mountains down through the lake to the southern sea
export const RIVER_CONTROL_POINTS = Object.freeze([
  { x: 310, z: -1850, width: 22 },
  { x: 240, z: -1450, width: 28 },
  { x: 110, z: -960, width: 32 },
  { x: -10, z: -560, width: 36 },
  { x: 120, z: -240, width: 38 },
  { x: 165, z: 160, width: 42 },
  { x: 140, z: 540, width: 44 },
  { x: 190, z: 960, width: 52 },
  { x: 210, z: 1260, width: 58 },
  { x: 340, z: 1580, width: 70 },
  { x: 460, z: 1950, width: 92 },
]);

// Highway & asphalt road network connecting all major POIs
export const ROAD_SEGMENTS = Object.freeze([
  // Ring highway around center
  { points: [[-880, -760], [-410, -480], [-140, 80], [-310, 860], [-1240, 980]], width: 9.5, type: 'asphalt' },
  { points: [[-140, 80], [420, 460], [1080, 620], [1430, 1290]], width: 9.0, type: 'asphalt' },
  { points: [[-880, -760], [110, -1160], [920, -860], [1240, -160], [1080, 620]], width: 9.0, type: 'asphalt' },
  { points: [[-140, 80], [40, -140], [280, -160], [680, -130]], width: 7.5, type: 'asphalt' },
  { points: [[-1280, -180], [-760, 120], [-140, 80]], width: 8.5, type: 'asphalt' },
  { points: [[-310, 860], [140, 740], [420, 460]], width: 8.5, type: 'asphalt' },
  // Dirt tracks
  { points: [[-1280, -180], [-880, -760]], width: 5.5, type: 'dirt' },
  { points: [[-760, 120], [-1240, 980]], width: 5.5, type: 'dirt' },
  { points: [[920, -860], [680, -130]], width: 5.0, type: 'dirt' },
  { points: [[420, 460], [1240, -160]], width: 5.5, type: 'dirt' },
  { points: [[110, -1160], [-410, -480]], width: 5.0, type: 'dirt' },
]);

// Continuous rail line running west-to-east through Grand Depot
export const RAIL_CONTROL_POINTS = Object.freeze([
  { x: -1680, z: 1020 },
  { x: -1240, z: 920 },
  { x: -780, z: 880 },
  { x: -310, z: 860 },
  { x: 180, z: 820 },
  { x: 640, z: 740 },
  { x: 1080, z: 680 },
  { x: 1620, z: 620 },
]);

// Explicit bridge placements where roads/rail cross the river
export const BRIDGES = Object.freeze([
  { x: 148, z: -155, yaw: 0.08, length: 68, width: 11, type: 'road' },
  { x: 142, z: 720, yaw: 0.35, length: 74, width: 11, type: 'road' },
  { x: 165, z: 822, yaw: 0.08, length: 76, width: 8, type: 'rail' },
  { x: 102, z: -985, yaw: 0.14, length: 62, width: 10, type: 'road' },
]);

// Gulag spawn points (elevated arena far above skybox ceiling visually sealed inside concrete walls)
export const GULAG_ARENA_SIZE = 44;

export function getPOIById(id) {
  return POIS.find((p) => p.id === id) || POIS[0];
}

export function getNearestPOI(x, z) {
  let best = POIS[0];
  let bestD = Infinity;
  for (let i = 0; i < POIS.length; i++) {
    const p = POIS[i];
    const d = Math.hypot(x - p.x, z - p.z);
    if (d < bestD) {
      bestD = d;
      best = p;
    }
  }
  return { poi: best, dist: bestD };
}
