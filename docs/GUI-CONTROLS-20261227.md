# v0.1.10 — rendered knobs and visible signal flow

Original 3-D black chickenhead controls replace the flat vector silhouette in v0.1.9. The original model has a rounded moulded crown, satin phenolic plastic, a conforming ivory index and a black skirt. All 121 positions are individually rendered with fixed studio lighting; the image itself is not rotated in the plugin. Four embedded RGBA banks contain 128x128 cells, with 32/32/32/25 frames. Render source: Source/plugin/Artwork/knobs/render_knob.py. Runtime needs no Blender, Python, separate image directory or network access.

The native slider selects the nearest rendered position (2.25 degrees per image). Host automation, numerical values, range/skew, double-click reset and parameter precision remain continuous and unchanged. Drawing uses cached shared image regions on the message thread. No frames are generated in realtime and no work was added to the audio callback.

## Layout

A fixed 1340 x 560 logical-pixel window is wider and shorter than v0.1.9. Left-to-right: Input, Gate, Drive, Amplifier, Cabinet, Output. The DSP was already in this order; this is a visual correction. The approved black amp, snake and red tubes remain. All 25 parameters, DSP headers, processor, routing, latency, plugin identity and state format are unchanged.

The main amp photo retains its grille and snake proportions; its empty control face is taller for actual native controls. Side-panel material and screws reuse the original backplate. Meter readouts retain the actual aggregate input/output peak, including -inf at silence; they are not fabricated stereo-channel readings. IR names and error messages have full-text tooltips.

The numeric field borders have been removed from resting sliders, while direct numeric entry is preserved. The chosen render material is black plastic rather than metal. There is no tube or snake animation.

## Verification

The Windows host suite verifies all parameter bindings and non-overlap, plus valid transparency for every one of the 121 frames and the left-to-right positions of the actual controls. It renders a native screenshot for visual inspection before delivery. Core and bit-parity comparisons of Eco/Emulation against frozen v0.1.9 remain packaging gates. No claim of target-system DAW qualification or improved audio CPU load.
