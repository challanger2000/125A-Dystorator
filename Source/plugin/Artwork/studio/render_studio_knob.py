import bpy, math, sys, os
from mathutils import Vector
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
out=args[0] if args else '/workspace/scratch/16f0b3ec9762/knob-render'
frames=int(args[1]) if len(args)>1 else 1
os.makedirs(out,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.device='CPU';scene.cycles.samples=32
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
# Machined round control: stepped skirt, fine grip flutes and a recessed cap.
metal=material('Dark nickel bevel',(.13,.15,.16),.32,.08)
metal.node_tree.nodes['Principled BSDF'].inputs['Metallic'].default_value=.82
cylinder('Machined edge ring',.98,.20,.43,metal)
cylinder('Black grip barrel',.92,.34,.56,plastic)
cylinder('Matte inset cap',.84,.12,.76,side)
for i in range(80):
 a=2*math.pi*i/80
 bpy.ops.mesh.primitive_cube_add(size=1,location=(.916*math.sin(a),.916*math.cos(a),.56))
 o=bpy.context.object;o.name='Fine grip flute';o.scale=(.014,.021,.12)
 o.rotation_euler[2]=-a;o.parent=root;o.data.materials.append(side)
 bevel(o,.012,3)
# An ivory enamel inset is part of the rotating physical control.
bpy.ops.mesh.primitive_cube_add(size=1,location=(0,.635,.827))
o=bpy.context.object;o.name='Ivory enamel index';o.scale=(.045,.255,.008)
o.parent=root;o.data.materials.append(ivory);bevel(o,.015,4)

def area(name,pos,power,size,shape='DISK',size_y=None):
 data=bpy.data.lights.new(name,'AREA');data.energy=power;data.shape=shape;data.size=size
 if size_y is not None:data.size_y=size_y
 o=bpy.data.objects.new(name,data);bpy.context.collection.objects.link(o);o.location=pos;o.rotation_euler=(Vector((0,0,.4))-o.location).to_track_quat('-Z','Y').to_euler()
area('Large upper-left softbox',(-3,4,6),430,3,'RECTANGLE',1.8)
area('Narrow right rim',(3,1,3.8),150,1.3,'RECTANGLE',3.3)
area('Broad low fill',(-1,-3,4),70,4)
cam=bpy.data.cameras.new('Orthographic asset camera');o=bpy.data.objects.new('Camera',cam);bpy.context.collection.objects.link(o)
o.location=(0,-.65,9);o.rotation_euler=(Vector((0,0,.4))-o.location).to_track_quat('-Z','Y').to_euler();cam.type='ORTHO';cam.ortho_scale=2.70;scene.camera=o
scene.render.film_transparent=True
for j in range(frames):
 root.rotation_euler[2]=math.radians(135-270*j/max(1,frames-1)) if frames>1 else 0
 scene.render.filepath=os.path.join(out,f'knob-{j:03}.png')
 bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out,'StudioControl.blend'))
