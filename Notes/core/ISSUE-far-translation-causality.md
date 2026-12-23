---
title: "A near-regular shape far from the origin violates causality"
type: issue
area: core
status: open
date: 2026-12-17
---

# A near-regular shape far from the origin violates causality

A near-regular polygon that solves cleanly where it sits can, moved far from the origin, solve with causality
violations while reporting complete. Which translations fail turns on how each one rounds the coordinates. Recorded
under the [reference retirement spec](./reference-retirement-decisions.md), decision 21. **Node 7 ports it.**

## Exhibit

Two fixtures of upstream's test fixtures, each a single loop solved with every option at its default. For each `t` in
`translations`, every `x` and every `y` of the outline has `t` added to it, in double arithmetic.

`NEAR_REGULAR_CIRCLE_48`:

```json
{
  "outline": [
    [448.7167292060716, 280.42107116699225], [444.8888739433602, 261.1771432346218],
    [438.58192987669304, 242.59748514523656], [429.90381056766574, 224.99999999999994],
    [419.00300104368523, 208.68578564869188], [406.0660171779821, 193.93398282201787],
    [391.314214351308, 180.99699895631466], [375, 170.0961894323342], [357.40251485476335, 161.41807012330696],
    [338.82285676537805, 155.11112605663973], [319.5789288330077, 151.28327079392844], [300, 150],
    [280.42107116699225, 151.28327079392844], [261.1771432346219, 155.11112605663976],
    [242.5974851452366, 161.41807012330696], [224.99999999999994, 170.09618943233423],
    [208.68578564869188, 180.99699895631477], [193.9339828220178, 193.93398282201792],
    [180.9969989563147, 208.6857856486919], [170.09618943233417, 225.00000000000006],
    [161.41807012330696, 242.59748514523653], [155.11112605663976, 261.1771432346219],
    [151.28327079392844, 280.42107116699225], [150, 300], [151.28327079392844, 319.5789288330078],
    [155.11112605663976, 338.82285676537816], [161.418070123307, 357.40251485476347], [170.0961894323342, 375],
    [180.99699895631474, 391.3142143513081], [193.93398282201787, 406.06601717798213],
    [208.6857856486919, 419.0030010436853], [225.00000000000003, 429.9038105676658],
    [242.5974851452366, 438.58192987669304], [261.1771432346219, 444.88887394336024],
    [280.42107116699225, 448.7167292060716], [300, 450], [319.57892883300775, 448.7167292060716],
    [338.8228567653781, 444.88887394336024], [357.40251485476347, 438.58192987669304], [375, 429.9038105676658],
    [391.3142143513081, 419.0030010436853], [406.06601717798213, 406.06601717798213],
    [419.0030010436853, 391.3142143513081], [429.9038105676658, 375], [438.58192987669304, 357.40251485476347],
    [444.88887394336024, 338.8228567653781], [448.7167292060716, 319.57892883300775], [450, 300]
  ],
  "translations": [200000000000, 5000000000000]
}
```

`NEAR_REGULAR_ROSETTE5_40`:

```json
{
  "outline": [
    [479.5813016392875, 271.5571160471097], [442.6584774442729, 253.6474508437579],
    [405.2993246381779, 246.3473142822726], [384.94678440936946, 238.28254850929028],
    [383.56601717798213, 216.4339828220178], [388.16778784387094, 178.6474508437579],
    [382.5444642041366, 137.99736738166752], [360.2583139031147, 114.54397932244504],
    [328.44288395289027, 120.41869836071243], [300, 150.0000000000001], [281.51254444082105, 183.2747994607463],
    [267.5532155906305, 200.1390657890089], [246.34731428227258, 194.70067536182205],
    [211.83221215612906, 178.64745084375795], [171.43398282201784, 171.4339828220179],
    [142.24168609688525, 185.38187580296776], [137.9973673816676, 217.4555357958634],
    [157.34152255572704, 253.647450843758], [183.2747994607463, 281.51254444082105], [195, 300],
    [183.27479946074624, 318.48745555917895], [157.34152255572695, 346.35254915624216],
    [137.99736738166757, 382.54446420413666], [142.24168609688527, 414.6181241970323],
    [171.4339828220179, 428.5660171779821], [211.83221215612906, 421.3525491562421],
    [246.34731428227263, 405.29932463817795], [267.55321559063054, 399.8609342109911],
    [281.51254444082105, 416.72520053925376], [300, 450], [328.4428839528903, 479.58130163928763],
    [360.25831390311475, 485.45602067755493], [382.54446420413666, 462.0026326183324],
    [388.167787843871, 421.3525491562421], [383.56601717798213, 383.56601717798213],
    [384.94678440936946, 361.71745149070966], [405.2993246381779, 353.65268571772737],
    [442.658477444273, 346.3525491562421], [479.58130163928763, 328.4428839528903], [495, 300]
  ],
  "translations": [40000000000]
}
```

## What the pin returns

Measured on 2026-12-17 at upstream `206b78d9c5604c3f42eea67ad9ea30da7d26be00`, core's source transpiled without type
checking, under Node 24.6.0. Every row reports **`complete: true`**. Node ids are the solver's.

| Fixture | `t` | Interior nodes | `causality-violation` |
|---|---|---|---|
| Circle 48 | 0 | 1 | none |
| Circle 48 | 2e11 | 27 | 5: one offset, three clearance, one direction |
| Circle 48 | 5e12 | 21 | 12, all clearance |
| Rosette5 40 | 0 | 16 | none |
| Rosette5 40 | 4e10 | 19 | 1, clearance: node 58 is dated at offset 0.217 and lies 0.027 from the boundary, in unit space |

## Correct result

Each input completes at each translation with **no causality violation**.

## Upstream's note and tests

- `packages/core/tests/straight-skeleton/large-coordinate-known-failures.test.ts`, which pins these counts, and those
  of further translations up to 1e13. Its signatures are evidence for this note and are not ported as expectations.
- `docs/notes/solver-hardening-backlog.md`, item 1, describes an earlier state of the solver at extreme translation.

## Where it is pinned

Each row asserts the correct result above and is a known red. It is predicted from upstream's committed records by
the soundness rules of [node 7's decision spec](./single-loop-proof-decisions.md), decision 9; the built suite
decides.

- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_200000000000`
- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_5000000000000`
- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_6000000000000`
- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_7000000000000`
- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_8000000000000`
- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_9000000000000`
- `skeleton.solve_sound_sweep_fine_circle48.corpus.sweep_fine_fine_circle48_10000000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_40000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_50000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_60000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_5000000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_6000000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_7000000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_8000000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_9000000000000`
- `skeleton.solve_sound_sweep_fine_rosette40.corpus.sweep_fine_fine_rosette40_10000000000000`
