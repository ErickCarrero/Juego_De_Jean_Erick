"""Variantes con trama de las pieles de criaturas para cuando tapan la cámara (Source/JeanErick/CamaraCriaturas.cpp).
UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta completa>. Buscar VISOR_FAUNA_OK.
Solo crea /Game/Fauna/Visor: no cambia M_Bestia ni M_Aracnida. Repetir si se rehace alguno de los dos."""
import unreal as u
lib=u.EditorAssetLibrary; mel=u.MaterialEditingLibrary
# Bayer 4x4 en pantalla. La sombra queda entera: la criatura no pierde el apoyo en el suelo.
CODE='''
#if defined(SHADOW_DEPTH_SHADER)
return 1;
#else
uint2 p = uint2(Parameters.SvPosition.xy) & 3u;
const float b[16] = {0,8,2,10, 12,4,14,6, 3,11,1,9, 15,7,13,5};
return Visible > (b[p.y*4u+p.x]+.5)/16. ? 1 : 0;
#endif
'''
for src in ('/Game/Fauna/Bestias/M_Bestia','/Game/Fauna/Aracnidas/M_Aracnida'):
    name=src.split('/')[-1]; dest='/Game/Fauna/Visor/'+name+'_Visor'
    if lib.does_asset_exist(dest): assert lib.delete_asset(dest)
    m=lib.duplicate_asset(src,dest); assert m,src
    m.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
    v=mel.create_material_expression(m,u.MaterialExpressionScalarParameter,-900,2100)
    v.set_editor_property('parameter_name','VisorVisible'); v.set_editor_property('default_value',1.)
    c=mel.create_material_expression(m,u.MaterialExpressionCustom,-450,2100)
    c.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1); c.set_editor_property('code',CODE)
    i=u.CustomInput(); i.set_editor_property('input_name','Visible'); c.set_editor_property('inputs',[i])
    assert mel.connect_material_expressions(v,'',c,'Visible')
    assert mel.connect_material_property(c,'',u.MaterialProperty.MP_OPACITY_MASK)
    mel.recompile_material(m); assert lib.save_loaded_asset(m,only_if_is_dirty=False)
    u.log('VISOR_FAUNA_OK '+name)
