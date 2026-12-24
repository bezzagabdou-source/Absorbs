# GHASAQ, second edition

The same game as `../ghasaq` with the same car shapes, but without real car names, badges, lettering or photographs. `../ghasaq` is the edition with the real cars; nothing here changes it, and it keeps its own Vercel project and domain.

- `names.mjs`: the id and name of every car in this edition, and the list of words the build refuses to publish.
- `vite.config.mjs`: builds `../ghasaq`, renames the cars, swaps in the files below, writes `credits.html` from `../ghasaq/CREDITS.md`.
- `models/cars/`: the cars without badges, written by `../ghasaq/scripts/debadge.mjs`. Run it again after a car in `../ghasaq/public/models/cars` changes.
- `ui/`: garage pictures of those cars, and one mission picture.

`npm ci --prefix ../ghasaq && npm run build` writes `dist/`. If the build stops with "real names are left", a new name or file has to be added to `names.mjs`.

Removing names and badges lowers the legal risk. It is not a permission: the shape of a famous car can be protected too.
