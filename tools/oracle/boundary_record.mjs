// One boundary case recorded, and the boundary data gathered (boundary decisions 54 to 57). Upstream computes every
// expectation: `prepareBoundary`, `canonicaliseForSolve` and the outline predicates are asked of upstream's own
// functions, and the one thing stated here is the library's deviation DIFF-68 (decision 44). Each case is then held
// to what `solveSkeleton` itself does with it, which is what proves the three defaults of `boundary_probe.mjs`.
import {isDeepStrictEqual} from 'node:util';
import {gatherCases} from './corpus.mjs';
import {assertBoundaryCoverage} from './boundary_coverage.mjs';
import {gatherBoundaryCases} from './boundary_corpus.mjs';
import {outlineHolding, prepareRaw} from './boundary_probe.mjs';
import {boundaryId} from './boundary_shapes.mjs';
import {namingCase, refusalOf} from './solve_record.mjs';

/** Scope §1's thirteen diagnostic kinds, in its order: the `blocking` lines of the index. */
const DIAGNOSTIC_KINDS = [
    'winding_normalised', 'vertices_canonicalised', 'step_failure', 'unresolved_edges', 'coaxial_completion',
    'causality_violation', 'simultaneous_across_rings', 'multi_ring_step_refused', 'holed_topology_violation',
    'holed_equal_time_violation', 'holed_time_order_violation', 'holed_planarity_violation',
    'holed_unculled_self_loop',
];
const EXTENT_REFUSAL = {kind: 'extent-out-of-range'};

const loopsOf = ({vertices, options}) => [vertices, ...(options.holes ?? []).map(hole => hole.vertices)];
const hasHoles = ({options}) => (options.holes ?? []).length > 0;

/** Whether every vertex of every loop is one point: the zero side that DIFF-66 keeps (decision 44). */
function isCoincident(item) {
    const [first, ...rest] = loopsOf(item).flat();
    return rest.every(vertex => vertex.x === first.x && vertex.y === first.y);
}

/** `canonicaliseForSolve` as upstream answers it: its refusal or its polygon, for a single loop. */
function forSolveOf({boundary, core}, {vertices, options}) {
    const copy = structuredClone({vertices, options});
    try {
        const polygon = boundary.canonicaliseForSolve(copy.vertices,
            {perceptualFloor: copy.options.perceptualFloor, weights: copy.options.weights});
        const {removedCount, maxDeviation, pinnedCount, pinnedUnderFloorCount, indexRemap} = polygon;
        return {removedCount, maxDeviation, pinnedCount, pinnedUnderFloorCount, vertices: polygon.vertices, indexRemap};
    } catch (error) {
        if (error instanceof core.SkeletonInputRefusal) return {refusal: refusalOf(error)};
        throw error;
    }
}

/** The prepared boundary as the record states it: the outline predicates of a single loop, and none for holes. */
function preparedOf(upstream, {prepared, floor}) {
    const {normalisation, loops, loopMaps, vertices, weights, diagnostics} = prepared;
    const outline = loops.length === 1 ? outlineHolding(upstream, vertices, floor) : undefined;
    return {normalisation, loops, loopMaps, vertices, weights, diagnostics, outline};
}

function assertSame(actual, expected, what) {
    if (!isDeepStrictEqual(actual, expected)) throw new Error(what);
}

/** Holds a case to what `solveSkeleton` does with it: the same refusal, or the same normalisation, weights and maps. */
function assertAgreesWithSolve({core}, item, raw) {
    const copy = structuredClone({vertices: item.vertices, options: item.options});
    let result;
    try {
        result = core.solveSkeleton(copy.vertices, copy.options);
    } catch (error) {
        if (!(error instanceof core.SkeletonInputRefusal)) throw error;
        assertSame(raw.refusal, refusalOf(error), 'prepareBoundary and solveSkeleton refuse differently');
        return;
    }
    if ('refusal' in raw) throw new Error('prepareBoundary refuses what solveSkeleton solves');
    const {prepared} = raw;
    assertSame(result.normalisation, prepared.normalisation, 'the solve has another normalisation');
    assertSame(result.weights, prepared.weights, 'the solve has other weights');
    // A merged result of a self-intersecting outline has no maps (decision 25).
    if (result.loopMaps !== null) assertSame(result.loopMaps, prepared.loopMaps, 'the solve has other loop maps');
    const kinds = diagnostics => diagnostics.map(({kind}) => kind);
    assertSame(kinds(result.diagnostics.slice(0, prepared.diagnostics.length)), kinds(prepared.diagnostics),
        'the solve does not begin with the boundary\'s diagnostics');
}

/**
 * `{item, outcome, forSolve, conflicts, flagged, coincident}`: the outcome is the refusal or the prepared boundary of
 * the file; the last three are what the proofs read and the file does not hold.
 */
export function recordBoundaryCase(upstream, item) {
    return namingCase(item, () => {
        const raw = prepareRaw(upstream, item);
        const flagged = 'prepared' in raw && raw.prepared.normalisation.degenerateExtent;
        const coincident = 'prepared' in raw && isCoincident(item);
        // DIFF-68: the extent upstream could not scale, where it is not DIFF-66's zero side (decisions 43 and 44).
        const refusedForExtent = flagged && !coincident;
        if (!refusedForExtent) assertAgreesWithSolve(upstream, item, raw);
        let outcome = {refusal: EXTENT_REFUSAL};
        if ('refusal' in raw) outcome = {refusal: raw.refusal};
        else if (!refusedForExtent) outcome = {prepared: preparedOf(upstream, raw)};
        const forSolve = hasHoles(item) ? undefined : forSolveOf(upstream, item);
        return {item, outcome, forSolve, conflicts: raw.conflicts, flagged, coincident};
    }, boundaryId);
}

/** The index's data: upstream's classes of the 13 kinds, the corpus outlines that meet a predicate, the cases. */
function boundaryIndex(upstream, cases) {
    const corpusOutlines = gatherCases(upstream).flatMap(item => {
        const raw = prepareRaw(upstream, item);
        if ('refusal' in raw || raw.prepared.loops.length !== 1) return [];
        const holding = outlineHolding(upstream, raw.prepared.vertices, raw.floor);
        return holding.length === 0 ? [] : [{suite: item.suite, name: item.name, holding}];
    });
    return {
        blocking: DIAGNOSTIC_KINDS.map(kind => ({
            kind, blocking: upstream.boundary.isBlockingDiagnosticKind(kind.replaceAll('_', '-')),
        })),
        corpusOutlines,
        cases: cases.map(({family, name}) => ({family, name})),
    };
}

/** Every boundary case recorded, the coverage of decision 56 asserted, and the index. */
export function gatherBoundary(upstream) {
    const cases = gatherBoundaryCases(upstream);
    const records = cases.map(item => recordBoundaryCase(upstream, item));
    assertBoundaryCoverage(records);
    return {records, index: boundaryIndex(upstream, cases)};
}
