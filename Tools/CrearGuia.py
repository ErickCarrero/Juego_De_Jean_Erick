"""M_Guia: haz vertical turquesa que se apaga hacia arriba. Señala la próxima estación de la historia en Veta-9.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta absoluta> -AllowCommandletRendering
"""
import os
import sys
import unreal as u
sys.path.insert(0, os.path.join(u.SystemLibrary.get_project_directory(), "Tools"))
import MaterialPersonaje as MP
mel, lib, ruta = u.MaterialEditingLibrary, u.EditorAssetLibrary, "/Game/Minas/M_Guia"
if lib.does_asset_exist(ruta): lib.delete_asset(ruta)
m = MP.abrir(ruta, u.Material, u.MaterialFactoryNew())
m.set_editor_property("blend_mode", u.BlendMode.BLEND_ADDITIVE); m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
n = lambda c, x, y: mel.create_material_expression(m, c, x, y)
une = mel.connect_material_expressions
col = n(u.MaterialExpressionVectorParameter, -900, 0); col.set_editor_property("parameter_name", "Color"); col.set_editor_property("default_value", u.LinearColor(.12, 3.4, 2.9, 1))
w = n(u.MaterialExpressionWorldPosition, -1300, 300); o = n(u.MaterialExpressionObjectPositionWS, -1300, 420)
r = n(u.MaterialExpressionSubtract, -1100, 300); une(w, "", r, "A"); une(o, "", r, "B")
z = n(u.MaterialExpressionComponentMask, -940, 300)
for c, v in (("r", False), ("g", False), ("b", True), ("a", False)): z.set_editor_property(c, v)
une(r, "", z, "")
alto = n(u.MaterialExpressionDivide, -780, 300); alto.set_editor_property("const_b", 1100.0); une(z, "", alto, "A")
mas = n(u.MaterialExpressionAdd, -640, 300); mas.set_editor_property("const_b", .5); une(alto, "", mas, "A")
inv = n(u.MaterialExpressionOneMinus, -500, 300); une(mas, "", inv, "")
sat = n(u.MaterialExpressionSaturate, -380, 300); une(inv, "", sat, "")
cae = n(u.MaterialExpressionPower, -260, 300); cae.set_editor_property("const_exponent", 1.7); une(sat, "", cae, "Base")
f = n(u.MaterialExpressionFresnel, -900, 560); f.set_editor_property("exponent", 1.0); f.set_editor_property("base_reflect_fraction", 0.0)
g = n(u.MaterialExpressionOneMinus, -700, 560); une(f, "", g, "")
h = n(u.MaterialExpressionPower, -520, 560); h.set_editor_property("const_exponent", 2.4); une(g, "", h, "Base")
op = n(u.MaterialExpressionMultiply, -100, 400); une(cae, "", op, "A"); une(h, "", op, "B")
P = u.MaterialProperty; assert mel.connect_material_property(col, "", P.MP_EMISSIVE_COLOR); assert mel.connect_material_property(op, "", P.MP_OPACITY)
mel.recompile_material(m)
assert lib.save_loaded_asset(m, only_if_is_dirty=False)
u.log("GUIA_OK")
