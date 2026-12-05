#!/usr/bin/env node
/**
 * Emits a tiny base64 thumbnail of a PNG so build agents / CI logs can "see"
 * a screenshot without downloading artifacts (artifact endpoints are often
 * blocked by sandbox network policy).
 *
 * Writes a self-contained HTML <img> data URI to stdout, wrapped in a fenced
 * block so it survives GitHub's commit-comment markdown.
 */
import { readFileSync } from 'node:fs';
import zlib from 'node:zlib';

function readPNG(file) {
  const buf = readFileSync(file);
  let pos = 8;
  let width = 0;
  let height = 0;
  let bitDepth = 8;
  let colorType = 6;
  const idat = [];
  while (pos < buf.length) {
    const len = buf.readUInt32BE(pos);
    const type = buf.toString('ascii', pos + 4, pos + 8);
    const data = buf.subarray(pos + 8, pos + 8 + len);
    if (type === 'IHDR') {
      width = data.readUInt32BE(0);
      height = data.readUInt32BE(4);
      bitDepth = data[8];
      colorType = data[9];
    } else if (type === 'IDAT') idat.push(data);
    else if (type === 'IEND') break;
    pos += 12 + len;
  }
  const raw = zlib.inflateSync(Buffer.concat(idat));
  return { width, height, bitDepth, colorType, raw };
}

/** Minimal PNG pixel reader (8-bit, colour types 2 and 6, no interlace). */
function decode(png) {
  const { width, height, raw, colorType } = png;
  const bpp = colorType === 6 ? 4 : 3;
  const stride = width * bpp;
  const out = Buffer.alloc(width * height * 4);
  const prev = Buffer.alloc(stride);
  let p = 0;
  for (let y = 0; y < height; y++) {
    const filter = raw[p++];
    const line = Buffer.from(raw.subarray(p, p + stride));
    p += stride;
    for (let x = 0; x < stride; x++) {
      const a = x >= bpp ? line[x - bpp] : 0;
      const b = prev[x];
      const c = x >= bpp ? prev[x - bpp] : 0;
      let v = line[x];
      switch (filter) {
        case 1: v += a; break;
        case 2: v += b; break;
        case 3: v += (a + b) >> 1; break;
        case 4: {
          const pa = Math.abs(b - c);
          const pb = Math.abs(a - c);
          const pc = Math.abs(a + b - 2 * c);
          v += pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
          break;
        }
        default: break;
      }
      line[x] = v & 0xff;
    }
    for (let x = 0; x < width; x++) {
      const i = (y * width + x) * 4;
      out[i] = line[x * bpp];
      out[i + 1] = line[x * bpp + 1];
      out[i + 2] = line[x * bpp + 2];
      out[i + 3] = bpp === 4 ? line[x * bpp + 3] : 255;
    }
    line.copy(prev);
  }
  return { width, height, rgba: out };
}

function boxDownscale(img, targetW) {
  const scale = Math.max(1, Math.round(img.width / targetW));
  const w = Math.floor(img.width / scale);
  const h = Math.floor(img.height / scale);
  const out = Buffer.alloc(w * h * 4);
  for (let y = 0; y < h; y++) {
    for (let x = 0; x < w; x++) {
      let r = 0, g = 0, b = 0, a = 0, n = 0;
      for (let dy = 0; dy < scale; dy++) {
        for (let dx = 0; dx < scale; dx++) {
          const i = ((y * scale + dy) * img.width + (x * scale + dx)) * 4;
          r += img.rgba[i];
          g += img.rgba[i + 1];
          b += img.rgba[i + 2];
          a += img.rgba[i + 3];
          n++;
        }
      }
      const o = (y * w + x) * 4;
      out[o] = r / n;
      out[o + 1] = g / n;
      out[o + 2] = b / n;
      out[o + 3] = a / n;
    }
  }
  return { width: w, height: h, rgba: out };
}

/** Re-encode as a JPEG-ish quality PNG (still PNG, small). */
function encode(img) {
  const { width, height, rgba } = img;
  const stride = width * 3 + 1;
  const raw = Buffer.alloc(stride * height);
  for (let y = 0; y < height; y++) {
    raw[y * stride] = 0;
    for (let x = 0; x < width; x++) {
      const i = (y * width + x) * 4;
      // posterize slightly to shrink the deflate stream
      raw[y * stride + 1 + x * 3] = rgba[i] & 0xf8;
      raw[y * stride + 2 + x * 3] = rgba[i + 1] & 0xf8;
      raw[y * stride + 3 + x * 3] = rgba[i + 2] & 0xf8;
    }
  }
  const idat = zlib.deflateSync(raw, { level: 9 });
  const chunks = [Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a])];
  let table = null;
  const crc32 = (buf) => {
    if (!table) {
      table = new Int32Array(256);
      for (let n = 0; n < 256; n++) {
        let c = n;
        for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
        table[n] = c;
      }
    }
    let c = -1;
    for (let i = 0; i < buf.length; i++) c = table[(c ^ buf[i]) & 0xff] ^ (c >>> 8);
    return (c ^ -1) >>> 0;
  };
  const chunk = (type, data) => {
    const len = Buffer.alloc(4);
    len.writeUInt32BE(data.length);
    const body = Buffer.concat([Buffer.from(type, 'ascii'), data]);
    const crc = Buffer.alloc(4);
    crc.writeUInt32BE(crc32(body));
    return Buffer.concat([len, body, crc]);
  };
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(width, 0);
  ihdr.writeUInt32BE(height, 4);
  ihdr[8] = 8;
  ihdr[9] = 2;
  chunks.push(chunk('IHDR', ihdr), chunk('IDAT', idat), chunk('IEND', Buffer.alloc(0)));
  return Buffer.concat(chunks);
}

const files = process.argv.slice(2);
const MAX_W = Number(process.env.THUMB_W || 360);
for (const f of files) {
  try {
    const img = decode(readPNG(f));
    const small = boxDownscale(img, MAX_W);
    const png = encode(small);
    const b64 = png.toString('base64');
    console.log(`#### ${f} (${img.width}×${img.height} → ${small.width}×${small.height}, ${(b64.length / 1024).toFixed(0)} kB)`);
    console.log(`![${f}](data:image/png;base64,${b64})`);
    console.log('');
  } catch (e) {
    console.log(`${f}: thumbnail failed ${e.message}`);
  }
}
