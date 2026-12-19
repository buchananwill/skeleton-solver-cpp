// The functions that node 7 ports, and the blocks of them that no single-loop case runs (single-loop proof decision 5).
// A block that no case runs is on this list, each with its verdict, or the export fails:
//   not_ported: the block is no part of what node 7 ports, `by` citing the decision of the node's specs that says so;
//   stage_test: the block is ported and the stage test row named in `by` covers it by a hand-written state, under the
//   feature names of the unit split.
// An entry that names no unreached block fails the export too, so the list shrinks as the cases reach more.
export const NOT_PORTED = 'not_ported';
export const STAGE_TEST = 'stage_test';
/** The block that stands for a function that no case called, of which V8 reports no block. */
export const NEVER_CALLED = '(never called)';
export const SOLVER_FILES = [
    'algorithm-complex-cases', 'algorithm-helpers', 'algorithm-termination-cases', 'causality-check',
    'coincident-events', 'collision-handling', 'collision-helpers', 'event-order', 'generate-split-event',
    'graph-helpers', 'layer-links', 'normalisation', 'solve-entry', 'solver-context', 'step-driver', 'step-scope',
    'terminal-ladder', 'vertex-event', 'wall-time', 'wavefront-check', 'wavefront-links', 'whole-events',
];

const group = (verdict, by, blocks) => blocks.map(([file, fn, block]) => ({file, fn, block, verdict, by}));
/** The blocks of functions that no case called: one each, by file and function. */
const never = functions => functions.map(([file, fn]) => [file, fn, NEVER_CALLED]);

