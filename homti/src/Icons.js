/** Inline, original SVG icons. No font, network request or emoji dependency. */
export function icon(name, className = '') {
  const safeName = String(name).replace(/[^a-z0-9-]/gi, '');
  const safeClass = String(className).replace(/[^a-z0-9_ -]/gi, '');
  return `<svg class="ui-icon ${safeClass}" viewBox="0 0 24 24" aria-hidden="true" focusable="false"><use href="#i-${safeName}"></use></svg>`;
}
