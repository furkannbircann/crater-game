"""Makes the materials of the beams, the lamp glass, the fire, the smoke, the dug bits, the stars, the belt, the ground, the lines through it the light of the gate, the glass, light walls and sky of the star labyrinth, the moon, the flags' cloth and the sky by day, and keeps those that are there. Run by the editor:

UnrealEditor-Cmd Krater.uproject -run=pythonscript -EnablePlugins=PythonScriptPlugin
    -script="tools/asset-pipeline/make_materials.py"
"""
import os
import unreal

PLACE = "/Game/Krater/Effects"
edit = unreal.MaterialEditingLibrary

# How squarely a round piece faces the eye: 1 in its middle, 0 at its rim. Long pieces are looked at across, wherever they point.
FACING = """
float3 v = V - A * dot(V, A) * Long;
float f = saturate(dot(normalize(N), v / max(length(v), 0.001)));
"""


# Noise that is made up on the spot. Any gives a number to a place, Soft runs smoothly between such numbers, Cloud lays four sizes of it over each other.
NOISE = """
struct FNoise
{
	float Any(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
	float Soft(float2 p)
	{
		float2 i = floor(p), t = frac(p);
		t = t * t * (3 - 2 * t);
		return lerp(lerp(Any(i), Any(i + float2(1, 0)), t.x), lerp(Any(i + float2(0, 1)), Any(i + 1), t.x), t.y);
	}
	float Cloud(float2 p) { return Soft(p) * 0.5 + Soft(p * 2.03 + float2(7, 3)) * 0.27 + Soft(p * 4.1 + float2(1, 9)) * 0.15 + Soft(p * 8.3 + float2(5, 2)) * 0.08; }
} Noise;
"""


