import unreal

world = unreal.EditorLoadingAndSavingUtils.load_map("/Game/Maps/Lvl_Foundry")
if not world:
    raise RuntimeError("Foundry map could not be loaded")
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
volumes = [a for a in actors if isinstance(a, unreal.NavMeshBoundsVolume)]
players = [a for a in actors if a.get_class().get_name() == "BP_TPSPlayer_C"]
meshes = [a for a in actors if isinstance(a, unreal.StaticMeshActor)]
assert len(volumes) == 1, "Expected one navigation volume"
assert len(players) == 1, "Expected one TPS player"
origin, extent = volumes[0].get_actor_bounds(False)
unreal.log("FOUNDRY_CHECK nav_origin=" + str(origin) + " nav_extent=" + str(extent))
assert extent.x >= 3200 and extent.y >= 3200 and extent.z >= 500, "Navigation bounds too small"
assert len(meshes) >= 180, "Map geometry missing"
unreal.log("FOUNDRY_CHECK player=" + str(players[0].get_actor_location()) + " geometry=" + str(len(meshes)))
unreal.log("FOUNDRY_CHECK_OK")
