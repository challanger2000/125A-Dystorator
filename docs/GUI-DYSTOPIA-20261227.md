# Dystopia interface — v0.1.9 development

Approved visual direction: physical black amp head, scratched black steel/tolex, silver model badge, four red-glowing tubes behind honeycomb grille and a large original black serpent. The illustration was generated for this project, then separated into a backplate with all controls removed. Its JPEG is compiled into both the VST3 and native integration test through JUCE BinaryData. No external runtime assets or downloads.

## Working controls

- 16 native vector chickenhead sliders. Existing APVTS ranges, units, editable numeric values, host automation, defaults and double-click reset retained.
- Six native LED toggle switches bound to the same parameters.
- Tube-set and drive-model dropdowns bound to the same parameters.
- CLEAN/BLUE/RED buttons replace the channel dropdown, using host parameter gestures and reflecting host changes on the message-thread timer.
- Existing Mono/Stereo, Emulation/Eco, quality, IR loading and built-in cabinet operations retain their original processor APIs.
- All 25 parameter IDs, default values, audio processor code, DSP headers, host latency and state format are unchanged from v0.1.8.
- Input/output peak meters show the existing aggregate input/output peaks, not separate stereo-channel meters.

Fixed 1000 x 668 logical-pixel window: selected to keep the approved amp silhouette and utility controls visible without scrolling. Windows/host DPI scaling still applies. No new custom zoom or resize control.

## GUI overhead

The image is decoded and scaled once at editor construction. Tubes and snake are static artwork. The timer only polls meters/state at 25 Hz; meter repaint invalidations are restricted to their small rectangles. Native controls invalidate themselves on changes. No graphical work was added to the audio callback. This is a design constraint; it is not a measured guarantee of zero GUI CPU/GPU usage.

## Validation

The Windows integration suite checks all 16 slider bindings in both directions, all six switch bindings, both choice bindings, all three channel buttons, and visibility/non-overlap/bounds of 34 interactive components. It renders GUI.png from the native editor at the installed dimensions. Existing host regression tests, core tests and direct bit-parity comparisons of both audio models against frozen v0.1.8 remain release-package gates. Final screenshot must be inspected before delivery.

The native GUI reproduces the selected composition with real controls, not a clickable image of fixed knob positions. A few practical utility elements differ from the concept: true parameter units, existing tube/drive menus, no fictitious preset browser or separate L/R meter readings. A development package remains subject to Studio One/Fender Studio Pro testing on the target system.
