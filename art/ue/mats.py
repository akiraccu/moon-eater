import unreal, os
AT=unreal.AssetToolsHelpers.get_asset_tools(); EAL=unreal.EditorAssetLibrary; ML=unreal.MaterialEditingLibrary; P=unreal.MaterialProperty; CT=unreal.CustomMaterialOutputType
D="/Game/Duel/Mat"; TX=lambda n:unreal.load_asset("/Game/Duel/Tex/"+n)
class M:
    def __init__(s,name,**pr):
        p=D+"/"+name
        if EAL.does_asset_exist(p): s.m=unreal.load_asset(p); ML.delete_all_material_expressions(s.m)
        else: s.m=AT.create_asset(name,D,unreal.Material,unreal.MaterialFactoryNew())
        for k,v in pr.items(): s.m.set_editor_property(k,v)
        s.y=0; s.name=name
    def n(s,c,**k):
        s.y+=90; e=ML.create_material_expression(s.m,getattr(unreal,"MaterialExpression"+c),-900,s.y)
        for a,v in k.items(): e.set_editor_property(a,v)
        return e
    def V(s,n,v): return s.n("VectorParameter",parameter_name=n,default_value=unreal.LinearColor(*(list(v)+[1])[:4]))
    def S(s,n,v): return s.n("ScalarParameter",parameter_name=n,default_value=v)
    def T(s,n,tex,uv=None,kind=None,norm=False):
        t=s.n("TextureSampleParameter2D",parameter_name=n,texture=TX(tex)); ST=unreal.MaterialSamplerType
        t.set_editor_property("sampler_type",ST.SAMPLERTYPE_NORMAL if tex.endswith("_N") else ST.SAMPLERTYPE_LINEAR_COLOR if (tex.endswith("_D") or tex in ("T_Noise","T_Fx","T_Trail")) else ST.SAMPLERTYPE_COLOR)
        if uv is not None: s.c(uv,t,"UVs")
        return t
    def c(s,a,b,i,o=""):
        if isinstance(a,tuple): a,o=a
        if not ML.connect_material_expressions(a,o,b,i): unreal.log_error("%s connect %s.%s -> %s.%s"%(s.name,a.get_class().get_name(),o,b.get_class().get_name(),i))
    def custom(s,code,inp,out=CT.CMOT_FLOAT3,extra=()):
        e=s.n("Custom",code=code,output_type=out); L=[]
        for k in inp: c=unreal.CustomInput(); c.set_editor_property("input_name",k); L.append(c)
        e.set_editor_property("inputs",L); X=[]
        for n,t in extra: o=unreal.CustomOutput(); o.set_editor_property("output_name",n); o.set_editor_property("output_type",t); X.append(o)
        e.set_editor_property("additional_outputs",X)
        for k,v in inp.items(): s.c(v,e,k)
        return e
    def out(s,a,p,o=""):
        if isinstance(a,tuple): a,o=a
        if not ML.connect_material_property(a,o,p): unreal.log_error("%s property %s"%(s.name,p))
    def done(s,*usage):
        for u in usage: s.m.set_editor_property(u,True)
        ML.recompile_material(s.m); EAL.save_loaded_asset(s.m); unreal.log("MAT "+s.name); return s.m