export const UNREACHED_BLOCKS = [
    ...group(NOT_PORTED, 'decision 1: componentsOfRings and the children of several rings are node 8', [
        ...never([
            ['algorithm-complex-cases', 'componentsAsChildren'], ['algorithm-complex-cases', 'childrenOfSeveralRings'],
        ]),
    ]),
    ...group(NOT_PORTED, 'decision 1: crossRingRuns, third fronts, the facing gap and linkMergeGapOnWall are node 8', [
        ...never([
            ['vertex-event', 'crossRingRuns'], ['vertex-event', 'gapDirection'], ['vertex-event', 'wallFacingGap'],
            ['vertex-event', 'bisectionsForMergeOnWall'], ['layer-links', 'linkMergeGapOnWall'],
            ['whole-events', 'meetsThirdFront'], ['whole-events', 'runsOf'], ['whole-events', 'withThirdFronts'],
            ['whole-events', 'thirdFrontOf'], ['whole-events', 'third'],
        ]),
    ]),
    ...group(NOT_PORTED, 'decision 1: wallsAreAntiparallel and gapOnFasterWall are node 8', [
        ...never([['wall-time', 'wallsAreAntiparallel'], ['wall-time', 'gapOnFasterWall']]),
    ]),
    ...group(NOT_PORTED, 'decision 1: both layer refusals are node 8', [
        ...never([['whole-events', 'wholeLayerRefusal'], ['whole-events', 'pairwiseLayerRefusal'],
            ['whole-events', 'describe']]),
    ]),
    ...group(NOT_PORTED, 'decision 1: the readers of a finished graph are nodes 10 and 11', [
        ...never([['graph-helpers', 'skeletonHoleCount']]),
    ]),
    ...group(NOT_PORTED, 'decision 1: of normalisation.ts node 7 owns denormalising graphs and snapshots alone', [
        ['normalisation', 'makeSkeletonNormalisation', '{ return identityNormalisation({ x: 0, y'],
        ['normalisation', 'makeSkeletonNormalisation', '{ return identityNormalisation(centre); '],
        ['normalisation', 'makeSkeletonNormalisation', '{ return identityNormalisation(centre);  #2'],
        ...never([
            ['normalisation', 'identityNormalisation'], ['normalisation', 'normaliseLength'],
            ['normalisation', 'normaliseArea'], ['normalisation', 'denormaliseArea'],
        ]),
    ]),
    ...group(NOT_PORTED, 'decision 3: the arrival error model whole, the per-pair window and the offset distances', [
        ...never([
            ['collision-helpers', 'pairSimultaneityWindow'], ['collision-helpers', 'compareArrivalsAtPairWindow'],
            ['collision-helpers', 'arrivalsAreSimultaneous'], ['collision-helpers', 'sourceOffsetDistance'],
            ['collision-helpers', 'makeOffsetDistance'],
        ]),
    ]),
    ...group(NOT_PORTED, 'decision 3: checkSharedParents, ensureDirectionNotReversed, linkInitialRing, addNode, '
        + 'interiorEdgeIndex and loopNeighbours', [
        ...never([
            ['collision-helpers', 'checkSharedParents'], ['algorithm-helpers', 'ensureDirectionNotReversed'],
            ['wavefront-links', 'linkInitialRing'], ['graph-helpers', 'addNode'],
            ['graph-helpers', 'interiorEdgeIndex'], ['graph-helpers', 'loopNeighbours'], ['graph-helpers', 'next'],
            ['graph-helpers', 'previous'],
        ]),
    ]),
    ...group(NOT_PORTED, 'decision 3: the legacy entries (DIFF-10)', [
        ...never([
            ['solve-entry', 'runAlgorithmV5'], ['solve-entry', 'runAlgorithmV5Stepped'],
            ['step-driver', 'runSimplePolygonStepped'],
        ]),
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
        ['graph-helpers', 'initBoundingPolygon', '? [{ start: 0, count: nodes.length }]'],
    ]),
    ...group(NOT_PORTED, 'decision 1: a step of several rings is node 8', [
        ['algorithm-complex-cases', 'handleInteriorNGon', '? childrenOfSeveralRings(context, input.'],
    ]),
    ...group(NOT_PORTED, 'decision 4: a step of several rings is refused at dispatch, so no layer meets one', [
        ['algorithm-complex-cases', 'terminalLadderLayer', '{ (0, step_scope_1.refuseStep)(context, '],
    ]),
    ...group(NOT_PORTED, 'decision 1: runs across rings and third fronts are node 8', [
        ['whole-events', 'asWholeEvents', 'const runs = rings.length > 1 ? (0, vert'],
        ['whole-events', 'asWholeEvents', ': undefined'],
        ['whole-events', 'asWholeEvents', '{ return null; } merges.push({ merge, pl'],
        ['whole-events', 'bisectionsOfWholeMerge', '?.resolution'],
        ['whole-events', 'bisectionsOfWholeMerge', '?.ok'],
        ['whole-events', 'bisectionsOfWholeMerge', '{ const { gaps, facing, segment } = onWa'],
        ['whole-events', 'bisectionsOfWholeMerge', 'case \'cross\': return (0, vertex_event_1.'],
    ]),
    ...group(NOT_PORTED, 'decision 1: simultaneous_across_rings is node 8', [
        ['algorithm-complex-cases', 'refuseUnsettledLayer', 'const verdict = resolution !== null ? (0'],
        ['algorithm-complex-cases', 'refuseUnsettledLayer', ': (0, whole_events_1.pairwiseLayerRefusa'],
        ['algorithm-complex-cases', 'refuseUnsettledLayer', '{ (0, step_scope_1.refuseStep)(context, '],
    ]),
    ...group(NOT_PORTED, 'decision 1: the holed guard is node 8', [
        ['solve-entry', 'verifySolvedGraph', '? (0, holed_guard_1.holedSkeletonViolati'],
    ]),
    ...group(NOT_PORTED, 'decision 1: third fronts are node 8', [
        ['algorithm-complex-cases', 'resolveLayerEvents', '&& resolution !== null'],
        ['algorithm-complex-cases', 'resolveLayerEvents', '{ resolution = (0, whole_events_1.withTh'],
        ['algorithm-complex-cases', 'resolveWholeMerge', '?.resolution'],
        ['algorithm-complex-cases', 'resolveWholeMerge', '{ context.probe?.thirdFrontResolved?.(co'],
    ]),
    ...group(NOT_PORTED, 'decision 1: wavefrontVertexAt is node 8', [
        ['solver-context', 'wavefrontVertexAt', 'wavefrontVertexAt(bisectorId, time) { //'],
    ]),
    ...group(NOT_PORTED, 'decision 22: every throw of upstream\'s is an Error (`throw ` without `new` is one rethrow, in the boundary stage)', [
        ['step-driver', 'stepAlgorithm', ': String(e)'],
    ]),
    ...group(NOT_PORTED, 'decision 23: segments asked of an interior edge', [
        ['solver-context', 'activeExteriorEdgeSegments', '{ throw new Error("Can only find active '],
    ]),
    ...group(NOT_PORTED, 'decision 23: the arity guards', [
        ['algorithm-termination-cases', 'handleInteriorEdgePair', '{ throw new Error("Invalid call: expecti'],
        ['algorithm-termination-cases', 'handleInteriorEdgeTriangle', '{ throw new Error("Invalid call: expecti'],
        ['algorithm-complex-cases', 'handleInteriorNGon', '{ throw new Error("Greater than 3 edges '],
    ]),
    ...group(NOT_PORTED, 'decision 23: the guard on fewer than two bisectors', [
        ['step-driver', 'handleAlgorithmStepInput', '{ throw new Error("Fewer than 2 interior'],
    ]),
    ...group(NOT_PORTED, 'decision 23: the loop lookups\' three throws', [
        ['graph-helpers', 'loopOfExteriorEdge', '{ throw new Error(`Exterior edge ${exter'],
        ['graph-helpers', 'loopOfExteriorEdge', '{ throw new Error(`Edge ${exteriorEdgeId'],
        ['graph-helpers', 'loopOfExteriorEdge', '{ throw new Error(`Exterior edge ${exter #2'],
    ]),
    ...group(NOT_PORTED, 'decision 23: weightOf of an interior edge', [
        ['solver-context', 'weightOf', '{ throw new Error(`Edge ${exteriorEdgeId'],
    ]),
    ...group(NOT_PORTED, 'decision 3: chargeSitingResidual', [
        ['coincident-events', 'chargeSitingResidual', '?? 0'],
    ]),
    ...group(NOT_PORTED, 'decision 3: what no solve reads is not ported; only graph-merge.ts and the interface name them', [
        ['solver-context', 'isPrimaryNonReflex', 'function isPrimaryNonReflex(id) { if (ed'],
        ['solver-context', 'isAcceptedInterior', 'isAcceptedInterior(edge) { return accept'],
    ]),
    ...group(NOT_PORTED, 'decision 3: the decomposition and merge (DIFF-02)', [
        ['solve-entry', 'solveUnitPolygon', ': null'],
        ['solve-entry', 'solveUnitPolygon', '{ // W-spec W45: each piece of a split e'],
    ]),
    ...group(NOT_PORTED, 'decision 3: the merged path (DIFF-02)', [
        ['solve-entry', 'verifySolvedGraph', '? solve.runs.map(run => (0, causality_ch'],
    ]),
    ...group(NOT_PORTED, 'decision 3: the position budgets', [
        ['solver-context', 'findOrAddNode', '?? 0'],
        ['collision-helpers', 'nodePositionUncertainty', '?? 0'],
        ['collision-helpers', 'collideInteriorEdges', '? 0'],
        ['collision-helpers', 'collideInteriorEdges', ': separationBudget'],
    ]),
    ...group(NOT_PORTED, 'decision 3: the probe (DIFF-23)', [
        ['step-driver', 'runSimplePolygon', '?.(context, errors)'],
    ]),
    ...group(NOT_PORTED, 'decision 3: the two primary-bisector lookups', [
        ['solver-context', 'primaryWiddershinsBisector', 'function primaryWiddershinsBisector(edge'],
        ['solver-context', 'primaryClockwiseBisector', 'function primaryClockwiseBisector(edgeId'],
    ]),
    ...group(NOT_PORTED, 'decision 9: no merged graph reaches a solve', [
        ['solve-entry', 'verifySolvedGraph', 'else { (0, normalisation_1.denormaliseGr'],
        ['solve-entry', 'verifySolvedGraph', ': []'],
        ['solve-entry', 'summarise', '{ diagnostics.push({ kind: \'self-interse'],
        ['solve-entry', 'summarise', '? null'],
        ['solve-entry', 'solveSkeletonStepped', '{ // THE SELF-INTERSECTING PATH (decisio'],
        ['solve-entry', 'denormaliseSnapshots', '{ continue; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.driver.several_rings', [
        ['step-driver', 'handleAlgorithmStepInput', '{ // A STEP OF SEVERAL RINGS ALWAYS GOES'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.bisectors.basis_pointing_outward', [
        ['algorithm-helpers', 'ensureBisectionIsInterior', '? (0, core_functions_1.negateVector)(bis'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.causality.defaults_and_skips', [
        ['causality-check', 'deriveArrivals', '?? 1'],
        ['causality-check', 'deriveArrivals', 'continue;'],
        ['causality-check', 'deriveArrivals', '?? 1 #2'],
        ['causality-check', 'checkWavefrontCausality', 'continue;'],
        ['causality-check', 'checkWavefrontCausality', 'continue; #2'],
        ['causality-check', '(anonymous)', '?? 1'],
        ['causality-check', 'rateViolations', 'continue;'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.causality.rate', [
        ['causality-check', 'rateViolations', 'found.push(violation(\'rate\', interiorEdg'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.pricing.edges_that_cannot_meet', [
        ['collision-helpers', 'collideInteriorAndExteriorEdge', '{ return null; }'],
        ['collision-helpers', 'collideInteriorAndExteriorEdge', 'return null;'],
        ['collision-helpers', 'collideEdges', '{ return []; }'],
        ['collision-helpers', 'collideEdges', '{ return []; } #2'],
        ['collision-helpers', 'findOrComputeCollision', '{ return []; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_events.vertex_to_vertex', [
        ['collision-handling', 'handleCollisionEvent', '{ const otherInterior = context.getInter'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.event_order.comparators', [
        ['event-order', 'inArrivalOrder', '{ return ordered.map(entry => entry.even'],
        ['event-order', '(anonymous)', '? a.moment - b.moment'],
        ['event-order', 'inPrecedenceOrder', '{ next = placed.indexOf(false); }'],
        ['event-order', 'earliestArrivalMoment', '?? []'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.ladder.layer_closure', [
        ['algorithm-complex-cases', 'terminalLadderLayer', '{ // No acceptance here: exterior edges '],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.ladder.rungs', [
        ['terminal-ladder', 'solveDegenerateClosure', '{ valid = false; break; }'],
        ['terminal-ladder', 'solveParallelClosure', '{ return undefined; }'],
        ['terminal-ladder', 'solveParallelClosure', '|| anchorId < leading.edgeId'],
        ['terminal-ladder', 'antiParallelArmAdmits', 'const [, , verdict] = (0, intersection_e'],
        ['terminal-ladder', 'findCoaxialCompletion', '|| offset < best.offset'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.links.broken_orbit', [
        ['wavefront-links', 'ringsOfWavefront', '{ break; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.layer_rows', [
        ['layer-links', 'clockwiseOf', '?? wavefront_links_1.NOT_LIVE'],
        ['layer-links', 'widdershinsOf', '{ return this.pending.get(id)?.widdershi'],
        ['layer-links', 'widdershinsOf', '?? wavefront_links_1.NOT_LIVE'],
        ['layer-links', 'widdershinsOf', ': wavefront_links_1.NOT_LIVE'],
        ['layer-links', 'linkBirth', '{ return; }'],
        ['layer-links', 'linkBirth', '{ return; } #2'],
        ['layer-links', 'linkBirth', '? id'],
        ['layer-links', 'linkBirth', '? id #2'],
        ['layer-links', 'parentsOf', '? undefined'],
        ['layer-links', 'parentsOf', '{ return undefined; }'],
        ['layer-links', 'settleLayerLinks', '{ continue; }'],
        ['layer-links', 'successorOn', '?? id'],
        ['layer-links', 'struckPiece', '{ break; }'],
        ['layer-links', 'struckPiece', '? onRing.find(holdsStrike) ?? pieces.fin'],
        ['layer-links', 'struckPiece', '?? pieces.find(holdsStrike)'],
        ['layer-links', 'holdsStrike', '(piece) => piece.cut === undefined || al'],
        ['layer-links', 'exteriorGap', '{ return 1; }'],
        ['layer-links', 'partitionArc', '{ return 0; }'],
        ['layer-links', 'partitionArc', '{ break; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.links.pair_of_two_that_are_not_neighbours', [
        ['wavefront-links', 'pairCollapseSides', 'return undefined;'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.links.slot_never_opened', [
        ['wavefront-links', 'storedClockwiseOf', '?? exports.NOT_LIVE'],
        ['wavefront-links', 'storedClockwiseOf', ': exports.NOT_LIVE'],
        ['wavefront-links', 'next', '? exports.NOT_LIVE'],
        ['wavefront-links', '(anonymous)', '?? exports.NOT_LIVE'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer.layer_without_events', [
        ['algorithm-complex-cases', 'handleInteriorNGon', '{ return []; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.bisectors.negative_offset_is_ignored', [
        ['solver-context', 'updateMaxOffset', '{ return; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.pair.closures', [
        ['algorithm-termination-cases', 'handleInteriorEdgePair', '{ context.acceptAll(input.interiorEdges)'],
        ['algorithm-termination-cases', 'handleInteriorEdgePair', '{ context.crossWireEdges(id1, id2); }'],
        ['algorithm-termination-cases', 'handleInteriorEdgePair', '?.rung'],
        ['algorithm-termination-cases', 'handleInteriorEdgePair', '{ // Two live edges ARE the pair: pricin'],
        ['algorithm-termination-cases', 'handleInteriorEdgePair', 'else { // Standard convergence — wire bo'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.graph_edits.cross_wire', [
        ['solver-context', 'crossWireEdges', 'crossWireEdges(id1, id2) { const edge1 ='],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.pair.snap_precedes_birth', [
        ['algorithm-termination-cases', 'tryAttachEdgeToNode', '{ logger_1.stepLog.debug(`Rejecting snap'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.births.duplicate_events', [
        ['algorithm-complex-cases', 'selectPartitionEvents', '{ duplicates.add(partitionEvent); contin'],
        ['algorithm-complex-cases', 'selectPartitionEvents', 'const droppable = (0, layer_links_1.drop'],
        ['algorithm-complex-cases', '(anonymous)', ': position.get(a.members[0]) - position.'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.splits.no_split', [
        ['generate-split-event', 'splitPricing', '{ return null; }'],
        ['generate-split-event', 'findOffsetViaIncenter', '{ return null; }'],
        ['generate-split-event', 'findOffsetViaIncenter', '{ logger_1.splitLog.warn(`Offset distanc'],
        ['generate-split-event', 'findOffsetByDirectStrike', '{ return null; }'],
        ['generate-split-event', 'incenterSplit', '{ return null; }'],
        ['generate-split-event', 'generateSplitEvent', '{ return null; }'],
        ['generate-split-event', 'generateSplitEventViaBisector', '{ return null; }'],
        ['generate-split-event', 'generateSplitEventFromTheEdgeItself', '{ return null; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.splits.accepted_parent', [
        ['generate-split-event', 'generateSplitEventFromTheEdgeItself', '{ throw new Error(\'Cannot compute span w'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.bisectors.accepted_parent', [
        ['algorithm-helpers', 'addBisectionEdge', '{ throw new Error(\'Cannot compute span w'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.splits.broken_wavefront_link', [
        ['solver-context', 'activeExteriorEdgeSegments', '{ throw new Error(`Segment (e${broken.fr'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.non_adjacent_collapse', [
        ['layer-links', 'linkPairCollapse', '{ throw new Error(`Pair collapse of e${w'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.graph_edits.non_finite_node', [
        ['solver-context', 'findOrAddNode', '{ throw new Error(`Cannot place a node a'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.driver.one_bisector_child', [
        ['step-driver', 'stepAlgorithm', '{ errors.push(`Sub-polygon [${input.inte'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.coincidence.unanchored_merge', [
        ['coincident-events', 'assertMergesAreAnchored', '{ throw new Error(`Coincidence clusterin'],
        ['coincident-events', 'assertMergesAreAnchored', '{ throw new Error(`Coincidence clusterin #2'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.driver.outside_a_step', [
        ['step-scope', 'currentStepMembers', '?? null'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.triangle.three_line_system_undetermined', [
        ['algorithm-termination-cases', 'solveTerminalTriangle', '{ logger_1.stepLog.debug(`Terminal trian'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.causality.no_dating_wall', [
        ['wall-time', 'datingWallOf', 'return undefined;'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer.merge_without_bisections', [
        ['algorithm-complex-cases', 'resolveWholeMerge', '{ return []; }'],
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.driver.several_rings', [
        ...never([['step-scope', 'refuseStep']]),
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.links.wavefront_breaches', [
        ...never([['wavefront-check', 'checkWavefront'], ['wavefront-check', 'live'], ['wavefront-check', 'interior']]),
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.drop_rule', [
        ...never([['layer-links', 'droppableBirths']]),
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.vertex_to_vertex_parents', [
        ...never([['layer-links', 'linkVertexToVertex']]),
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.layer_links.cuts_along_an_edge', [
        ...never([['layer-links', 'alongEdge']]),
    ]),
    ...group(STAGE_TEST, 'skeleton.solve_stages.triangle.completion_priced_head_on', [
        ['algorithm-termination-cases', 'handleInteriorEdgeTriangle', '// THE COMPLETION, IN THE TRIANGLE\'S OWN'],
        ['collision-helpers', 'priceHeadOnPair', '? \'interiorPair\''],
    ]),
];
