# Simkash Vocal Delay — AI Delay Knowledge & Analyzer Design (0.2.0)

## What this milestone actually adds

This update adds a research-informed delay knowledge base containing 55 distinct starter profiles (five under each existing category), connects those profiles to the existing preset menu, and makes the existing AI Analyzer button use the selected preset as a genre/style hint. The Analyzer now proposes delay timing, feedback, wet mix, tone, HP/LP, modulation, analog colour, and all six wet-path EQ bands. It adapts some repeat brightness and modulation using input-level features.

**This is an expert-system/rule-based Analyzer, not a trained ML model.** It does not claim to infer a musical genre from an isolated vocal with reliable accuracy. No new UI controls, panels, colours, or geometry have been added. If the user leaves the preset selector at Default Preset, the Analyzer uses the neutral Studio Clean / Tight Vocal starting profile. Selecting a genre preset supplies the genre/style context to the Analyzer.

## Research conclusions

1. Delay has no single correct time for a genre. Choose between short thickening/slap, tempo-synchronised rhythmic repeats, and selective phrase/word throws according to the arrangement and the vocal's role.
2. A very short 20–40 ms delay can create doubling/thickening; a distinct slapback commonly sits in a wider 60–140 ms region. Published examples vary: Sound On Sound documents 20–80 ms as one slap starting point, while other Sound On Sound and Sweetwater guidance places characteristic slapback around 60–180 ms / 60–140 ms. Treat these as audition ranges, not immutable standards.
3. Tempo-synchronised choices should include straight, dotted and triplet note values. At 120 BPM, quarter = 500 ms, eighth = 250 ms, dotted eighth = 375 ms, eighth triplet ≈166.7 ms, sixteenth =125 ms, and sixteenth triplet ≈83.3 ms.
4. Vocal delay should be judged in the full arrangement. Dense sections can require less wet energy; exposed sections can tolerate longer or more obvious repeats. Selective throws on phrase endings are often more useful than leaving a loud delay running continuously.
5. Filtering the repeats is a major part of clarity: reducing low-frequency energy avoids masking; softening upper frequencies can keep sibilance from becoming distracting. The delay-path filter can be applied repeatedly inside the feedback loop so later repeats darken further; this exact routing must be implemented/tested deliberately.
6. Feedback controls how many audible repeats occur. Keep feedback lower for tight verses and short slap; increase cautiously for long throws/ambience. High feedback can build up or become unstable, so the engine must clamp and smooth it.
7. Modulation should normally be subtle for intelligible lead vocals. Higher depth is an effect choice for sustained notes, adlibs, or special transitions, not a default for every vocal.
8. Mix level depends on routing. On an insert, a moderate wet/dry blend is a practical starting point. On an auxiliary send, the delay is normally fully wet and the return/send level controls balance. This UI currently behaves as an insert-style mix control.

## Timing formula

`quarter_ms = 60000 / BPM`

Multiply the quarter-note duration by the note's beat multiplier:

| Division | Quarter-note multiplier | At 120 BPM |
|---|---:|---:|
| 1/2 | 2.0 | 1000 ms |
| 1/4 | 1.0 | 500 ms |
| 1/4 dotted | 1.5 | 750 ms |
| 1/8 | 0.5 | 250 ms |
| 1/8 dotted | 0.75 | 375 ms |
| 1/8 triplet | 1/3 | 166.7 ms |
| 1/16 | 0.25 | 125 ms |
| 1/16 triplet | 1/6 | 83.3 ms |

Free-time slap presets are not locked to the grid. Their millisecond value must remain a separate parameter from host-sync note divisions.

## Genre/style starting-point policy

The five-per-category values in `AI_DELAY_KNOWLEDGE_BASE.json` are internally authored starter profiles based on the documented techniques above and conservative sound-design heuristics. They are **not** claimed to be official genre standards or published measurements. The category is a useful starting hint, but the analyzer still has to consider delivery, brightness, transient character, tempo, and arrangement density. Users should audition and adjust.

## Current Analyzer behavior

- When the preset menu has a factory preset selected, its category/profile acts as the style context.
- If Default Preset or a user preset is selected, the Analyzer currently falls back to the neutral Tight Vocal profile. It does not guess a genre from the waveform.
- Input level-normalised sample-difference brightness is used only as a coarse brightness proxy, not a calibrated FFT/spectral centroid.
- Crest factor is used conservatively to reduce feedback/modulation depth on transient-heavy inputs.
- Recommendations affect delay timing, feedback, wet mix, filters, modulation, Analog, all six wet-path EQ bands, and a conservative Output trim based on observed input peak. This trim is not a limiter or true-peak guarantee.
- Manual controls remain editable after applying the recommendation.

## Current implementation boundaries

- The preset catalogue includes creative/stereo concepts, but the current DSP does not yet implement cross-feedback ping-pong or independent left/right delay times. Those named creative profiles do not yet deliver the full ping-pong/offset behavior until the stereo routing stage is implemented.
- Output trim is a conservative peak-based suggestion only; the plugin does not yet include a true-peak limiter or oversampled clip protection.
- The Analyzer has no automatic genre classifier in this milestone. Its genre/style prior comes from the selected factory preset in the existing UI.

