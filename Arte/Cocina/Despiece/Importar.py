import sys,os,unreal as u
sys.path.insert(0,os.path.join(u.SystemLibrary.get_project_directory(),'Tools'))
from ImportarPuerto import opciones,cargar,guardar
for name in ['SM_L_Anexo','SM_L_Despiece']:
    op=opciones(False)
    d=op.get_editor_property('static_mesh_import_data')
    for k,v in dict(auto_generate_collision=False,generate_lightmap_u_vs=False,combine_meshes=True,
        vertex_color_import_option=u.VertexColorImportOption.REPLACE,
        normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():
        d.set_editor_property(k,v)
    m=cargar('Arte/Cocina/Despiece/'+name+'.fbx','/Game/Nave/Cocina',op)
    for i,x in enumerate(m.get_editor_property('static_materials')):
        k=str(x.get_editor_property('material_slot_name'))
        mat=u.load_asset('/Game/Restaurante/Materiales/MI_L_'+k)
        assert mat,k
        m.set_material(i,mat)
    guardar(m)
    u.log('DESPIECE '+name+' '+str(m.get_bounding_box().min))
u.log('DESPIECE_OK')