F1,F2,F3,F4=CT.CMOT_FLOAT1,CT.CMOT_FLOAT2,CT.CMOT_FLOAT3,CT.CMOT_FLOAT4; BM=unreal.BlendMode; SM=unreal.MaterialShadingModel
# ================= master surface: fighters, weapons, props =================
def master():
    m=M("M_Master",two_sided=True,blend_mode=BM.BLEND_MASKED,opacity_mask_clip_value=.5); uv=m.n("TextureCoordinate"); ti=m.S("Tile",1.); mu=m.n("Multiply"); m.c(uv,mu,"A"); m.c(ti,mu,"B")
    dn=m.T("DetailN","T_Weave_N",mu); dd=m.T("DetailD","T_Weave_D",mu); vc=m.n("VertexColor"); wp=m.n("WorldPosition"); nuv=m.n("TextureCoordinate",u_tiling=1.7,v_tiling=1.7); nz=m.T("DisN","T_Noise",nuv); vn=m.n("VertexNormalWS"); cv=m.n("CameraVectorWS")
    I=dict(Base=m.V("Base",(.2,.2,.2)),Rough=m.S("Rough",.8),Metal=m.S("Metal",0.),Dt=(dd,"R"),VC=vc,VA=(vc,"A"),WP=wp,N=vn,V=cv,WearCol=m.V("WearCol",(.5,.5,.55)),Wear=m.S("Wear",.5),Wet=m.S("Wet",1.),Emis=m.V("Emis",(0,0,0)),EmisStr=m.S("EmisStr",0.),Rim=m.V("Rim",(.05,.075,.13)),Flash=m.V("Flash",(0,0,0)),Dis=m.S("Dissolve",0.),DisCol=m.V("DisCol",(.5,.9,2.)),Nz=(nz,"R"),Glow=m.V("Glow",(0,0,0)),Fuzz=m.S("Fuzz",0.),DAmt=m.S("DetailAmt",.8),AoAmt=m.S("AoAmt",.75),Heat=m.S("Heat",0.))
    code="""
float d=Dt; float ao=lerp(1.0,VC.r,AoAmt); float edge=saturate(VC.g*(.55+d*.9));
float3 b=Base.rgb*lerp(1.0,d*1.65,DAmt)*lerp(.30,1.0,ao);
b=lerp(b,WearCol.rgb*(.6+.8*d),saturate(edge*Wear));
float nov=saturate(dot(N,V)); float fr=pow(1-nov,3.5);
b+=Fuzz*fr*(Base.rgb*2.2+.02)*ao;
float wet=saturate(1.0-(WP.z-2)/34.0)*Wet; b*=lerp(1.0,.42,wet);
oR=lerp(saturate(Rough+(.5-d)*.28*DAmt-edge*Wear*.18),.14,wet*.75); oM=saturate(Metal+edge*Wear*.0);
float up=saturate(N.z*.5+.6); float3 e=Rim.rgb*fr*fr*ao*up*1.6;
e+=Emis.rgb*EmisStr*(.72+.28*d);
e+=Glow.rgb*(VC.g*1.6+.10+fr*.6);
e+=Flash.rgb*(.30+fr*1.5);
float k=Nz-Dis*1.15; oA=(Dis<=.001)?1.0:step(0.0,k+.0)*1.0; if(Dis>.001){ e+=DisCol.rgb*saturate(1-k/.10)*6.0; }
e+=Heat*float3(1.0,.32,.07)*(4.0+3*d);
oE=e; oAO=lerp(.45,1.0,ao); return b;"""
    c=m.custom(code,I,F3,(("oR",F1),("oM",F1),("oE",F3),("oA",F1),("oAO",F1))); m.out(c,P.MP_BASE_COLOR,"return" if False else ""); m.out(c,P.MP_ROUGHNESS,"oR"); m.out(c,P.MP_METALLIC,"oM"); m.out(c,P.MP_EMISSIVE_COLOR,"oE"); m.out(c,P.MP_OPACITY_MASK,"oA"); m.out(c,P.MP_AMBIENT_OCCLUSION,"oAO")
    nn=m.custom("float3 n=Nm; n.xy*=S; return normalize(n);",dict(Nm=(dn,"RGB"),S=m.S("NStr",.8)),F3); m.out(nn,P.MP_NORMAL); m.done("used_with_skeletal_mesh","used_with_instanced_static_meshes","used_with_static_lighting")
# ================= foliage / cards =================
def card():
    m=M("M_Card",two_sided=True,blend_mode=BM.BLEND_MASKED,shading_model=SM.MSM_TWO_SIDED_FOLIAGE,opacity_mask_clip_value=.42); uv=m.n("TextureCoordinate"); t=m.T("Tex","T_Blossom",uv); vc=m.n("VertexColor"); pr=m.n("PerInstanceRandom")
    c=m.custom("float3 k=T.rgb*lerp(Tint.rgb,Tint2.rgb,saturate(Ph))*(.72+.5*VC.g); oE=k*(Em+lerp(0,.10,Ph)); oS=k*.9; return k;",dict(T=(t,"RGB"),VC=vc,Tint=m.V("Tint",(1,1,1)),Tint2=m.V("Tint2",(.9,.08,.07)),Ph=m.S("Phase",0.),Em=m.S("Em",.02)),F3,(("oE",F3),("oS",F3)))
    m.out(c,P.MP_BASE_COLOR); m.out(c,P.MP_EMISSIVE_COLOR,"oE"); m.out(c,P.MP_SUBSURFACE_COLOR,"oS"); m.out(t,P.MP_OPACITY_MASK,"A"); r=m.n("Constant",r=.75); m.out(r,P.MP_ROUGHNESS)
    w=m.custom("float p=VC.g*6.28+R*6.28; float g=.5+.5*sin(Tm*.55+WP.x*.0022+WP.y*.0013); float s=sin(Tm*(1.3+VC.g)+p)+.5*sin(Tm*2.9+p*2.1); return float3(1,.35,-.10)*(s*.35+g*1.1)*VC.b*VC.b*Wind+float3(sin(Tm*7+p),cos(Tm*6.1+p),0)*VC.b*g*Wind*.035;",dict(VC=vc,R=pr,Tm=m.n("Time"),WP=m.n("WorldPosition"),Wind=m.S("Wind",9.)),F3); m.out(w,P.MP_WORLD_POSITION_OFFSET); m.done("used_with_instanced_static_meshes")