## Why online text cannot train a genre model by itself

Internet articles and plugin manuals can support a knowledge base of techniques, timing formulas, and cautious starting ranges. They do not provide the paired, labelled audio examples and ground-truth settings needed to train a reliable audio classifier. Genre is also not reliably determined from an isolated vocal: rap delivery can appear in trap, drill, hip-hop, pop, or hybrid productions. A true classifier needs labelled audio and calibrated evaluation, and should be allowed to return `Unknown / Ambiguous` rather than force a genre label.


## Candidate research datasets and licensing cautions

These are possible research inputs, not datasets already downloaded or incorporated into this package:

- **VocalSet** contains 10.1 hours of monophonic recordings from 20 singers across vocal techniques. It can support singing-technique/acoustic feature work, but it is not a genre-balanced Rap/Trap/Drill/R&B dataset. The Zenodo record lists CC BY 4.0; attribution and the exact dataset terms must be preserved. https://zenodo.org/records/1193957
- **MTG-Jamendo** contains over 55,000 full tracks with 195 genre, instrument and mood/theme tags. It is full-mix tagging data rather than isolated-vocal-only data, and the project states that its dataset is for non-commercial research/academic use; commercial use requires separate written authorization. https://mtg.github.io/mtg-jamendo-dataset/
- **MUSDB18** contains 150 full-length tracks with isolated vocal stems. Its distribution notes state educational/research purposes and require express rights-holder permission for commercial use. Do not use it to train a commercial Simkash model unless those permissions are secured. https://sigsep.github.io/datasets/musdb.html

A realistic route is to use appropriately licensed material for early research, then build a larger consented/commissioned set of isolated vocals with matching full-mix context, style labels and producer-rated delay outcomes. Dataset terms do not automatically grant commercial model-training rights; review the actual licenses and obtain permissions before including any audio in a commercial training pipeline.

## Proper ML training plan (future milestone)

1. Assemble a legally usable, consented, sufficiently diverse dataset of isolated vocal recordings and vocal-plus-instrumental contexts; document licenses, consent, performer privacy, sample rate, and source provenance.
2. Label multiple independent dimensions instead of one simplistic genre label: vocal role (lead/adlib/double/throw), delivery (spoken/rapped/sung/chant), density, sustainedness, transient density, brightness/sibilance, and broad genre tags. Support multi-label and hybrid genre labels.
3. Use audio analysis features such as log-mel spectrograms, spectral centroid/roll-off/flux, RMS envelope, crest factor, zero-crossing rate, onset density, pitch/prosody summaries, and speech/music activity. Do not infer style from RMS alone.
4. Train a compact multi-label model offline; separate train/validation/test splits by artist/recording so the same singer/session cannot leak across splits.
5. Evaluate macro-F1, per-class precision/recall, calibration, confusion matrix, robustness across microphones/languages/accents, and an explicit unknown threshold. Validate recommended parameter profiles in blind level-matched listening tests with producers.
6. Run inference on a worker thread, never inside the real-time audio callback. Use confidence-weighted recommendations, smoothing, safe bounds, undo/revert, and manual override.

## Primary sources consulted

- Sweetwater, “Supercharge Your Vocals with Delay Processing” — slapback, doubling, ping-pong, tape and digital delay descriptions: https://www.sweetwater.com/insync/supercharge-your-vocals-with-delay-processing/
- Sound On Sound, “Digital Delay Tactics” — practical delay starting points and modulation-time ranges: https://www.soundonsound.com/techniques/digital-delay-tactics
- Sound On Sound, “Six Practical Uses for Delay” — slapback commonly around 80–150 ms, with no single correct time: https://www.soundonsound.com/techniques/six-practical-uses-delay
- Sound On Sound, “How To Make Your Vocals Twice As Good, Part 2” — eighth-note vocal thickening, filtering repeats, and automation for longer effects: https://www.soundonsound.com/techniques/how-make-your-vocals-twice-good-part-2
- Sound On Sound, “Creating & Using Custom Delay Effects” — vocal slapback and stereo/time variation examples: https://www.soundonsound.com/techniques/creating-using-custom-delay-effects
- iZotope, “8 Tips for Mixing Rap and Hip-Hop” — vocal throws on selected words/phrase endings and 100% wet throw return: https://izotope.com/community/blog/8-tips-for-mixing-rap-and-hip-hop
- iZotope, “How to Make Vocals Sit in the Mix” — subtle 80–100 ms single-repeat vocal thickening example: https://izotope.com/community/blog/how-to-sit-vocals-in-a-mix
- Ableton Echo product documentation — note, triplet, dotted and millisecond sync modes: https://www.ableton.com/en/packs/echo/
- FabFilter Timeless 3 help — tempo sync, feedback, delay routing, filters and modulation concepts: https://www.fabfilter.com/help/timeless/using/delaycontrols
  https://www.fabfilter.com/help/timeless/using/filters
  https://www.fabfilter.com/help/timeless/using/modulation

These sources inform technique descriptions. The actual 55 preset values are Simkash's own unvalidated starting points and must not be attributed to those authors.
