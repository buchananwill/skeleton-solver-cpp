---
title: "Standalone Skeleton Solver"
type: design-vision
area: core
status: active
date: 2026-12-17
---

# Standalone Skeleton Solver

Drafted by the arc lead from the user's charter of 2026-12-17, and ruled correct and `active` by the user that day
(SSC.D13).

## Where this should arrive

A generic C++ straight-skeleton library that can be embedded in Unreal Engine or in any other C++ context, in the way
the Manifold geometry library can.

- **The algorithm stands alone.** The core is self-contained and speaks in standard library types, which can be assumed
  widely compatible, through an API stable enough to wrap in any host application.
- **The algorithm can be seen without a host.** The repository carries some minimal rendering package, so the solver
  can be demoed independently of any host environment.
- **The library can be taken alone** (the user's objective, SSC.D25). There are two layers: the skeleton solver, with
  only the standard library as a dependency, and a proprietary (in-house), minimal renderer that lets the library be
  demoed and user-tested without heavyweight third-party code. The second depends strictly on the first and never the
  reverse, so anyone is free to vendor only the first, without extra complexity.
- **The library is free of other people's terms.** It is MIT-licensed, and kept separate from engine dependencies and
  from licensing ones.
- **It becomes the frontier** (SSC.D29). Once it reaches parity with the TypeScript, this repository leads the solver's
  design.
- **It is packaged for engines** (SSC.D29, SSC.D389). The project releases with Godot and Bevy bindings. Both engines
  are open source, and between them they prove the library's compatibility with C++ and Rust environments.
- **It is made to be vendored** (SSC.D31). It is intended to replace the UE C++ port through a drop-in Plugin that the
  user wraps separately, to avoid licensing issues. This repository concerns itself only with the code that will be
  vendored, under a clear versioning policy, so that any future update is trackable downstream.
- **It is at home in Unreal projects.** C++20 is the suggested pin: Unreal is an expected host, and C++20 gives a solid
  baseline of modern idioms.

## Why it is being built this way

The TypeScript solver is the upstream design and the frontier implementation until this library reaches parity with it,
so it is the safe source for the logic until then. The existing Unreal C++ is a port of it: proven, and carrying baggage
to eliminate. The charter also held it to be behind on the most recent features; the bootstrap audit found its algorithm
level with upstream (SSC.F9), with some fidelity defects (SSC.F10). Converting it should keep what was proven, lose the
baggage and agree with upstream, and then go further: a small surface can be engineered to a higher standard.
