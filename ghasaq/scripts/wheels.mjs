// Cars whose steering wheel is one piece with the cabin: its centre, slope and radius, measured on the mesh. Run after a rebuild of these cars; CarModel.carve() cuts the wheel out so it can turn under the hands.
import fs from 'fs'; const F = 'public/models/cars.json', M = JSON.parse(fs.readFileSync(F));
const W = {
  golf8: [[0.365, 0.923, 0.3], 0.35, 0.178],
  golf2: [[0.39, 0.807, 0.535], 0.29, 0.182],
  r208: [[0.39, 0.881, 0.312], 0.27, 0.186],
  countach: [[0.345, 0.776, 0.255], 0.35, 0.157],
  gt86: [[0.356, 0.815, 0.2], 0.32, 0.152],
  leon: [[0.362, 0.817, 0.551], 0.19, 0.184],
  p911: [[0.347, 0.862, 0.222], 0.42, 0.175],
  p930: [[0.296, 0.768, 0.297], 0.42, 0.18],
  z: [[0.38, 0.88, 0.16], 0.42, 0.18],
  m3e30: [[0.3, 0.81, 0.39], 0.49, 0.169],
  m3e46: [[0.34, 0.87, 0.37], 0.46, 0.178],
  prado: [[0.38, 1.22, 0.5], 0.19, 0.16]
};
for (const [id, [at, tilt, r]] of Object.entries(W)) Object.assign(M[id], { steer: at, steerTilt: tilt, steerR: r }); fs.writeFileSync(F, JSON.stringify(M));
