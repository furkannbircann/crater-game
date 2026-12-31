"""Unreal Python commandlet. Reuse the miner skeleton, texture detail and roughness."""
import unreal as u

lib = u.EditorAssetLibrary
edit = u.MaterialEditingLibrary
folder = '/Game/Krater/Robots/'
base = u.load_asset(folder+'SKM_RobotMiner')
def copy_asset(source, name):
    path = folder+name
    return u.load_asset(path) if lib.does_asset_exist(path) else lib.duplicate_asset(source.get_path_name(),path)

def shade(source, name, prop, code):
    mat = copy_asset(source,name)
    original = edit.get_material_property_input_node(mat,prop)
    if not original:
        raise RuntimeError('Missing input '+name)
    if isinstance(original,u.MaterialExpressionCustom) and original.get_editor_property('desc') == 'Lobby paint':
        custom = original
    else:
        custom = edit.create_material_expression(mat,u.MaterialExpressionCustom,-240,80)
        custom.set_editor_property('desc','Lobby paint')
        pin = u.CustomInput()
        pin.set_editor_property('input_name','Pigment')
        custom.set_editor_property('inputs',[pin])
        custom.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
        assert edit.connect_material_expressions(original,'',custom,'Pigment')
        assert edit.connect_material_property(custom,'',prop)
    custom.set_editor_property('code',code)
    edit.recompile_material(mat)
    lib.save_loaded_asset(mat,False)
    return mat

for suffix,body,trim,eyes in [
    ('Foreman','0.82,0.70,0.52','0.8,0.042,0.014','1,.52,.065'),
    ('Night','.047,.032,.061','.32,.061,.56','1,.18,.73'),
    ('Azure','.024,.081,.16','.03,.34,.84','.22,.93,1')]:
    mesh = copy_asset(base,'SKM_Robot'+suffix)
    slots = list(mesh.get_editor_property('materials'))
    for i,slot in enumerate(base.materials):
        source = slot.material_interface
        key = source.get_name()
        u.log('SKIN '+key)
        if key == 'M_RobotMiner':
            mat = shade(source,'M_Robot'+suffix,u.MaterialProperty.MP_BASE_COLOR,f"""
float3 c = Pigment.rgb;
float orange = smoothstep(.06,.22,c.r - max(c.g,c.b)) * smoothstep(.01,.08,c.g-c.b);
float teal = smoothstep(.008,.055,min(c.g,c.b)-c.r);
float3 painted = lerp(c,float3({body}) * (c.b/.2),teal);
return saturate(lerp(painted,float3({trim})*(c.r/.78),orange));""")
        elif key == 'M_RobotMinerLight':
            mat = shade(source,'M_Robot'+suffix+'Light',u.MaterialProperty.MP_EMISSIVE_COLOR,
                        f'return float3({eyes})*max(Pigment.r,max(Pigment.g,Pigment.b));')
        else:
            continue
        slots[i].set_editor_property('material_interface',mat)
    mesh.set_editor_property('materials',slots)
    assert mesh.materials[0].material_interface != base.materials[0].material_interface
    lib.save_loaded_asset(mesh,False)
    u.log('SKIN DONE '+suffix)
