import unreal
import os

folder = '/Game/Weapons'
unreal.EditorAssetLibrary.make_directory(folder)
task = unreal.AssetImportTask()
task.filename = os.path.join(unreal.Paths.project_dir(), 'Tools/WeaponAssets/AssaultRifle.obj')
task.destination_path = folder
task.destination_name = 'SM_AssaultRifle'
task.automated = True
task.replace_existing = True
task.save = True
options = unreal.FbxImportUI()
options.import_mesh = True
options.import_materials = False
options.import_textures = False
options.import_as_skeletal = False
options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
options.static_mesh_import_data.combine_meshes = True
options.static_mesh_import_data.convert_scene = False
options.static_mesh_import_data.generate_lightmap_u_vs = True
task.options = options
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
mesh = unreal.load_asset(folder + '/SM_AssaultRifle')
if not mesh:
    raise RuntimeError('Rifle import failed')
colors = {'Metal': (0.045, 0.055, 0.065), 'Tan': (0.28, 0.22, 0.12), 'Grip': (0.018, 0.022, 0.025), 'Accent': (0.4, 0.42, 0.44)}
materials = {}
for name, color in colors.items():
    material = unreal.load_asset(folder + '/M_Rifle_' + name)
    if not material:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_Rifle_' + name, folder, unreal.Material, unreal.MaterialFactoryNew())
        base = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionConstant3Vector)
        base.constant = unreal.LinearColor(*color, 1)
        unreal.MaterialEditingLibrary.connect_material_property(base, '', unreal.MaterialProperty.MP_BASE_COLOR)
        rough = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionConstant)
        rough.r = 0.7 if name == 'Grip' else 0.42
        unreal.MaterialEditingLibrary.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
        metal = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionConstant)
        metal.r = 0.65 if name in ('Metal', 'Accent') else 0.05
        unreal.MaterialEditingLibrary.connect_material_property(metal, '', unreal.MaterialProperty.MP_METALLIC)
        unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    materials[name] = material
for i, slot in enumerate(mesh.get_editor_property('static_materials')):
    name = str(slot.material_slot_name)
    unreal.log('Rifle material slot ' + str(i) + ' = ' + name)
    mesh.set_material(i, materials.get(name, materials['Metal']))
unreal.EditorAssetLibrary.save_loaded_asset(mesh)
unreal.log('RIFLE_IMPORT_OK bounds=' + str(mesh.get_bounding_box()))
