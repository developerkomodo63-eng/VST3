# DevKomodo — Optimization Pass 02

## GUI
- Replaced the generic JUCE editor path with a shared DevKomodo editor for the standard plugins.
- Added proper control types: rotary sliders, ComboBox controls for choices and ToggleButton controls for booleans.
- Added a compact preset workflow with four lightweight factory variations: Default, Warm, Bright and Heavy.
- Added per-plugin user preset folders using the `.dkpreset` format.
- Added Reset without introducing images, animations or heavyweight UI frameworks.

## DSP / CPU
- Distortion Guitar/Bass: stopped rebuilding the scoop filter coefficients every audio block. Coefficients are now rebuilt only when Scoop changes.
- AmpSim: stopped rebuilding six tone/cabinet filter coefficient sets every audio block. They are rebuilt only when tone, voice or cabinet settings change.
- EQ: stopped rebuilding all six EQ filter coefficient sets every audio block. They are rebuilt only when one of the EQ controls changes.
- Kept the 2x oversampling in the distortion/overdrive path where it is useful for aliasing control without moving to a heavy 4x/8x design.
- Added Release-oriented compiler/LTO configuration at the project level.

## Design goal
The target remains the same: keep the large plugin count while making the whole collection practical to run in large projects. DSP quality improvements should justify their CPU cost; expensive processing is not added just for complexity.
