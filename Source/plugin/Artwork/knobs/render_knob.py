import bpy, math, sys, os
from mathutils import Vector
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
out=args[0] if args else '/workspace/scratch/16f0b3ec9762/knob-render'
frames=int(args[1]) if len(args)>1 else 1
os.makedirs(out,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.device='CPU';scene.cycles.samples=64
scene.cycles.use_denoising=False
scene.render.threads_mode='FIXED';scene.render.threads=8
scene.render.resolution_x=192;scene.render.resolution_y=192;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGBA';scene.render.film_transparent=True
scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
world=bpy.data.worlds.new('Studio');world.use_nodes=True
world.node_tree.nodes['Background'].inputs[0].default_value=(.23,.25,.28,1)
world.node_tree.nodes['Background'].inputs[1].default_value=.22
scene.world=world

def material(name,color,rough=.3,coat=.15):
 m=bpy.data.materials.new(name);m.use_nodes=True
 p=m.node_tree.nodes.get('Principled BSDF');p.inputs['Base Color'].default_value=(*color,1)
 p.inputs['Roughness'].default_value=rough;p.inputs['Coat Weight'].default_value=coat
 p.inputs['Coat Roughness'].default_value=.27;p.inputs['IOR'].default_value=1.48
 return m
plastic=material('Dense molded black phenolic',(.012,.014,.017),.28,.22)
n=plastic.node_tree.nodes.new('ShaderNodeTexNoise');n.inputs['Scale'].default_value=280
n.inputs['Detail'].default_value=2
b=plastic.node_tree.nodes.new('ShaderNodeBump');b.inputs['Strength'].default_value=.075;b.inputs['Distance'].default_value=.007
plastic.node_tree.links.new(n.outputs['Fac'],b.inputs['Height']);plastic.node_tree.links.new(b.outputs['Normal'],plastic.node_tree.nodes['Principled BSDF'].inputs['Normal'])
side=material('Matte black skirt',(.008,.010,.012),.36,.1)
ivory=material('Ivory pointer inlay',(.83,.79,.65),.37,.1)
root=bpy.data.objects.new('Control',None);bpy.context.collection.objects.link(root)

def bevel(obj,width=.07,segments=5):
 mod=obj.modifiers.new('Molded rounded edges','BEVEL');mod.width=width;mod.segments=segments
 mod=obj.modifiers.new('Weighted surface normals','WEIGHTED_NORMAL');mod.keep_sharp=True;mod.weight=50
 for p in obj.data.polygons:p.use_smooth=True

def cylinder(name,radius,depth,z,mat):
 bpy.ops.mesh.primitive_cylinder_add(vertices=128,radius=radius,depth=depth,location=(0,0,z))
 obj=bpy.context.object;obj.name=name;obj.data.materials.append(mat);obj.parent=root;bevel(obj,.05,5)
 return obj
cylinder('Lower black skirt',1.04,.18,.18,side)
cylinder('Raised skirt shoulder',.95,.16,.31,plastic)
# Solid pointer silhouette, rounded rear bulb, broad shoulder and a long tapered nose.
outline=[(0,1.30),(.10,1.24),(.22,.91),(.30,.57),(.49,.27),(.63,-.06),(.66,-.42),(.55,-.77),(.30,-.95),(0,-1.00),(-.30,-.95),(-.55,-.77),(-.66,-.42),(-.63,-.06),(-.49,.27),(-.30,.57),(-.22,.91),(-.10,1.24)]
# Rounded moulded shoulder and domed upper face, all one continuous mesh.
rings=[(1.,.28),(1.,.49),(.97,.65),(.88,.81),(.66,.91),(.30,.95)]
N=len(outline)
verts=[(x*scale,y*scale,z) for scale,z in rings for x,y in outline]
faces=[tuple(reversed(range(N)))]
for k in range(len(rings)-1):
 for n in range(N):faces.append((k*N+n,k*N+(n+1)%N,(k+1)*N+(n+1)%N,(k+1)*N+n))
verts.append((0,0,.96));center=len(verts)-1
for n in range(N):faces.append(((len(rings)-1)*N+n,(len(rings)-1)*N+(n+1)%N,center))
mesh=bpy.data.meshes.new('Continuous rounded pointer mould');mesh.from_pydata(verts,[],faces);mesh.update()
obj=bpy.data.objects.new('Chickenhead handle',mesh);bpy.context.collection.objects.link(obj);obj.data.materials.append(plastic);obj.parent=root
for p in obj.data.polygons:p.use_smooth=True
sub=obj.modifiers.new('Smooth moulded crown','SUBSURF');sub.levels=2;sub.render_levels=2
# Thin ivory paint conforms to the real 3-D crown, rather than floating above it.
bpy.context.view_layer.update();evaluated=obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
vs=[]
for n in range(25):
 y=.16+n*(.94/24)
 for x in (-.035,.035):
  hit,loc,norm,idx=evaluated.ray_cast(Vector((x,y,3)),Vector((0,0,-1)))
  if not hit:raise RuntimeError('Index paint missed knob crown')
  vs.append((x,y,loc.z+.004))
fs=[(2*n,2*n+1,2*n+3,2*n+2) for n in range(24)]
me=bpy.data.meshes.new('Painted ivory pointer');me.from_pydata(vs,[],fs);me.update()
o=bpy.data.objects.new('Ivory index paint',me);bpy.context.collection.objects.link(o);o.data.materials.append(ivory);o.parent=root

def area(name,pos,power,size,shape='DISK',size_y=None):
 data=bpy.data.lights.new(name,'AREA');data.energy=power;data.shape=shape;data.size=size
 if size_y is not None:data.size_y=size_y
 o=bpy.data.objects.new(name,data);bpy.context.collection.objects.link(o);o.location=pos;o.rotation_euler=(Vector((0,0,.4))-o.location).to_track_quat('-Z','Y').to_euler()
area('Large upper-left softbox',(-3,4,6),430,3,'RECTANGLE',1.8)
area('Narrow right rim',(3,1,3.8),150,1.3,'RECTANGLE',3.3)
area('Broad low fill',(-1,-3,4),70,4)
cam=bpy.data.cameras.new('Orthographic asset camera');o=bpy.data.objects.new('Camera',cam);bpy.context.collection.objects.link(o)
o.location=(0,-1.15,8);o.rotation_euler=(Vector((0,0,.4))-o.location).to_track_quat('-Z','Y').to_euler();cam.type='ORTHO';cam.ortho_scale=3.30;scene.camera=o
scene.render.film_transparent=True
for j in range(frames):
 root.rotation_euler[2]=math.radians(135-270*j/max(1,frames-1)) if frames>1 else 0
 scene.render.filepath=os.path.join(out,f'knob-{j:03}.png')
 bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out,'Chickenhead.blend'))
