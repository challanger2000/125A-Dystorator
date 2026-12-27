# Alternate Studio interface — v0.1.11

Original design: warm-grey anodised frontplate, slim charcoal aluminium frame, round matte controls with nickel edge and ivory index, petrol selections, amber meters. Gain/Master are larger; five tone controls form the centre row. All processing controls remain visible. Left-to-right order: input, gate, drive, amp, cabinet, output.

The original Dystopia artwork/chickenheads remain a second view, selected instantly without processor reconfiguration. Appearance is a computer-local preference (JUCE PropertiesFile, GUI thread only), not a host parameter or project-state field. New instances read the saved preference; existing open instances retain their own view.

Each view has 121 rendered control orientations. `Artwork/studio/render_studio_knob.py` reproduces the original round-knob mesh/lighting in Blender 4.3.2, Cycles CPU. Render 192 px transparent PNGs and downsample/stack into four 128 px frame banks (32/32/32/25). No render engine ships in the plugin. The fixed frontplate is drawn into a cache once per editor. Meter refresh remains 25 Hz with small invalidation regions. No animation, timers or workers were added to audio processing.

All DSP source, PluginProcessor.cpp/.h, host IDs, defaults, latency and state format are byte-identical to v0.1.10. Windows CI validates both views' 35 interactive controls, bidirectional bindings, non-overlap, actual signal order, all 242 transparent frames and project-state preservation. It saves native screenshots of both. Core parity compares against the unchanged v0.1.9 baseline in both modes.

Known processing limits carry forward: Emulation + Reference 8x stereo can exceed real-time deadlines. This UI work does not claim lower DSP load or new DAW qualification.
