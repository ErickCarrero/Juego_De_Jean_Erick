"""Materiales del impacto: M_Chispa (rayas de luz) y M_Destello (borde que enciende al enemigo golpeado).

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta absoluta> -AllowCommandletRendering
"""
import os
import sys
import unreal as u
sys.path.insert(0, os.path.join(u.SystemLibrary.get_project_directory(), "Tools"))
import MaterialPersonaje as MP
mel, CARPETA = u.MaterialEditingLibrary, "/Game/Personajes/Golpes"


def crear(nombre, usos, borde):
    ruta = CARPETA + "/" + nombre
    if u.EditorAssetLibrary.does_asset_exist(ruta): u.EditorAssetLibrary.delete_asset(ruta)
    m = MP.abrir(ruta, u.Material, u.MaterialFactoryNew())
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE); m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    n = lambda c, x, y: mel.create_material_expression(m, c, x, y)
    une = mel.connect_material_expressions
    col = n(u.MaterialExpressionVectorParameter, -900, 0); col.set_editor_property("parameter_name", "Color"); col.set_editor_property("default_value", u.LinearColor(1, 1, 1, 1))
    f = n(u.MaterialExpressionFresnel, -900, 420); f.set_editor_property("exponent", 1.6 if borde else 1.0); f.set_editor_property("base_reflect_fraction", .3 if borde else 0.0)
    if borde:
        fu = n(u.MaterialExpressionScalarParameter, -900, 620); fu.set_editor_property("parameter_name", "Fuerza"); fu.set_editor_property("default_value", 0.0)
        op = n(u.MaterialExpressionMultiply, -300, 420); une(f, "", op, "A"); une(fu, "", op, "B")
    else:
        i = n(u.MaterialExpressionOneMinus, -700, 420); une(f, "", i, "")
        op = n(u.MaterialExpressionPower, -300, 420); op.set_editor_property("const_exponent", 2.2); une(i, "", op, "Base")
    ex = n(u.MaterialExpressionEyeAdaptationInverse, -900, 200); e = n(u.MaterialExpressionMultiply, -300, 0); une(col, "", e, "A"); une(ex, "", e, "B")
    P = u.MaterialProperty; assert mel.connect_material_property(e, "", P.MP_EMISSIVE_COLOR); assert mel.connect_material_property(op, "", P.MP_OPACITY)
    for s in usos: mel.set_material_usage(m, s)
    mel.recompile_material(m)
    assert u.EditorAssetLibrary.save_loaded_asset(m, only_if_is_dirty=False)


U = u.MaterialUsage
crear("M_Chispa", [U.MATUSAGE_INSTANCED_STATIC_MESHES], False)
crear("M_Destello", [U.MATUSAGE_SKELETAL_MESH, U.MATUSAGE_MORPH_TARGETS], True)
u.log("GOLPES_OK")
