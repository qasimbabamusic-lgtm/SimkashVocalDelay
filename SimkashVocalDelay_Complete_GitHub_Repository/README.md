# SIMKASH Vocal Delay

**Brand spelling:** SIMKASH (S-I-M-K-A-S-H)  
**Product:** Simkash Vocal Delay  
**Brand credit:** Powered by Qasim Baba Music  
**Target:** Windows x64 VST3  
**Build method:** GitHub Actions cloud runner

## Start here

Read [`START_HERE.txt`](START_HERE.txt). This package contains the complete repository tree, including the workflow already placed at `.github/workflows/windows-vst3-build.yml`. Extract this ZIP, then upload the extracted folder to a new empty private GitHub repository. Do not upload the ZIP as a ZIP file. You do not need to copy or paste YAML manually.

## Original UI lock

`Assets/Original_UI_Reference.webp` is the supplied 1672 × 941 UI reference and the design source of truth. Preserve its layout, labels, controls, spacing, and black/orange styling. Do not substitute a generated redesign. The brand spelling is SIMKASH.

## Build

A push to `main` automatically starts the Windows VST3 build. The workflow configures CMake, downloads JUCE 9.0.7 using CMake FetchContent, compiles `SimkashVocalDelay_VST3`, verifies the bundle, and uploads the artifact `Simkash-Vocal-Delay-Windows-x64-VST3`.

No Visual Studio, CMake, Git, or JUCE installation is required on the user's PC for this cloud-build path.

## Current implementation scope

- JUCE C++ project targeting Windows x64 VST3.
- Stereo delay engine with host tempo sync and manual BPM fallback.
- Delay divisions, feedback, wet mix, tone and HP/LP filtering.
- Modulation controls.
- Six-band parametric EQ with filter-type choices and draggable graph points.
- Analog colour/saturation stage and output level.
- Plugin parameter state and preset file save/load scaffolding.
- 55 research-informed starter profiles and an Analyzer knowledge/rules system.

## Known limitations — do not mistake this for a finished commercial release

- The AI Analyzer is currently a research-informed rule/knowledge system, not a trained neural-network classifier.
- The spectrum display and multi-band visual behavior require additional real-audio validation.
- Ping-pong stereo offset processing and several advanced features still need implementation/validation.
- The source has not yet passed a successful Windows CI compile. The next Actions run is the first compile verification after the `JuceHeader.h` fix.
- Factory preset values need listening tests and level-matched refinement.
- DAW compatibility, CPU profiling, installer creation, code signing, and release testing remain future work.

## JUCE licensing

JUCE offers AGPLv3 and commercial licensing options. Confirm the applicable licence for your distribution model before shipping a closed-source commercial plugin: https://juce.com/get-juce/ and https://juce.com/legal/.
