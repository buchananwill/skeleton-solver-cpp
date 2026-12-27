// The functions that nodes 7 and 8 port, and the blocks of them that no case runs, single-loop or holed (single-loop
// proof decision 5, holed proof decision 5). A block that no case runs is on this list, each with its verdict, or the
// export fails:
//   not_ported: the block is no part of what the nodes port, `by` citing the decision of the node's specs that says so,
//   node 7's by its number alone and node 8's as `decision <n> of node 8`;
//   stage_test: the block is ported and the stage test row named in `by` covers it by a hand-written state, a row of
//   the stage tests or of the test-side wavefront check that the merge gate finds in tests/test_manifest.txt;
//   no_row: the block is ported and no row can run it, `by` naming the issue note that says why.
// An entry that names no unreached block fails the export too, so the list shrinks as the cases reach more.
export const NOT_PORTED = 'not_ported';
export const STAGE_TEST = 'stage_test';
export const NO_ROW = 'no_row';
/** The block that stands for a function that no case called, of which V8 reports no block. */
export const NEVER_CALLED = '(never called)';
/** The name V8 gives a function that has none. */
export const ANONYMOUS = '(anonymous)';
export const SOLVER_FILES = [
    'algorithm-complex-cases', 'algorithm-helpers', 'algorithm-termination-cases', 'causality-check',
    'coincident-events', 'collision-handling', 'collision-helpers', 'event-order', 'flat-rings', 'generate-split-event',
    'graph-helpers', 'holed-guard', 'layer-links', 'normalisation', 'ring-components', 'solve-entry', 'solver-context',
    'step-driver', 'step-scope', 'terminal-ladder', 'vertex-event', 'wall-time', 'wavefront-check', 'wavefront-links',
    'whole-events',
];

const group = (verdict, by, blocks) => blocks.map(([file, fn, block]) => ({file, fn, block, verdict, by}));
/** The blocks of functions that no case called: one each, by file and function. */
const never = functions => functions.map(([file, fn]) => [file, fn, NEVER_CALLED]);

