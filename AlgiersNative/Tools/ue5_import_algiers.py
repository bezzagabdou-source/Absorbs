"""
Unreal Engine 5.5+ Editor Python Auto-Importer for El Bahdja (Algiers Open World).
Run inside UE5 Editor: Tools -> Execute Python Script -> Tools/ue5_import_algiers.py

Imports:
  - All 20 native binary glTF 2.0 (.glb) 3D models into /Game/Models/
  - All PBR textures (graffiti murals, zellige tilework, Cafe El Bahdja, asphalt, Wilaya 16 plates) into /Game/Textures/
  - All 19 synthesized PCM WAV audio files into /Game/Audio/
  - Any user-fetched external files inside Content/External/
  - Creates & saves the startup map /Game/Maps/Algiers_ElMadania with AAlgiersWorldGenerator placed at origin.
"""
import os
from pathlib import Path
import unreal


def import_batch(source_dir: Path, glob_pattern: str, dest_game_path: str) -> int:
    if not source_dir.exists():
        return 0
    files = sorted(source_dir.glob(glob_pattern))
    if not files:
        return 0

    tasks = []
    for f in files:
        task = unreal.AssetImportTask()
        task.filename = str(f)
        task.destination_path = dest_game_path
        task.destination_name = f.stem
        task.replace_existing = True
        task.automated = True
        task.save = True
        tasks.append(task)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    unreal.log(f"[ElBahdja] Imported {len(tasks)} assets into {dest_game_path}")
    return len(tasks)


def create_algiers_startup_level() -> None:
    level_path = "/Game/Maps/Algiers_ElMadania"
    lvl_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    lvl_sub.new_level(level_path)

    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    gen_class = unreal.load_class(None, "/Script/ElBahdja.AlgiersWorldGenerator")
    if gen_class:
        gen = actor_sub.spawn_actor_from_class(gen_class, unreal.Vector(0, 0, 0))
        gen.set_actor_label("Algiers_WorldGenerator_ElMadania")

    # Place PlayerStart directly on Riadh El Feth facing monumental Maqam Echahid
    ps_class = unreal.PlayerStart
    ps = actor_sub.spawn_actor_from_class(ps_class, unreal.Vector(-4200.0, 0.0, 4320.0))
    ps.set_actor_label("PlayerStart_RiadhElFeth")

    lvl_sub.save_current_level()
    unreal.log(f"[ElBahdja] Saved startup map: {level_path}")


def main() -> None:
    content_dir = Path(unreal.Paths.project_content_dir())
    total = 0
    total += import_batch(content_dir / "Models", "*.glb", "/Game/Models")
    total += import_batch(content_dir / "Textures", "*.png", "/Game/Textures")
    total += import_batch(content_dir / "Textures", "*.webp", "/Game/Textures")
    total += import_batch(content_dir / "Audio", "*.wav", "/Game/Audio")
    total += import_batch(content_dir / "External" / "Textures", "*.*", "/Game/External/Textures")
    total += import_batch(content_dir / "External" / "Memes", "*.wav", "/Game/External/Memes")
    create_algiers_startup_level()
    unreal.log(f"[ElBahdja] Complete! Total imported assets: {total}. Press PLAY to explore Algiers!")


if __name__ == "__main__":
    main()
