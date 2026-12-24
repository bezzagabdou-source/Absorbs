// three/tsl with its generic types erased: the runtime is dynamic and the published types reject valid scalar/vector mixes.
import * as T from 'three/tsl';
type N = any; // eslint-disable-line
const t = T as N;
export const { Fn, uniform, vec2, vec3, vec4, ivec2, float, int, texture, textureLoad, cubeTexture, uv, attribute, positionWorld, positionLocal, positionGeometry, normalWorld, normalLocal, normalMap, normalView, normalGeometry, cameraPosition, cameraViewMatrix, cameraProjectionMatrix, mix, smoothstep, clamp, max, min, dot, cross, normalize, pow, exp, sin, cos, atan, asin, fract, floor, abs, length, step, reflect, screenUV, varying, varyingProperty, select, instanceIndex, vertexIndex, pass, mrt, output, renderOutput, mod, reference, positionView, dFdx, dFdy, sign } = t as Record<string, N>;
/** a value that is the same for every object in the frame. It lives in one shared buffer; a plain uniform() would be copied again for every single draw */
export const shared = (v: N): N => (T as N).uniform(v).setGroup((T as N).renderGroup);
