/* ---------------------------------------------------------------------------
 * Pure-C smoke test for the engine ABI.
 *
 * This translation unit is compiled by a C compiler, which proves
 * src/bindings/c_api.h stays valid C (no C++ syntax, no C++ headers) before
 * the Android JNI / iOS shells ever see it. It is linked against the C++
 * engine, so it also proves the symbol names are unmangled across the seam.
 * ------------------------------------------------------------------------- */
#include "bindings/c_api.h"

#include <stdio.h>

int main(void) {
    homti_engine* e = engine_create(480, 270, HOMTI_TIER_LOW);
    if (e == NULL) {
        fprintf(stderr, "engine_create failed\n");
        return 1;
    }

    /* a short deterministic headless run */
    engine_step_only(e, 120);

    homti_frame_report r;
    if (engine_frame_report(e, &r) != 0) {
        fprintf(stderr, "engine_frame_report failed\n");
        engine_destroy(e);
        return 2;
    }

    printf("c_api smoke ok  version=%s  ents=%d  hash=0x%llx  draws=%d\n",
           engine_version(),
           r.alive_entities,
           (unsigned long long)r.state_hash,
           r.draw_calls);

    engine_destroy(e);
    engine_destroy(NULL); /* must stay a no-op */

    if (r.alive_entities < 2)
        return 3;
    if (r.state_hash == 0u)
        return 4;
    return 0;
}
