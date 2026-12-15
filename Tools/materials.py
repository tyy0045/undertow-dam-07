"""Run using UE's PythonScript commandlet with the project open."""
import unreal as ue

E = ue.MaterialEditingLibrary
lib = ue.EditorAssetLibrary
folder = '/Game/Undertow'
if not lib.does_directory_exist(folder):
    lib.make_directory(folder)
P = ue.MaterialProperty
for mode in ['Metal', 'Flow', 'Rime']:
    name = 'M_' + mode
    path = folder+'/'+name
    m = lib.load_asset(path) if lib.does_asset_exist(path) else ue.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,ue.Material,ue.MaterialFactoryNew())
    E.delete_all_material_expressions(m)
    def expr(kind, x,y,**opts):
        val = E.create_material_expression(m, getattr(ue,'MaterialExpression'+kind),x,y)
        for k,v in opts.items():
            val.set_editor_property(k,v)
        return val
    tint = expr('VectorParameter',-1200,-300,parameter_name='Tint',default_value=ue.LinearColor(.12,.2,.25,1))
    glow = expr('ScalarParameter',-800,300,parameter_name='Glow',default_value=0)
    rough = expr('ScalarParameter',-350,400,parameter_name='Rough',default_value=.51 if mode=='Metal' else .20)
    metal = expr('ScalarParameter',-350,250,parameter_name='Alloy',default_value=.29 if mode=='Metal' else .03)
    pos = expr('WorldPosition',-1200,-65)
    args = [('Pigment',tint),('LocationWS',pos)]
    if mode=='Metal':
        args.append(('Enamel',glow))
        args.append(('Polish',rough))
    if mode=='Flow':
        args.append(('ClockFlow',expr('ScalarParameter',-1150,160,parameter_name='StreamTime',default_value=0)))
    code = {
    'Metal':"""
// Tri-planar brushed enamel, dark water stains and broken oxidised flecks.
// Derivatives stop hairline machining marks aliasing in the distance.
struct Coating {
    float Noise(float2 p) {
        float2 b=floor(p), f=frac(p);
        f=f*f*(3.-2.*f);
        float4 q=frac(dot(b,float2(.1031,.13787))+float4(0,.1031,.13787,.24097));
        q*=q+37.17; q*=q+q;
        float4 k=frac(q);
        return lerp(lerp(k.x,k.y,f.x),lerp(k.z,k.w,f.x),f.y);
    }
};
Coating alloy;
float3 pt=LocationWS;
float3 axis=abs(normalize(cross(ddy(pt),ddx(pt))+float3(0,0,1e-6)));
float2 p=axis.z>max(axis.x,axis.y)?pt.xy:(axis.x>axis.y?pt.yz:pt.xz);
float wide=alloy.Noise(p*.013);
float pool=alloy.Noise(p*.047+.68*wide);
float stain=alloy.Noise(p*float2(.107,.012));
float patina=alloy.Noise(p*.265+stain);
float attenuation=1.-smoothstep(.24,1.35,length(fwidth(p)));
float grain=lerp(.48,alloy.Noise(p*2.4),attenuation);
float cut=alloy.Noise(float2(dot(p,float2(.051,.011)),dot(p,float2(-.27,1.44))));
float scuff=pow(saturate(cut),12.)*attenuation;
float damp=smoothstep(.43,.66,wide*.39+pool*.39+stain*.22);
float chipped=smoothstep(.75,.86,patina*.42+grain*.28+stain*.30);
float3 raw=Pigment.rgb*(.83+.17*grain+.105*patina+.11*wide-.195*damp);
raw+=float3(.19,.21,.23)*scuff+.041*chipped;
raw=lerp(raw,raw*float3(1.13,.64,.4)+float3(.045,.012,.006),
    .48*chipped*saturate(Polish*2.));
return lerp(raw,Pigment.rgb,saturate(Enamel*1.32));
""",
    'Flow':"""
float2 p=LocationWS.xy;
float2 q=(p+float2(0,ClockFlow*550.))*float2(.016,.006);
q+=float2(.91*sin(q.y*1.72+.63*q.x)+.18*cos(q.y*5.6),.47*cos(q.x*1.37-q.y));
float h=sin(q.x*1.7+.97*sin(q.y*2.7))+.48*cos(4.1*q.x+.83*q.y+.56*sin(2.*q.x));
float stream=sin(11.*q.x+1.51*q.y+1.96*h)+.48*cos(q.x*24.+2.9*q.y+4.*h);
float foam=smoothstep(1.3,1.995,h+stream*.53);
float streak=smoothstep(1.11,1.5,stream);
float light=saturate(.26+.22*h+.17*cos(q.x*4.+q.y+ClockFlow)+.08*stream);
return lerp(float3(.002,.019,.035),Pigment.rgb*1.18,light)+float3(.64,.9,1.)*(foam*.66+streak*.18);
""",
    'Rime':"""
float2 p=LocationWS.xy*.013;
p+=.015*sin(p.yx*19.)+.042*sin(p*6.);
float2 baseCell=floor(p); float2 u=frac(p);
float first=5., second=5.;
[unroll] for(int j=-1;j<=1;j++){
[unroll] for(int i=-1;i<=1;i++){
float2 ofs=float2(i,j); float2 id=baseCell+ofs;
float2 rnd=frac(sin(float2(dot(id,float2(77.5,33.1)),dot(id,float2(24.3,65.1))))*9832.);
float dis=length(ofs+rnd-u);
second=min(second,max(dis,first)); first=min(first,dis);
}}
float seam=1.-smoothstep(0.,.045,second-first);
return Pigment.rgb * (.51+.6*first) + float3(.52,.85,1.)*(.74*seam+.16*pow(first,2.));
"""}[mode]
    ins=[]
    for arg,_ in args:
        v=ue.CustomInput()
        v.set_editor_property('input_name',arg)
        ins.append(v)
    surf=expr('Custom',-800,-250,inputs=ins,code=code,output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)
    for key,node in args:
        assert E.connect_material_expressions(node,'',surf,key),key
    if mode=='Metal':
        # The same puddle pattern breaks up broad specular reflections.
        mod=expr('Custom',-328,450,inputs=ins,code=code.split('float chipped')[0]+
            'return clamp(Polish+.095*(grain-.5)+.13*(stain-.53)-.15*damp+.07*scuff,.12,.95);',
            output_type=ue.CustomMaterialOutputType.CMOT_FLOAT1)
        for key,node in args:
            assert E.connect_material_expressions(node,'',mod,key),key
        rough=mod
    if mode=='Flow':
        normal=expr('Custom',-380,660,inputs=ins,code=code.split('float foam')[0]+
            'return normalize(float3(.28*h+.19*stream,.132*stream+.17*sin(4.*q.y+2.1*q.x),1.));',
            output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3)
        for key,node in args:
            assert E.connect_material_expressions(node,'',normal,key),key
        assert E.connect_material_property(normal,'',P.MP_NORMAL)
    lit=expr('Multiply',-380,65)
    E.connect_material_expressions(surf,'',lit,'A')
    E.connect_material_expressions(glow,'',lit,'B')
    for node,field in [(surf,P.MP_BASE_COLOR),(lit,P.MP_EMISSIVE_COLOR),(rough,P.MP_ROUGHNESS),(metal,P.MP_METALLIC)]:
        assert E.connect_material_property(node,'',field)
    for usage in [ue.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES,ue.MaterialUsage.MATUSAGE_SKELETAL_MESH]:
        E.set_material_usage(m,usage)
    E.recompile_material(m)
    lib.save_loaded_asset(m,False)
    ue.log("UNDERTOW_SAVED "+name)
