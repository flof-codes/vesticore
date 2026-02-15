# Adaptive Deadzone Study - Idea

> **Status**: Study idea archive (not validated for execution)
> **Privacy Note**: Participant identifiers in this document are anonymized placeholder codes only (e.g., `P1`).

## Overview

Pilot study concept: compare adaptive vs static threshold vestibular feedback during metronome-paced tandem gait on a visible line.

Primary outcome: roll deviation standard deviation (degrees).

## Design

- Within-subject comparison of adaptive vs static thresholds.
- Task sequence: `5s` left leg -> `5s` tandem -> `5s` right leg -> `5s` tandem, repeated for `40s` total.
- Arms crossed, eyes open.
- Warmup: one familiarization trial to learn rhythm.
- Each subject completes 9 blocks in counterbalanced order, yielding 3 trials per condition.
- Rest: 1 minute between trials, 2 minutes between rounds.
- Feedback modality: bone-conduction audio.

## Conditions

- `M` (Measurement): no feedback, baseline assessment.
- `S` (Static): threshold fixed at SD from preceding measurement block.
- `A` (Adaptive): threshold at `1.15x` rolling SD (EMA time constant `750ms`).

## Threshold Rationale (Referenced in Source)

- Sienko et al. 2008, *Vibrotactile feedback for postural control*  
  `https://sienkolab.engin.umich.edu/wp-content/uploads/sites/315/2018/01/JVR_2008.pdf`
- Ballardini et al. 2020, *Vibrotactile Feedback for Improving Standing Balance*  
  `https://www.frontiersin.org/articles/10.3389/fbioe.2020.00094/full`
- Fleszar et al. 2018, *Audio biofeedback for balance in cerebellar ataxia*  
  `https://pmc.ncbi.nlm.nih.gov/articles/PMC5988780/`

## Mechanism (From Source)

The baseline SD can be inflated by high variability during stance transitions, so static feedback may mainly trigger during transitions and miss settling phases. Adaptive thresholds follow rolling SD and can provide feedback throughout the task.

Hypothesis: adaptive thresholding outperforms static thresholding.

## Pilot Data (n=3) - Roll SD (deg)

| Subject | Trial | Measurement | Static | Adaptive |
| --- | --- | --- | --- | --- |
| P1 | 1 | 1.54 | 0.87 | 0.75 |
| P1 | 2 | 2.16 | 0.95 | 0.81 |
| P1 | 3 | 0.93 | 0.82 | 0.83 |
| P2 | 1 | 3.38 | 1.82 | 1.55 |
| P2 | 2 | 1.76 | 1.25 | 1.23 |
| P2 | 3 | 1.72 | 1.19 | 1.24 |
| P2 | 4 | 2.28 | 1.42 | 1.34 |
| P3 | 1 | 1.09 | 0.90 | 0.81 |
| P3 | 2 | 1.07 | 0.83 | 0.71 |
| P3 | 3 | 0.89 | 0.76 | 0.82 |

## Key Takeaways (From Source)

1. Both feedback modalities improve balance performance compared to no feedback (`~35-40%`, `p = 0.035`).
2. Adaptive feedback outperforms static in Trial 1 (`9.9%` gap, `p = 0.02`).
3. Performance converges by Trial 3 (`0.4%` gap).
4. Adaptive advantage is attributed to feedback density (static under-triggers early against fixed baseline thresholds).
5. Adaptive thresholding is presented as more effective for accelerating performance.
