"""Desde UnrealEditor-Cmd con -run=pythonscript. Solo las cuatro piezas de laboratorio."""
import sys,os,unreal as u
sys.path.insert(0,os.path.join(u.SystemLibrary.get_project_directory(),'Tools'))
from ImportarPuerto import opciones,cargar,guardar,COCINA
for nombre in ['Acceso','Cultivo','Esporas','Incubadora']:
    op=opciones(False)
    d=op.get_editor_property('static_mesh_import_data')
    for k,v in dict(auto_generate_collision=False,generate_lightmap_u_vs=False,combine_meshes=True).items():d.set_editor_property(k,v)
    m=cargar('Arte/Cocina/SM_C_'+nombre+'.fbx',COCINA,op)
    slots=m.get_editor_property('static_materials')
    assert len(slots)==(2 if nombre=='Incubadora' else 1)
    for i,x in enumerate(slots):
        vidrio='Pecera' in str(x.get_editor_property('material_slot_name'))
        mat=u.load_asset('/Game/Personajes/Puerto/M_Pecera' if vidrio else '/Game/Personajes/Comun/MI_Puerto_A')
        assert mat
        m.set_material(i,mat)
    guardar(m)
    u.log('LAB_MEDIDA '+nombre+' '+str(m.get_bounding_box().max))
u.log('LAB_OK')
