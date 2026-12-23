"""Piso de la tienda y la sala: el mismo atlas de Forja con el color más oscuro y mate, para que no se vea blanco.

UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta absoluta> -AllowCommandletRendering
"""
import unreal as u
mel, lib = u.MaterialEditingLibrary, u.EditorAssetLibrary
C = "/Game/Distrito/Forja/"
if not lib.does_asset_exist(C + "M_Forja"): C = "/Game/Distrito/"
if lib.does_asset_exist(C + "M_ForjaPiso"): lib.delete_asset(C + "M_ForjaPiso")
m = lib.duplicate_asset(C + "M_Forja", C + "M_ForjaPiso")
P = u.MaterialProperty
nodo = mel.get_material_property_input_node(m, P.MP_BASE_COLOR)
tono = mel.create_material_expression(m, u.MaterialExpressionVectorParameter, -640, -760)
tono.set_editor_property("parameter_name", "Tono"); tono.set_editor_property("default_value", u.LinearColor(.47, .43, .41, 1))
mul = mel.create_material_expression(m, u.MaterialExpressionMultiply, -280, -480)
assert mel.connect_material_expressions(nodo, "RGB", mul, "A") and mel.connect_material_expressions(tono, "", mul, "B")
assert mel.connect_material_property(mul, "", P.MP_BASE_COLOR)
r = mel.get_material_property_input_node(m, P.MP_ROUGHNESS)
s = mel.create_material_expression(m, u.MaterialExpressionAdd, -280, -200); s.set_editor_property("const_b", .12)
assert mel.connect_material_expressions(r, "G", s, "A") and mel.connect_material_property(s, "", P.MP_ROUGHNESS)
mel.recompile_material(m)
assert lib.save_loaded_asset(m, only_if_is_dirty=False)
u.log("PISO_OK " + C)