def material(name, blend, code, colours, numbers, moving=False, lit=False, each=(), skin=None, bumps=None, laid=(), glass=None, sheet=False, chart=None, sway=None, **settings):
    """each: numbers that every instance has of its own. skin: a colour and a normal texture. lit: shaded by the lights of the place.
    bumps: code that gives a direction on the sheet, for a surface whose colour code gives its roughness as well.
    glass: a roughness. The colour code is what shines out of a dark surface as smooth as that. sheet: the code knows the place on the sheet (U).
    laid: a colour and a normal texture that the game gives it, on the first and the second sheet of a mesh. Its code also knows the place
    (P), with a chart the second sheet (U), the colour of the corners (C) and how far the eye is (Far).
    chart: the name of a texture that the game gives it, which the code reads by itself.
    sway: code that gives how far a corner of the mesh is moved in the world, in centimetres. It knows P, T and where that is in the world (W), and not the eye."""
    if os.getenv("KRATER_MATERIAL_ONLY") not in (None, name):
        return
    path = f"{PLACE}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):  # the game holds on to it from the start, so it cannot be emptied here
        unreal.log(f"KEPT {path}")
        return
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, PLACE, unreal.Material, unreal.MaterialFactoryNew())
    if not lit:
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", blend)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    for key, value in settings.items():
        m.set_editor_property(key, value)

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
    for n, key in enumerate(each):  # only the corners of a mesh know which instance they are of
        number = edit.create_material_expression(m, unreal.MaterialExpressionPerInstanceCustomData, -1500, 500 + n * 100)
        number.set_editor_property("data_index", n)
        nodes[key] = edit.create_material_expression(m, unreal.MaterialExpressionVertexInterpolator, -1200, 500 + n * 100)
        assert edit.connect_material_expressions(number, "", nodes[key], ""), key
    if each and blend != unreal.BlendMode.BLEND_OPAQUE:  # a flat piece that hangs in the air must not show where it cuts into something, nor in front of the eye
        nodes["U"] = edit.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 1300)
        nodes["Free"] = edit.create_material_expression(m, unreal.MaterialExpressionDepthFade, -900, 1400)
        nodes["Free"].set_editor_property("fade_distance_default", 40.0)
        nodes["Far"] = edit.create_material_expression(m, unreal.MaterialExpressionPixelDepth, -900, 1500)
    for n, key in enumerate(laid):
        nodes[key] = edit.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -900, 1300 + n * 300)
        nodes[key].set_editor_property("parameter_name", key)
        nodes[key].set_editor_property("texture", unreal.load_asset("/Engine/EngineMaterials/DefaultNormal" if n else "/Engine/EngineResources/DefaultTexture"))
        nodes[key].set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if n else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        sheet = edit.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1200, 1300 + n * 300)
        sheet.set_editor_property("coordinate_index", n)
        assert edit.connect_material_expressions(sheet, "", nodes[key], "UVs"), key
    if laid:
        if "Boundary0" in numbers:
            nodes["LayerUV"] = edit.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 2200)
        nodes["P"] = edit.create_material_expression(m, unreal.MaterialExpressionLocalPosition, -900, 300)
        if chart:
            nodes["U"] = edit.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 2000)
            nodes["U"].set_editor_property("coordinate_index", 1)
        nodes["C"] = edit.create_material_expression(m, unreal.MaterialExpressionVertexColor, -900, 400)
        nodes["Far"] = edit.create_material_expression(m, unreal.MaterialExpressionPixelDepth, -900, 1900)
    elif bumps or (sheet and "U" not in nodes):
        nodes["U"] = edit.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 1300)
    if skin:
        for n, (key, texture) in enumerate(zip(("Skin", "Bumps"), skin)):
            sample = edit.create_material_expression(m, unreal.MaterialExpressionTextureSample, -900, 1300 + n * 300)
            sample.set_editor_property("texture", unreal.load_asset(texture))
            sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if n else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
            if n:
                assert edit.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_NORMAL)
            else:
                nodes[key] = sample
        rough = edit.create_material_expression(m, unreal.MaterialExpressionConstant, -150, 500)
        rough.set_editor_property("r", 0.95)
        assert edit.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if chart:
        nodes[chart] = edit.create_material_expression(m, unreal.MaterialExpressionTextureObjectParameter, -900, 1700)
        nodes[chart].set_editor_property("parameter_name", chart)
        nodes[chart].set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/DefaultTexture"))
    for n, (key, value) in enumerate(colours.items()):
        nodes[key] = edit.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 500 + n * 200)
        nodes[key].set_editor_property("parameter_name", key)
        nodes[key].set_editor_property("default_value", unreal.LinearColor(*value))
    for n, (key, value) in enumerate(numbers.items()):
        nodes[key] = edit.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, 500 + n * 100)
        nodes[key].set_editor_property("parameter_name", key)
        nodes[key].set_editor_property("default_value", value)

    def written(text, kind, y, knows=None):
        known = {key: source for key, source in nodes.items() if knows is None or key in knows}
        node = edit.create_material_expression(m, unreal.MaterialExpressionCustom, -400, y)
        pins = [unreal.CustomInput() for _ in known]
        for pin, key in zip(pins, known):
            pin.set_editor_property("input_name", key)
        node.set_editor_property("inputs", pins)
        node.set_editor_property("output_type", kind)
        node.set_editor_property("code", (FACING if knows is None else "") + text)
        for key, source in known.items():
            assert edit.connect_material_expressions(source, "", node, key), key
        return node

    shade = written(code, unreal.CustomMaterialOutputType.CMOT_FLOAT4, 200)
    if bumps:
        assert edit.connect_material_property(written(bumps, unreal.CustomMaterialOutputType.CMOT_FLOAT3, 700), "", unreal.MaterialProperty.MP_NORMAL)
        rough = edit.create_material_expression(m, unreal.MaterialExpressionComponentMask, -150, 500)
        for channel, on in zip("rgba", (False, False, False, True)):
            rough.set_editor_property(channel, on)
        edit.connect_material_expressions(shade, "", rough, "")
        assert edit.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if sway:
        nodes["W"] = edit.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -900, 2100)
        assert edit.connect_material_property(written(sway, unreal.CustomMaterialOutputType.CMOT_FLOAT3, 1100, ("P", "T", "W")), "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    light = edit.create_material_expression(m, unreal.MaterialExpressionComponentMask, -150, 200)
    for channel, on in zip("rgba", (True, True, True, False)):
        light.set_editor_property(channel, on)
    edit.connect_material_expressions(shade, "", light, "")
    assert edit.connect_material_property(light, "", unreal.MaterialProperty.MP_BASE_COLOR if lit and glass is None else unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if glass is not None:
        for n, (value, what) in enumerate(((0.012, unreal.MaterialProperty.MP_BASE_COLOR), (glass, unreal.MaterialProperty.MP_ROUGHNESS))):
            plain = edit.create_material_expression(m, unreal.MaterialExpressionConstant, -150, 500 + n * 100)
            plain.set_editor_property("r", value)
            assert edit.connect_material_property(plain, "", what)
    if blend != unreal.BlendMode.BLEND_OPAQUE:
        cover = edit.create_material_expression(m, unreal.MaterialExpressionComponentMask, -150, 350)
        for channel, on in zip("rgba", (False, False, False, True)):
            cover.set_editor_property(channel, on)
        edit.connect_material_expressions(shade, "", cover, "")
        assert edit.connect_material_property(cover, "", unreal.MaterialProperty.MP_OPACITY_MASK if blend == unreal.BlendMode.BLEND_MASKED else unreal.MaterialProperty.MP_OPACITY)
    edit.recompile_material(m)
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    unreal.log(f"MADE {path}: {edit.get_num_material_expressions(m)} nodes")


material("M_BeamSolid", unreal.BlendMode.BLEND_OPAQUE, "return float4(lerp(Edge.rgb, Middle.rgb, pow(f, Sharp)), 1);",
         {"Edge": (1, 0.1, 0.05, 1), "Middle": (4, 3, 2, 1)}, {"Long": 1.0, "Sharp": 1.5})
# The glass of a robot's lamp whose battery runs down: dark, with as much light in it as is left.
material("M_LampGlass", unreal.BlendMode.BLEND_OPAQUE, "return float4(Colour.rgb * Glow * 9 + float3(0.020, 0.022, 0.026) * (0.4 + 2 * pow(1 - f, 3)), 1);",
         {"Colour": (1, 0.82, 0.55, 1)}, {"Long": 0.0, "Glow": 0.0}, used_with_skeletal_mesh=True)
# Light that hangs in the air. It also dims what is behind it, or its colour would be lost on bright ground.
material("M_BeamGlow", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, """
float s = pow(f, Soft);
float wave = pow(0.5 + 0.5 * sin(6.2831853 * (P.z * 0.01 * Waves - T * Speed)), 3);
return float4(Colour.rgb * s * (1 + wave * 1.5 * saturate(Waves)), saturate(s * Dim));
""", {"Colour": (1, 0.1, 0.05, 1)}, {"Long": 1.0, "Soft": 2.0, "Dim": 0.4, "Waves": 0.0, "Speed": 0.0}, True)
# A pillar of light, or the tail of a falling stone, on a cylinder or cone a metre tall. Streaks run up it, Size of them over its length and Flow a second;
# Break is how much of it they eat away, and Fade how soon it is gone towards its upper end.
material("M_SkyLight", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, NOISE + """
float t = saturate(P.z * 0.01 + 0.5);
float2 d = P.xy / max(length(P.xy), 0.001);
float z = t * Size - T * Flow;
float n = lerp(Noise.Cloud(float2(d.x * 2.2, z)), Noise.Cloud(float2(d.y * 2.2 + 9, z + 5)), d.x * d.x);
float s = pow(f, Soft) * pow(1 - t, Fade) * lerp(1, saturate((n - 0.27) * 2.6), Break);
return float4(Colour.rgb * s, saturate(s * Dim));
""", {"Colour": (1, 0.5, 0.1, 1)}, {"Long": 1.0, "Soft": 1.6, "Dim": 0.4, "Size": 6.0, "Flow": 1.0, "Break": 0.6, "Fade": 1.0}, True)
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
# Smoke and dust: a torn puff on a flat piece that is turned to the eye. Old ones wear away from their rim.
PUFF = NOISE + """
float2 at = U * 2 - 1;
float s = Seed * 37.7, r = length(at);
float2 bend = float2(Noise.Cloud(U * 2.2 + float2(s, -s)), Noise.Cloud(U * 2.2 + float2(-s, s)));
float n = saturate((Noise.Cloud(U * 2.6 + float2(s, s * 1.7) + bend * 1.9) - 0.5) * 2.6 + 0.5);
float fine = saturate((Noise.Cloud(U * 6.5 + float2(-s, s) + bend * 2) - 0.5) * 2.4 + 0.5);
float body = 1 - r * 1.12 + (n - 0.62) * 1.05 + (fine - 0.5) * 0.38;
float cover = smoothstep(0.02 + 0.22 * Age, 0.62 + 0.34 * Age, body) * smoothstep(1, 0.62, r) * Cover * Free * saturate((Far - 25) / 90);
return float4(float3(R, G, B) * (0.5 + 0.55 * n + 0.3 * fine), saturate(cover));
"""
material("M_Puff", unreal.BlendMode.BLEND_TRANSLUCENT, PUFF, {}, {"Long": 0.0}, lit=True, each=("R", "G", "B", "Cover", "Seed", "Age"),
         translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
# The same in the small world, where everything is within a hand of everything else and of the eye.
material("M_SmallPuff", unreal.BlendMode.BLEND_TRANSLUCENT, PUFF.replace(" * Free * saturate((Far - 25) / 90)", ""), {}, {"Long": 0.0}, lit=True, each=("R", "G", "B", "Cover", "Seed", "Age"),
         translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
# The same as light: the dust that flies up into the moon has to be seen at night, too.
material("M_ShiningDust", unreal.BlendMode.BLEND_TRANSLUCENT, PUFF, {}, {"Long": 0.0}, each=("R", "G", "B", "Cover", "Seed", "Age"), use_translucency_vertex_fog=False)
# A spark: a line of light with a hot middle, on a flat piece that points where it flies.
material("M_Spark", unreal.BlendMode.BLEND_ADDITIVE, """
float2 at = U * 2 - 1;
float thin = exp(-at.y * at.y * 14), body = smoothstep(1, 0.1, abs(at.x)) * thin;
return float4((float3(R, G, B) * body + body * body * body * 2) * Cover * Free * smoothstep(1, 0.7, abs(at.y)), 1 + 0 * Seed * Age * Far);
""", {}, {"Long": 0.0}, each=("R", "G", "B", "Cover", "Seed", "Age"), use_translucency_vertex_fog=False)
# A dug bit in the colour of its layer, with the grain of the modelled clod. Tint colours one that is not an instance.
material("M_Grit", unreal.BlendMode.BLEND_OPAQUE, """
return float4((Tint.rgb + float3(R, G, B)) * clamp(dot(Skin.rgb, float3(0.3, 0.6, 0.1)) / 0.156, 0.4, 1.9), 1);
""", {"Tint": (0, 0, 0, 1)}, {"Long": 0.0}, lit=True, each=("R", "G", "B"),
         skin=("/Game/Krater/Machines/T_SoilClod_Color", "/Game/Krater/Machines/T_SoilClod_Normal"))
# The night sky on the inside of a ball round the world: three sizes of stars and a band of far ones. Each star keeps clear of the edge of its own square.
STARS = NOISE + """
float3 d = normalize(P), a = abs(d);
float2 q;
float face;
if (a.z >= a.x && a.z >= a.y) { q = d.xy / a.z; face = d.z < 0 ? 1 : 0; }
else if (a.x >= a.y) { q = d.yz / a.x; face = d.x < 0 ? 3 : 2; }
else { q = d.xz / a.y; face = d.y < 0 ? 5 : 4; }

float b = dot(d, normalize(float3(0.42, 0.35, 0.84)));
float n = Noise.Cloud(float2(d.x * 3.1 + d.z * 1.3 + 9, d.y * 3.1 - d.z * 1.9 + 4)), m = Noise.Cloud(float2(d.x * 7.3 + d.z * 3 + 2, d.y * 7.3 - d.z * 4 + 8));
float across = b * 3.6 + (n - 0.5) * 0.9, dark = b * 9 + (n - 0.5) * 2;
float band = exp(-across * across), lane = smoothstep(0.42, 0.62, m) * exp(-dark * dark);
float3 light = band * (0.25 + 0.95 * n) * (1 - 0.75 * lane) * lerp(float3(0.10, 0.085, 0.17), float3(0.17, 0.12, 0.13), m) * Band;

const float Many[3] = { 24, 62, 120 }, Share[3] = { 0.42, 0.40, 0.34 }, Weight[3] = { 1, 0.35, 0.16 };
for (int k = 0; k < 3; k++)
{
	float2 g = (q * 0.5 + 0.5) * Many[k], c = floor(g);
	float s = face * 17 + k * 11;
	float4 luck = float4(Noise.Any(c + float2(s, 0)), Noise.Any(c + float2(0, s + 3)), Noise.Any(c + float2(s + 5, 9)), Noise.Any(c + float2(13, s * 2 + 1)));
	if (frac(luck.z * 7.7) < Share[k] + band * 0.35)
	{
		float2 off = (g - c - 0.25 - 0.5 * luck.xy) / Many[k] * 2;
		float big = pow(luck.w, k == 0 ? 7 : 4) * Weight[k], size = (0.0011 + 0.0016 * big) * Size;
		float glow = exp(-dot(off, off) / (size * size)) * (0.25 + 3.2 * big) * (0.85 + 0.15 * sin(T * (1.5 + 3 * luck.x) + luck.y * 40));
		if (k == 0) // the brightest have points
		{
			float2 thin = off / 0.0007;
			glow += big * 0.5 * (exp(-abs(off.x) / 0.006 - thin.y * thin.y) + exp(-abs(off.y) / 0.006 - thin.x * thin.x));
		}
		light += glow * lerp(float3(1, 0.72, 0.5), float3(0.62, 0.78, 1), luck.z);
	}
}
return float4(light * smoothstep(-0.01, 0.22, -V.z) * Show, 1);
"""
material("M_Stars", unreal.BlendMode.BLEND_ADDITIVE, STARS, {}, {"Long": 0.0, "Show": 1.0, "Band": 0.6, "Size": 1.0}, True, two_sided=True, use_translucency_vertex_fog=False)
# The belt's rubber, as metres along it and across. Run is how far it has gone: everything on it comes round again after 16 metres.
BELT = """
struct FBelt
{
	float Any(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
	float Soft(float2 p, float Round)
	{
		float2 i = floor(p), t = frac(p);
		t = t * t * (3 - 2 * t);
		float a = i.x - Round * floor(i.x / Round), b = i.x + 1 - Round * floor((i.x + 1) / Round);
		return lerp(lerp(Any(float2(a, i.y)), Any(float2(b, i.y)), t.x), lerp(Any(float2(a, i.y + 1)), Any(float2(b, i.y + 1)), t.x), t.y);
	}
	float Cloud(float2 p, float Round) { return Soft(p, Round) * 0.5 + Soft(p * 2, Round * 2) * 0.27 + Soft(p * 4, Round * 4) * 0.15 + Soft(p * 8, Round * 8) * 0.08; }
	float Rib(float2 u)
	{
		float s = frac((u.x + abs(u.y) * 0.7) * 4);
		return smoothstep(0, 0.05, s) * smoothstep(0.20, 0.15, s) * smoothstep(0.305, 0.29, abs(u.y));
	}
	float High(float2 u) { return Rib(u) * 0.005 + Cloud(u * float2(24, 24), 384) * 0.0012; }
} Belt;
float2 u = float2(U.x + Run, U.y);
"""
material("M_Belt", unreal.BlendMode.BLEND_OPAQUE, BELT + """
float rib = Belt.Rib(u), big = Belt.Cloud(u * float2(2, 5), 32), fine = Belt.Cloud(u * float2(20, 26), 320);
float middle = smoothstep(0.32, 0.12, abs(u.y));
float soil = saturate(smoothstep(0.62, 0.30, big + (fine - 0.5) * 0.5) * (0.25 + 0.65 * middle) * (1 - 0.65 * rib) + 0.12 * middle);
float3 rubber = lerp(float3(0.016, 0.015, 0.015), float3(0.050, 0.046, 0.044), fine) * (1 + 0.8 * rib);
return float4(lerp(rubber, float3(0.36, 0.105, 0.036) * (0.6 + 0.6 * fine), soil), lerp(0.62 + 0.15 * fine, 0.95, soil));
""", {}, {"Long": 0.0, "Run": 0.0}, lit=True, two_sided=True, bumps=BELT + """
const float e = 0.004;
float h = Belt.High(u);
return normalize(float3(h - Belt.High(u + float2(e, 0)), h - Belt.High(u + float2(0, e)), e));
""")

# The ground. Where it has been shaken loose it is cracked through: big pieces, and small ones inside them. The pieces are cut out of space, so that the
# cracks run on round every corner. Near gives the way across the nearest crack and how far it is, both in pieces.
CRACKS = """
struct FCracks
{
	float3 Any(float3 p) { return frac(sin(float3(dot(p, float3(127.1, 311.7, 74.7)), dot(p, float3(269.5, 183.3, 246.1)), dot(p, float3(113.5, 271.9, 124.6)))) * 43758.5453); }
	float4 Near(float3 p, out float3 Piece)
	{
		float3 c = floor(p), f = p - c, a = 9, b = 9;
		float da = 99, db = 99;
		Piece = c;
		for (int z = -1; z <= 1; z++) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++)
		{
			float3 o = float3(x, y, z), v = o + 0.1 + 0.8 * Any(c + o) - f;
			float d = dot(v, v);
			if (d < da) { db = da; b = a; da = d; a = v; Piece = c + o; }
			else if (d < db) { db = d; b = v; }
		}
		float3 across = normalize(b - a);
		return float4(across, dot((a + b) * 0.5, across));
	}
	float3 Bent(float3 p) { return p + 4 * sin(p.yzx * 0.11 + 1) + 1.6 * sin(p.zxy * 0.31); }
	float Pixel(float far) { return far * 0.0011; }
} Cracks;
float loose = saturate(C.r);
float3 bent = Cracks.Bent(P), big, small;
"""
SOIL_COLOUR = CRACKS + """
float3 ground = Layers.rgb;
[branch] if (loose > 0.01)
{
	float pixel = Cracks.Pixel(Far);
	float4 a = Cracks.Near(bent / 52, big), b = Cracks.Near(bent / 17 + 5, small);
	float wideA = 2.6 * loose, wideB = 0.9 * loose; // centimetres to each side
	float deepA = smoothstep(wideA + pixel, wideA * 0.35, a.w * 52) * saturate(wideA / pixel), deepB = smoothstep(wideB + pixel, wideB * 0.3, b.w * 17) * saturate(wideB / pixel);
	float pale = 0.86 + 0.34 * Cracks.Any(big + 3).x + 0.16 * (Cracks.Any(small + 7).x - 0.5);
	ground *= lerp(1, pale, loose);
	ground *= 1 - 0.93 * max(deepA, 0.7 * deepB);
}
return float4(ground, 0.95);
"""
SOIL_BUMPS = CRACKS + """
float3 way = normalize(float3(Grain.xy * 0.55, Grain.z));
[branch] if (loose > 0.01)
{
	float4 a = Cracks.Near(bent / 52, big), b = Cracks.Near(bent / 17 + 5, small);
	float3 lean = a.xyz * smoothstep(9, 1, a.w * 52) * 0.8 + b.xyz * smoothstep(3.2, 0.5, b.w * 17) * 0.45; // the pieces are worn round at their edges
	lean += (Cracks.Any(big + 11) - 0.5) * 0.5 + (Cracks.Any(small + 13) - 0.5) * 0.22; // and lie a little askew
	way = normalize(way + TransformWorldVectorToTangent(Parameters.TangentToWorld, lean) * float3(1, 1, 0) * loose);
}
return way;
"""
material("M_Soil", unreal.BlendMode.BLEND_OPAQUE, SOIL_COLOUR, {}, {"Long": 0.0}, lit=True, laid=("Layers", "Grain"), bumps=SOIL_BUMPS)

# The same ground as it is seen from close by: Grit has small stones and grains, their slopes in red and green and their height in blue. It is laid twice, at two sizes, so that nobody
# sees it repeat. Without it the ground looked like smooth cloth in the light of the head lamp. Stones catch some light, the dust between them none.
GRIT = """
float3 near = Texture2DSample(Grit, GritSampler, U * 2.7).rgb, wide = Texture2DSample(Grit, GritSampler, float2(U.y, -U.x) * 0.83 + 0.37).rgb;
float close = saturate(1.25 - Far / 2600);
"""
GRITTY = """
float high = near.b * 0.6 + wide.b * 0.4;
float stone = smoothstep(0.45, 0.80, max(near.b, wide.b)) * close;
ground *= lerp(1, 0.55 + 0.95 * high, Fleck * close);
ground = lerp(ground, dot(ground, float3(0.3, 0.6, 0.1)) * float3(1.12, 1.0, 0.92), 0.28 * stone * Fleck);
return float4(ground, 0.95 - 0.30 * stone);
"""
GRIT_BUMPS = SOIL_BUMPS.replace("float3 way = normalize(float3(Grain.xy * 0.55, Grain.z));", GRIT + """
float3 way = normalize(float3(Grain.xy * 0.45 + ((near.xy * 2 - 1) * 1.0 + (wide.xy * 2 - 1) * 0.9) * Steep * close, Grain.z));
""")
material("M_GritSoil", unreal.BlendMode.BLEND_OPAQUE, SOIL_COLOUR.replace("return float4(ground, 0.95);", GRIT + GRITTY), {}, {"Long": 0.0, "Fleck": 1.0, "Steep": 1.0}, lit=True, laid=("Layers", "Grain"), chart="Grit", bumps=GRIT_BUMPS)

# The same warped depth as PaintLayers. P is continuous across the excavation mesh.
STRATA = """
float depth = LayerUV.y + .00032*sin(bent.x*.21 + bent.y*.18);
float4 below = smoothstep(-0.001, 0.001, depth - float4(Boundary0, Boundary1, Boundary2, Boundary3));
float sand = 1 - below.x, clay = below.x - below.y, basalt = below.z - below.w;
float2 deep = smoothstep(-.001,.001,depth-float2(Boundary4,Boundary5));
float slate = below.y-below.z, iron = below.w-deep.x, glassBand = deep.x-deep.y;
float relief = 0, tone = 1, gloss = 0, oxidised = 0;
float detail = saturate(1.4 - Far / 950);
[branch] if (sand > 0)
{
    float wind = dot(P, float3(.92,.38,.62)) + 8*sin(P.y*.037 + P.x*.011) + 3*sin(P.z*.06 + P.y*.07);
    float crest = sin(wind*.27 + 1.3*sin(wind*.063));
    float strength = .6 + .25*sin(P.y*.019 + P.z*.014) + .15*sin(P.x*.04);
    float wave = strength * (crest + .32*sin(wind*.54 + 2.6*sin(wind*.063)));
    relief += sand * wave * .65;
    tone += sand * (.24*wave - .12*wide.b);
}
[branch] if (clay > 0)
{
    float ledge = P.z + 4*sin(P.x*.045 + P.y*.026) + 2*sin(P.y*.071);
    float bands = sin(ledge*.35) + .32*sin(ledge*1.08);
    float3 island;
    float seam = Cracks.Near((P + .24*(bent-P))/float3(33,33,22), island).w;
    float split = 1 - smoothstep(.005,.035,seam);
    float rim = 1 - smoothstep(.03,.085,seam);
    float patch = Cracks.Any(island+11).y - .5;
    tone += clay * (.14*bands + .24*patch + detail*(.14*rim - .76*split));
    relief += clay * (.4*bands + detail*(.28*rim - .7*split));
    gloss = clay * (.13 + .08*patch);
}
[branch] if (slate > 0)
{
    float bed = dot(P,float3(.47,-.35,1)) + 1.6*sin(dot(P.xy,float2(.09,.04))) + .25*(bent.z-P.z);
    float stripe = frac(bed/26 + .12*sin(bed*.14));
    float split = 1-smoothstep(.01,.08,min(stripe,1-stripe));
    float vein = (1-smoothstep(.004,.026,abs(stripe-.73))) * smoothstep(-.3,.65,sin(P.x*.047+P.y*.08));
    float scratch = sin(bed*2.6 + .3*sin(P.x*.37)) * detail;
    tone += slate * (.31*(stripe-.5)-.45*split+.38*vein+.06*scratch);
    relief += slate * (1.6*stripe-.52*split+.055*scratch);
    gloss += slate * (.12+.12*vein);
}
[branch] if (basalt > 0)
{
    float2 q = (P.xy + 3*sin(P.z*.016 + P.yx*.021) + .18*(bent.xy-P.xy))/55;
    float2 grid = float2(1,1.73205);
    float2 a = (frac(q/grid+.5)-.5)*grid, b = (frac(q/grid)-.5)*grid;
    float2 cell = dot(a,a) < dot(b,b) ? a : b;
    float facet = Cracks.Any(float3(q-cell,2)).x;
    float edge = max(abs(cell.x),dot(abs(cell),float2(.5,.866025)));
    float joint = smoothstep(.43,.50,edge);
    float crosscut = 1 - smoothstep(.005,.033,abs(frac(P.z*.011 + facet + bent.x*.001)-.5));
    float pits = smoothstep(.59,.86,wide.b)*detail;
    tone += basalt * (.47*(facet-.5) - .48*joint - .26*crosscut - .53*pits + .12*smoothstep(.36,.43,edge));
    relief += basalt * (1.45*(facet-.5) - 1.6*joint - .6*crosscut - .55*pits);
}
[branch] if (iron > 0)
{
    float ore = abs(sin(dot(bent,float3(.032,.021,-.047)) + .6*sin(P.y*.057) + .35*sin(P.z*.12)));
    float ribbon = 1-smoothstep(.16,.42,ore+.19*(wide.b-.5));
    float rust = smoothstep(.48,.78,ore) * smoothstep(.33,.78,wide.b+.24*sin(P.x*.12));
    float dent = smoothstep(.46,.84,wide.b) * detail;
    tone += iron * (.56*ribbon-.32*dent-.14*rust);
    relief += iron * (.52*ribbon-.63*dent);
    gloss += iron * (.12+.39*ribbon);
    oxidised = iron * rust;
}
[branch] if (glassBand > 0)
{
    float3 shard;
    float gap = max(0,Cracks.Near((P+.15*(bent-P))/78,shard).w);
    float arc = frac(5.5*sqrt(max(gap,.0001)) + .15*sin(P.z*.09));
    float lip = (1-smoothstep(.01,.09,arc))*detail;
    float edge = 1-smoothstep(.002,.025,gap);
    relief += glassBand * (.72*sqrt(gap)+.22*arc-.55*edge);
    tone += glassBand * (-.25+.24*arc+.39*lip-.42*edge);
    gloss += glassBand * (.44+.12*lip);
}
"""
STRATA_SHADE = GRITTY.replace("return float4(ground, 0.95 - 0.30 * stone);", STRATA + """
ground = lerp(ground,float3(.32,.085,.025),oxidised*.76);
ground = lerp(ground,ground*float3(.81,.85,1.8),glassBand);
return float4(ground * max(.17,tone), max(.22,.95 - .30 * stone - gloss));
""")
STRATA_BUMPS = GRIT_BUMPS.replace("return way;", STRATA + """
float3 dx = ddx(P), dy = ddy(P);
float3 rx = cross(dy,N), ry = cross(N,dx);
float det = dot(dx,rx);
float3 slope = (ddx(relief)*rx + ddy(relief)*ry) * sign(det) / max(abs(det),.0001);
float2 tilt = TransformWorldVectorToTangent(Parameters.TangentToWorld, slope).xy;
return normalize(way - float3(clamp(tilt,-.8,.8),0)*close);
""")
material("M_StrataSoil", unreal.BlendMode.BLEND_OPAQUE, SOIL_COLOUR.replace("return float4(ground, 0.95);", GRIT + STRATA_SHADE),
         {}, {"Long": 0.0, "Fleck": 1.0, "Steep": 1.0, **{f"Boundary{i}": 0.0 for i in range(6)}},
         lit=True, laid=("Layers", "Grain"), chart="Grit", bumps=STRATA_BUMPS)

# The ground that is never dug: the crater's floor and its mountains. The bands of the mountains are broken by dark rock, pale salt, green copper and rust, or they would be one colour all round.
material("M_MountainSoil", unreal.BlendMode.BLEND_OPAQUE, NOISE + SOIL_COLOUR.replace("return float4(ground, 0.95);", """
float up = smoothstep(80, 520, P.z);
[branch] if (up > 0.001)
{
	float2 s = P.xy * 0.01 + P.z * float2(0.013, -0.011);
	float rough = Noise.Cloud(s * 1.7), wide = Noise.Cloud(s * 0.085 + 3);
	float rust = smoothstep(0.50, 0.66, Noise.Cloud(s * 0.13 + 71)), dark = smoothstep(0.53, 0.60, wide + (rough - 0.5) * 0.22);
	float salt = smoothstep(0.60, 0.67, Noise.Cloud(float2(s.x * 0.10, s.y * 0.10 + P.z * 0.004) + 31) + (rough - 0.5) * 0.25), green = smoothstep(0.645, 0.70, Noise.Cloud(s * 0.16 + 113) + (rough - 0.5) * 0.18);
	ground = lerp(ground, float3(0.30, 0.065, 0.028) * (0.6 + 0.8 * rough), 0.65 * rust * up);
	ground = lerp(ground, float3(0.62, 0.47, 0.34) * (0.7 + 0.6 * rough), 0.75 * salt * up);
	ground = lerp(ground, float3(0.085, 0.215, 0.165) * (0.6 + 0.8 * rough), 0.7 * green * up);
	ground = lerp(ground, float3(0.075, 0.050, 0.055) * (0.5 + rough), 0.85 * dark * up);
}
""" + GRIT + GRITTY), {}, {"Long": 0.0, "Fleck": 1.0, "Steep": 1.0}, lit=True, laid=("Layers", "Grain"), chart="Grit", bumps=GRIT_BUMPS)

# The light in the ring of a teleport gate, on a flat round piece a metre across: it opens from the middle and turns, the faster the nearer to the middle.
material("M_GateLight", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, NOISE + """
float2 d = P.xy * 0.02;
float r = length(d), a = atan2(d.y, d.x);
float slow = T * 0.7 + 1.9 / (r + 0.30), fast = -T * 0.45 + 2.6 / (r + 0.22);
float2 one = float2(d.x * cos(slow) - d.y * sin(slow), d.x * sin(slow) + d.y * cos(slow)), two = float2(d.x * cos(fast) + d.y * sin(fast), d.y * cos(fast) - d.x * sin(fast));
float n = Noise.Cloud(one * 3.2 + 11), m = Noise.Cloud(two * 6.5 + 31);
float arms = pow(0.5 + 0.5 * sin(a * 3 + T * 2.2 + 4.5 / (r + 0.35) + n * 5), 2.2);
float torn = Open * 1.06 - (m - 0.5) * 0.16 * (1.02 - Open);
float inside = smoothstep(torn, torn - 0.05, r);
float rim = exp(-pow((r - torn * 0.96) / 0.055, 2)), core = exp(-r * r * 9);
float3 light = lerp(Deep.rgb, Colour.rgb, saturate(arms * 0.75 + (n - 0.35) * 0.9)) * (0.45 + 0.9 * m);
light += Colour.rgb * (rim * 1.7 + arms * smoothstep(0.55, 0.8, m) * 1.4) + float3(0.75, 1, 0.95) * core * (0.7 + 0.6 * n);
return float4(light * Bright * inside, saturate(inside * (0.82 + 0.18 * arms)));
""", {"Colour": (0.055, 0.745, 0.62, 1), "Deep": (0.004, 0.055, 0.12, 1)}, {"Long": 0.0, "Open": 1.0, "Bright": 1.6}, True)

# Light in threads: Round runs smoothly between numbers on a band that closes after n cells, Thread draws bright lines where two sizes of it meet their middle.
THREADS = NOISE.replace("} Noise;", """	float Round(float2 p, float n)
	{
		float2 i = floor(p), t = frac(p);
		t = t * t * (3 - 2 * t);
		float a = i.x - n * floor(i.x / n), b = a + 1 >= n ? 0 : a + 1;
		return lerp(lerp(Any(float2(a, i.y)), Any(float2(b, i.y)), t.x), lerp(Any(float2(a, i.y + 1)), Any(float2(b, i.y + 1)), t.x), t.y);
	}
	float Thread(float2 p, float n, float thin)
	{
		float k = Round(p, n) * 0.64 + Round(p * float2(2, 2.1) + float2(0, 7), n * 2) * 0.36;
		return pow(saturate(1 - abs(k * 2 - 1)), thin);
	}
} Noise;""")
# The light in a machine's gate: a round tunnel that leads away behind the ring, drawn with the way the eye looks, so that it moves as one walks past.
material("M_GateVortex", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, THREADS + """
float2 q = P.xy * 0.02;
float r = length(q), round_ = atan2(q.y, q.x) / 6.2831853 + 0.5;
// Where the look through this point meets the wall of the tunnel
float3 d = -V, side = normalize(cross(A, float3(0, 0, 1)));
float turn = sign(dot(d, A)), into = max(abs(dot(d, A)), 0.12);
float2 at = float2(-q.x * turn, -q.y), go = float2(-dot(d, side) * turn, d.z);
float g = max(dot(go, go), 0.0004), h = dot(at, go);
float deep = min((-h + sqrt(max(h * h + g * (1.02 - r * r), 0))) / g * into, 14);
float2 wall = at + go * deep / into;
float u = atan2(wall.y, wall.x) / 6.2831853 + 0.5 + deep * 0.055 + T * 0.035;
float haze = exp(-deep * 0.20);
// Threads of light that run along it towards the eye, clouds behind them and rings that come by
float cloud = Noise.Round(float2(u * 7, deep * 0.55 + T * 1.3), 7) * 0.6 + Noise.Round(float2(u * 17, deep * 1.3 + T * 2.1), 17) * 0.4;
float far = Noise.Thread(float2(u * 9, deep * 0.42 + T * 1.9), 9, 9), near = Noise.Thread(float2(u * 21, deep * 0.8 + T * 3.4), 21, 14);
float pulse = pow(0.5 + 0.5 * sin(deep * 2.1 + T * 3.2), 24) * (0.4 + cloud);
float3 light = Deep.rgb * (0.5 + 1.6 * cloud * cloud) + Colour.rgb * (0.75 * smoothstep(0.42, 0.85, cloud) + 1.9 * far + 0.7 * pulse) + Cool.rgb * (1.7 * near + 1.4 * far * far);
light *= haze;
light += lerp(Colour.rgb, float3(1, 0.92, 1), 0.45) * (0.14 * (1 - haze) + 1.7 * pow(1 - haze, 9) * (0.8 + 0.5 * cloud)); // the other end
// The torn rim, which the opening pushes outwards
float n = Noise.Round(float2(round_ * 11, r * 2.5 - T * 1.1), 11), m = Noise.Thread(float2(round_ * 13 + n * 0.8, r * 4 - T * 2.3), 13, 7), fine = Noise.Thread(float2(round_ * 34, r * 9 - T * 4), 34, 6);
float edge = Open * 1.03 - (n - 0.5) * 0.30 * (1.02 - Open);
float inside = smoothstep(edge, edge - 0.03, r), off = max(edge - r, 0);
float rim = exp(-off * 26), band = exp(-off * 9);
light += Colour.rgb * (1.7 * rim + 2.6 * m * band) + Cool.rgb * 2.2 * fine * band * band + float3(1, 0.93, 1) * (1.3 * rim * rim * (0.5 + n) + 3 * m * m * band * band);
light *= 1 + 1.5 * (1 - Open);
return float4(light * Bright * inside, inside);
""", {"Colour": (0.36, 0.10, 1.0, 1), "Cool": (0.10, 0.62, 1.0, 1), "Deep": (0.012, 0.006, 0.045, 1)}, {"Long": 0.0, "Open": 1.0, "Bright": 1.0}, True, use_translucency_vertex_fog=False)

# Round an open gate, on a flat disc that is wider than the ring. Rim is the ring's share of it, Floor how far under its middle the ground lies, Wave how much of the opening's wave is over.
material("M_GateHalo", unreal.BlendMode.BLEND_ADDITIVE, THREADS + """
float2 q = P.xy * 0.02;
float r = length(q), s = r / Rim, off = s - 1, u = atan2(q.y, q.x) / 6.2831853 + 0.5;
float n = Noise.Round(float2(u * 9 + T * 0.35, 3), 9) * 0.6 + Noise.Round(float2(u * 23 - T * 0.5, 8), 23) * 0.4;
float tall = lerp(0.10, 0.55, n * n) * (1 + Flash);
float flame = Noise.Thread(float2(u * 19 + off * 1.6, off * 3.2 - T * 1.9), 19, 5) * smoothstep(tall, 0, off) * step(0, off);
float glow = exp(-abs(off) * 5.5) * 0.30 + exp(-abs(off) * 26) * 0.9;
float3 light = Colour.rgb * (glow * (0.75 + 0.5 * n) + 1.8 * flame) + float3(1, 0.94, 0.9) * flame * flame * 0.9;
light *= Open * (1 + 1.6 * Flash);
float gone = 1 - Wave, at = 1 + 1.02 * (1 - pow(gone, 2.6)), x = (s - at) / (0.030 + 0.07 * Wave);
light += (Colour.rgb * 2.6 + 0.9) * exp(-x * x) * gone * gone * (0.5 + n);
light += Colour.rgb * pow(Noise.Round(float2(u * 41, 5), 41), 5) * exp(-max(off, 0) * 2.2) * gone * gone * gone * 5;
float ground = smoothstep(0, 0.22, Floor - q.y); // it fades before it comes to the ground
return float4(light * ground * smoothstep(1, 0.80, r) * smoothstep(0.80, 0.98, s), 1);
""", {"Colour": (0.36, 0.10, 1.0, 1)}, {"Long": 0.0, "Open": 1.0, "Flash": 0.0, "Wave": 1.0, "Rim": 0.476, "Floor": 0.55}, True, use_translucency_vertex_fog=False)

# What shoots out of a gate as it opens, on a ball that is drawn out to both sides of the ring. Age runs from 0 to 1.
material("M_GateSurge", unreal.BlendMode.BLEND_ADDITIVE, THREADS + """
float up = abs(P.z) * 0.02, u = atan2(P.y, P.x) / 6.2831853 + 0.5, gone = 1 - Age;
float a = Noise.Thread(float2(u * 11 + up * 0.7, up * 2.2 - Age * 7), 11, 6), b = Noise.Thread(float2(u * 27 - up, up * 5 - Age * 13), 27, 8);
float skin = pow(1 - f, 1.6);
float3 light = Colour.rgb * (0.10 + 0.9 * skin + 2.4 * a + 1.2 * b) + float3(1, 0.95, 0.95) * (1.6 * a * a + b * b + 0.7 * skin * skin);
return float4(light * gone * gone * smoothstep(0, 0.10, Age) * smoothstep(1.0, 0.72, up * (0.6 + 0.4 * Age)) * 1.5, 1);
""", {"Colour": (0.36, 0.10, 1.0, 1)}, {"Long": 0.0, "Age": 0.0}, True, use_translucency_vertex_fog=False)

# A line that is seen through the ground: the tunnels of a mole, and the one it would dig.
material("M_Through", unreal.BlendMode.BLEND_TRANSLUCENT, "return float4(Colour.rgb * (0.55 + 0.45 * f), Cover);", {"Colour": (0.1, 1.0, 0.6, 1)}, {"Long": 0.0, "Cover": 0.6}, disable_depth_test=True)

# The star labyrinth. Its sky: stars to all sides, below too, and clouds of far light. It is made of the night sky, which has none under the horizon.
SPACE = STARS.replace("light * smoothstep(-0.01, 0.22, -V.z) * Show", "light + far")
assert SPACE != STARS
SPACE = SPACE.replace("return float4(", """
float c = Noise.Cloud(float2(d.x * 1.7 - d.z * 2.1 + 5, d.y * 1.9 + d.z * 1.4 + 3)), e = Noise.Cloud(float2(d.y * 2.6 + d.z * 1.1 + 12, d.x * 2.2 - d.y * 1.3 + 7));
float3 far = lerp(float3(0.030, 0.012, 0.085), float3(0.010, 0.040, 0.095), smoothstep(0.35, 0.65, e)) * smoothstep(0.34, 0.80, c) * Clouds;
return float4(""")
material("M_Space", unreal.BlendMode.BLEND_ADDITIVE, SPACE, {}, {"Long": 0.0, "Band": 0.9, "Size": 1.0, "Clouds": 1.0}, True, two_sided=True, use_translucency_vertex_fog=False)
# Its floor: dark glass with a line of light round every cell. One that was walked on stays lit, and light runs along the way that is shown. Size is how long and wide a cell is, in metres.
material("M_MazeFloor", unreal.BlendMode.BLEND_OPAQUE, """
float2 rim = min(U, Size.xy - U);
float side = min(rim.x, rim.y);
float inner = smoothstep(0.075, 0.09, side) * smoothstep(0.125, 0.11, side);
float2 mid = abs(U - Size.xy * 0.5);
float spark = smoothstep(0.10, 0.02, max(mid.x, mid.y));
float glow = Lit * (0.10 + 0.22 * exp(-side * 3.2) + 0.5 * spark);
float3 light = Colour.rgb * (inner * lerp(0.35, 1.7, Lit) + glow + 0.006);
float run = Way > 0.5 ? Guide * (0.25 + 1.6 * pow(0.5 + 0.5 * sin(Way * 0.9 - T * 7), 6)) : 0;
light += float3(1, 0.93, 0.72) * run * smoothstep(0.12, 0.30, side) * (0.35 + 0.65 * smoothstep(0.55, 0.0, mid.y));
return float4(light, 1);
""", {"Colour": (0.6, 0.4, 0.2, 1), "Size": (5, 2.2, 0, 0)}, {"Long": 0.0, "Guide": 0.0}, True, lit=True, each=("Lit", "Way"), glass=0.16, sheet=True)
# Its walls, which can be seen through. Kind: 0 plain, 1 turquoise with bars that stand, 2 pink with a lattice, 3 the door. Shut goes to 0 as one opens: only its line on the floor is left then.
material("M_MazeWall", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, """
float h = P.z * 0.01, x = U.x;
float top = smoothstep(2.30, 2.36, h), foot = smoothstep(0.10, 0.02, h);
float s = 0, cover = 0;
if (Kind < 0.5)
{
	s = 0.045 + 0.10 * smoothstep(1.1, 0, h) + top * 1.5 + foot * 0.6;
	cover = 0.30 + 0.45 * smoothstep(1.25, 0.2, h) + top;
}
else
{
	float here = Shut * 2.6 - h;
	float up = smoothstep(-0.02, 0.10, here), edge = exp(-pow((here - 0.03) / 0.06, 2)) * step(0.02, Shut) * step(Shut, 0.98);
	float bars = smoothstep(0.42, 0.30, abs(frac(x * 3.2) - 0.5) * 2) * (0.75 + 0.25 * sin(h * 5 - T * 3));
	float2 g = abs(frac(float2(x + h, x - h) * 1.25 + T * 0.05) - 0.5) * 2;
	float net = max(smoothstep(0.72, 0.86, g.x), smoothstep(0.72, 0.86, g.y));
	float veil = 0.55 + 0.45 * sin(h * 7 + sin(x * 5 + T) * 1.2 - T * 2);
	float form = Kind < 1.5 ? bars : Kind < 2.5 ? net : veil * 0.7;
	s = up * (0.16 + 1.25 * form + top) + edge * 3;
	cover = up * (0.30 + 0.45 * form);
	float dash = Kind < 1.5 ? step(frac(x * 3.2), 0.5) : Kind < 2.5 ? step(frac(x * 1.25), 0.82) : 0;
	s += foot * dash * 0.8;
	cover += foot * dash * 0.4;
}
return float4(Colour.rgb * s, saturate(cover));
""", {"Colour": (0.6, 0.4, 0.2, 1)}, {"Long": 0.0, "Kind": 0.0, "Shut": 1.0}, True, sheet=True)
# The moon of all sold ground, on a flat sheet Room times as wide as it is. Bands gives the colour at each share of its volume, from the bottom up. Sun is the way to the sun: right, up, and to the eye. Heart is the light deep in it, which shines through the rock, most of all where a dent has made it thin.
MOON = NOISE.replace("} Noise;", """	// How high the ground lies: dents with a rim, in three sizes, on rough rock
	float Land(float2 p)
	{
		float land = Cloud(p * 5) * 0.030 + Cloud(p * 17 + 4) * 0.010;
		const float Many[3] = { 1.7, 3.6, 7.5 }, Deep[3] = { 0.075, 0.036, 0.016 };
		for (int k = 0; k < 3; k++)
		{
			float2 g = p * Many[k] + k * 7.3, c = floor(g);
			for (int n = 0; n < 9; n++)
			{
				float2 o = c + float2(n % 3 - 1, n / 3 - 1);
				float luck = Any(o + 31 * k);
				if (luck > 0.45) { continue; }
				float wide = lerp(0.22, 0.52, Any(o + 5)), d = length(g - o - 0.3 - 0.4 * float2(Any(o + 11), Any(o + 23))) / wide;
				land += Deep[k] * wide * (d < 1 ? 1.5 * d * d - 1 : 0.5 * exp(-(d - 1) * 5));
			}
		}
		return land;
	}
} Noise;""") + """
float2 q = float2(P.x, -P.y) * 0.02 * Room;
float r = length(q), w = max(fwidth(r), 0.0005);
float disc = saturate((1 - r) / w + 0.5);
float3 n = float3(q, sqrt(saturate(1 - r * r))) / max(r, 1);
float3 up = normalize(float3(0.27, 0.91, 0.31)), side = normalize(cross(up, float3(0, 0, 1))), front = cross(side, up);
float h = dot(n, up), turn = atan2(dot(n, side), dot(n, front));
float2 m = n.xy / (1 + n.z) * 2; // the near half of the ball laid flat, without a pole that would draw the dents out
float e = 0.012;
float here = Noise.Land(m);
float2 slope = float2(Noise.Land(m + float2(e, 0)) - here, Noise.Land(m + float2(0, e)) - here) / e;
float3 east = normalize(float3(4, 0, -2 * m.x) - n * 2 * m.x), north = normalize(float3(0, 4, -2 * m.y) - n * 2 * m.y);
float3 b = normalize(n - (east * slope.x + north * slope.y) * 0.9);
float wave = clamp(h + (Noise.Cloud(float2(turn * 1.3 + 3, h * 1.5)) - 0.5) * 0.16 + (Noise.Cloud(float2(turn * 6, h * 7 + 5)) - 0.5) * 0.04, -1, 1);
float share = (2 + 3 * wave - wave * wave * wave) * 0.25;
float3 rock = Bands.SampleLevel(BandsSampler, float2(0.5, share), 0).rgb * (0.72 + 0.56 * Noise.Cloud(m * 9 + 2)) * (1 + here * 3);
float lit = saturate(dot(b, Sun.xyz) * 1.25 + 0.04) * smoothstep(-0.12, 0.16, dot(n, Sun.xyz));
float3 light = rock * (lit * lerp(Night, Noon, Day) * float3(1, 0.95, 0.88) + Dim * lerp(float3(0.75, 0.85, 1.2), 1, Day));
float heart = Heart * exp(-r * r * 2.6) * lerp(1.6, 9, Day) * (0.35 + 1.1 * Noise.Cloud(m * 3 + 8)) * lerp(0.6, 2.2, saturate(-here * 14));
light += heart * lerp(float3(1, 0.36, 0.07), float3(1, 0.72, 0.34), exp(-r * r * 5));
float veil = Day * Haze * (1 - 0.65 * lit);
float glow = pow(saturate((Room - r) / (Room - 1)), 3) * (1 - disc) * saturate(0.35 + dot(q / max(r, 0.01), Sun.xy) * 0.6 + Sun.z * 0.35) * (1 - Day * 0.8) * Halo;
float warm = Heart * pow(saturate((Room - r) / (Room - 1)), 3) * (1 - disc) * lerp(0.10, 0.5, Day);
return float4(light * disc * (1 - veil * 0.5) + glow * float3(0.9, 0.75, 0.6) + warm * float3(1, 0.5, 0.18), disc * (1 - veil));
"""
MOON_NUMBERS = {"Long": 0.0, "Room": 1.6, "Day": 0.0, "Night": 2.2, "Noon": 5.0, "Dim": 0.10, "Haze": 0.62, "Halo": 0.10, "Heart": 0.0}
material("M_MoonHeart", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, MOON, {"Sun": (0.5, 0.5, 0.7, 0)}, MOON_NUMBERS, True, chart="Bands", use_translucency_vertex_fog=False)


def changed(code, *pairs):
    """The code with each old text, which is in it once, replaced by the new one."""
    for old, new in pairs:
        assert code.count(old) == 1, old
        code = code.replace(old, new)
    return code


# What the burst leaves of it: a crescent, open to the upper right, with a ragged rim and the bands on its broken inside. Heat is how much its wound still glows.
material("M_MoonShell", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, changed(MOON,
    ("float3 up = normalize(float3(0.27", """float2 o = q - float2(0.44, 0.24);
float far = length(o), through = far - 0.90 - 0.16 * (Noise.Cloud(q * 4 + 3) - 0.5) - 0.07 * (Noise.Cloud(q * 13 + 1) - 0.5);
float in_ = far - 1.09 - 0.20 * (Noise.Cloud(q * 5 + 17) - 0.5) - 0.06 * (Noise.Cloud(q * 17 + 9) - 0.5);
bool wall = in_ < 0;
float keep = saturate(through / max(fwidth(through), 0.002) + 0.5), deep = saturate(-in_ / max(through - in_, 0.01));
float edge = saturate(1 - abs(in_) * 16) + (wall ? saturate(1 - through * 14) : 0);
float3 at = wall ? float3(q, n.z * (1 - 1.5 * deep)) : n;
float3 up = normalize(float3(0.27"""),
    ("float h = dot(n, up)", "float h = dot(at, up)"),
    ("float2 m = n.xy / (1 + n.z) * 2;", "float2 m = wall ? q * 1.7 + 5 : n.xy / (1 + n.z) * 2;"),
    ("float wave = clamp(", "if (wall) { n = normalize(float3(-o / far, 0.45)); b = normalize(n - float3(slope, 0) * 0.7); }\nfloat wave = clamp("),
    ("float veil = Day", """float crack = pow(saturate(1 - abs(Noise.Cloud(m * 3.1 + 11) - 0.5) * 11), 2);
light += Heat * lerp(1, 5, Day) * (wall ? 0.10 + 1.3 * crack + 1.1 * edge : 0.7 * edge * edge) * lerp(float3(1, 0.22, 0.03), float3(1, 0.62, 0.22), saturate(edge * 0.6 + crack * 0.4));
disc *= keep;
float veil = Day"""),
    ("* (1 - disc) * saturate(0.35", "* (1 - disc) * pow(min(r, 1), 8) * saturate(0.35"),
), {"Sun": (0.5, 0.5, 0.7, 0)}, {**MOON_NUMBERS, "Heat": 0.0}, True, chart="Bands", use_translucency_vertex_fog=False)
# The burst itself, on a sheet Room times as wide as the moon. Age is the seconds since the flash: before it, light falls into the moon; after it a ring of light runs out, with rays and glowing dust behind it.
material("M_MoonWave", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, NOISE + """
float2 q = float2(P.x, -P.y) * 0.02 * Room;
float r = max(length(q), 0.001);
float2 d = q / r;
float3 s = 0;
float cover = 0;
if (Age < 0)
{
	float k = saturate(1 + Age / 1.5), n = Noise.Cloud(d * 23 + 40);
	float dash = pow(frac(log(r) * 0.9 + (Age + 1.5) * (0.9 + k) + n * 9), 5);
	s = float3(1, 0.62, 0.22) * dash * smoothstep(0.46, 0.66, Noise.Cloud(d * 31 + 7)) * smoothstep(0, 0.25, k) * smoothstep(0.85, 1.25, r) * exp(-(r - 1) * 0.75) * 1.6;
	s += float3(1, 0.8, 0.5) * exp(-r * r * lerp(9, 60, k)) * k * k * 3;
}
else
{
	float flash = saturate(Age / 0.06) * exp(-Age * 1.5);
	s = float3(1, 0.94, 0.84) * flash * (26 * exp(-r * r * 0.7) + 2.4 / (0.3 + r * r));
	float R = 0.9 + 5.2 * (1 - exp(-Age * 0.30)), w = 0.05 + 0.030 * Age, n = Noise.Cloud(d * 4 + 20 + Age * 0.05), x = (r - R) / w;
	float ring = exp(-x * x) * (x > 0 ? 1 : 0.8) + 0.30 * exp(-abs(r - R) * 2.2) * step(r, R);
	s += lerp(float3(1, 0.86, 0.62), float3(1, 0.50, 0.20), saturate(Age * 0.12)) * ring * (0.35 + 1.3 * n) * exp(-Age * 0.20) * 1.5;
	float ray = pow(saturate(Noise.Cloud(d * 11 + 3) * 1.5 - 0.35), 3);
	s += float3(1, 0.70, 0.36) * ray * exp(-r * 0.55) * exp(-Age * 0.65) * 3.2 * smoothstep(0, 0.2, Age);
	float wide = 1.1 + 2.6 * (1 - exp(-Age * 0.25)), cloud = Noise.Cloud(q * 2.4 / wide + d * 0.35 + 9), fine = Noise.Cloud(q * 7 / wide + 31);
	float dust = smoothstep(0.38, 0.75, cloud * 0.75 + fine * 0.3) * exp(-r * r / (wide * wide) * 1.6) * smoothstep(0, 0.8, Age) * exp(-Age * 0.10);
	s += dust * lerp(float3(0.85, 0.36, 0.16), float3(0.42, 0.22, 0.36), saturate(r / wide)) * 0.75;
	cover = dust * 0.45;
}
float out_ = smoothstep(Room, Room * 0.72, r) * (Age > 0 ? 1 - smoothstep(18, 25, Age) : 1);
return float4(s * lerp(1, 3.2, Day) * out_, cover * out_);
""", {}, {"Long": 0.0, "Room": 6.5, "Day": 0.0, "Age": -9.0}, True, use_translucency_vertex_fog=False)
# What is born of it, on a sheet Room times as wide as the moon: a burning heart with five veins of light. Join draws the veins in and straightens and fattens them, until they are the points of a golden star. Pulse is the light it gives as they close.
material("M_MoonStar", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, NOISE + """
float2 q = float2(P.x, -P.y) * 0.02 * Room;
float r = max(length(q), 0.001), fine = max(fwidth(q.x) + fwidth(q.y), 0.002);
float J = smoothstep(0, 1, Join), loose = 1 - J;
float reach = lerp(1.0, 0.52, J), k = 1.2566371;
float a = atan2(q.x, q.y) + loose * 1.7, i = round(a / k), b = a - i * k, arm = i < -1.5 ? i + 5 : i;
float along = r * cos(b), side = r * sin(b);
side += smoothstep(0.08, 0.5, along) * loose * (0.085 * sin(along * 6.5 + arm * 2.1 + T * 0.5) + 0.035 * sin(along * 17 + arm * 4.3 - T * 0.8));
float vein = (0.030 - 0.020 * along / reach) * (1 + 0.35 * sin(along * 31 + arm * 3)), spike = max(reach - along, 0) * 0.325;
float wide = lerp(vein, spike, J * J * (3 - 2 * J));
float d = along > reach ? length(float2(side, along - reach)) : abs(side) - wide;
float twig = abs(abs(side) - max(along - 0.30, 0) * 0.42 - 0.03 * sin(along * 23 + arm)) - 0.009 * (1.3 - along);
twig = max(twig, max(0.32 - along, along - reach * 0.86));
float body = saturate(0.5 - d / (fine * 1.2)), twigs = saturate(0.5 - twig / (fine * 1.2)) * loose;
float run = pow(0.5 + 0.5 * sin(along * 11 + T * 4 + arm * 1.3), 4);
float3 gold = float3(1, 0.52, 0.11), pale = float3(1, 0.86, 0.56);
float3 thread = lerp(gold, pale, 0.25 + 0.5 * run) * (1.5 + 1.6 * run);
float facet = side > 0 ? 1 : 0, grain = Noise.Cloud(q * 7 + 3);
float3 metal = lerp(gold * float3(0.62, 0.50, 0.45), lerp(gold, pale, 0.65) * 1.55, facet) * (0.85 + 0.35 * grain) + pale * 0.9 * exp(-r * r * 26) + pale * 0.5 * exp(-abs(side) / max(fine * 1.5, 0.006));
float3 s = body * lerp(thread, metal * 1.25, J * J) + twigs * gold * (0.7 + run);
float core = lerp(0.17, 0.05, J), ball = smoothstep(core * 1.04, core * 0.94, r) * saturate(1 - J * 1.1);
float boil = Noise.Cloud(q * 16 + float2(T * 0.3, -T * 0.22));
s = lerp(s, lerp(float3(1, 0.24, 0.03), pale, smoothstep(0.35, 0.72, boil) * 0.8 + 0.2 * (1 - r / core)) * 2.6, ball);
float breath = 0.9 + 0.1 * sin(T * 1.4), off = max(d, 0);
s += (1 - max(body, ball)) * gold * breath * (exp(-off * lerp(26, 11, J)) * lerp(0.50, 0.42, J) + exp(-r * r * lerp(9, 3.6, J)) * lerp(0.55, 0.30, J));
float busy = saturate(Join * 12) * saturate((1 - Join) * 12), n = Noise.Cloud(q / r * 19 + 40);
s += busy * pale * pow(frac(log(r) * 0.8 + T * 0.22 + n * 9), 14) * smoothstep(0.50, 0.66, Noise.Cloud(q / r * 27 + 7)) * smoothstep(0.25, 0.6, r) * exp(-r * 0.9) * 1.8;
float ray = exp(-abs(q.x) * 60) * exp(-abs(q.y) * 1.8) + exp(-abs(q.y) * 60) * exp(-abs(q.x) * 1.8);
float ring = (r - 0.5 - 1.3 * (1 - Pulse)) / 0.06;
s += Pulse * pale * (1.6 * exp(-r * r * 2.4) + 1.2 * ray + 0.9 * exp(-ring * ring));
s += J * J * J * pale * ray * 0.22 * breath;
float rim = saturate((Room - max(abs(q.x), abs(q.y))) * 3);
return float4(s * lerp(1.25, 4.0, Day) * Show * rim, saturate(max(max(body, ball), twigs)) * Show * rim);
""", {}, {"Long": 0.0, "Room": 2.0, "Day": 0.0, "Join": 0.0, "Show": 0.0, "Pulse": 0.0}, True, use_translucency_vertex_fog=False)
# A piece of it, in the colour of its ground. It is too far for the lights of the place, so it is shaded here as the moon is. Hot is how much it still glows.
material("M_MoonShard", unreal.BlendMode.BLEND_OPAQUE, """
float3 n = normalize(N);
float k = saturate(dot(Skin.rgb, float3(0.6, 0.6, 0.6)));
float3 rock = float3(R, G, B) * (0.25 + 1.5 * k);
float lit = saturate(dot(n, normalize(Sun.xyz)) * 1.1 + 0.08), fire = saturate(-dot(n, Middle.xyz) * 0.3 + 0.55);
float3 light = rock * (lit * lerp(2.2, 5.0, Day) * float3(1, 0.95, 0.88) + lerp(float3(0.10, 0.11, 0.15), 0.9, Day));
light += Hot * lerp(1, 4, Day) * float3(1, 0.30, 0.05) * (0.25 + 2.2 * pow(saturate(1 - k * 1.6), 3)) * fire;
return float4(light, 1);
""", {"Sun": (0, 0, 1, 0), "Middle": (1, 0, 0, 0)}, {"Long": 0.0, "Day": 0.0, "Hot": 0.0}, each=("R", "G", "B"),
    skin=("/Game/Krater/Machines/T_MoonBoulder_Color", "/Game/Krater/Machines/T_MoonBoulder_Normal"))

# The cloth of the flags round the claim. It hangs on its pole at X 0 and waves the more, the further from it.
material("M_Pennant", unreal.BlendMode.BLEND_OPAQUE, """
float x = saturate(P.x / 68);
float weave = 0.93 + 0.07 * sin(P.x * 9) * sin(P.z * 9);
float worn = smoothstep(0.72, 1.0, x + 0.10 * sin(P.z * 1.3 + P.x * 0.4));
return float4(lerp(Colour.rgb, float3(0.62, 0.36, 0.20), worn * 0.55) * weave, 1);
""", {"Colour": (0.90, 0.17, 0.015, 1)}, {"Long": 0.0}, True, lit=True, two_sided=True, sway="""
float x = saturate(P.x / 68), at = dot(W.xy, float2(0.0021, 0.0034));
float wave = sin(x * 6.0 - T * 6.5 + at) + 0.45 * sin(x * 11.0 - T * 10.3 + at * 2.7);
return x * float3(-0.42, 0.91, 0) * wave * 6.5 + float3(0, 0, x * (1.5 * sin(T * 3.1 + at) - 2));
""")

# What there is to see in the sky by day, on the inside of a ball round the world: thin clouds that drift with the wind, and a far world with a ring that is lit from where
# the sun stands. Way is where that world is and Wide how big, as a share of the way to it. Low is 1 while the sun is near the horizon. By night only the far world is left.
material("M_CloudSky", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, NOISE + """
float3 d = normalize(P), light = 0;
float cover = 0, near = dot(d, Way.xyz);
[branch] if (near > 0.8)
{
	float3 side = normalize(cross(float3(0, 0, 1), Way.xyz)), up = cross(Way.xyz, side);
	float2 q = float2(dot(d, side), dot(d, up)) / (near * Wide), tilted = float2(q.x * 0.94 + q.y * 0.34, q.y * 0.94 - q.x * 0.34);
	float far = length(q), soft = fwidth(far) + 0.004;
	float ball = smoothstep(1 + soft, 1 - soft, far);
	float3 out_ = q.x * side + q.y * up - Way.xyz * sqrt(saturate(1 - far * far));
	float lit = smoothstep(-0.12, 0.75, dot(out_, Sun.xyz));
	float bent = tilted.y + 0.05 * tilted.x * tilted.x;
	float bands = Noise.Cloud(float2(bent * 7 + 3, tilted.x * 0.7 + 5)), storm = Noise.Cloud(tilted * float2(3, 11) + 9);
	float3 ground = lerp(float3(0.72, 0.40, 0.22), float3(0.95, 0.80, 0.62), smoothstep(0.30, 0.68, bands * 0.75 + storm * 0.25));
	light = ground * lit * ball * (0.55 + 0.45 * sqrt(saturate(1 - far * far)));
	cover = ball;
	float2 flat = float2(tilted.x, tilted.y / 0.24);
	float r = length(flat), grooves = 0.35 + 0.65 * Noise.Soft(float2(r * 17, 2));
	float ring = smoothstep(1.32, 1.38, r) * smoothstep(2.22, 2.14, r) * grooves * (1 - 0.85 * smoothstep(0.03, 0.0, abs(r - 1.86))) * (tilted.y < 0 ? 1 : 1 - ball);
	light = lerp(light, float3(0.90, 0.72, 0.52) * (0.35 + 0.65 * saturate(Sun.z + 0.4)), ring * 0.8);
	cover = max(cover, ring * 0.7);
	light *= Far * lerp(0.35, 1.0, Day);
	cover *= 1 - 0.93 * Day; // by day the lit air is before it, and only its light comes through
}
[branch] if (Day > 0.01 && d.z > 0.015)
{
	float2 p = d.xy / (d.z + 0.16) * 0.95 + float2(0.0045, 0.0021) * T;
	float2 bend = float2(Noise.Cloud(p * 0.9 + 3), Noise.Cloud(p * 0.9 + 17)) - 0.5;
	float2 drawn = float2(p.x * 0.80 + p.y * 0.35, p.y * 1.35 - p.x * 0.45);
	float field = Noise.Cloud(drawn * 0.55 + 11 + bend * 0.6), thin = Noise.Cloud(drawn * 2.1 + bend * 1.1 + 5), fine = Noise.Cloud(drawn * 7 + bend * 2 + 20);
	float veil = smoothstep(0.47, 0.80, field * 0.55 + thin * 0.42 + (fine - 0.5) * 0.26);
	veil *= smoothstep(0.015, 0.20, d.z) * Clouds;
	float round_ = pow(saturate(dot(d, Sun.xyz)), 10);
	float3 shine = lerp(float3(1.0, 0.93, 0.86), float3(1.0, 0.46, 0.20), Low) * (0.75 + 0.35 * thin + 1.3 * round_) * Bright * Day;
	light = light * (1 - veil) + shine * veil;
	cover = cover + veil * (1 - cover);
}
return float4(light * smoothstep(-0.01, 0.05, d.z), saturate(cover) * smoothstep(-0.01, 0.05, d.z));
""", {"Way": (0, 0.8, 0.6, 0), "Sun": (0, 0, 1, 0)}, {"Long": 0.0, "Wide": 0.09, "Day": 1.0, "Low": 0.0, "Clouds": 0.8, "Bright": 3.0, "Far": 1.2}, True, two_sided=True, use_translucency_vertex_fog=False)

# What stands in the crater many times over: the paints that come with a model are not made for that.
for name, model in (("M_RockSkin", "CraterRock"), ("M_SpireSkin", "CraterSpire"), ("M_PennantPole", "BorderFlag")):
    material(name, unreal.BlendMode.BLEND_OPAQUE, "return float4(Skin.rgb, 1);", {}, {"Long": 0.0}, lit=True, skin=(f"/Game/Krater/Machines/T_{model}_Color", f"/Game/Krater/Machines/T_{model}_Normal"))
# The grilles of the seller's shelves, and the small stones on the mountains: one model in four kinds of rock.
for name, model, code in (("M_BayGrilleSkin", "BayGrille", "return float4(Skin.rgb, 1);"), ("M_StoneSand", "CraterStone", "return float4(Skin.rgb, 1);"),
    ("M_StoneBasalt", "CraterStone", "return float4(lerp(float3(0.030, 0.024, 0.030), float3(0.150, 0.115, 0.115), saturate(dot(Skin.rgb, float3(1.2, 1.2, 1.2)))), 1);"),
    ("M_StoneSalt", "CraterStone", "return float4(lerp(float3(0.36, 0.25, 0.18), float3(0.80, 0.70, 0.58), saturate(dot(Skin.rgb, float3(1.2, 1.2, 1.2)))), 1);"),
    ("M_StoneCopper", "CraterStone", "float k = saturate(dot(Skin.rgb, float3(1.4, 1.4, 1.4))); return float4(lerp(float3(0.16, 0.070, 0.040), float3(0.125, 0.190, 0.115), smoothstep(0.25, 0.75, k)) * (0.6 + 0.6 * k), 1);")):
    material(name, unreal.BlendMode.BLEND_OPAQUE, code, {}, {"Long": 0.0}, lit=True, skin=(f"/Game/Krater/Machines/T_{model}_Color", f"/Game/Krater/Machines/T_{model}_Normal"))

# The northern lights: curtains that hang over the crater. Their lower edge is sharp and has a violet rim, over it they are green, and they fade upwards through violet into red. Each step goes through one height of them.
AURORA = NOISE + """
float3 d = normalize(P), light = 0;
[branch] if (d.z > 0.02)
{
	const int Steps = 26;
	float2 way = d.xy / (d.z + 0.10);
	float spread = length(way) * 1.5 / Steps, wide = max(0.075, spread * 0.8), jump = Noise.Any(d.xy * 731 + frac(T) * 13); // every point begins a little elsewhere, or the steps would show as lines
	[loop] for (int n = 0; n < Steps; n++)
	{
		float a = (n + jump) / Steps;
		float2 p = way * (1 + a * 1.5) * 0.9;
		float f = p.y + 0.55 * sin(p.x * 0.8 + T * 0.045) + 0.22 * sin(p.x * 2.1 - T * 0.07 + 1.3) + 0.09 * sin(p.x * 5.3 + T * 0.16);
		float row = floor(f * 0.55), off = (f * 0.55 - row - 0.5) / 0.55;
		float along = p.x + row * 7.7;
		float where_ = smoothstep(0.22, 0.60, Noise.Soft(float2(along * 0.55 + T * 0.02, row * 3.1 + T * 0.013)));
		float rays = 0.35 + 0.65 * Noise.Soft(float2(along * 9 + T * 0.25, row)) * (0.6 + 0.8 * Noise.Soft(float2(along * 23 - T * 0.4, row + 5)));
		float thin = exp(-off * off / (wide * wide)) * 0.075 / wide + 0.05 * exp(-off * off * 3);
		float high = smoothstep(0, 0.035, a) * exp(-a * (3.6 - 1.6 * rays));
		float3 ink = lerp(float3(0.62, 0.16, 0.85), float3(0.10, 1.0, 0.36), smoothstep(0.0, 0.10, a));
		ink = lerp(ink, float3(0.10, 0.62, 0.78), smoothstep(0.26, 0.46, a));
		ink = lerp(ink, float3(0.62, 0.15, 0.80), smoothstep(0.42, 0.62, a) * 0.85);
		ink = lerp(ink, float3(1.0, 0.10, 0.22), smoothstep(0.60, 0.90, a));
		light += ink * thin * high * rays * where_ * (1 + 1.6 * a);
	}
	light *= 15.0 / Steps * smoothstep(0.02, 0.20, d.z);
}
return float4(light * Bright * Show, 1);
"""
material("M_Aurora", unreal.BlendMode.BLEND_ADDITIVE, AURORA, {}, {"Long": 0.0, "Show": 1.0, "Bright": 1.0}, True, two_sided=True, use_translucency_vertex_fog=False)

# The six stones of the ring that leads to the moon: one grey rock in the colour of a layer.
material("M_MoonBoulder", unreal.BlendMode.BLEND_OPAQUE, "float k = saturate(dot(Skin.rgb, float3(0.6, 0.6, 0.6))); return float4(Colour.rgb * (0.10 + 1.5 * k), 1);", {"Colour": (0.5, 0.5, 0.5, 1)}, {"Long": 0.0}, lit=True,
    skin=("/Game/Krater/Machines/T_MoonBoulder_Color", "/Game/Krater/Machines/T_MoonBoulder_Normal"))
# What is in that ring, on a flat round disc. Fill lets golden light in from the rim to the middle, Show draws it away again from what lies behind: the ground of the moon under stars, or with Home the crater at night.
# It is drawn as if it lay far behind the disc, so it moves as one walks past.
material("M_MoonPortal", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, THREADS.replace("} Noise;", """	// How high the ground of the moon lies: dents with a rim, in two sizes
	float Land(float2 p)
	{
		float land = Cloud(p * 3) * 0.05 + Cloud(p * 11 + 4) * 0.02;
		for (int k = 0; k < 2; k++)
		{
			float2 g = p * (k ? 3.1 : 1.2) + k * 7.3, c = floor(g);
			for (int n = 0; n < 9; n++)
			{
				float2 o = c + float2(n % 3 - 1, n / 3 - 1);
				if (Any(o + 31 * k) > 0.5) { continue; }
				float wide = lerp(0.22, 0.50, Any(o + 5)), d = length(g - o - 0.3 - 0.4 * float2(Any(o + 11), Any(o + 23))) / wide;
				land += (k ? 0.05 : 0.12) * wide * (d < 1 ? 1.5 * d * d - 1 : 0.5 * exp(-(d - 1) * 5));
			}
		}
		return land;
	}
} Noise;""") + """
float2 q = P.xy * 0.02;
float r = length(q), a = atan2(q.y, q.x);
// The light: strands that run round the ring and wind inwards
float n = Noise.Cloud(float2(cos(a), sin(a)) * 1.6 + float2(T * 0.25, r * 2)), m = Noise.Cloud(float2(cos(a + r * 3 - T * 1.7), sin(a + r * 3 - T * 1.7)) * (2 + r * 9));
float u = a / 6.2831853 + 0.5 + r * 0.42 - T * 0.10, big = Noise.Thread(float2(u * 8 + n * 0.5, r * 3.1 + T * 0.7), 8, 6), thin = Noise.Thread(float2(u * 23, r * 7 + T * 1.6), 23, 9);
float strands = 0.10 + 0.95 * big + 0.60 * thin + 0.35 * m * m;
float front = 1.02 - Fill * 1.10 + (n - 0.5) * 0.22 * (1 - Fill) + 0.10 * (1 - Fill) * sin(a - T * 2.4); // how far in it has come
float gold = smoothstep(front - 0.02, front + 0.10, r);
float edge = exp(-pow((r - front) / 0.05, 2)) * step(0.001, Fill) * (1 - Show);
float gone = Show * 1.35 - 0.12 * (n - 0.5); // the picture opens from the middle outwards, and leaves a rim of light
float seen = 1 - smoothstep(min(gone, 0.90) - 0.16, min(gone, 0.90) + 0.02, r + 0.05 * (m - 0.5));
seen *= saturate(Show * 8);
float3 light = Colour.rgb * (0.10 + 1.7 * strands) + float3(1, 0.86, 0.55) * (big * big * 1.3 + thin * thin * 0.7 + edge * 1.5);
// What lies behind it
float3 d = -V, side = normalize(cross(A, float3(0, 0, 1)));
float into = max(abs(dot(d, A)), 0.2);
float turn = sign(dot(d, A)); // seen from behind, right is left
float2 s = float2(-q.x * turn, -q.y) + float2(-dot(d, side) * turn, d.z) / into * 0.55;
float3 view = 0;
float hill = Home > 0.5 ? -0.20 + 0.16 * Noise.Soft(float2(s.x * 1.3 + 4, 1)) + 0.03 * Noise.Soft(float2(s.x * 7, 3)) : -0.34 - 0.10 * s.x * s.x + 0.035 * Noise.Soft(float2(s.x * 5 + 2, 1));
if (s.y > hill)
{
	float2 g = s * 16, c = floor(g);
	float luck = Noise.Any(c), spark = smoothstep(0.10, 0.0, length(g - c - 0.25 - 0.5 * float2(Noise.Any(c + 3), Noise.Any(c + 9)))) * step(0.72, luck);
	view = spark * (0.6 + 0.4 * sin(T * 2 + luck * 60)) * lerp(float3(0.7, 0.8, 1), float3(1, 0.85, 0.7), Noise.Any(c + 17));
	view += Home > 0.5 ? float3(0.012, 0.014, 0.045) * (1.4 - s.y) : float3(0.004, 0.004, 0.010);
	float2 e = (s - (Home > 0.5 ? float2(-0.35, 0.42) : float2(0.36, 0.44))) / (Home > 0.5 ? 0.20 : 0.26); // the other world in its sky
	float o = length(e);
	if (o < 1)
	{
		float up = sqrt(1 - o * o), lit = saturate(dot(float3(e, up), float3(-0.62, 0.45, 0.64)));
		float3 rock = Home > 0.5 ? lerp(float3(0.34, 0.33, 0.36), float3(0.55, 0.30, 0.42), smoothstep(0.35, 0.65, Noise.Cloud(float2(e.x, e.y * 4) + 3))) : lerp(float3(0.52, 0.17, 0.06), float3(0.75, 0.40, 0.18), Noise.Cloud(float2(e.x * 1.5 + T * 0.01, e.y * 5) + 8));
		view = rock * (lit * 1.5 + 0.02) * smoothstep(1, 0.93, o);
	}
}
else
{
	float far = 0.30 / (hill - s.y + 0.16); // how far away this bit of ground is
	float2 w = float2(s.x * far, far) * 2.4 + float2(T * 0.015, 0);
	float here = Noise.Land(w), slope = (Noise.Land(w + float2(0.03, 0.02)) - here) / 0.036;
	float3 rock = Home > 0.5 ? lerp(float3(0.30, 0.075, 0.03), float3(0.50, 0.17, 0.06), Noise.Cloud(w * 2)) : lerp(float3(0.36, 0.35, 0.38), float3(0.60, 0.58, 0.60), Noise.Cloud(w * 2));
	view = rock * saturate(0.55 + slope * 1.5) * (Home > 0.5 ? 0.35 : 0.75);
}
float3 all = lerp(light * gold * Bright, view + Colour.rgb * (big * 0.55 + thin * 0.35) * smoothstep(0.45, 0.95, r), seen);
float torn = smoothstep(1.0, 0.95, r + 0.05 * m); // ends inside the stones, not in a cut line
return float4(all * torn, saturate(max(gold * 0.75, seen)) * torn);
""", {"Colour": (1.0, 0.42, 0.07, 1)}, {"Long": 0.0, "Fill": 0.0, "Show": 0.0, "Bright": 2.0, "Home": 0.0}, True, use_translucency_vertex_fog=False)

# The veins of light in the moon, on a tube: U.x runs from the tip to the heart. Flow is how far the light has come. Before that it only glimmers.
VEIN = """
float lit = Flow >= 1 ? 1 : 1 - smoothstep(Flow * 1.1 - 0.08, Flow * 1.1, U.x);
float front = Flow > 0 && Flow < 1 ? exp(-pow((U.x - Flow * 1.1 + 0.04) * 22, 2)) : 0;
float run = pow(0.5 + 0.5 * sin(6.2831853 * (U.x * 9 - T * 0.9)), 3);
"""
material("M_MoonVein", unreal.BlendMode.BLEND_OPAQUE, VEIN + """
float glimmer = 0.10 + 0.16 * pow(0.5 + 0.5 * sin(T * 1.6 + U.x * 30), 2);
return float4(Colour.rgb * (glimmer * (0.4 + 0.6 * f) + lit * (0.9 + 1.4 * run) * (0.5 + f) + front * 9) * Bright, 1);
""", {"Colour": (1.0, 0.42, 0.07, 1)}, {"Long": 0.0, "Flow": 0.0, "Bright": 2.0}, True, sheet=True)
# The same seen through the ground, for a scanner and while the light runs down.
material("M_MoonVeinThrough", unreal.BlendMode.BLEND_TRANSLUCENT, VEIN + """
float show = saturate(0.35 + 0.35 * run + lit * 0.4 + front) * Show * smoothstep(0, 0.02, U.x);
return float4(Colour.rgb * (0.8 + 1.2 * lit + 5 * front) * (0.6 + 0.4 * f) * Bright, show * Cover);
""", {"Colour": (1.0, 0.50, 0.12, 1)}, {"Long": 0.0, "Flow": 0.0, "Show": 1.0, "Cover": 0.75, "Bright": 1.3}, True, sheet=True, disable_depth_test=True)
# Cracks in the ground over a vein's tip, laid onto it from above. They run out from the middle, and light comes out of them.
material("M_MoonCrack", unreal.BlendMode.BLEND_TRANSLUCENT, NOISE + """
float2 p = (U - 0.5) * 2;
float r = length(p), a = atan2(p.y, p.x);
float2 s = p * 3.2 + Seed;
float2 bent = p + 0.22 * (float2(Noise.Cloud(s), Noise.Cloud(s + 7)) - 0.5);
float a2 = atan2(bent.y, bent.x) / 6.2831853 + 0.5;
float way = a2 * 7 + Seed, line_ = abs(frac(way) - 0.5) * 2;
float wide = 0.05 * (1 - r) * Wide, off = (1 - line_) * length(bent) * 0.45;
float2 c = floor(s * 1.6), q = frac(s * 1.6);
float near1 = 9, near2 = 9;
for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++)
{
	float2 o = float2(x, y), at = o + float2(Noise.Any(c + o), Noise.Any(c + o + 31)) - q;
	float d = length(at);
	if (d < near1) { near2 = near1; near1 = d; } else near2 = min(near2, d);
}
float net = near2 - near1;
float core = smoothstep(wide, 0, off) + smoothstep(0.10 * Wide, 0, net) * smoothstep(0.75, 0.15, r);
float halo = exp(-off * 14) * 0.25 + exp(-net * 9) * 0.12 * smoothstep(0.8, 0.1, r);
float edge = smoothstep(1.0, 0.45, r);
return float4(Colour.rgb * (core * 3 + halo) * edge * Glow * Bright, saturate(core * edge));
""", {"Colour": (1.0, 0.42, 0.07, 1)}, {"Long": 0.0, "Glow": 1.0, "Bright": 2.5, "Seed": 0.0, "Wide": 1.0}, sheet=True, material_domain=unreal.MaterialDomain.MD_DEFERRED_DECAL)
# The light in the golden seal, seen from above: Fill lets it run from the middle to the rim. Before that it only glimmers.
material("M_SealGlow", unreal.BlendMode.BLEND_OPAQUE, """
float r = length(P.xy) / 135;
float lit = Fill >= 1 ? 1 : 1 - smoothstep(Fill * 1.15 - 0.12, Fill * 1.15, r);
float front = Fill > 0 && Fill < 1 ? exp(-pow((r - Fill * 1.15 + 0.06) * 14, 2)) : 0;
float run = pow(0.5 + 0.5 * sin(6.2831853 * (r * 1.2 - T * 0.45)), 4);
float glimmer = 0.05 + 0.10 * pow(0.5 + 0.5 * sin(T * 1.1 - r * 2), 3);
return float4(Colour.rgb * (glimmer * (0.4 + 0.6 * f) + lit * (0.9 + 0.8 * run) * (0.5 + 0.7 * f) + front * 7) * Bright, 1);
""", {"Colour": (1.0, 0.46, 0.09, 1)}, {"Long": 0.0, "Fill": 0.0, "Bright": 2.5}, True)
# A line of gold on the ground, on a strip: U.x is how many metres it is from the seal, U.y runs across. Front is how far the light has come.
material("M_SealThread", unreal.BlendMode.BLEND_ADDITIVE, """
float x = abs(U.y * 2 - 1);
float wide = 0.17 + 0.04 * sin(U.x * 1.7) + 0.03 * sin(U.x * 4.3);
float core = smoothstep(wide, wide * 0.45, x), halo = pow(saturate(1 - x), 3) * 0.16;
float behind = Front - U.x;
float lit = smoothstep(0, 0.25, behind), head = lit * exp(-max(behind, 0) * 0.55);
float run = pow(0.5 + 0.5 * sin(6.2831853 * (U.x * 0.09 - T * 0.55)), 6);
return float4(Colour.rgb * (core * (0.75 + 1.1 * run) + halo * (1 + run) + head * (core * 5 + halo * 6)) * lit * Bright, 1);
""", {"Colour": (1.0, 0.46, 0.09, 1)}, {"Long": 0.0, "Front": 0.0, "Bright": 2.2}, True, sheet=True, two_sided=True, sway="""
// along the line of sight, so that it looks the same, but the uneven ground does not cut it
float3 eye = DFHackToFloat(ResolvedView.WorldCameraOrigin) - W;
return eye * min(0.5, 28 / max(length(eye), 1));
""")
# The floor round the seal, laid onto it from above: gold in the finest cracks of the ground, and rings that run outwards. Fill is how far it has come.
material("M_SealFloor", unreal.BlendMode.BLEND_TRANSLUCENT, NOISE + """
float2 p = (U - 0.5) * 2;
float r = length(p), fade = smoothstep(1.0, 0.35, r);
float2 s = p * 6;
s += 0.7 * (float2(Noise.Cloud(s * 0.7), Noise.Cloud(s * 0.7 + 9)) - 0.5);
float2 c = floor(s), q = frac(s);
float near1 = 9, near2 = 9;
for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++)
{
	float2 o = float2(x, y), at = o + float2(Noise.Any(c + o), Noise.Any(c + o + 31)) - q;
	float d = length(at);
	if (d < near1) { near2 = near1; near1 = d; } else near2 = min(near2, d);
}
float net = near2 - near1;
float lit = 1 - smoothstep(Fill * 1.2 - 0.15, Fill * 1.2, r);
float ring_ = Fill > 0 && Fill < 1 ? exp(-pow((r - Fill * 1.2 + 0.08) * 12, 2)) : 0;
float wave = pow(0.5 + 0.5 * sin(6.2831853 * (r * 1.6 - T * 0.35)), 6);
float veins = smoothstep(0.055, 0.01, net) * (0.5 + 0.8 * wave) + exp(-net * 12) * 0.10;
float haze = 0.05 + 0.10 * wave * fade;
return float4(Colour.rgb * ((veins + haze) * lit * 1.6 + ring_ * (0.7 + 3 * smoothstep(0.1, 0, net))) * fade * Bright, saturate(veins * lit * fade * 0.6));
""", {"Colour": (1.0, 0.46, 0.09, 1)}, {"Long": 0.0, "Fill": 0.0, "Bright": 1.6}, True, sheet=True, material_domain=unreal.MaterialDomain.MD_DEFERRED_DECAL)
# The sky is the lid of a shell as wide as 1, in whose middle the crater lies. It turns up round its hinge on the horizon by Angle. Over gives how high over the lid's lip one
# sees it that way, or less than nothing where it leaves the view free. KraterLid.cpp has the same sum.
LID = """
struct FLid
{
	float3 At, Up;
	float Over(float3 d, float3 hinge, float angle)
	{
		float s = sin(angle), c = cos(angle);
		float3 middle = hinge * (1 - c) + float3(0, 0, s);
		Up = float3(0, 0, c) + hinge * s;
		At = 0;
		float b = dot(d, middle), q = b * b - dot(middle, middle) + 1;
		if (q < 0) return -1;
		At = d * (b - sqrt(q)) - middle;
		if (b > sqrt(q) && dot(At, Up) >= 0) return dot(At, Up);
		At = d * (b + sqrt(q)) - middle;
		return b + sqrt(q) > 0 ? dot(At, Up) : -1;
	}
	// how far it is to the next rib or ring on the inside of a lid
	float Ribs(float3 at, float3 up, float3 hinge)
	{
		float3 x = normalize(cross(hinge, up)), y = cross(up, x);
		float high = dot(at, up), turn = atan2(dot(at, y), dot(at, x)) / 6.2831853 * 10;
		float rib = abs(frac(turn) - 0.5) / 10 * 6.2831853 * sqrt(saturate(1 - high * high));
		float ring_ = asin(clamp(high, -1, 1)) / 0.2094 - 0.17;
		return min(high > 0.90 ? 1 : rib, abs(frac(ring_) - 0.5) * 0.2094);
	}
} Lid;
"""
# The ball on which that is seen: the golden lines that run up the sky and meet over the crater (Rise), then the lip of the lid, and behind it the world that ours lies in.
material("M_SkyVault", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, NOISE + LID + """
float3 d = -normalize(V), hinge = Hinge.xyz;
float h = Lid.Over(d, hinge, Angle), lid = smoothstep(-0.003, 0.003, h), bright = lerp(0.8, 4.2, Day), over = smoothstep(-0.03, 0.01, d.z);
float3 gold = float3(1, 0.50, 0.11), light = 0;
float cover = 0;
[branch] if (lid > 0 && Rise > 0)
{
	float dist = Lid.Ribs(Lid.At, Lid.Up, hinge);
	float behind = Rise * 1.12 - h, lit = smoothstep(0, 0.05, behind), head = lit * exp(-max(behind, 0) * 9) * step(Rise, 0.999);
	float run = pow(0.5 + 0.5 * sin(6.2831853 * (h * 1.6 - T * 0.4)), 4);
	float rib = smoothstep(0.0065, 0.0025, dist) + exp(-dist * 70) * 0.35 + exp(-dist * 16) * 0.07;
	float knob = exp(-max(0, 1 - h) * 55) * smoothstep(0.9, 1.0, Rise);
	light = gold * bright * (rib * lit * Glow * (0.55 + 0.5 * run) + head * (rib * 2.5 + 0.10) + knob * Glow * 1.6);
	cover = saturate(rib * lit * Glow * 0.5);
	float lip = smoothstep(0.052, 0.046, h) * smoothstep(0, 0.02, Angle);
	float groove = 0.55 + 0.45 * sin(saturate(h / 0.05) * 9.4 + 0.6);
	float3 x = normalize(cross(hinge, Lid.Up)), y = cross(Lid.Up, x);
	float turn = atan2(dot(Lid.At, y), dot(Lid.At, x)) / 6.2831853 * 90, bead = smoothstep(0.24, 0.12, length(float2(frac(turn) - 0.5, (h - 0.026) * 14)));
	float3 metal = lerp(float3(0.16, 0.075, 0.020), float3(0.95, 0.52, 0.16), groove * (0.6 + 0.4 * Noise.Soft(float2(turn * 0.7, h * 90)))) * bright * 0.55 + bead * float3(1, 0.78, 0.42) * bright * 1.6;
	light = lerp(light, metal, lip);
	cover = lerp(cover, 1, lip);
}
[branch] if (lid < 1 && Angle > 0)
{
	float turn = atan2(d.y, d.x), high = d.z;
	float3 low = float3(1.0, 0.55, 0.27), middle = float3(0.62, 0.27, 0.40), top = float3(0.075, 0.070, 0.24);
	float3 far = lerp(lerp(low, middle, smoothstep(0.05, 0.45, high)), top, smoothstep(0.35, 0.95, high));
	float2 p = d.xy / (high + 0.35) * 1.3 + float2(0.0016, 0.0007) * T;
	float2 bend = float2(Noise.Cloud(p + 3), Noise.Cloud(p + 17)) - 0.5;
	float cloud = smoothstep(0.42, 0.78, Noise.Cloud(p * float2(0.9, 1.9) + bend * 1.3 + 7) * 0.75 + Noise.Cloud(p * 4 + bend * 2) * 0.25);
	far = lerp(far, lerp(float3(1.0, 0.62, 0.42), float3(0.42, 0.24, 0.46), smoothstep(0.2, 0.9, high)), cloud * 0.65);
	float2 star = d.xy / (high + 0.6) * 26, cell = floor(star);
	float luck = Noise.Any(cell + 51);
	far += (luck > 0.86) * exp(-length(frac(star) - 0.5 - 0.3 * (float2(Noise.Any(cell), Noise.Any(cell + 9)) - 0.5)) * 13) * smoothstep(0.35, 0.8, high) * (1 - cloud) * float3(1, 0.86, 0.66) * 2.4;
	float bar = Lid.Ribs(d, float3(0, 0, 1), hinge);
	far += gold * (smoothstep(0.006, 0.002, bar) * 0.30 + exp(-bar * 60) * 0.10) * (1 - 0.7 * cloud) * smoothstep(0.90, 0.80, high); // that world has a lid too
	float wall = 0.30 + 0.05 * sin(turn * 3 + 1) + 0.03 * sin(turn * 7) + 0.012 * Noise.Cloud(float2(turn * 22, 3)); // the rim of that world's crater, with the layers of ours
	float deep = saturate((wall - high) / 0.32) * 6 + 0.35 * (Noise.Cloud(float2(turn * 9, high * 16)) - 0.5);
	float3 ground = deep < 1 ? float3(0.78, 0.30, 0.14) : deep < 2 ? float3(0.88, 0.58, 0.16) : deep < 3 ? float3(0.42, 0.55, 0.70) : deep < 4 ? float3(0.36, 0.14, 0.62) : deep < 5 ? float3(0.12, 0.50, 0.40) : float3(0.72, 0.08, 0.32);
	ground *= 0.55 + 0.75 * Noise.Cloud(float2(turn * 14 + high * 5, high * 30));
	ground = lerp(ground, low, 0.58);
	far = lerp(far, ground, smoothstep(wall + 0.002, wall - 0.002, high));
	float sun = saturate(dot(d, Sun.xyz));
	far += Day * float3(1, 0.86, 0.62) * (pow(sun, 900) * 9 + pow(sun, 40) * 0.5);
	far *= bright * Far;
	far += gold * bright * exp(-saturate(-h) * 26) * 0.55; // the light of the lip
	light = lerp(far, light, lid);
	cover = lerp(1, cover, lid);
}
return float4(light * over, saturate(cover) * over);
""", {"Hinge": (1, 0, 0, 0), "Sun": (0, 0, 1, 0)}, {"Long": 0.0, "Angle": 0.0, "Rise": 0.0, "Glow": 1.0, "Day": 1.0, "Far": 0.3}, True, two_sided=True, use_translucency_vertex_fog=False)
# The robot of that world, a kilometre tall. No light of ours reaches it, so it is shaded here: its own low sun, the sky, and from below the gold that shines out of our crater. The lid hides it as long as it is before it.
material("M_SkyGiant", unreal.BlendMode.BLEND_MASKED, LID + """
float3 d = -normalize(V), n = normalize(N);
float free_ = Lid.Over(d, Hinge.xyz, Angle) < 0 ? 1 : 0;
float3 own = lerp(Texture2DSample(Skin, SkinSampler, U).rgb, 1, Bare) * Tint.rgb;
float bright = lerp(0.8, 4.2, Day);
float key = saturate(dot(n, normalize(-Hinge.xyz * 0.35 + cross(Hinge.xyz, float3(0, 0, 1)) * 0.8 + float3(0, 0, 0.55)))), under = pow(saturate(0.45 - 0.55 * n.z), 2), rim = pow(1 - saturate(dot(n, V)), 3);
float3 light = float3(1.0, 0.74, 0.50) * key * 1.25 + float3(0.30, 0.22, 0.36) * (0.6 + 0.4 * n.z) + float3(1, 0.48, 0.10) * under * 0.75;
float3 seen = own * light + rim * float3(1.0, 0.52, 0.28) * 0.45 + Shine.rgb;
seen = lerp(seen, float3(0.92, 0.48, 0.30), lerp(Haze, Haze * 0.25, smoothstep(0.1, 0.8, d.z)));
return float4(seen * bright * Far, free_);
""", {"Hinge": (1, 0, 0, 0), "Tint": (1, 1, 1, 1), "Shine": (0, 0, 0, 0)}, {"Long": 0.0, "Angle": 0.0, "Bare": 0.0, "Day": 1.0, "Far": 0.3, "Haze": 0.35}, sheet=True, chart="Skin", used_with_skeletal_mesh=True)
# The crystal that the giant lets fall: clear and deep, with light in its heart and along its edges. The sheet goes from 0 at an edge to 1 in the middle of a face.
material("M_GiftCrystal", unreal.BlendMode.BLEND_OPAQUE, NOISE + """
float high = saturate(P.z / 100), edge = U.y, pulse = 0.85 + 0.15 * sin(T * 1.7 + high * 5);
float3 in_ = P * 0.09 - reflect(V, N) * 0.9; // what is inside moves against its skin as one walks round it
float veil = Noise.Cloud(in_.xy * 1.3 + in_.z * 0.6 + float2(0, T * 0.03)), crack = smoothstep(0.035, 0.0, abs(Noise.Cloud(in_.xz * 0.8 + in_.y) - 0.5));
float line_ = smoothstep(0.07, 0.015, edge) + exp(-edge * 7) * 0.35;
float heart = pow(f, 1.6) * (0.35 + 0.65 * veil) * smoothstep(1.0, 0.25, high);
float3 deep = Colour.rgb * float3(0.10, 0.22, 0.34), pale = lerp(Colour.rgb, 1, 0.55);
float3 light = deep * (0.5 + 0.8 * veil) + Colour.rgb * heart * 0.75 * pulse + pale * (line_ * 0.8 + crack * 0.28 * f) + pale * pow(1 - f, 3) * 0.45;
return float4(light * Glow, 1);
""", {"Colour": (0.06, 0.80, 0.76, 1)}, {"Long": 0.0, "Glow": 1.0}, True, lit=True, glass=0.08, sheet=True)
# The heart of the moon: dark rock, on a ball. Crack opens it, and Glow lets the light behind the cracks burn through all of it.
material("M_MoonHeartRock", unreal.BlendMode.BLEND_OPAQUE, CRACKS.replace("float loose = saturate(C.r);", "").replace("float3 bent = Cracks.Bent(P), big, small;", "") + """
float3 big, small, p = P * 0.085;
p += 0.25 * sin(p.yzx * 2.3 + 1);
float a = Cracks.Near(p, big).w, b = Cracks.Near(p * 2.7 + 5, small).w / 2.7;
float open = 0.055 * Crack + 0.03 * Glow;
float gap = smoothstep(open, open * 0.3, a) + 0.7 * smoothstep(open * 0.45, 0, b);
float halo = exp(-a * 16) * 0.35;
float3 ember = Colour.rgb * (gap * 5 + halo) * Crack * (0.75 + 0.45 * Beat);
float3 fire = lerp(Colour.rgb, float3(1, 0.86, 0.55), 0.45) * (1.6 + 1.2 * pow(f, 1.5) + 0.5 * sin(a * 18 - T * 2));
float3 rock = float3(0.030, 0.026, 0.034) * (0.35 + 1.3 * Cracks.Any(big).x) * (0.35 + 0.65 * f);
return float4((rock * (1 - Glow) + ember + fire * Glow * 2.4) * Bright, 1);
""", {"Colour": (1.0, 0.40, 0.06, 1)}, {"Long": 0.0, "Crack": 0.0, "Glow": 0.0, "Beat": 0.0, "Bright": 1.0}, True)
# Laid over a stone of the ring whose vein is awake.
material("M_MoonStoneLight", unreal.BlendMode.BLEND_ADDITIVE, "return float4(Colour.rgb * Glow * (0.22 + 1.3 * pow(1 - f, 2)), 1);", {"Colour": (1.0, 0.42, 0.07, 1)}, {"Long": 0.0, "Glow": 0.0})
# Laid over the moon's heart once it burns: slow bubbles of fire, dark between them. Glow lets them in.
material("M_MoonHeartFire", unreal.BlendMode.BLEND_ADDITIVE, CRACKS.replace("float loose = saturate(C.r);", "").replace("float3 bent = Cracks.Bent(P), big, small;", "") + """
float3 big, small, p = P * 0.075;
p += 0.35 * sin(p.yzx * 1.9 + T * 0.35) + 0.16 * sin(p.zxy * 4.7 - T * 0.6);
float a = Cracks.Near(p, big).w, b = Cracks.Near(p * 2.6 + 0.3 * sin(T * 0.4), small).w;
float hot = smoothstep(0.02, 0.45, a) * (0.55 + 0.45 * sin(T * 1.3 + 6.28 * Cracks.Any(big).x)), grain = smoothstep(0, 0.4, b);
float heat = saturate(0.18 + 0.62 * hot + 0.30 * grain * hot);
float3 fire = lerp(float3(0.55, 0.05, 0.004), Colour.rgb, smoothstep(0.1, 0.6, heat));
fire = lerp(fire, float3(1.0, 0.72, 0.30), smoothstep(0.62, 1.0, heat));
return float4(fire * (0.35 + 1.5 * heat * heat) * (0.75 + 0.6 * pow(1 - f, 2)) * Glow * Bright, 1);
""", {"Colour": (1.0, 0.30, 0.03, 1)}, {"Long": 0.0, "Glow": 0.0, "Bright": 1.0}, True)
