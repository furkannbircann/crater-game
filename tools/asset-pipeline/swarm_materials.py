"""After import_models.py: material variants for instanced characters and the sand ball."""
import unreal

place = '/Game/Krater/Swarm'
edit = unreal.MaterialEditingLibrary
lib = unreal.EditorAssetLibrary
for key in ('Body', 'Legs', 'ArmL', 'ArmR', 'HandL', 'HandR', 'Ball'):
    name = 'M_Bug' + key
    if lib.does_asset_exist(place + '/' + name):
        continue
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, place, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('used_with_instanced_static_meshes', True)
    inputs = {'P': edit.create_material_expression(m, unreal.MaterialExpressionLocalPosition, -850, 0)}
    ball = key == 'Ball'
    if not ball:
        texture = unreal.load_asset(place + '/T_Swarm' + key)
        texture.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        texture.set_editor_property('filter', unreal.TextureFilter.TF_NEAREST)
        lib.save_loaded_asset(texture)
        sample = edit.create_material_expression(m, unreal.MaterialExpressionTextureSample, -850, 200)
        sample.set_editor_property('texture', texture)
        inputs['Pigment'] = sample
    node = edit.create_material_expression(m, unreal.MaterialExpressionCustom, -445, 0)
    pins = [unreal.CustomInput() for k in inputs]
    for k, pin in zip(inputs, pins):
        pin.set_editor_property('input_name', k)
    node.set_editor_property('inputs', pins)
    node.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    node.set_editor_property('code', """
float3 cell = floor(P * 3.5);
float grain = frac(sin(dot(cell, float3(72.81,42.91,13.43))) * 4352.31);
""" + ("return lerp(float3(.30,.061,.016), float3(.97,.51,.16), grain*grain);" if ball else
       "return Pigment.rgb * lerp(0.76, 1.06, grain);"))
    for key_in, source in inputs.items():
        assert edit.connect_material_expressions(source, "", node, key_in)
    assert edit.connect_material_property(node, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = edit.create_material_expression(m, unreal.MaterialExpressionConstant, -340, 320)
    rough.set_editor_property("r", .93 if ball else .4)
    assert edit.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    edit.recompile_material(m)
    lib.save_loaded_asset(m)
    unreal.log('MADE ' + name)
