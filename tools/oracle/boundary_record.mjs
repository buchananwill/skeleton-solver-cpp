// One boundary case recorded, and the boundary data gathered (boundary decisions 54 to 57). Upstream computes every
// expectation and none is restated here but the three defaults of `boundary_probe.mjs` and the library's deviation
// DIFF-68 (decision 44). `prepareBoundary`, `canonicaliseForSolve` and the outline predicates are asked of
// upstream's own functions, and each case is then held to what `solveSkeleton` itself does with it, which proves the
// defaults.
import {gatherCases} from './corpus.mjs';
import {assertBoundaryCoverage} from './boundary_coverage.mjs';
import {gatherBoundaryCases} from './boundary_corpus.mjs';
import {EXTENT_REFUSAL, degenerateExtentOf, outlineOf, prepareRaw} from './boundary_probe.mjs';
import {boundaryId} from './boundary_shapes.mjs';
import {answerOrRefusal, assertSame, namingCase} from './solve_record.mjs';

/** Scope §1's thirteen diagnostic kinds, in its order, as upstream spells them: the `blocking` lines of the index. */
const DIAGNOSTIC_KINDS = [
    'winding-normalised', 'vertices-canonicalised', 'step-failure', 'unresolved-edges', 'coaxial-completion',
    'causality-violation', 'simultaneous-across-rings', 'multi-ring-step-refused', 'holed-topology-violation',
    'holed-equal-time-violation', 'holed-time-order-violation', 'holed-planarity-violation',
    'holed-unculled-self-loop',
];

const loopsOf = ({vertices, options}) => [vertices, ...(options.holes ?? []).map(hole => hole.vertices)];
const hasHoles = ({options}) => (options.holes ?? []).length > 0;

/** Whether every vertex of every loop is one point: the zero side that DIFF-66 keeps (decision 44). */
function isCoincident(item) {
    const [first, ...rest] = loopsOf(item).flat();
    return rest.every(vertex => vertex.x === first.x && vertex.y === first.y);
}

/** `canonicaliseForSolve` as upstream answers it: its refusal or its polygon, for a single loop. */
function forSolveOf(upstream, item) {
    const solved = answerOrRefusal(upstream, item, ({vertices, options}) => upstream.boundary.canonicaliseForSolve(
        vertices, {perceptualFloor: options.perceptualFloor, weights: options.weights}));
    if ('refusal' in solved) return solved;
    const {removedCount, maxDeviation, pinnedCount, pinnedUnderFloorCount, vertices, indexRemap} = solved.answer;
    return {removedCount, maxDeviation, pinnedCount, pinnedUnderFloorCount, vertices, indexRemap};
}

/** The prepared boundary as the record states it: the outline predicates of a single loop, and none for holes. */
const preparedOf = (upstream, raw) => ({...raw.prepared, outline: outlineOf(upstream, raw)});

/**
 * Holds a case to what `solveSkeleton` does with it: the same refusal, or the same normalisation, weights and maps. A
 * merged result has no maps (decision 25), which only an outline that crosses itself gives.
 */
function assertAgreesWithSolve({core}, item, raw, outline) {
    const solved = answerOrRefusal({core}, item, ({vertices, options}) => core.solveSkeleton(vertices, options));
    if ('refusal' in solved) {
        assertSame(raw.refusal, solved.refusal, 'prepareBoundary and solveSkeleton refuse differently');
        return;
    }
    if ('refusal' in raw) throw new Error('prepareBoundary refuses what solveSkeleton solves');
    const {answer: result} = solved;
    const {prepared} = raw;
    assertSame(result.normalisation, prepared.normalisation, 'the solve has another normalisation');
    assertSame(result.weights, prepared.weights, 'the solve has other weights');
    if (result.loopMaps === null) {
        if (!outline?.includes('crossing')) throw new Error('the solve has no loop maps but the outline does not cross');
    } else {
        assertSame(result.loopMaps, prepared.loopMaps, 'the solve has other loop maps');
    }
    const kinds = diagnostics => diagnostics.map(({kind}) => kind);
    assertSame(kinds(result.diagnostics.slice(0, prepared.diagnostics.length)), kinds(prepared.diagnostics),
        'the solve does not begin with the boundary\'s diagnostics');
}

/** The outcome of the file: upstream's refusal, DIFF-68's refusal of a flagged extent, or the prepared boundary. */
function outcomeOf(upstream, raw, refusedForExtent) {
    if ('refusal' in raw) return {refusal: raw.refusal};
    return refusedForExtent ? {refusal: EXTENT_REFUSAL} : {prepared: preparedOf(upstream, raw)};
}

/**
 * `{item, outcome, forSolve, observed, flagged, coincident}`: the outcome is the refusal or the prepared boundary of
 * the file; the last three are what the proofs read and the file does not hold.
 */
export function recordBoundaryCase(upstream, item) {
    return namingCase(item, () => {
        const raw = prepareRaw(upstream, item);
        const flagged = degenerateExtentOf(raw);
        const coincident = 'prepared' in raw && isCoincident(item);
        // DIFF-68: the extent upstream could not scale, where it is not DIFF-66's zero side (decisions 43 and 44).
        const refusedForExtent = flagged && !coincident;
        if (!refusedForExtent) assertAgreesWithSolve(upstream, item, raw, outlineOf(upstream, raw));
        const forSolve = hasHoles(item) ? undefined : forSolveOf(upstream, item);
        const outcome = outcomeOf(upstream, raw, refusedForExtent);
        return {item, outcome, forSolve, observed: raw.observed, flagged, coincident};
    }, boundaryId);
}

/** The index's data: upstream's classes of the 13 kinds, the corpus outlines that meet a predicate, the cases. */
function boundaryIndex(upstream, cases) {
    const corpusOutlines = gatherCases(upstream).flatMap(item => {
        const holding = outlineOf(upstream, prepareRaw(upstream, item)) ?? [];
        return holding.length === 0 ? [] : [{suite: item.suite, name: item.name, holding}];
    });
    return {
        blocking: DIAGNOSTIC_KINDS.map(kind => ({kind, blocking: upstream.boundary.isBlockingDiagnosticKind(kind)})),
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
