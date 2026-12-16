import type { MapDefinition, RectCollider, SurfaceType } from '../core/types.ts';
import { CAR_RESTITUTION } from '../core/constants.ts';

/**
 * Generates collision AABBs for parked cars and side props from a MapDefinition.
 * Walls along +/-Z are handled analytically in BallPhysics and PlayerPhysics for max speed.
 */
export function buildMapColliders(map: MapDefinition): RectCollider[] {
  const cols: RectCollider[] = [];

  map.parkedCars.forEach((car, i) => {
    if (!car.playableObstacle) return;
    // Account for yaw (most cars parked parallel to X axis => yaw ~ ±PI/2)
    const sinY = Math.abs(Math.sin(car.yaw));
    const cosY = Math.abs(Math.cos(car.yaw));
    const halfX = (car.spec.length * sinY + car.spec.width * cosY) * 0.5;
    const halfZ = (car.spec.length * cosY + car.spec.width * sinY) * 0.5;

    cols.push({
      id: `car_${i}_${car.spec.id}`,
      minX: car.x - halfX,
      maxX: car.x + halfX,
      minZ: car.z - halfZ,
      maxZ: car.z + halfZ,
      height: car.spec.height,
      restitution: CAR_RESTITUTION,
      kind: 'car',
    });
  });

  // Street side bin & wooden crate near corners (adds authentic ricochets!)
  if (map.id === 'cite') {
    cols.push({
      id: 'bin_nw',
      minX: -18.8,
      maxX: -17.9,
      minZ: -6.9,
      maxZ: -6.1,
      height: 1.05,
      restitution: 0.65,
      kind: 'bin',
    });
    cols.push({
      id: 'crate_se',
      minX: 16.5,
      maxX: 17.5,
      minZ: 5.7,
      maxZ: 6.6,
      height: 0.65,
      restitution: 0.58,
      kind: 'crate',
    });
  }

  return cols;
}

export function surfaceAt(map: MapDefinition, x: number, z: number): SurfaceType {
  for (let i = 0; i < map.surfaceZones.length; i++) {
    const zone = map.surfaceZones[i];
    if (x >= zone.minX && x <= zone.maxX && z >= zone.minZ && z <= zone.maxZ) {
      return zone.type;
    }
  }
  return map.baseSurface;
}
