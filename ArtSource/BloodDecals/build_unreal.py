"""Run with UnrealEditor-Cmd -run=PythonScript -script=<this file>."""
from pathlib import Path
import json
import traceback
import unreal

ROOT = Path(__file__).resolve().parent
DEST = '/Game/Art/Generated/BloodDecals'
LIB = unreal.EditorAssetLibrary
MAT = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
SHAPES = {
    'Smear': ['PalmDrag', 'ThinDrag', 'DiagonalWipe', 'DownwardWipe'],
    'Spray': ['FanSpray', 'RadialImpact', 'SideSpray', 'DripSpray'],
}


def asset(name, cls, factory, sub=''):
    folder = DEST + ('/' + sub if sub else '')
    existing = LIB.load_asset(folder + '/' + name) if LIB.does_asset_exist(folder + '/' + name) else None
    if existing:
        assert isinstance(existing, cls), 'Unexpected existing asset: ' + name
        return existing
    result = TOOLS.create_asset(name, folder, cls, factory)
    assert result, 'Asset creation failed: ' + name
    return result


def save(obj):
    assert LIB.save_loaded_asset(obj, only_if_is_dirty=False), obj.get_path_name()


def expression(material, cls, x, y, **props):
    node = MAT.create_material_expression(material, cls, x, y)
    assert node
    for key, value in props.items():
        node.set_editor_property(key, value)
    return node


def connect(a, output, b, input_name):
    assert MAT.connect_material_expressions(a, output, b, input_name), (a, output, b, input_name)