# ================= sky =================
def sky():
    m=M("M_Sky",two_sided=True,shading_model=SM.MSM_UNLIT); cv=m.n("CameraVectorWS")
    nto=m.n("TextureObjectParameter",parameter_name="Noise",texture=TX("T_Noise"),sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR); mto=m.n("TextureObjectParameter",parameter_name="Moon",texture=TX("T_Moon"),sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    code="""
float3 d=-V; float h=d.z; float E=Ecl; float ph=saturate(Ph);
float3 zen=lerp(float3(.0016,.0030,.0085),float3(.0060,.0006,.0012),ph), hor=lerp(float3(.020,.034,.066),float3(.085,.010,.008),ph);
float3 md=normalize(MD.xyz); float cm=dot(d,md); float ang=acos(clamp(cm,-1,1));
float3 c=lerp(hor,zen,pow(saturate(abs(h)*1.25+.02),.55));
// stars
float2 su=float2(atan2(d.y,d.x)*3.2,asin(clamp(d.z,-1,1))*6.4)*9.0; float2 ci=floor(su); float2 cf=su-ci-.5; float4 rn=frac(sin(float4(dot(ci,float2(12.98,78.2)),dot(ci,float2(39.3,11.1)),dot(ci,float2(73.1,52.2)),dot(ci,float2(27.6,57.5))))*43758.545);
float2 sp=(rn.xy-.5)*.7; float st=step(.74,rn.z)*exp(-dot(cf-sp,cf-sp)*lerp(900,260,rn.w*rn.w))*(.35+1.8*rn.w*rn.w)*(.75+.25*sin(Tm*(2+rn.x*4)+rn.y*20)); c+=st*saturate(h*5)*float3(.75,.85,1.0)*.55*saturate(ang*3-.4);
// clouds
float2 pu=d.xy/(max(h,.0)+.16); float n1=Texture2DSampleLevel(Noise,NoiseSampler,pu*.10+float2(Tm*.0011,0),0).r; float n2=Texture2DSampleLevel(Noise,NoiseSampler,pu*.31+float2(Tm*.0021,.3),0).b; float cl=saturate((n1*.75+n2*.38-.52)*2.6)*saturate(h*7);
// moon disc
float3 r=normalize(cross(float3(0,0,1),md)), u=cross(md,r); float2 q=float2(dot(d,r),dot(d,u))/MSize; float R=length(q);
float3 mt=Texture2DSampleLevel(Moon,MoonSampler,q*.5*float2(1,-1)+.5,0).rgb; float disc=saturate((1-R)*140*MSize*8); float limb=.62+.38*sqrt(saturate(1-R*R));
float2 oc=q-OD.xy*(1-E)*2.35; float OR=length(oc); float shade=saturate((OR-1.0)*(26))+.0; shade=lerp(1,shade,saturate(E*60));
float3 mc=float3(1.0,.97,.90)*pow(mt,1.25)*limb*MB; c=lerp(c,mc*shade,disc);
float lit=1-smoothstep(0,.97,E);
// halo
float3 hc=lerp(float3(.30,.42,.70),float3(.9,.16,.06),ph); c+=hc*lit*(exp(-ang*9)*.10+exp(-ang*34)*.34)*(1-disc)*MB*.55; c+=cl*lerp(float3(.012,.018,.032),float3(.05,.006,.004),ph)*1.4+cl*hc*exp(-ang*5.5)*.13*(.25+lit)*(1-disc*.75);
// eclipse corona
float th=atan2(q.y,q.x); float k1=Texture2DSampleLevel(Noise,NoiseSampler,float2(th*.159*3,R*.05-Tm*.012),0).r, k2=Texture2DSampleLevel(Noise,NoiseSampler,float2(th*.159*7,R*.02-Tm*.02),0).b; float ec=smoothstep(.90,1,E); float str=pow(saturate(k1*1.3-.15),2)+.35*k2;
float co=(exp(-(R-1)*9)*2.6+exp(-(R-1)*2.3)*str*1.5+exp(-(R-1)*.75)*.16)*step(1,R); float3 cc=lerp(float3(1.0,.62,.40),float3(1.0,.055,.018),saturate((R-1)*1.6)); c+=cc*co*ec*CB*(1-cl*.45); c=lerp(c,float3(0,0,0),saturate((1.0-R)*70)*ec);
float bead=exp(-dot(q-float2(.71,.71)*1.0,q-float2(.71,.71)*1.0)*38)*smoothstep(.80,.93,E)*(1-smoothstep(.96,1.0,E)); c+=bead*float3(1.,.9,.8)*60;
c*=lerp(.0,1.0,saturate(h*18+1.0)); return c*Br;"""
    c=m.custom(code,dict(V=cv,Tm=m.n("Time"),MD=m.V("MoonDir",(1,0,.2)),MSize=m.S("MoonSize",.13),Ecl=m.S("Eclipse",0.),Ph=m.S("Phase",0.),OD=m.V("OccDir",(-.75,-.66,0)),MB=m.S("MoonBright",3.2),CB=m.S("CoronaBright",4.),Br=m.S("Bright",1.),Noise=nto,Moon=mto)); m.out(c,P.MP_EMISSIVE_COLOR); m.done()
# ================= mirror lake =================
def water():
    m=M("M_Water"); ST=unreal.MaterialSamplerType; wp=m.n("WorldPosition"); cv=m.n("CameraVectorWS"); sp=m.n("ScreenPosition"); no=m.n("TextureObjectParameter",parameter_name="WN",texture=TX("T_Water_N"),sampler_type=ST.SAMPLERTYPE_NORMAL); rt=m.n("TextureObjectParameter",parameter_name="Refl",texture=TX("T_Noise"),sampler_type=ST.SAMPLERTYPE_LINEAR_COLOR)
    inp=dict(WP=wp,V=cv,SP=sp,WN=no,Refl=rt,Tm=m.n("Time"),Cam=m.n("CameraPositionWS"),Gt=m.S("GT",0.),Calm=m.S("Calm",1.),RB=m.S("ReflBright",1.),Deep=m.V("Deep",(.0012,.0022,.0036)),HasR=m.S("HasRefl",0.),Tnt=m.V("Tint",(.86,.93,1.05)),Horizon=m.V("Horizon",(.02,.034,.066)))
    NR=24
    for i in range(NR): inp["R%d"%i]=(m.V("Rip%d"%i,(0,0,-1000,0)),"RGBA")
    code="float2 p=WP.xy; float dist=length(Cam-WP); float fade=1/(1+dist*.00055);\nfloat3 a=UnpackNormalMap(Texture2DSample(WN,WNSampler,p*.0016+float2(Tm*.006,Tm*.0035))), b=UnpackNormalMap(Texture2DSample(WN,WNSampler,p*.0047-float2(Tm*.009,-Tm*.006))); float2 g=(a.xy*.55+b.xy*.45)*.085*Calm*fade;\nfloat4 L[%d]={%s}; float foam=0;\n"%(NR,",".join("R%d"%i for i in range(NR)))
    code+="""[loop] for(int i=0;i<%d;i++){ float t=Gt-L[i].z; float s=L[i].w; if(t<0||t>5||s<=0) continue; float2 v=p-L[i].xy; float d=length(v)+.001; float c=165+55*saturate(s); float fr=c*t; float w=22+t*26*(.6+s*.5); float x=(d-fr)/w; if(abs(x)>4&&d>fr) continue; float env=exp(-x*x*.9)*exp(-t*1.15)/(1+d*.0045)+.55*exp(-d*d/(5200*(.4+s)))*exp(-t*2.4); float sl=cos((d-fr)*(.155/(1+.35*s)))*env*s; g+=v/d*sl*.62; foam+=s*env*env*.35*saturate(1-t*.7); }
float3 n=normalize(float3(g,1)); oN=n; float3 VV=V; float nov=saturate(dot(n,VV)); float F=.16+.84*pow(1-nov,3.2);
float2 uv=SP.xy; uv.y=1-uv.y; float2 off=g*float2(.55,.85)*saturate(260/dist+.10); uv+=off; float3 r=0; float bl=(.0007+.0022*saturate(dist*.0004));
r+=Texture2DSampleLevel(Refl,ReflSampler,saturate(uv),0).rgb*.4; r+=Texture2DSampleLevel(Refl,ReflSampler,saturate(uv+float2(0,bl*2.5)),0).rgb*.2; r+=Texture2DSampleLevel(Refl,ReflSampler,saturate(uv-float2(0,bl*2.5)),0).rgb*.2; r+=Texture2DSampleLevel(Refl,ReflSampler,saturate(uv+float2(bl,0)),0).rgb*.1; r+=Texture2DSampleLevel(Refl,ReflSampler,saturate(uv-float2(bl,0)),0).rgb*.1;
r=min(r,float3(24,24,24)); r=lerp(Horizon.rgb*.8,r,HasR);
oR=lerp(.09,.22,saturate(dist*.00008)); oB=float3(.004,.007,.010)+foam*.05; return r*F*Tnt.rgb*RB+Deep.rgb+foam*Horizon.rgb*.8;"""%NR
    c=m.custom(code,inp,F3,(("oN",F3),("oR",F1),("oB",F3))); m.m.set_editor_property("tangent_space_normal",False); m.out(c,P.MP_EMISSIVE_COLOR); m.out(c,P.MP_NORMAL,"oN"); m.out(c,P.MP_ROUGHNESS,"oR"); m.out(c,P.MP_BASE_COLOR,"oB"); s=m.n("Constant",r=.03); m.out(s,P.MP_SPECULAR); m.done()
# ================= fx =================
def fx():
    TL=unreal.TranslucencyLightingMode
    for name,blend in (("M_FxAdd",BM.BLEND_ADDITIVE),("M_FxAlpha",BM.BLEND_TRANSLUCENT)):
        m=M(name,two_sided=True,blend_mode=blend,shading_model=SM.MSM_UNLIT); t=m.T("Tex","T_Fx",m.n("TextureCoordinate")); vc=m.n("VertexColor"); u1=m.n("TextureCoordinate",coordinate_index=1); df=m.n("DepthFade",fade_distance_default=14.)
        c=m.custom("float a=T.a*VA*DF; oA=saturate(a); return VC.rgb*U.x*%s;"%("a" if "Add" in name else "1"),dict(T=(t,"RGBA"),VC=vc,VA=(vc,"A"),U=u1,DF=df),F3,(("oA",F1),)); m.out(c,P.MP_EMISSIVE_COLOR); m.out(c,P.MP_OPACITY,"oA")
        m.m.set_editor_property("translucency_pass",unreal.MaterialTranslucencyPass.MTP_BEFORE_DOF); m.m.set_editor_property("disable_depth_test",False); m.done()
    m=M("M_FxFront",two_sided=True,blend_mode=BM.BLEND_ADDITIVE,shading_model=SM.MSM_UNLIT); t=m.T("Tex","T_Fx",m.n("TextureCoordinate")); vc=m.n("VertexColor"); u1=m.n("TextureCoordinate",coordinate_index=1); c=m.custom("float a=T.a*VA; oA=saturate(a); return VC.rgb*U.x*a;",dict(T=(t,"RGBA"),VC=vc,VA=(vc,"A"),U=u1),F3,(("oA",F1),)); m.out(c,P.MP_EMISSIVE_COLOR); m.out(c,P.MP_OPACITY,"oA"); m.m.set_editor_property("disable_depth_test",True); m.m.set_editor_property("translucency_pass",unreal.MaterialTranslucencyPass.MTP_BEFORE_DOF); m.done()
    m=M("M_Trail",two_sided=True,blend_mode=BM.BLEND_TRANSLUCENT,shading_model=SM.MSM_UNLIT); t=m.T("Tex","T_Trail",m.n("TextureCoordinate")); vc=m.n("VertexColor"); u1=m.n("TextureCoordinate",coordinate_index=1); df=m.n("DepthFade",fade_distance_default=6.)
    c=m.custom("float a=T.a*VA*DF; oA=saturate(a*U.y); return VC.rgb*U.x*(.55+a*1.2);",dict(T=(t,"RGBA"),VC=vc,VA=(vc,"A"),U=u1,DF=df),F3,(("oA",F1),)); m.out(c,P.MP_EMISSIVE_COLOR); m.out(c,P.MP_OPACITY,"oA"); m.m.set_editor_property("translucency_pass",unreal.MaterialTranslucencyPass.MTP_BEFORE_DOF); m.done()
    m=M("M_Ghost",two_sided=False,blend_mode=BM.BLEND_TRANSLUCENT,shading_model=SM.MSM_UNLIT); wp=m.n("WorldPosition"); vn=m.n("VertexNormalWS"); cv=m.n("CameraVectorWS"); nz=m.T("N","T_Noise",m.n("TextureCoordinate",u_tiling=1.3,v_tiling=1.3)); vc=m.n("VertexColor")
    c=m.custom("float f=pow(1-saturate(abs(dot(N,V))),2.2); float s=.6+.4*sin(WP.z*.35-Tm*14); float a=(f*1.25+.10+VC.g*.35)*lerp(1,s,.45)*lerp(.55,1.2,Nz); oA=saturate(a*Op); return Col.rgb*(a*2.2+.15)*Str;",dict(WP=wp,N=vn,V=cv,Nz=(nz,"R"),Tm=m.n("Time"),VC=vc,Col=m.V("Col",(1.,.12,.06)),Op=m.S("Op",1.),Str=m.S("Str",2.)),F3,(("oA",F1),)); m.out(c,P.MP_EMISSIVE_COLOR); m.out(c,P.MP_OPACITY,"oA"); m.done("used_with_skeletal_mesh")
# ================= screen grade =================
def pp():
    m=M("M_PP",material_domain=unreal.MaterialDomain.MD_POST_PROCESS,blendable_location=unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING); sc=m.n("SceneTexture",scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0); nz=m.n("TextureObjectParameter",parameter_name="Noise",texture=TX("T_Noise"),sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    code="""
float2 uv=GetDefaultSceneTextureUV(Parameters,14); float2 vp=GetViewportUV(Parameters); float2 c=vp-Cen.xy; float3 o=0; float asp=View.ViewSizeAndInvSize.x*View.ViewSizeAndInvSize.w;
if(Rad>.001){ float tw=0; float j=frac(sin(dot(vp,float2(12.9898,78.233)))*43758.5453); for(int i=0;i<14;i++){ float t=(i+j)/14.0; float w=1-t*.6; float2 q=saturate(Cen.xy+c*(1-Rad*t*.42)); o+=SceneTextureLookup(ViewportUVToSceneTextureUV(q,14),14,false).rgb*w; tw+=w;} o/=tw; }
else { float2 ca=c*dot(c,c)*(Chr*.030); o.r=SceneTextureLookup(ViewportUVToSceneTextureUV(saturate(vp-ca),14),14,false).r; o.g=SceneTextureLookup(uv,14,false).g; o.b=SceneTextureLookup(ViewportUVToSceneTextureUV(saturate(vp+ca),14),14,false).b; }
float l=dot(o,float3(.30,.59,.11)); o=lerp(o,l.xxx*Grade.rgb,Des);
float2 cc=(vp-.5)*float2(asp/1.777,1); float r=length(cc)*1.25; float n=Texture2DSampleLevel(Noise,NoiseSampler,vp*float2(asp,1)*.9+Tm*float2(.006,.010),0).r; float v=saturate((r+(n-.5)*.42-(1.02-RedV*.62))*2.1)*saturate(RedV*3);
o=lerp(o,float3(.22,.004,.004)*(.25+l*1.5)+o*float3(.35,.0,.0),v*.93); o*=lerp(1,float3(1,.30,.26),RedV*.42);
o*=1-saturate(r*r*Vig*(.62)); o=o*(1-Dark)+Flash.rgb*Flash.a; return float4(o,1);"""
    c=m.custom(code,dict(SC=sc,Noise=nz,Tm=m.n("Time"),Cen=m.V("Center",(.5,.5,0)),Rad=m.S("Radial",0.),Chr=m.S("Chroma",.25),Des=m.S("Desat",0.),Grade=m.V("GradeCol",(1,1,1)),RedV=m.S("RedVig",0.),Vig=m.S("Vig",.55),Dark=m.S("Dark",0.),Flash=(m.n("VectorParameter",parameter_name="Flash",default_value=unreal.LinearColor(1,1,1,0)),"RGBA")),F4); 
    m.out(c,P.MP_EMISSIVE_COLOR); m.done()
# ================= instances =================
def inst():
    par=unreal.load_asset(D+"/M_Master"); cards=unreal.load_asset(D+"/M_Card"); N={"n":0}
    def mi(name,parent,vec={},sca={},tex={}):
        p=D+"/I/"+name; a=unreal.load_asset(p) if EAL.does_asset_exist(p) else AT.create_asset(name,D+"/I",unreal.MaterialInstanceConstant,unreal.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(a,parent)
        for k,v in vec.items(): ML.set_material_instance_vector_parameter_value(a,k,unreal.LinearColor(*(list(v)+[1])[:4]))
        for k,v in sca.items(): ML.set_material_instance_scalar_parameter_value(a,k,float(v))
        for k,v in tex.items(): ML.set_material_instance_texture_parameter_value(a,k,TX(v))
        ML.update_material_instance(a); EAL.save_loaded_asset(a); N["n"]+=1; return a
    def det(t): return dict(DetailN="T_%s_N"%t,DetailD="T_%s_D"%t)
    # base, rough, metal, detail, tile, normal strength, extra
    PL=dict(undersuit=((.03,.032,.04),.9,0,"Weave",1.5,.7,{}),leather=((.10,.055,.03),.6,0,"Hide",1,1,{}),tabi=((.05,.05,.06),.9,0,"Weave",1,.8,{}),kimono=((.050,.062,.100),.9,0,"Weave",1,.9,{"Fuzz":.8}),wrap=((.30,.26,.20),.95,0,"Weave",1,1.2,{"Fuzz":.3}),iron=((.32,.32,.34),.42,1,"Steel",.7,1,{"Wear":.7}),
     hakama=((.045,.045,.055),.92,0,"Weave",1,.9,{"Fuzz":.8}),straw=((.42,.29,.13),.85,0,"Straw",1,1.2,{}),rope=((.40,.30,.17),.9,0,"Rope",.8,1.2,{}),collar=((.42,.38,.31),.9,0,"Weave",1,.8,{}),obi=((.20,.035,.03),.85,0,"Weave",1,1,{"Fuzz":.4}),gourd=((.42,.17,.05),.35,0,"Hide",.5,.3,{}),coat=((.12,.085,.06),.95,0,"Weave",.8,1.2,{"Fuzz":.7}),
     scarf=((.46,.018,.016),.9,0,"Weave",.9,1.,{"Fuzz":.9}),cloth_dark=((.04,.04,.05),.9,0,"Weave",1,.8,{"Fuzz":.6}),skin=((.45,.27,.18),.55,0,"Hide",2,.35,{}),eye=((.10,.07,.05),.15,0,"Hide",1,0,{}),hair=((.02,.018,.02),.45,0,"Hair",.6,1.2,{}),lacquer=((.012,.010,.012),.15,0,"Hide",.5,.15,{}),gold=((.75,.5,.2),.35,1,"Steel",.7,.7,{}))
    BL=dict(undersuit=((.02,.02,.025),.9,0,"Weave",1.5,.7,{}),gauntlet=((.030,.031,.038),.45,.3,"Steel",.8,.8,{"Wear":.8}),boots=((.03,.031,.037),.55,.2,"Steel",.8,.8,{"Wear":.7}),lamellar=((.024,.028,.044),.26,.45,"Steel",.8,.7,{"Wear":.9}),cord=((.09,.13,.40),.8,0,"Rope",.8,1,{"Fuzz":.6}),iron=((.12,.125,.14),.36,1,"Steel",.7,1,{"Wear":.8}),cloth_white=((.58,.58,.60),.9,0,"Weave",1,.9,{"Fuzz":.2}),
     cloth_dark=((.03,.03,.04),.9,0,"Weave",1,.8,{"Fuzz":.6}),hakama=((.020,.023,.040),.88,0,"Weave",1,1,{"Fuzz":1.}),rope=((.50,.42,.28),.9,0,"Rope",.8,1.4,{}),paper=((.85,.84,.80),.9,0,"Weave",2,.2,{}),haori=((.60,.61,.66),.9,0,"Weave",.9,1,{"Fuzz":.15}),hair=((.62,.65,.74),.42,0,"Hair",.6,1.5,{"DetailAmt":.55}),mask=((.80,.78,.74),.20,0,"Hide",.5,.12,{"DetailAmt":.25,"Wear":0}),mask_black=((.012,.012,.016),.12,0,"Hide",.5,.1,{}),
     eye_glow=((.1,.2,.4),.5,0,"Hide",1,0,{"Emis":(.40,.75,1.0),"EmisStr":14}),silver=((.80,.83,.90),.18,1,"Steel",.6,.5,{"DetailAmt":.35}),gold=((.75,.52,.22),.3,1,"Steel",.7,.7,{}))
    PR=dict(blade=((.60,.62,.66),.16,1,"Steel",.35,.25,{"DetailAmt":.3,"Wear":1.,"WearCol":(1,1,1)}),blade_boss=((.55,.60,.70),.13,1,"Steel",.35,.25,{"DetailAmt":.3,"Wear":1.,"WearCol":(1,1,1)}),brass=((.62,.42,.16),.35,1,"Steel",.7,.7,{}),grip=((.42,.38,.32),.8,0,"Hide",2,.8,{}),grip_boss=((.10,.12,.22),.7,0,"Hide",2,.8,{}),wrap_dark=((.03,.03,.035),.85,0,"Rope",1,1,{}),wrap_white=((.62,.62,.62),.85,0,"Rope",1,1,{}),silver=((.80,.83,.90),.2,1,"Steel",.6,.5,{}),
     lacquer_boss=((.010,.011,.018),.12,0,"Hide",.4,.1,{}),cord_blue=((.09,.14,.42),.8,0,"Rope",1,1,{}),torii=((.36,.050,.026),.62,0,"Wood",.55,1.3,{"Wear":.25,"WearCol":(.10,.075,.055)}),torii_black=((.018,.016,.016),.55,0,"Wood",.55,1.1,{}),rope=((.46,.38,.25),.92,0,"Rope",1.6,1.8,{}),paper=((.82,.81,.77),.9,0,"Weave",2,.2,{}),cut_glow=((.16,.10,.06),.7,0,"Wood",1,1.,{}),
     stone=((.17,.175,.18),.86,0,"Stone",.8,1.3,{}),lantern_glow=((.3,.2,.1),.8,0,"Weave",1,.2,{"Emis":(1.,.46,.13),"EmisStr":9}),paper_glow=((.4,.3,.2),.8,0,"Weave",1,.4,{"Emis":(1.,.50,.18),"EmisStr":3.2}),wood=((.09,.055,.032),.75,0,"Wood",1,1.2,{}),rock=((.075,.080,.088),.72,0,"Stone",.7,1.8,{}),bark=((.060,.048,.042),.88,0,"Wood",.8,2.,{}),mountain=((.012,.018,.030),1.,0,"Stone",.0002,.0,{"Wet":0}),lily_stem=((.06,.13,.04),.7,0,"Weave",1,.2,{}))
    for pre,L in (("MI_player_",PL),("MI_boss_",BL),("MI_prop_",PR)):
        for k,(b,r,mt,dt,tl,ns,ex) in L.items():
            v=dict(Base=b); s=dict(Rough=r,Metal=mt,Tile=tl,NStr=ns); s.setdefault("Wear",.35 if mt else .25)
            for a,x in ex.items(): (v if isinstance(x,tuple) else s)[a]=x
            if pre!="MI_prop_": s.setdefault("Wet",.8)
            v.setdefault("WearCol",(.55,.57,.62) if mt else tuple(min(c*2.4+.05,1) for c in b)); mi(pre+k,par,v,s,det(dt))
    for k,t,tint,t2,w in (("blossom","T_Blossom",(.92,.86,.95),(.80,.05,.055),9),("petal","T_Petal",(.92,.86,.95),(.85,.05,.05),0),("reed","T_Reed",(.50,.58,.62),(.45,.22,.18),22),("plume","T_Plume",(.72,.78,.88),(.70,.30,.26),22),("lily","T_Lily",(1,1,1),(1.3,1,1),6)): mi("MI_prop_"+k,cards,dict(Tint=tint,Tint2=t2),dict(Wind=w),dict(Tex=t))
    unreal.log("INST %d"%N["n"])
    # hook onto meshes
    for who in ("player","boss"):
        sk=unreal.load_asset("/Game/Duel/Fighters/SK_"+who.capitalize()); ms=list(sk.materials)
        for x in ms:
            a=unreal.load_asset(D+"/I/MI_%s_%s"%(who,x.get_editor_property("material_slot_name"))); 
            if not a: unreal.log_error("no mat %s"%x.get_editor_property("material_slot_name"))
            x.set_editor_property("material_interface",a)
        sk.set_editor_property("materials",ms); EAL.save_loaded_asset(sk)
    for p in EAL.list_assets("/Game/Duel/Props"):
        a=unreal.load_asset(p)
        if not isinstance(a,unreal.StaticMesh): continue
        for i,x in enumerate(a.static_materials):
            k="MI_prop_%s"%x.material_slot_name; q=unreal.load_asset(D+"/I/"+k) if EAL.does_asset_exist(D+"/I/"+k) else None
            if q: a.set_material(i,q)
            elif str(x.material_slot_name)!="halo": unreal.log_error("no mat %s %s"%(a.get_name(),x.material_slot_name))
        EAL.save_loaded_asset(a)
if __name__=="__main__":
    import sys
    W=[a for a in sys.argv[1:] if a in globals()] or ["master","card","sky","water","fx","pp","inst"]
    for f in W: globals()[f]()
    unreal.log("DONE "+" ".join(W))
