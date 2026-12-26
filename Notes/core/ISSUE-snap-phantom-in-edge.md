---
title: "A snap can leave a node holding an edge that does not end on it"
type: issue
area: core
status: open
date: 2026-12-22
---

# A snap can leave a node holding an edge that does not end on it

The pair's snap pre-pass gives a bisector a target and adds it to that node's in-edges
([node 7 terminal cases](./single-loop-terminal-decisions.md), decision 72), and a snap made before any later step stays
(decision 73). Where the pair then cross-wires or terminates, the bisector is retargeted and the snapped node keeps an
in-edge that no longer ends on it.

Upstream does the same, and its own comment on `tryAttachEdgeToNode` calls such phantom in-edges a flaw. The port is
bit-identical to it until the parity milestone (roadmap node 12), where this library leads and the phantom is
revisited. The solve's invariants require only that an edge appear in its target's in-edges, which holds.

## The rows that keep it

Five rows of `skeleton.solve_stages.pair` expect the in-edge as upstream leaves it:

- `order.head_on_pair_keeps_the_snap_made_before_it`
- `snap.snaps_to_a_node_on_the_ray`
- `snap.nearest_node_wins`
- `snap.first_of_equal_distances_wins`
- `snap.dated_node_at_the_same_moment_is_snapped`

No known red asserts the correct result, and these five pass on the defect, against SSC.D76 (SSC.F172). What they
become is open to the user (session 15).
