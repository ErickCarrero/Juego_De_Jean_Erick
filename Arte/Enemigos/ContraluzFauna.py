"""Añade a M_Fauna un contraluz tenue para separar la silueta del fondo oscuro. Repetible.
Ejecutar con UnrealEditor-Cmd -run=pythonscript -AllowCommandletRendering, después de ImportarFauna.py."""
import unreal as u
mel=u.MaterialEditingLibrary
mat=u.load_asset('/Game/Fauna/M_Fauna')
E=u.MaterialProperty.MP_EMISSIVE_COLOR
nodo=mel.get_material_property_input_node(mat,E)
salida=mel.get_material_property_input_node_output_name(mat,E)
assert nodo
if nodo.get_editor_property('desc')!='ContraluzFauna':
    N=lambda k,x,y:mel.create_material_expression(mat,getattr(u,'MaterialExpression'+k),x,y)
    f=N('Fresnel',-700,900);f.set_editor_property('exponent',3.4);f.set_editor_property('base_reflect_fraction',0.)
    n=N('VertexNormalWS',-700,1050)
    c=N('VectorParameter',-700,1150);c.set_editor_property('parameter_name','ColorBorde');c.set_editor_property('default_value',u.LinearColor(.5,.62,.9,1))
    b=N('ScalarParameter',-700,1350);b.set_editor_property('parameter_name','Borde');b.set_editor_property('default_value',.42)
    k=N('Custom',-400,950);k.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    ent=[]
    for q in ('F','Nw','Color','Fuerza'):
        i=u.CustomInput();i.set_editor_property('input_name',q);ent.append(i)
    k.set_editor_property('inputs',ent)
    k.set_editor_property('code','return Color*F*Fuerza*(.35+.65*saturate(Nw.z*.7+.5));')
    for a,q in ((f,'F'),(n,'Nw'),(c,'Color'),(b,'Fuerza')):assert mel.connect_material_expressions(a,'',k,q)
    s=N('Add',-150,850);s.set_editor_property('desc','ContraluzFauna')
    assert mel.connect_material_expressions(nodo,salida,s,'A')
    assert mel.connect_material_expressions(k,'',s,'B')
    assert mel.connect_material_property(s,'',E)
    mel.recompile_material(mat)
    assert u.EditorAssetLibrary.save_loaded_asset(mat,False)
u.log('FAUNA_CONTRALUZ_OK')
