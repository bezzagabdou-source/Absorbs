/**
 * Shareable goal replay clip exporter:
 * Records a short canvas clip (WebM) when MediaRecorder is available,
 * and falls back cleanly to downloading a crisp PNG highlight snapshot.
 */
export async function exportCanvasClip(
  canvas: HTMLCanvasElement,
  durationMs = 2400
): Promise<'webm' | 'png' | 'unsupported'> {
  if (typeof window === 'undefined' || !canvas) return 'unsupported';

  // Prefer crisp WebM capture if supported
  if (typeof MediaRecorder !== 'undefined' && typeof canvas.captureStream === 'function') {
    try {
      const mime = MediaRecorder.isTypeSupported('video/webm;codecs=vp9')
        ? 'video/webm;codecs=vp9'
        : MediaRecorder.isTypeSupported('video/webm')
        ? 'video/webm'
        : '';
      if (mime) {
        const stream = canvas.captureStream(30);
        const rec = new MediaRecorder(stream, { mimeType: mime, videoBitsPerSecond: 2_500_000 });
        const chunks: Blob[] = [];
        const done = new Promise<Blob>((resolve) => {
          rec.ondataavailable = (e) => {
            if (e.data && e.data.size > 0) chunks.push(e.data);
          };
          rec.onstop = () => resolve(new Blob(chunks, { type: mime }));
        });
        rec.start();
        await new Promise((r) => setTimeout(r, durationMs));
        rec.stop();
        const blob = await done;
        const url = URL.createObjectURL(blob);
        triggerDownload(url, `homti-foot-goal-${Date.now()}.webm`);
        setTimeout(() => URL.revokeObjectURL(url), 4000);
        return 'webm';
      }
    } catch {
      // Fall back to PNG snapshot
    }
  }

  try {
    const dataUrl = canvas.toDataURL('image/png');
    triggerDownload(dataUrl, `homti-foot-goal-${Date.now()}.png`);
    return 'png';
  } catch {
    return 'unsupported';
  }
}

function triggerDownload(href: string, filename: string): void {
  const a = document.createElement('a');
  a.href = href;
  a.download = filename;
  document.body.appendChild(a);
  a.click();
  document.body.removeChild(a);
}
