# Original Dystopia artwork

DystopiaChassis.jpg is the original backplate generated for 125A Dystorator on 2026-12-27 and edited to remove baked controls. It contains the amp, snake, tube glow, grille and original 125A/DYSTORATOR badges. No third-party amp logos, interface screenshots or extracted game assets are used. JPEG is a runtime-size conversion of the generated master kept in the user's saved files.

Controls, indicators, readouts and scales are drawn in PluginEditor.cpp. The resource is built into the plugin and integration test using the DystoratorArtwork BinaryData target.

## Rendered chickenhead controls (v0.1.10)
The original geometry and materials are reproducible with Blender 4.3.2 and render_knob.py in knobs/. No Peavey images, sampled knobs or third-party 3-D models are included. Each physical rotation is rendered under fixed lights. The four Chickenhead PNG banks are the only runtime knob assets; the Blender/Python tools are not runtime dependencies.

Rebuild asset frames with Blender:
    blender -b -t 8 --python knobs/render_knob.py -- /absolute/output/frames 121
Then convert batches with FFmpeg (start 0/32/64/96, counts 32/32/32/25):
    ffmpeg -start_number 0 -i /absolute/output/frames/knob-%03d.png -vf "scale=128:128:flags=lanczos,tile=1x32:nb_frames=32" -frames:v 1 -compression_level 9 knobs/Chickenhead0.png