export const UNREACHED_BLOCKS = [
    ...group(NOT_PORTED, 'decision 2 of node 8: the probe\'s flatRingClosed and thirdFrontResolved are DIFF-23\'s', [
        ['algorithm-complex-cases', 'resolveWholeMerge', '?.(context, merge.edgeIds, thirdFront.re'],
        ['flat-rings', 'closeFlatRings', '?.(context, plan.ring)'],
    ]),
    ...group(NOT_PORTED, 'decision 8 of node 8: a refusal\'s detail is one fixed sentence, no number formatted', [
        ['flat-rings', 'stretchShape', ': `node ${nodeOffLine} lies more than ${'],
        ['step-scope', 'refuseStep', '? \'outside a step\''],
        ['whole-events', 'describe', '(event) => `${event.eventType} [${event.'],
    ]),
    ...group(NOT_PORTED, 'decision 40 of node 8: equal time reports the node with no number, so no position is '
        + 'written in the caller\'s space', [
        ['holed-guard', 'toCallerSpace', 'position => position'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.third_fronts.facing.grazing_gap_refuses_at_once', [
        ['vertex-event', 'wallFacingGap', '{ return (0, verdict_1.refuse)(`the gap '],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.third_fronts.find.splits_on_two_walls_leave_no_cut', [
        ['whole-events', 'thirdFrontOf', '{ return third((0, verdict_1.refuse)(`it'],
    ]),
    ...group(STAGE_TEST,
        'skeleton.solve_stages.third_fronts.find.ring_placement_that_is_its_whole_ring_leaves_no_cut', [
        ['whole-events', 'thirdFrontOf', '{ return third((0, verdict_1.refuse)(\'a '],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.components.area_at_bar_is_degenerate', [
        ['ring-components', ANONYMOUS, '{ (0, step_scope_1.refuseStep)(context, '],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.components.witness_beside_later_outer', [
        ['ring-components', ANONYMOUS, '{ (0, step_scope_1.refuseStep)(context,  #2'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.components.witness_in_no_outer_ring', [
        ['ring-components', 'componentsOfRings', '{ (0, step_scope_1.refuseStep)(context, '],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.flat_rings.clause.segment_off_front', [
        ['flat-rings', 'frontSegments', '{ return fail(\'segment-off-front\', `node'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.flat_rings.clause.stretch_same_way', [
        ['flat-rings', 'stretchesOf', '{ return fail(\'stretch-same-way\', `the s'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.flat_rings.clause.stretch_walls_not_antiparallel', [
        ['flat-rings', 'stretchesOf', '{ return fail(\'stretch-walls-not-antipar'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.flat_rings.clause.stretches_meet', [
        ['flat-rings', 'stretchShape', '{ return fail(\'stretches-meet\', `the str'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.flat_rings.clause.stretch_under_bar', [
        ['flat-rings', 'stretchShape', '{ return fail(\'stretch-under-bar\', `the '],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.flat_rings.plan.ring_of_one_node', [
        ['flat-rings', 'levelRuns', '{ return (0, verdict_1.accept)({ levelEn'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.flat_rings.clause.level_off_stretch', [
        ['flat-rings', 'levelRuns', '{ return fail(\'level-off-stretch\', `the '],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.flat_rings.clause.level_doubled', [
        ['flat-rings', 'levelRuns', '{ return fail(\'level-doubled\', `the leve'],
    ]),
    ...group(NOT_PORTED, 'decision 14: an id is an index and the edges grow with the interior edges, so no interior '
        + 'edge lacks its edge', [
        ['holed-guard', 'wallsAtNodes', '{ continue; }'],
    ]),
    ...group(STAGE_TEST,
        'skeleton.solve_stages.layer_refusals.pairwise.shared_merges_with_an_event_across_rings_refuse', [
        ['whole-events', 'pairwiseLayerRefusal', 'if ((0, coincident_events_1.mergesShareA'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.cross_rings.whole.find.a_step_of_one_ring_places_nothing_across', [
        ['whole-events', 'asWholeEvents', ': undefined'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.ring_children.time.earliest_by_moment', [
        ['algorithm-complex-cases', ANONYMOUS, '? event'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_refusals.step.no_event_across_rings_climbs_no_ladder', [
        ['algorithm-complex-cases', 'terminalLadderLayer', '{ (0, step_scope_1.refuseStep)(context, '],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.holed_driver.ring_of_two_beside_one_of_four_is_refused', [
        ['step-driver', 'handleAlgorithmStepInput', '{ (0, step_scope_1.refuseStep)(context, '],
    ]),
    ...group(NOT_PORTED, 'decision 1: nodes 10 and 11 own the readers of a finished graph',
        never([['graph-helpers', 'skeletonHoleCount']])),
    ...group(NOT_PORTED, 'decision 1: of normalisation.ts node 7 owns denormalising graphs and snapshots alone', [
        ['normalisation', 'makeSkeletonNormalisation', '{ return identityNormalisation({ x: 0, y'],
        ['normalisation', 'makeSkeletonNormalisation', '{ return identityNormalisation(centre); '],
        ['normalisation', 'makeSkeletonNormalisation', '{ return identityNormalisation(centre);  #2'],
        ...never([
            ['normalisation', 'identityNormalisation'], ['normalisation', 'normaliseLength'],
            ['normalisation', 'normaliseArea'], ['normalisation', 'denormaliseArea'],
        ]),
    ]),
    ...group(NOT_PORTED, 'decision 3: the arrival error model whole, with the position budgets, chargeSitingResidual, '
        + 'the per-pair window, the field offsetDistance and the two distances of intersectionData', [
        ...never([
            ['collision-helpers', 'pairSimultaneityWindow'], ['collision-helpers', 'compareArrivalsAtPairWindow'],
            ['collision-helpers', 'arrivalsAreSimultaneous'], ['collision-helpers', 'sourceOffsetDistance'],
            ['collision-helpers', 'makeOffsetDistance'],
        ]),
        ['coincident-events', 'chargeSitingResidual', '?? 0'],
        ['solver-context', 'findOrAddNode', '?? 0'],
        ['collision-helpers', 'nodePositionUncertainty', '?? 0'],
        ['collision-helpers', 'collideInteriorEdges', '? 0'],
        ['collision-helpers', 'collideInteriorEdges', ': separationBudget'],
    ]),
    ...group(NOT_PORTED, 'decision 3: a search found no caller in a solve', never([
        ['collision-helpers', 'checkSharedParents'], ['algorithm-helpers', 'ensureDirectionNotReversed'],
        ['wavefront-links', 'linkInitialRing'], ['graph-helpers', 'addNode'],
        ['graph-helpers', 'interiorEdgeIndex'], ['graph-helpers', 'loopNeighbours'], ['graph-helpers', 'next'],
        ['graph-helpers', 'previous'],
    ])),
    ...group(NOT_PORTED, 'decision 3: what no solve reads is not ported, which a search of the callers confirms', [
        ['solver-context', 'isPrimaryNonReflex', 'function isPrimaryNonReflex(id) { if (ed'],
        ['solver-context', 'isAcceptedInterior', 'isAcceptedInterior(edge) { return accept'],
        ['solver-context', 'primaryWiddershinsBisector', 'function primaryWiddershinsBisector(edge'],
        ['solver-context', 'primaryClockwiseBisector', 'function primaryClockwiseBisector(edgeId'],
    ]),
    ...group(NOT_PORTED, 'decision 3: the legacy entries (DIFF-10)', never([
        ['solve-entry', 'runAlgorithmV5'], ['solve-entry', 'runAlgorithmV5Stepped'],
        ['step-driver', 'runSimplePolygonStepped'],
    ])),
    ...group(NOT_PORTED, 'decision 3: the decomposition and merge (DIFF-02)', [
        ['solve-entry', 'solveUnitPolygon', '{ // W-spec W45: each piece of a split e'],
        ['solve-entry', 'verifySolvedGraph', '? solve.runs.map(run => (0, causality_ch'],
    ]),
    ...group(NOT_PORTED, 'decision 3: the probe (DIFF-23)', [
        ['step-driver', 'runSimplePolygon', '?.(context, errors)'],
    ]),
    ...group(NOT_PORTED, 'decision 13: the exterior graph checks nothing, node 6 makes the table an invariant', [
        ['graph-helpers', 'loopTableBreach', '{ return { kind: \'too-small\', loop, coun'],
        ['graph-helpers', 'loopTableBreach', '{ return { kind: \'wrong-start\', loop, st'],
        ['graph-helpers', 'loopTableBreach', ': { kind: \'wrong-cover\', covered: next }'],
        ['graph-helpers', 'validatedLoops', '{ switch (breach.kind) { case \'too-small'],
    ]),
    ...group(NOT_PORTED, 'decision 13: the weights and the loop table are copied from the prepared boundary', [
        ['graph-helpers', 'initBoundingPolygon', '{ throw new input_refusal_1.SkeletonInpu'],
        ['graph-helpers', 'initBoundingPolygon', '? nodes.map(() => 1)'],
        ['holed-guard', 'arrivalAt', '?? 1'],
        ['graph-helpers', 'initBoundingPolygon', '? [{ start: 0, count: nodes.length }]'],
    ]),
    ...group(NOT_PORTED, 'decision 9: no merged graph reaches a solve', [
        ['solve-entry', 'verifySolvedGraph', 'else { (0, normalisation_1.denormaliseGr'],
        ['solve-entry', 'verifySolvedGraph', ': []'],
        ['solve-entry', 'summarise', '{ diagnostics.push({ kind: \'self-interse'],
        ['solve-entry', 'summarise', '? null'],
        ['solve-entry', 'solveSkeletonStepped', '{ // THE SELF-INTERSECTING PATH (decisio'],
        ['solve-entry', 'denormaliseSnapshots', '{ continue; }'],
    ]),
    ...group(NOT_PORTED, 'decision 23: a throw that no solve can reach gets no branch, a non-Error one included', [
        ['step-driver', 'stepAlgorithm', ': String(e)'],
        ['solver-context', 'activeExteriorEdgeSegments', '{ throw new Error("Can only find active '],
        ['algorithm-termination-cases', 'handleInteriorEdgePair', '{ throw new Error("Invalid call: expecti'],
        ['algorithm-termination-cases', 'handleInteriorEdgeTriangle', '{ throw new Error("Invalid call: expecti'],
        ['algorithm-complex-cases', 'handleInteriorNGon', '{ throw new Error("Greater than 3 edges '],
        ['step-driver', 'handleAlgorithmStepInput', '{ throw new Error("Fewer than 2 interior'],
        ['graph-helpers', 'loopOfExteriorEdge', '{ throw new Error(`Exterior edge ${exter'],
        ['graph-helpers', 'loopOfExteriorEdge', '{ throw new Error(`Edge ${exteriorEdgeId'],
        ['graph-helpers', 'loopOfExteriorEdge', '{ throw new Error(`Exterior edge ${exter #2'],
        ['solver-context', 'weightOf', '{ throw new Error(`Edge ${exteriorEdgeId'],
    ]),
    ...group(NOT_PORTED,
        'decision 42 of the events spec: the instigators are the step\'s members, so the port has no wall one', [
        ['collision-helpers', 'collideEdges', '{ return []; } #2'],
    ]),
    ...group(NOT_PORTED,
        'decision 47 of the events spec: the one caller orders by precedence, so the port has no order without it', [
        ['event-order', 'inArrivalOrder', '{ return ordered.map(entry => entry.even'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.bisectors.basis.l_vertex_3_is_negated_into_the_l', [
        ['algorithm-helpers', 'ensureBisectionIsInterior', '? (0, core_functions_1.negateVector)(bis'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.causality.clearance_missing_weights_read_as_one', [
        ['causality-check', 'deriveArrivals', '?? 1'],
        ['causality-check', 'deriveArrivals', '?? 1 #2'],
        ['causality-check', ANONYMOUS, '?? 1'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.causality.node_without_interior_edge_skipped', [
        ['causality-check', 'deriveArrivals', 'continue;'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.causality.every_absent_element_is_skipped', [
        ['causality-check', 'checkWavefrontCausality', 'continue;'],
        ['causality-check', 'checkWavefrontCausality', 'continue; #2'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.causality.rate_clockwise_parent_past_the_table_is_skipped', [
        ['causality-check', 'rateViolations', 'continue;'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.causality.rate_negative_violates', [
        ['causality-check', 'rateViolations', 'found.push(violation(\'rate\', interiorEdg'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.memo.acceptance_of_the_target_is_asked_afresh', [
        ['collision-helpers', 'findOrComputeCollision', '{ return []; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.memo.a_wall_target_of_a_calm_instigator_is_memoised_empty', [
        ['collision-helpers', 'collideInteriorAndExteriorEdge', 'return null;'],
    ]),
    ...group(NO_ROW, 'Notes/core/ISSUE-acceptance-returns-unreachable.md', [
        ['collision-helpers', 'collideInteriorAndExteriorEdge', '{ return null; }'],
        ['collision-helpers', 'collideEdges', '{ return []; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_events.handle.two_that_are_not_neighbours_meet_at_a_vertex', [
        ['collision-handling', 'handleCollisionEvent', '{ const otherInterior = context.getInter'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.event_order.order.moment_before_priority', [
        ['event-order', ANONYMOUS, '? a.moment - b.moment'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.event_order.order.cycle_places_first_unblocked_then_first_unplaced', [
        ['event-order', 'inPrecedenceOrder', '{ next = placed.indexOf(false); }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.event_order.earliest_moment.empty', [
        ['event-order', 'earliestArrivalMoment', '?? []'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer.closure_ends_the_step', [
        ['algorithm-complex-cases', 'terminalLadderLayer', '{ // No acceptance here: exterior edges '],
        ['algorithm-complex-cases', 'handleInteriorNGon', '{ return []; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.ladder.degenerate.arrival_before_birth_is_refused', [
        ['terminal-ladder', 'solveDegenerateClosure', '{ valid = false; break; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.ladder.climb.every_refusal_of_the_parallel_closure', [
        ['terminal-ladder', 'solveParallelClosure', '{ return undefined; }'],
    ]),
    ...group(STAGE_TEST,
        'skeleton.solve_stages.ladder.climb.approaching_corridor_off_the_lane_ties_to_the_lowest_id_ids_reversed', [
        ['terminal-ladder', 'solveParallelClosure', '|| anchorId < leading.edgeId'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.ladder.climb.approaching_corridor_off_the_lane_ties_to_the_lowest_id', [
        ['terminal-ladder', 'antiParallelArmAdmits', 'const [, , verdict] = (0, intersection_e'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.ladder.climb.completion_takes_the_least_offset_first_of_ties', [
        ['terminal-ladder', 'findCoaxialCompletion', '|| offset < best.offset'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.links.rings_among_leave_members_out', [
        ['wavefront-links', 'ringsOfWavefront', '{ break; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.read.absent_links_read_as_none', [
        ['layer-links', 'clockwiseOf', '?? wavefront_links_1.NOT_LIVE'],
        ['layer-links', 'widdershinsOf', '?? wavefront_links_1.NOT_LIVE'],
        ['layer-links', 'widdershinsOf', '?? wavefront_links_1.NOT_LIVE #2'],
        ['layer-links', 'widdershinsOf', ': wavefront_links_1.NOT_LIVE'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.droppable.run_whose_bounds_meet_goes', [
        ['layer-links', 'droppableBirths', '{ run.forEach(id => droppable.add(candid'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.droppable.run_goes_whole_in_ring_order', [
        ['layer-links', 'droppableBirths', '{ continue; }'],
        ['layer-links', 'droppableBirths', 'first = previous; }'],
        ['layer-links', 'droppableBirths', 'run.push(next); }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.droppable.run_between_neighbours_that_are_not_live_goes', [
        ['layer-links', 'parentsOf', '{ return undefined; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.birth.not_pending_changes_nothing', [
        ['layer-links', 'linkBirth', '{ return; }'],
        ['layer-links', 'linkBirth', '{ return; } #2'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.birth.self_neighbour_becomes_its_own_id', [
        ['layer-links', 'linkBirth', '? id'],
        ['layer-links', 'linkBirth', '? id #2'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.droppable.run_before_a_birth_that_is_born_goes', [
        ['layer-links', 'parentsOf', '? undefined'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.births.collapse.is_born_and_linked', [
        ['layer-links', 'settleLayerLinks', '{ continue; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.strike.accepted_end_without_a_successor_stands_for_itself', [
        ['layer-links', 'successorOn', '?? id'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.strike.cut_of_another_wall_ends_the_walk', [
        ['layer-links', 'struckPiece', '{ break; }'],
    ]),
    ...group(STAGE_TEST,
        'skeleton.solve_stages.layer_links.strike.no_ring_piece.behind_cut_takes_the_piece_before_it', [
        ['layer-links', 'struckPiece', '?? pieces.find(holdsStrike)'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.arc.is_zero_for_a_token_that_is_not_pending', [
        ['layer-links', 'partitionArc', '{ return 0; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.arc.stops_at_a_member_that_is_not_live', [
        ['layer-links', 'partitionArc', '{ break; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.links.collapse_sides', [
        ['wavefront-links', 'pairCollapseSides', 'return undefined;'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.links.unstored_ids_have_no_links', [
        ['wavefront-links', 'storedClockwiseOf', '?? exports.NOT_LIVE'],
        ['wavefront-links', 'storedClockwiseOf', ': exports.NOT_LIVE'],
    ]),
    ...group(STAGE_TEST, 'skeleton.wavefront_invariants.breach_edge_without_a_slot', [
        ['wavefront-links', ANONYMOUS, '?? exports.NOT_LIVE'],
        ['wavefront-check', 'checkWavefront', '?? wavefront_links_1.NOT_LIVE'],
        ['wavefront-check', 'checkWavefront', '?? wavefront_links_1.NOT_LIVE #2'],
        ['wavefront-check', ANONYMOUS, '?? wavefront_links_1.NOT_LIVE'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.links.negative_link_ends_ring', [
        ['wavefront-links', 'next', '? exports.NOT_LIVE'],
    ]),
    ...group(NO_ROW, 'Notes/core/ISSUE-snap-retry-untestable.md', [
        ['algorithm-termination-cases', 'handleInteriorEdgePair', '{ context.acceptAll(input.interiorEdges)'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.pair.ladder.completion_is_cross_wired_and_priced_nowhere', [
        ['algorithm-termination-cases', 'handleInteriorEdgePair', '?.rung'],
        ['algorithm-termination-cases', 'handleInteriorEdgePair', '{ // Two live edges ARE the pair: pricin'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.pair.order.converging_pair_terminates_both_at_the_collision', [
        ['algorithm-termination-cases', 'handleInteriorEdgePair', 'else { // Standard convergence — wire bo'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.pair.snap.one_refuses_before_birth_and_the_other_a_dated_node', [
        ['algorithm-termination-cases', 'tryAttachEdgeToNode', '{ logger_1.stepLog.debug(`Rejecting snap'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.births.children.order.no_claim_by_first_member_place', [
        ['algorithm-complex-cases', ANONYMOUS, ': position.get(a.members[0]) - position.'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.splits.divisor.refuses_from_a_wall', [
        ['generate-split-event', 'splitPricing', '{ return null; }'],
        ['generate-split-event', 'findOffsetByDirectStrike', '{ return null; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.splits.divisor.refuses_via_a_bisector', [
        ['generate-split-event', 'findOffsetViaIncenter', '{ return null; }'],
        ['generate-split-event', 'incenterSplit', '{ return null; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.splits.negative.only_incenter_discards', [
        ['generate-split-event', 'findOffsetViaIncenter', '{ logger_1.splitLog.warn(`Offset distanc'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.splits.accepted.blocks_via_a_bisector.struck_wall', [
        ['generate-split-event', 'generateSplitEvent', '{ return null; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.splits.secondary.has_no_split_via_a_bisector', [
        ['generate-split-event', 'generateSplitEventViaBisector', '{ return null; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.splits.secondary.has_no_incenter_after_the_direct_strike', [
        ['generate-split-event', 'generateSplitEventFromTheEdgeItself', '{ return null; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.splits.accepted.parent_fails_without_a_direct_strike', [
        ['generate-split-event', 'generateSplitEventFromTheEdgeItself', '{ throw new Error(\'Cannot compute span w'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.bisectors.bear.accepted_clockwise_parent_changes_nothing', [
        ['algorithm-helpers', 'addBisectionEdge', '{ throw new Error(\'Cannot compute span w'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.splits.broken_link.fails_from_a_wall', [
        ['solver-context', 'activeExteriorEdgeSegments', '{ throw new Error(`Segment (e${broken.fr'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.collapse.non_adjacent_fails_before_any_change', [
        ['layer-links', 'linkPairCollapse', '{ throw new Error(`Pair collapse of e${w'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.graph_edits.non_finite_node.nan_x', [
        ['solver-context', 'findOrAddNode', '{ throw new Error(`Cannot place a node a'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.driver.one_bisector_child', [
        ['step-driver', 'stepAlgorithm', '{ errors.push(`Sub-polygon [${input.inte'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.coincidence.unanchored.zero_floor', [
        ['coincident-events', 'assertMergesAreAnchored', '{ throw new Error(`Coincidence clusterin'],
    ]),
    ...group(NO_ROW, 'Notes/core/ISSUE-unreached-anchor-pair-guard.md', [
        ['coincident-events', 'assertMergesAreAnchored', '{ throw new Error(`Coincidence clusterin #2'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.splits.validating.segments_ascend_outside_a_step', [
        ['step-scope', 'currentStepMembers', '?? null'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.triangle.solve.every_refusal_answers_nothing', [
        ['algorithm-termination-cases', 'solveTerminalTriangle', '{ logger_1.stepLog.debug(`Terminal trian'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.causality.dating_wall_of_a_bare_node_is_none', [
        ['wall-time', 'datingWallOf', 'return undefined;'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer.merge_of_one_unaccepted_arrival_bears_nothing', [
        ['algorithm-complex-cases', 'resolveWholeMerge', '{ return []; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.wavefront_invariants.breach_retired_but_linked', [
        ['wavefront-check', 'checkWavefront', '{ violations.push(`W1: e${id} is not liv'],
    ]),
    ...group(STAGE_TEST, 'skeleton.wavefront_invariants.breach_clockwise_neighbour_not_live', [
        ['wavefront-check', 'checkWavefront', '{ violations.push(`W1: live e${id} has c'],
    ]),
    ...group(STAGE_TEST, 'skeleton.wavefront_invariants.breach_clockwise_neighbour_not_reciprocal', [
        ['wavefront-check', 'checkWavefront', '{ violations.push(`W1: e${id}\'s clockwis'],
    ]),
    ...group(STAGE_TEST, 'skeleton.wavefront_invariants.breach_parents_disagree', [
        ['wavefront-check', 'checkWavefront', '{ violations.push(`W2: e${id}\'s clockwis'],
    ]),
    ...group(STAGE_TEST, 'skeleton.wavefront_invariants.breach_widdershins_neighbour_absent', [
        ['wavefront-check', 'checkWavefront', '{ violations.push(`W1: live e${id} has w'],
    ]),
    ...group(STAGE_TEST, 'skeleton.wavefront_invariants.breach_widdershins_neighbour_not_reciprocal', [
        ['wavefront-check', 'checkWavefront', '{ violations.push(`W1: e${id}\'s widdersh'],
    ]),
    ...group(STAGE_TEST, 'skeleton.wavefront_invariants.breach_input_holds_a_dead_edge', [
        ['wavefront-check', ANONYMOUS, '{ violations.push(`W3: step input ${inde'],
    ]),
    ...group(STAGE_TEST, 'skeleton.wavefront_invariants.breach_edge_in_two_inputs', [
        ['wavefront-check', ANONYMOUS, '{ violations.push(`W3: e${id} stands in '],
    ]),
    ...group(STAGE_TEST, 'skeleton.wavefront_invariants.breach_neighbour_in_another_input', [
        ['wavefront-check', ANONYMOUS, '{ violations.push(`W3: step input ${inde #2'],
    ]),
    ...group(STAGE_TEST, 'skeleton.wavefront_invariants.breach_segment_off_its_end', [
        ['wavefront-check', 'checkWavefront', '{ violations.push(`W4: segment (e${segme'],
        ['wavefront-check', 'checkWavefront', '{ violations.push(`W4: e${to} has widder'],
    ]),
    ...group(STAGE_TEST, 'skeleton.wavefront_invariants.breach_two_segments_on_one_bisector', [
        ['wavefront-check', 'checkWavefront', '{ violations.push(`W4: two segments of e'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.droppable.unlinked_candidates_go', [
        ['layer-links', 'droppableBirths', '{ // Not linked anywhere: going unborn c'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.vertex_to_vertex.ring_of_four',
        never([['layer-links', 'linkVertexToVertex']])),
    ...group(STAGE_TEST,
        'skeleton.solve_stages.triangle.completion_is_priced_head_on_and_all_three_terminate_at_the_midpoint', [
        ['algorithm-termination-cases', 'handleInteriorEdgeTriangle', '// THE COMPLETION, IN THE TRIANGLE\'S OWN'],
    ]),
];