def main():
    LIB.make_directory(DEST)
    textures = {}
    for kind in SHAPES:
        name = f'T_Blood_{kind}Atlas'
        tex = LIB.load_asset(DEST+'/Textures/'+name)
        if not tex:
            task = unreal.AssetImportTask()
            task.set_editor_property('filename', str(ROOT/(name+'.png')))
            task.set_editor_property('destination_path', DEST+'/Textures')
            task.set_editor_property('destination_name', name)
            task.set_editor_property('automated', True)
            task.set_editor_property('replace_existing', False)
            task.set_editor_property('save', True)
            TOOLS.import_asset_tasks([task])
            tex = LIB.load_asset(DEST+'/Textures/'+name)
        assert isinstance(tex, unreal.Texture2D), name
        tex.set_editor_property('srgb', True)
        tex.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_DEFAULT)
        tex.set_editor_property('compression_no_alpha', False)
        # Original generated RGBA is preserved, including its non-power-of-two dimensions.
        tex.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property('never_stream', True)
        tex.set_editor_property('address_x', unreal.TextureAddress.TA_CLAMP)
        tex.set_editor_property('address_y', unreal.TextureAddress.TA_CLAMP)
        save(tex)
        textures[kind] = tex

    master = asset('M_BloodDecal_Master', unreal.Material, unreal.MaterialFactoryNew())
    MAT.delete_all_material_expressions(master)
    master.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT)
    master.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    master.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_DEFAULT_LIT)

    uv = expression(master, unreal.MaterialExpressionTextureCoordinate, -1050, -200, u_tiling=0.5, v_tiling=0.5)
    offset = expression(master, unreal.MaterialExpressionVectorParameter, -1050, 10,
                        parameter_name='ShapeUVOffset', default_value=unreal.LinearColor(0,0,0,0), group='Shape (atlas cell)')
    mask = expression(master, unreal.MaterialExpressionComponentMask, -820, 10, r=True, g=True, b=False, a=False)
    add = expression(master, unreal.MaterialExpressionAdd, -600, -160)
    connect(offset, '', mask, 'Input')
    connect(uv, '', add, 'A')
    connect(mask, '', add, 'B')
    texture = expression(master, unreal.MaterialExpressionTextureSampleParameter2D, -350, -160,
                         parameter_name='BloodAtlas', texture=textures['Smear'], group='Shape (atlas cell)')
    connect(add, '', texture, 'UVs')
    tint = expression(master, unreal.MaterialExpressionVectorParameter, -340, 180,
                      parameter_name='BloodTint', default_value=unreal.LinearColor(.65,.22,.16,1), group='Appearance')
    colour = expression(master, unreal.MaterialExpressionMultiply, 20, -120)
    connect(texture, 'RGB', colour, 'A')
    connect(tint, '', colour, 'B')
    assert MAT.connect_material_property(colour, '', unreal.MaterialProperty.MP_BASE_COLOR)
    opacity = expression(master, unreal.MaterialExpressionScalarParameter, -330, 410,
                         parameter_name='Opacity', default_value=.9, slider_min=0, slider_max=1, group='Appearance')
    multiply_alpha = expression(master, unreal.MaterialExpressionMultiply, 20, 170)
    connect(texture, 'A', multiply_alpha, 'A')
    connect(opacity, '', multiply_alpha, 'B')
    assert MAT.connect_material_property(multiply_alpha, '', unreal.MaterialProperty.MP_OPACITY)
    for name, value, prop, y in [('Roughness',.8,unreal.MaterialProperty.MP_ROUGHNESS,410),
                                  ('Specular',.2,unreal.MaterialProperty.MP_SPECULAR,610)]:
        node = expression(master, unreal.MaterialExpressionScalarParameter, 30, y,
                          parameter_name=name, default_value=value, slider_min=0, slider_max=1, group='Appearance')
        assert MAT.connect_material_property(node, '', prop)
    MAT.layout_material_expressions(master)
    compile_errors = list(MAT.recompile_material(master))
    assert not compile_errors, 'Material shader compile errors: ' + repr(compile_errors)
    assert not MAT.get_material_error_expressions(master), 'Material contains expressions with errors'
    save(master)

    records = []
    for kind, shapes in SHAPES.items():
        for i, shape in enumerate(shapes):
            uv_offset = unreal.LinearColor((i%2)*.5,(i//2)*.5,0,0)
            for state in ['Fresh', 'Dried']:
                fresh = state == 'Fresh'
                name = f'MI_Blood_{kind}_{i+1:02}_{shape}_{state}'
                mi = asset(name, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew(), 'Instances/'+kind)
                MAT.set_material_instance_parent(mi, master)
                assert MAT.set_material_instance_texture_parameter_value(mi, 'BloodAtlas', textures[kind])
                assert MAT.set_material_instance_vector_parameter_value(mi, 'ShapeUVOffset', uv_offset)
                tint_val = unreal.LinearColor(.65,.22,.16,1) if fresh else unreal.LinearColor(.27,.14,.09,1)
                assert MAT.set_material_instance_vector_parameter_value(mi, 'BloodTint', tint_val)
                params = {'Opacity':.93 if fresh else .78,'Roughness':.23 if fresh else .88,'Specular':.42 if fresh else .16}
                for key,val in params.items():
                    assert MAT.set_material_instance_scalar_parameter_value(mi,key,val)
                MAT.update_material_instance(mi)
                save(mi)
                assert mi.get_editor_property('parent') == master
                assert MAT.get_material_instance_texture_parameter_value(mi,'BloodAtlas') == textures[kind]
                got_offset = MAT.get_material_instance_vector_parameter_value(mi,'ShapeUVOffset')
                assert abs(got_offset.r-uv_offset.r) < .001 and abs(got_offset.g-uv_offset.g) < .001
                for key,val in params.items():
                    assert abs(MAT.get_material_instance_scalar_parameter_value(mi,key)-val) < .001
                records.append({'asset':mi.get_path_name(),'kind':kind,'shape':shape,'state':state,
                                'uv_offset':[uv_offset.r,uv_offset.g],'parameters':params})
    assert len(records)==16
    summary = {'status':'success','shader_compile_errors':compile_errors,'master':master.get_path_name(),'domain':str(master.get_editor_property('material_domain')),
               'textures':[t.get_path_name() for t in textures.values()],'instances':records}
    (ROOT/'assets.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2),encoding='utf-8')
    if (ROOT/'build_error.txt').exists():
        (ROOT/'build_error.txt').unlink()
    unreal.log('BLOOD_DECALS_BUILD_SUCCESS: 2 RGBA textures, 1 decal master, 16 verified material instances')


try:
    main()
except Exception:
    (ROOT/'build_error.txt').write_text(traceback.format_exc(),encoding='utf-8')
    raise
