# AI Analyzer — V0.2 research-informed expert-system scope

The original RMS/brightness-only prototype has been expanded into a rule-based recommendation system backed by `Source/AI/DelayKnowledgeProfiles.h` and `Docs/AI_DELAY_KNOWLEDGE_BASE.json`. The existing preset selector supplies an optional style/genre hint; the Analyzer adapts the selected profile using a coarse level-normalised brightness proxy and crest factor. It now recommends delay division/free time, feedback, wet mix, tone, HP/LP, modulation, Analog, and all six wet-path EQ bands, and a conservative input-peak-based Output trim.

This is **not a trained machine-learning model** and does not claim reliable genre recognition from isolated vocals. Internet articles and manuals inform timing/technique guidance, but model training requires a rights-cleared labelled audio dataset, offline training, independent test splits, calibration, listening tests and worker-thread inference. See `AI_ANALYZER_RESEARCH_AND_TRAINING_PLAN.md`.

The UI layout is unchanged. A factory preset selection provides a genre/style context; Default Preset or user preset currently falls back to the neutral Tight Vocal profile. All parameters remain editable after Apply.
