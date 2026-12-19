// HOMTI deterministic size-5 football core — original C++17, no runtime dependencies.
// Build with scripts/build-homti-native.mjs (Clang -> wasm32-unknown-unknown).
// Distances: metres. Velocity: m/s. Spin: rad/s. Time: seconds.
// The JavaScript wrapper mirrors these POD layouts in src/native/NativeBallCore.js.

#define EXPORT __attribute__((visibility("default")))

namespace {

constexpr int STATE_COUNT = 16;
constexpr int CONFIG_COUNT = 28;
constexpr int EVENT_STRIDE = 8;
constexpr int MAX_EVENTS = 16;
constexpr int FLAG_GOAL = 1;
constexpr int FLAG_OUT = 2;
constexpr int FLAG_NET = 4;

// Config indices (doubles).
constexpr int C_GRAVITY = 0;
constexpr int C_AIR_DENSITY = 1;
constexpr int C_DRAG_COEFFICIENT = 2;
constexpr int C_DRAG_CALIBRATION = 3;
constexpr int C_MAGNUS_SCALE = 4;
constexpr int C_GROUND_RESTITUTION = 5;
constexpr int C_POST_RESTITUTION = 6;
constexpr int C_GRASS_FRICTION = 7;
constexpr int C_ASPHALT_FRICTION = 8;
constexpr int C_ROLLING_RESISTANCE = 9;
constexpr int C_SPIN_DAMPING = 10;
constexpr int C_MAX_SPEED = 11;
constexpr int C_HALF_WIDTH = 12;
constexpr int C_HALF_LENGTH = 13;
constexpr int C_GOAL_WIDTH = 14;
constexpr int C_GOAL_HEIGHT = 15;
constexpr int C_POST_RADIUS = 16;
constexpr int C_NET_DEPTH = 17;
constexpr int C_NET_RESTITUTION = 18;
constexpr int C_NET_DAMPING = 19;
constexpr int C_MOISTURE = 20;
constexpr int C_PREDICTION_DT = 21;
constexpr int C_LOW_SPEED_RESTITUTION = 22;
constexpr int C_SLEEP_SPEED = 23;
constexpr int C_SLEEP_SPIN = 24;
constexpr int C_SLEEP_TIME = 25;
constexpr int C_MAX_SUBSTEP_DISTANCE = 26;
constexpr int C_SPIN_DRAG = 27;

// State indices (doubles): p[0..2], previous[3..5], v[6..8], spin[9..11],
// radius[12], mass[13], flags[14], surface[15].
constexpr int S_PX = 0, S_PY = 1, S_PZ = 2;
constexpr int S_VX = 6, S_VY = 7, S_VZ = 8;
constexpr int S_SX = 9, S_SY = 10, S_SZ = 11;
constexpr int S_RADIUS = 12, S_MASS = 13, S_FLAGS = 14, S_SURFACE = 15;

// Event types and payload: [type, a, b, x, y, z, strength, extra].
constexpr int E_BOUNCE = 1, E_POST = 2, E_CROSSBAR = 3, E_GOAL = 4, E_OUT = 5, E_NET = 6;

struct Vec {
  double x, y, z;
};

Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec operator*(Vec a, double k) { return {a.x * k, a.y * k, a.z * k}; }
Vec &operator+=(Vec &a, Vec b) { a.x += b.x; a.y += b.y; a.z += b.z; return a; }
Vec &operator-=(Vec &a, Vec b) { a.x -= b.x; a.y -= b.y; a.z -= b.z; return a; }

double dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec cross(Vec a, Vec b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
double length(Vec a) { return __builtin_sqrt(dot(a, a)); }
double maximum(double a, double b) { return a > b ? a : b; }
double clamp(double value, double low, double high) {
  return value < low ? low : (value > high ? high : value);
}
int flags(double *state) { return static_cast<int>(state[S_FLAGS]); }
bool hasFlag(double *state, int flag) { return (flags(state) & flag) != 0; }
void setFlag(double *state, int flag, bool enabled) {
  int value = flags(state);
  state[S_FLAGS] = enabled ? (value | flag) : (value & ~flag);
}
Vec position(const double *state) { return {state[S_PX], state[S_PY], state[S_PZ]}; }
Vec velocity(const double *state) { return {state[S_VX], state[S_VY], state[S_VZ]}; }
Vec spin(const double *state) { return {state[S_SX], state[S_SY], state[S_SZ]}; }
void setPosition(double *state, Vec value) {
  state[S_PX] = value.x; state[S_PY] = value.y; state[S_PZ] = value.z;
}
void setVelocity(double *state, Vec value) {
  state[S_VX] = value.x; state[S_VY] = value.y; state[S_VZ] = value.z;
}
void setSpin(double *state, Vec value) {
  state[S_SX] = value.x; state[S_SY] = value.y; state[S_SZ] = value.z;
}

struct Events {
  double *data;
  int count;
};

void emit(Events &events, int type, double a, double b, Vec at, double strength = 0, double extra = 0) {
  if (events.count >= MAX_EVENTS) return;
  double *event = events.data + events.count * EVENT_STRIDE;
  event[0] = type; event[1] = a; event[2] = b;
  event[3] = at.x; event[4] = at.y; event[5] = at.z;
  event[6] = strength; event[7] = extra;
  events.count += 1;
}

struct Hit {
  bool valid = false;
  double t = 2;
  int type = 0;
  int side = 0;
  int scoringTeam = 0;
  Vec normal{0, 0, 0};
  double strength = 0;
};

void consider(Hit &best, Hit candidate, Vec v) {
  if (!candidate.valid || candidate.t < -0.000001 || candidate.t > 1.000001) return;
  candidate.t = clamp(candidate.t, 0, 1);
  // Goal crossings are notifications. Physical hits only count while closing.
  if (candidate.type != E_GOAL && dot(v, candidate.normal) >= -0.000001) return;
  if (!best.valid || candidate.t < best.t) best = candidate;
}

// Swept point versus a circle in two coordinates. This is the exact quadratic
// time of impact for a sphere against an infinite cylinder; cap checks are done
// by the caller. Returns false when there is no closing impact in [0, 1].
bool sweptCircle(double a0, double b0, double da, double db,
                 double centerA, double centerB, double radius,
                 double &t, double &na, double &nb) {
  const double oa = a0 - centerA, ob = b0 - centerB;
  const double aa = da * da + db * db;
  if (aa < 1e-12) return false;
  const double bb = 2 * (oa * da + ob * db);
  const double cc = oa * oa + ob * ob - radius * radius;
  if (cc <= 0) {
    // Already touching/overlapping: collide now only when moving deeper in.
    // Selecting the quadratic exit root here would tunnel through the post.
    const double magnitude = __builtin_sqrt(oa * oa + ob * ob);
    if (magnitude < 1e-9) { na = 0; nb = 1; } else { na = oa / magnitude; nb = ob / magnitude; }
    if (oa * da + ob * db >= 0) return false;
    t = 0;
    return true;
  }
  const double discriminant = bb * bb - 4 * aa * cc;
  if (discriminant < 0) return false;
  const double root = __builtin_sqrt(discriminant);
  const double candidate = (-bb - root) / (2 * aa);
  if (candidate < -0.000001 || candidate > 1.000001) return false;
  t = clamp(candidate, 0, 1);
  na = a0 + da * t - centerA;
  nb = b0 + db * t - centerB;
  const double magnitude = __builtin_sqrt(na * na + nb * nb);
  if (magnitude < 1e-9) { na = 0; nb = 1; } else { na /= magnitude; nb /= magnitude; }
  return true;
}

Vec acceleration(Vec v, Vec omega, const double *state, const double *config) {
  const double radius = state[S_RADIUS];
  const double mass = state[S_MASS] > 0.0001 ? state[S_MASS] : 0.43;
  const double area = 3.14159265358979323846 * radius * radius;
  // Quadratic drag: Fd = 1/2 rho Cd A v^2; divide by mass for acceleration.
  const double dragK = 0.5 * config[C_AIR_DENSITY] * config[C_DRAG_COEFFICIENT]
    * area / mass * config[C_DRAG_CALIBRATION];
  Vec result = v * (-dragK * length(v));
  result += cross(omega, v) * config[C_MAGNUS_SCALE];
  // Backspin/topspin also changes the boundary layer and therefore drag. This
  // bounded term is deterministic and uses the signed spin around the X axis.
  const double spinDrag = config[C_SPIN_DRAG] * __builtin_fabs(omega.x);
  result.x -= v.x * spinDrag;
  result.z -= v.z * spinDrag;
  result.y -= config[C_GRAVITY];
  return result;
}

void capSpeed(double *state, const double *config) {
  Vec v = velocity(state);
  const double speed = length(v);
  const double maximum = config[C_MAX_SPEED];
  if (speed > maximum && speed > 0) setVelocity(state, v * (maximum / speed));
}

void goalHit(const double *state, const double *config, Vec p, Vec d, int side, Hit &best, Vec v) {
  if (hasFlag(const_cast<double *>(state), FLAG_GOAL)) return;
  const double plane = side * config[C_HALF_LENGTH];
  if (__builtin_fabs(d.z) < 1e-10) return;
  const double t = (plane - p.z) / d.z;
  if (t < 0 || t > 1) return;
  // Do not detect the same plane when moving away from it.
  if ((side > 0 && d.z <= 0) || (side < 0 && d.z >= 0)) return;
  const double x = p.x + d.x * t;
  const double y = p.y + d.y * t;
  const double radius = state[S_RADIUS];
  if (__builtin_fabs(x) >= config[C_GOAL_WIDTH] * 0.5 - radius * 0.25) return;
  if (y < 0 || y >= config[C_GOAL_HEIGHT] - radius * 0.2) return;
  Hit hit;
  hit.valid = true; hit.t = t; hit.type = E_GOAL; hit.side = side;
  hit.scoringTeam = side > 0 ? 0 : 1;
  consider(best, hit, v);
}

void frameHits(const double *state, const double *config, Vec p, Vec d, Hit &best, Vec v) {
  const double radius = state[S_RADIUS] + config[C_POST_RADIUS];
  for (int sideIndex = 0; sideIndex < 2; ++sideIndex) {
    const int side = sideIndex == 0 ? -1 : 1;
    const double z = side * config[C_HALF_LENGTH];
    for (int postIndex = 0; postIndex < 2; ++postIndex) {
      const int postSide = postIndex == 0 ? -1 : 1;
      const double x = postSide * config[C_GOAL_WIDTH] * 0.5;
      double t, nx, nz;
      if (sweptCircle(p.x, p.z, d.x, d.z, x, z, radius, t, nx, nz)) {
        const double y = p.y + d.y * t;
        if (y >= 0 && y <= config[C_GOAL_HEIGHT]) {
          Hit hit; hit.valid = true; hit.t = t; hit.type = E_POST; hit.side = side;
          hit.normal = {nx, 0, nz}; hit.strength = -dot(v, hit.normal);
          consider(best, hit, v);
        }
      }
    }
    double t, ny, nz;
    if (sweptCircle(p.y, p.z, d.y, d.z,
                    config[C_GOAL_HEIGHT], z, radius, t, ny, nz)) {
      const double x = p.x + d.x * t;
      if (__builtin_fabs(x) <= config[C_GOAL_WIDTH] * 0.5) {
        Hit hit; hit.valid = true; hit.t = t; hit.type = E_CROSSBAR; hit.side = side;
        hit.normal = {0, ny, nz}; hit.strength = -dot(v, hit.normal);
        consider(best, hit, v);
      }
    }
  }
}

void netHits(const double *state, const double *config, Vec p, Vec d, Hit &best, Vec v) {
  const double halfGoal = config[C_GOAL_WIDTH] * 0.5;
  for (int sideIndex = 0; sideIndex < 2; ++sideIndex) {
    const int side = sideIndex == 0 ? -1 : 1;
    const double goalLine = side * config[C_HALF_LENGTH];
    const double back = side * (config[C_HALF_LENGTH] + config[C_NET_DEPTH]);
    if (__builtin_fabs(d.z) > 1e-10) {
      const double t = (back - p.z) / d.z;
      if (t >= 0 && t <= 1 && ((side > 0 && d.z > 0) || (side < 0 && d.z < 0))) {
        const double x = p.x + d.x * t, y = p.y + d.y * t;
        if (__builtin_fabs(x) <= halfGoal && y >= 0 && y <= config[C_GOAL_HEIGHT]) {
          Hit hit; hit.valid = true; hit.t = t; hit.type = E_NET; hit.side = side;
          hit.normal = {0, 0, -static_cast<double>(side)};
          hit.strength = -dot(v, hit.normal); consider(best, hit, v);
        }
      }
    }
    for (int panelIndex = 0; panelIndex < 2; ++panelIndex) {
      const int panel = panelIndex == 0 ? -1 : 1;
      const double xPlane = panel * halfGoal;
      if (__builtin_fabs(d.x) < 1e-10) continue;
      const double t = (xPlane - p.x) / d.x;
      if (t < 0 || t > 1) continue;
      const double z = p.z + d.z * t, y = p.y + d.y * t;
      const double lowZ = side < 0 ? back : goalLine;
      const double highZ = side < 0 ? goalLine : back;
      if (z >= lowZ && z <= highZ && y >= 0 && y <= config[C_GOAL_HEIGHT]) {
        Hit hit; hit.valid = true; hit.t = t; hit.type = E_NET; hit.side = side;
        hit.normal = {-static_cast<double>(panel), 0, 0};
        hit.strength = -dot(v, hit.normal); consider(best, hit, v);
      }
    }
  }
}

void groundHit(const double *state, Vec p, Vec d, Hit &best, Vec v) {
  const double radius = state[S_RADIUS];
  if (d.y >= 0) return;
  // Contact at the start of a substep is a valid t=0 impact. Ignoring it would
  // leave a downward velocity below the clamped floor on the next substep.
  const double t = p.y <= radius ? 0 : (radius - p.y) / d.y;
  if (t < 0 || t > 1) return;
  Hit hit; hit.valid = true; hit.t = t; hit.type = E_BOUNCE; hit.normal = {0, 1, 0};
  hit.strength = -v.y; consider(best, hit, v);
}

void applyRollingFriction(double *state, const double *config, double dt) {
  Vec p = position(state), v = velocity(state);
  if (p.y > state[S_RADIUS] + 0.001 || __builtin_fabs(v.y) >= 0.72) return;
  const bool turf = __builtin_fabs(p.x) <= config[C_HALF_WIDTH]
    && __builtin_fabs(p.z) <= config[C_HALF_LENGTH];
  double friction = turf ? config[C_GRASS_FRICTION] : config[C_ASPHALT_FRICTION];
  if (turf) friction *= 1 + config[C_MOISTURE] * 0.25;
  state[S_SURFACE] = turf ? 1 : 2;
  double factor = 1 / (1 + friction * dt); // stable exponential approximation
  v.x *= factor; v.z *= factor;
  const double horizontal = __builtin_sqrt(v.x * v.x + v.z * v.z);
  if (horizontal > 0) {
    const double reduced = maximum(0.0, horizontal - config[C_ROLLING_RESISTANCE] * dt);
    const double scale = horizontal > 0.00001 ? reduced / horizontal : 0;
    v.x *= scale; v.z *= scale;
  }
  if (__builtin_sqrt(v.x * v.x + v.z * v.z) < config[C_SLEEP_SPEED]) { v.x = 0; v.z = 0; }
  setVelocity(state, v);
  Vec omega = spin(state);
  omega.y *= 1 / (1 + 1.8 * dt);
  setSpin(state, omega);
}

void predictionGround(double *state, const double *config, double dt) {
  // Prediction uses the same turf contact response as the live integrator,
  // without emitting events or changing the real match state.
  Vec p = position(state), v = velocity(state);
  const double radius = state[S_RADIUS];
  if (p.y < radius) {
    p.y = radius;
    if (v.y < 0) {
      const double impact = -v.y;
      const double restitution = config[C_GROUND_RESTITUTION]
        * (config[C_LOW_SPEED_RESTITUTION] + (1 - config[C_LOW_SPEED_RESTITUTION]) * clamp(impact / 4.0, 0.0, 1.0));
      v.y = impact > 0.72 ? impact * restitution : 0;
    }
    setPosition(state, p);
    setVelocity(state, v);
  }
  applyRollingFriction(state, config, dt);
}

void sweep(double *state, const double *config, double dt, Events &events) {
  Vec p = position(state);
  Vec v = velocity(state);
  double remaining = 1;
  // A bounded impact loop handles goal notification followed by a net impact,
  // or a post ricochet followed by the ground, without tunnelling.
  for (int iteration = 0; iteration < 8 && remaining > 0.0000001; ++iteration) {
    const Vec d = v * (dt * remaining);
    Hit best;
    groundHit(state, p, d, best, v);
    frameHits(state, config, p, d, best, v);
    netHits(state, config, p, d, best, v);
    goalHit(state, config, p, d, -1, best, v);
    goalHit(state, config, p, d, 1, best, v);
    if (!best.valid) {
      p += d;
      remaining = 0;
      break;
    }
    p += d * best.t;
    remaining *= 1 - best.t;
    if (best.type == E_GOAL) {
      setFlag(state, FLAG_GOAL, true);
      emit(events, E_GOAL, best.scoringTeam, best.side, p);
      continue;
    }
    const double impact = -dot(v, best.normal);
    if (best.type == E_BOUNCE) {
      p.y = state[S_RADIUS];
      if (v.y < 0) {
        const double restitution = config[C_GROUND_RESTITUTION]
          * (config[C_LOW_SPEED_RESTITUTION] + (1 - config[C_LOW_SPEED_RESTITUTION]) * clamp(impact / 4.0, 0.0, 1.0));
        v.y = -v.y * restitution;
      }
      if (v.y < 0.72) v.y = 0;
      if (impact > 2.2) emit(events, E_BOUNCE, 0, 0, p, impact);
    } else if (best.type == E_NET) {
      const double normalVelocity = dot(v, best.normal);
      v -= best.normal * ((1 + config[C_NET_RESTITUTION]) * normalVelocity);
      v = v * config[C_NET_DAMPING];
      setFlag(state, FLAG_NET, true);
      emit(events, E_NET, best.side, 0, p, impact);
    } else {
      const double normalVelocity = dot(v, best.normal);
      v -= best.normal * ((1 + config[C_POST_RESTITUTION]) * normalVelocity);
      v = v * 0.88;
      Vec omega = spin(state);
      omega += cross(best.normal, v) * 0.08;
      setSpin(state, omega);
      emit(events, best.type, best.side, 0, p, impact);
    }
    p += best.normal * 0.0005;
    setPosition(state, p);
    setVelocity(state, v);
  }
  setPosition(state, p);
  setVelocity(state, v);
}

void checkOut(double *state, const double *config, Events &events) {
  const Vec p = position(state);
  const bool inPocket = __builtin_fabs(p.z) > config[C_HALF_LENGTH]
    && __builtin_fabs(p.z) <= config[C_HALF_LENGTH] + config[C_NET_DEPTH] + 0.1
    && __builtin_fabs(p.x) < config[C_GOAL_WIDTH] * 0.5
    && p.y < config[C_GOAL_HEIGHT];
  setFlag(state, FLAG_NET, inPocket);
  if (hasFlag(state, FLAG_OUT) || hasFlag(state, FLAG_GOAL)) return;
  const double radius = state[S_RADIUS] > 0 ? state[S_RADIUS] : 0.11;
  const bool outX = __builtin_fabs(p.x) > config[C_HALF_WIDTH] + radius;
  const bool outZ = __builtin_fabs(p.z) > config[C_HALF_LENGTH] + radius && !inPocket;
  if (outX || outZ) {
    setFlag(state, FLAG_OUT, true);
    emit(events, E_OUT, outX ? 1 : 0, outZ ? 1 : 0, p);
  }
}

} // namespace

extern "C" {

EXPORT int homti_version() { return 20261218; }

EXPORT void homti_reset(double *state, double x, double z) {
  const double radius = state[S_RADIUS] > 0 ? state[S_RADIUS] : 0.11;
  const double mass = state[S_MASS] > 0 ? state[S_MASS] : 0.43;
  for (int i = 0; i < STATE_COUNT; ++i) state[i] = 0;
  state[S_PX] = x; state[S_PY] = radius; state[S_PZ] = z;
  state[3] = x; state[4] = radius; state[5] = z;
  state[S_RADIUS] = radius; state[S_MASS] = mass;
  state[S_SURFACE] = 1; // reset spots are on the playing surface; JS refines outside turf
}

EXPORT void homti_kick(double *state, double dx, double dz, double speed,
                       double loft, double curve, double backspin, double maxSpeed) {
  double magnitude = __builtin_sqrt(dx * dx + dz * dz);
  if (magnitude < 0.0001) { dx = 0; dz = 1; magnitude = 1; }
  dx /= magnitude; dz /= magnitude;
  speed = clamp(speed, 0, maxSpeed);
  setVelocity(state, {dx * speed, maximum(0.0, loft), dz * speed});
  setSpin(state, {backspin, curve * 18, -curve * 5});
  state[S_FLAGS] = 0;
}

EXPORT int homti_step(double *state, const double *config, double dt, double *eventData) {
  Events events{eventData, 0};
  if (dt <= 0 || dt > 0.1) return 0;
  const Vec p = position(state);
  state[3] = p.x; state[4] = p.y; state[5] = p.z;
  const double radius = state[S_RADIUS];
  const double distance = length(velocity(state)) * dt;
  int substeps = static_cast<int>(__builtin_ceil(distance / maximum(0.01, config[C_MAX_SUBSTEP_DISTANCE])));
  const int timeSubsteps = static_cast<int>(__builtin_ceil(dt * 240));
  if (substeps < timeSubsteps) substeps = timeSubsteps;
  substeps = clamp(substeps, 1, 64);
  const double h = dt / substeps;
  for (int i = 0; i < substeps; ++i) {
    Vec v = velocity(state), omega = spin(state);
    v += acceleration(v, omega, state, config) * h;
    setVelocity(state, v);
    capSpeed(state, config);
    omega = omega * (1 / (1 + config[C_SPIN_DAMPING] * h));
    setSpin(state, omega);
    sweep(state, config, h, events);
    applyRollingFriction(state, config, h);
    if (position(state).y < radius) {
      Vec corrected = position(state); corrected.y = radius; setPosition(state, corrected);
    }
  }
  // Remove the tiny gravity residual left by the final substep at rest. Without
  // this clamp a sleeping ball can show a visible 120 Hz vertical jitter.
  Vec restingPosition = position(state);
  Vec restingVelocity = velocity(state);
  if (restingPosition.y <= radius + 0.001 && __builtin_fabs(restingVelocity.y) < 0.72) {
    restingPosition.y = radius;
    restingVelocity.y = 0;
    setPosition(state, restingPosition);
    setVelocity(state, restingVelocity);
  }
  checkOut(state, config, events);
  return events.count;
}

EXPORT void homti_predict(const double *state, const double *config, double time, double *out) {
  double local[STATE_COUNT];
  for (int i = 0; i < STATE_COUNT; ++i) local[i] = state[i];
  const double dt = config[C_PREDICTION_DT] > 0.0001 ? config[C_PREDICTION_DT] : 1.0 / 120.0;
  int steps = static_cast<int>(__builtin_ceil(maximum(0.0, time) / dt));
  steps = clamp(steps, 0, 720);
  const double actualDt = steps > 0 ? time / steps : 0;
  for (int i = 0; i < steps; ++i) {
    Vec v = velocity(local), omega = spin(local);
    v += acceleration(v, omega, local, config) * actualDt;
    setVelocity(local, v); capSpeed(local, config);
    setPosition(local, position(local) + v * actualDt);
    setSpin(local, omega * (1 / (1 + config[C_SPIN_DAMPING] * actualDt)));
    predictionGround(local, config, actualDt);
  }
  const Vec p = position(local);
  out[0] = p.x; out[1] = maximum(local[S_RADIUS], p.y); out[2] = p.z;
}

EXPORT double homti_goal_intersection(const double *state, const double *config,
                                      double goalZ, double maxTime, double *out) {
  double local[STATE_COUNT];
  for (int i = 0; i < STATE_COUNT; ++i) local[i] = state[i];
  const double dt = config[C_PREDICTION_DT] > 0.0001 ? config[C_PREDICTION_DT] : 1.0 / 120.0;
  const int steps = clamp(static_cast<int>(__builtin_ceil(maxTime / dt)), 1, 720);
  Vec previous = position(local);
  for (int i = 0; i < steps; ++i) {
    Vec v = velocity(local), omega = spin(local);
    v += acceleration(v, omega, local, config) * dt;
    setVelocity(local, v); capSpeed(local, config);
    Vec next = previous + v * dt;
    setPosition(local, next);
    setSpin(local, omega * (1 / (1 + config[C_SPIN_DAMPING] * dt)));
    if ((previous.z - goalZ) * (next.z - goalZ) <= 0 && __builtin_fabs(next.z - previous.z) > 1e-10) {
      const double t = clamp((goalZ - previous.z) / (next.z - previous.z), 0, 1);
      const Vec hit = previous + (next - previous) * t;
      // The live ball collides continuously with turf. A long-range keeper
      // estimate clamps a below-ground crossing to the playing surface rather
      // than reporting an impossible negative-height low ball.
      out[0] = hit.x; out[1] = maximum(local[S_RADIUS], hit.y); out[2] = goalZ;
      return (i + t) * dt;
    }
    predictionGround(local, config, dt);
    previous = position(local);
  }
  out[0] = out[1] = out[2] = 0;
  return -1;
}

} // extern "C"
