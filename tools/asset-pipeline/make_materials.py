"""Makes the materials of the beams and of the fire, and keeps those that are there. Run by the editor:

UnrealEditor-Cmd Krater.uproject -run=pythonscript -EnablePlugins=PythonScriptPlugin
    -script="tools/asset-pipeline/make_materials.py"
"""
import unreal

PLACE = "/Game/Krater/Effects"
edit = unreal.MaterialEditingLibrary

# How squarely a round piece faces the eye: 1 in its middle, 0 at its rim. Long pieces are looked at across, wherever they point.
FACING = """
float3 v = V - A * dot(V, A) * Long;
float f = saturate(dot(normalize(N), v / max(length(v), 0.001)));
"""


def material(name, blend, code, colours, numbers, moving=False):
    path = f"{PLACE}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):  # the game holds on to it from the start, so it cannot be emptied here
        unreal.log(f"KEPT {path}")
        return
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, PLACE, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", blend)
    m.set_editor_property("used_with_instanced_static_meshes", True)

    nodes = {}
    nodes["N"] = edit.create_material_expression(m, unreal.MaterialExpressionVertexNormalWS, -900, 0)
    nodes["V"] = edit.create_material_expression(m, unreal.MaterialExpressionCameraVectorWS, -900, 100)
    up = edit.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -1100, 200)
    up.set_editor_property("constant", unreal.LinearColor(0, 0, 1, 0))
    axis = edit.create_material_expression(m, unreal.MaterialExpressionTransform, -900, 200)
    axis.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    axis.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    edit.connect_material_expressions(up, "", axis, "")
    nodes["A"] = edit.create_material_expression(m, unreal.MaterialExpressionNormalize, -700, 200)
    edit.connect_material_expressions(axis, "", nodes["A"], "")
    if moving:
        nodes["P"] = edit.create_material_expression(m, unreal.MaterialExpressionLocalPosition, -900, 300)
        nodes["T"] = edit.create_material_expression(m, unreal.MaterialExpressionTime, -900, 400)
    for n, (key, value) in enumerate(colours.items()):
        nodes[key] = edit.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 500 + n * 200)
        nodes[key].set_editor_property("parameter_name", key)
        nodes[key].set_editor_property("default_value", unreal.LinearColor(*value))
    for n, (key, value) in enumerate(numbers.items()):
        nodes[key] = edit.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, 500 + n * 100)
        nodes[key].set_editor_property("parameter_name", key)
        nodes[key].set_editor_property("default_value", value)

    shade = edit.create_material_expression(m, unreal.MaterialExpressionCustom, -400, 200)
    pins = [unreal.CustomInput() for _ in nodes]
    for pin, key in zip(pins, nodes):
        pin.set_editor_property("input_name", key)
    shade.set_editor_property("inputs", pins)
    shade.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    shade.set_editor_property("code", FACING + code)
    for key, node in nodes.items():
        assert edit.connect_material_expressions(node, "", shade, key), key
    light = edit.create_material_expression(m, unreal.MaterialExpressionComponentMask, -150, 200)
    for channel, on in zip("rgba", (True, True, True, False)):
        light.set_editor_property(channel, on)
    edit.connect_material_expressions(shade, "", light, "")
    assert edit.connect_material_property(light, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if blend != unreal.BlendMode.BLEND_OPAQUE:
        cover = edit.create_material_expression(m, unreal.MaterialExpressionComponentMask, -150, 350)
        for channel, on in zip("rgba", (False, False, False, True)):
            cover.set_editor_property(channel, on)
        edit.connect_material_expressions(shade, "", cover, "")
        assert edit.connect_material_property(cover, "", unreal.MaterialProperty.MP_OPACITY)
    edit.recompile_material(m)
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    unreal.log(f"MADE {path}: {edit.get_num_material_expressions(m)} nodes")


material("M_BeamSolid", unreal.BlendMode.BLEND_OPAQUE, "return float4(lerp(Edge.rgb, Middle.rgb, pow(f, Sharp)), 1);",
         {"Edge": (1, 0.1, 0.05, 1), "Middle": (4, 3, 2, 1)}, {"Long": 1.0, "Sharp": 1.5})
# Light that hangs in the air. It also dims what is behind it, or its colour would be lost on bright ground.
material("M_BeamGlow", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, """
float s = pow(f, Soft);
float wave = pow(0.5 + 0.5 * sin(6.2831853 * (P.z * 0.01 * Waves - T * Speed)), 3);
return float4(Colour.rgb * s * (1 + wave * 1.5 * saturate(Waves)), saturate(s * Dim));
""", {"Colour": (1, 0.1, 0.05, 1)}, {"Long": 1.0, "Soft": 2.0, "Dim": 0.4, "Waves": 0.0, "Speed": 0.0}, True)
# Fire on an upright sheet a metre wide and tall: tongues that lick up and tear off. Seed keeps sheets behind each other apart.
material("M_Fire", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, """
struct FFlicker
{
	float Any(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
	float Soft(float2 p)
	{
		float2 i = floor(p), t = frac(p);
		t = t * t * (3 - 2 * t);
		return lerp(lerp(Any(i), Any(i + float2(1, 0)), t.x), lerp(Any(i + float2(0, 1)), Any(i + 1), t.x), t.y);
	}
} Flicker;
float2 u = P.xy * 0.01 + 0.5;
float rise = T * Speed + Seed;
float n = Flicker.Soft(float2(u.x * 7 + Seed, u.y * 2.2 - rise * 1.7)) * 0.6 + Flicker.Soft(float2(u.x * 15 + Seed, u.y * 5 - rise * 2.8)) * 0.4;
float x = u.x + (Flicker.Soft(float2(u.x * 3 + Seed, u.y * 2.5 - rise * 1.3)) - 0.5) * 0.34 * u.y;
float tongue = Tall * lerp(0.12, 1, smoothstep(0, 1, Flicker.Soft(float2(x * 8 + Seed * 3, rise * 0.9)))) * sqrt(saturate(1 - abs(x - 0.5) * 2));
float heat = saturate((1 - u.y / max(tongue, 0.01)) * 1.1 + (n - 0.5) * 1.5 - 0.12) * smoothstep(1, 0.8, u.y) * smoothstep(0, 0.22, u.y + 0.05);
float3 light = lerp(Edge.rgb, Middle.rgb, smoothstep(0.15, 0.8, heat)) * (2.6 * heat * heat + 0.9 * smoothstep(0, 0.4, heat)) * Bright;
return float4(light, saturate(heat * 0.35));
""", {"Edge": (1, 0.10, 0.008, 1), "Middle": (1, 0.50, 0.10, 1)}, {"Long": 1.0, "Seed": 0.0, "Tall": 0.7, "Speed": 1.0, "Bright": 1.0}, True)
