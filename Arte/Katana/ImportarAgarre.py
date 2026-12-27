"""Reimporta las armas empunadas (Empunar.py) y los clips de clientes corregidos, sin tocar materiales ni otros ajustes.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script="<ruta completa>/Arte/Katana/ImportarAgarre.py"
"""
import unreal as u
from pathlib import Path
arte = Path(__file__).resolve().parents[1]; lib = u.EditorAssetLibrary
u.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX False')
def tarea(f, destino, op):
    t = u.AssetImportTask()
    for k, v in dict(filename=str(f), destination_path=destino, destination_name=f.stem, automated=True, replace_existing=True, save=False, options=op).items(): t.set_editor_property(k, v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); assert t.imported_object_paths, f
    return u.load_asset(destino + '/' + f.stem)
def opciones(malla, sk):
    op = u.FbxImportUI()
    for k, v in dict(import_mesh=malla, import_as_skeletal=True, import_animations=not malla, import_materials=False, import_textures=False, create_physics_asset=False, automated_import_should_detect_type=False,
                     mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH if malla else u.FBXImportType.FBXIT_ANIMATION, original_import_type=u.FBXImportType.FBXIT_SKELETAL_MESH, skeleton=sk).items(): op.set_editor_property(k, v)
    if malla:
        d = op.get_editor_property('skeletal_mesh_import_data')
        for k, v in dict(import_morph_targets=False, update_skeleton_reference_pose=False, use_t0_as_ref_pose=False, vertex_color_import_option=u.VertexColorImportOption.REPLACE,
                         normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items(): d.set_editor_property(k, v)
    else:
        d = op.get_editor_property('anim_sequence_import_data'); d.set_editor_property('animation_length', u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
        for k in ('remove_redundant_keys', 'import_custom_attribute'): d.set_editor_property(k, False)
    return op
equipo = '/Game/Personajes/Filo/Equipo'
for f in [arte / 'Ronin/SKM_Arma_Katana.fbx'] + [arte / 'Filo/Equipo' / (n + '.fbx') for n in ('SKM_Arma_Nodachi', 'SKM_Veta_Aguijon', 'SKM_Veta_Colmillo')]:
    m = u.load_asset(equipo + '/' + f.stem); mats = {str(r.get_editor_property('material_slot_name')): r.get_editor_property('material_interface') for r in m.get_editor_property('materials')}
    orden = [r.get_editor_property('material_interface') for r in m.get_editor_property('materials')]; fis = m.get_editor_property('physics_asset')
    m = tarea(f, equipo, opciones(True, m.get_editor_property('skeleton'))); m.modify()
    ran = list(m.get_editor_property('materials')); nombres = [str(r.get_editor_property('material_slot_name')) for r in ran]
    m.set_editor_property('materials', [u.SkeletalMaterial(material_interface=mats.get(n, orden[min(i, len(orden) - 1)]), material_slot_name=n) for i, n in enumerate(nombres)])
    if fis: m.set_editor_property('physics_asset', fis)
    assert lib.save_loaded_asset(m, only_if_is_dirty=False)
    u.log('AGARRE_MALLA %s ranuras=%s antes=%s medio=%s' % (f.stem, nombres, list(mats), m.get_bounds().box_extent))
gente = '/Game/Personajes/Puerto'
for f in sorted((arte / 'Clientes/Acciones').glob('*.fbx')):
    if not (f.stem.endswith('_Feliz') or f.stem in ['AN_Cli_Glorp_' + c for c in ('Caminar', 'Llevar', 'Impaciente', 'Enojo')]): continue
    a = u.load_asset(gente + '/' + f.stem); L = a.get_play_length()
    a = tarea(f, gente, opciones(False, a.get_editor_property('skeleton'))); assert abs(a.get_play_length() - L) < .001, (f.stem, L, a.get_play_length())
    assert lib.save_loaded_asset(a, only_if_is_dirty=False); u.log('AGARRE_CLIP ' + f.stem)
u.log('AGARRE_IMPORT_OK')
