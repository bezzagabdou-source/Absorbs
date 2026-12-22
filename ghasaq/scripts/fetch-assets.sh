#!/bin/bash
# Downloads the raw third-party sources used by scripts/build-*.mjs, pinned to the exact commits
# they were taken from. Usage: bash scripts/fetch-assets.sh [name ...]   (default: everything)
# Target folder: $ASSET_SRC (default: <this package>/.assets/src, git-ignored). Needs git and about 3 GB free.
set -euo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
SRC="${ASSET_SRC:-$here/.assets/src}"; REPOS="${ASSET_REPOS:-$(dirname "$SRC")/repos}"
mkdir -p "$SRC" "$REPOS"
want=" $* "; failed=()
get() { # name  owner/repo  commit  path
  local n=$1 r=$2 c=$3 p=$4 d="$REPOS/${2//\//_}"
  [ "$want" = "  " ] || [[ "$want" == *" $n "* ]] || return 0
  [ -e "$SRC/$n/.ok" ] && return 0
  if [ ! -d "$d/.git" ]; then git init -q "$d"; git -C "$d" remote add origin "https://github.com/$r"; git -C "$d" config core.longpaths true; git -C "$d" config gc.auto 0; fi
  if git -C "$d" fetch -q --depth 1 --filter=blob:none origin "$c" && GIT_LFS_SKIP_SMUDGE=1 git -C "$d" checkout -q "$c" -- "$p"; then
    mkdir -p "$SRC/$n"; if [ -d "$d/$p" ]; then cp -r "$d/$p/." "$SRC/$n/"; else cp "$d/$p" "$SRC/$n/"; fi
    touch "$SRC/$n/.ok"; echo "ok      $n"
  else failed+=("$n ($r)"); echo "FAILED  $n  https://github.com/$r  $p"; fi
}
get b_atlanta   sidan54/ArchViz                                 4c82edfdfba796626d0f9662f69a6d660478e83c "public/models/office_building"
get b_vertascan wallX/ISEP-LEI-LAPR5                            dda1b49c5401b9b8a574a8aead1fcc929762f79c "threejs/test/imports/skyscraper_tower"
get b_eco       zxh19890103/unveil-landing                      e4f2fe88ff835d975e9ff09dd2b5d0ca2c9f5d71 "quickdemo/harbor3d/eco_tower"
get b_apt2      zxh19890103/unveil-landing                      e4f2fe88ff835d975e9ff09dd2b5d0ca2c9f5d71 "quickdemo/harbor3d/residential_complex_modern_apartment_building"
get b_zig       Kryangt/kryant_home                             57be7b8b79be21672dceea5eae201b913f5ee217 "Object/Building2"
get b_marina    tunan0126/ParadiseHotel                         32fe19225995e59a339a7f5b0ab8ebcead3bc0d8 "models/skyscraper"
get b_apt1      dabek782/City-in-three.js                       010766ced98d7fc40851f0c99a1062fa1cafa52f "city3d/models/apartment"
get b_oct       jiawanlong/Cesium-Examples                      cc71b8af7297b931f612827d26178dd18eb2e5f8 "examples/cesiumEx/gis-scene-sh/Static/data/building_-_octagonal_-_shiny"
get b_bev       jiawanlong/Cesium-Examples                      cc71b8af7297b931f612827d26178dd18eb2e5f8 "examples/cesiumEx/gis-scene-sh/Static/data/building_-_beveled_corners_-_shiny"
get b_brown     abd0175149-droid/new-mafia                      3157edfa7b0ff13108928b8137e0884e8432554d "frontend/public/3d/sketchfab/brownstone"
get h_v1        tharunraju1234/trail                            a9c084ecdbe60ef0c06b5ae47eb7760938e89774 "modern_luxury_villa_house_building_home"
get h_v4        tharunraju1234/trail                            a9c084ecdbe60ef0c06b5ae47eb7760938e89774 "new housw"
get h_v2        Daylun-Housing/DAYLUN                           5d3874a482d99ef46715833c55990792fba5b6df "public/models/house3"
get h_v3        Daylun-Housing/DAYLUN                           5d3874a482d99ef46715833c55990792fba5b6df "public/models/house2"
get jdm99       AutoLNK/3dmodels                                ad02d4b1063f77353d5487308f5a3ac423e70162 "jdm_sport_99_-_low_poly_model"
get carconcept  KhronosGroup/glTF-Sample-Assets                 6927e3f720516e33929f0361d564a2c075f4b3d2 "Models/CarConcept/glTF-Binary"
get city        raisimTech/raisim2Lib                           de13cf3b3ee326e66087b96780ed0378f4601a61 "rsc/city"
get forest      raisimTech/raisim2Lib                           de13cf3b3ee326e66087b96780ed0378f4601a61 "rsc/forest"
get suburbia    Ddenbror97/pvp-arena                            2b39bab27baff5865a72f77f3fb3f65bfd43eca6 "art/blender/suburbia/source"
get props       simcruisegame/osds                              f50ffb748bf688f6099b7c049540da77bfba7d83 "data/art/props"
get t_palm4     Yechuanjie/xiaomi-su7                           f91208a50cd686cf66fb29df2b40841c20fbbf0f "public/models/palm_tree"
get t_palm10    dji381/kamehouse                                0907c9611956f645a730ed818334aeef65898e7b "static/models/palm"
get t_realistic ninjavue/testdashboard                          c3a9ca3d40c5e545ba2afda531d9ce793bc446f4 "public/models/realistic_tree"
get t_real2     Patrick-Mayer/Escape-Room                       70664520475fdeac3cabf104cc0a4d7833738210 "Models/nature/realistic_tree_2_free"
get p_tl2       maxhanna/BugHosted                              67a8524df11872be7a258b6221375e04a3febe01 "maxhanna.client/src/assets/grandtheft/trafficLight"
get p_double    abdul-moominis-haq/Virtual_Village-with-Aframe  2aeacfd91adc6bd010efa39c949a2fec3e47786a "Models/double_guy_arm_light_pole_1"
get p_bill      Awu1227/3d_stock                                56f4402a37ce3b42ff78216850e44af001b4dc08 "public/models/billboard"
get p_busstop   Graphic-task-22/220812032-                      d4a3e0fd06091b97e5cd3f08a083d4cf11178a6d "Big task/public/assets/GLTF/bus_stop"
get nathan      LaurenBerrys/nestjs-ts-vue3-vite                67456db0c88cfe11329cad2cfd0c69efa66b22e4 "NvapNaive/public/static/obj/nathan_animated_003_-_walking_3d_man"
get sophia      Badmiaoo/TutoPhoto                              126fc464893792437995d72637910402568c5041 "app/public/scenes/parc/sophia_animated_003"
get eric        Badmiaoo/TutoPhoto                              126fc464893792437995d72637910402568c5041 "app/public/scenes/parc/eric_rigged_001"
get graffiti    my-pwa-apps/VRCLUB-2                            9b04057ff73d09d5f52af65ab3dd437c3d2065a3 "textures/graffiti"
get sk_be       FahadHameed89/GodotPlayground3D                 ee7d12bf857f4a5ceaa87c531ee20dd0fda44834 "assets/hdris/belfast_sunset_puresky_2k.hdr"
get sk_ni       joshuaas5/cronicas-de-aetheria                  a4a774e6e5041c955764bc0d8527f8293799efe4 "assets/hdri/qwantani_night_puresky.hdr"
get a_eng       gittizen/Klecmania                              ba64593909211b9a6f3284457a4b8af63c121ae2 "public/audio/engines"
get a_rbr       JodusNodus/rerbr                                130101dbcb1be2349af09bc664e9a18abfa6a497 "crates/rbr-sound/sounds"
get a_ville     RayaneRZ24/petite-ville-3d                      8f38f26628692466bae40fc938e59f36ea2f2a65 "assets/audio/city"

# Sounds and textures that the build scripts expect side by side.
if [ -e "$SRC/a_rbr/.ok" ] && [ -e "$SRC/a_ville/.ok" ]; then
  mkdir -p "$SRC/a_misc"; cp "$SRC"/a_rbr/{skid_tarmac,rain_light,rain_heavy}.wav "$SRC/a_ville/horn.mp3" "$here"/assets-src/impact/*.ogg "$SRC/a_misc/"
fi
# Originals kept in this repository: their upstream repository is gone or has no stable path.
mkdir -p "$SRC/ffcars" "$SRC/grass" "$SRC/../ads"; cp "$here"/assets-src/grass/*.jpg "$SRC/grass/"; cp "$here"/assets-src/ffcars/* "$SRC/ffcars/"; cp "$here"/assets-src/ads/*.jpg "$SRC/../ads/"
if [ ${#failed[@]} -gt 0 ]; then printf 'Could not download:\n'; printf '  %s\n' "${failed[@]}"; exit 1; fi
echo "Sources ready in $SRC"
