// One case solved, recorded and asserted (oracle decisions 14, 17, 19, 20 and 22). It records and does not judge.
import {isDeepStrictEqual} from 'node:util';
import {hasHoles} from './boundary_shapes.mjs';

const OPTION_KEYS = new Set(['weights', 'holes', 'perceptualFloor', 'noiseFloor', 'normaliseWinding']);
const HOLE_KEYS = new Set(['vertices', 'weights']);
/** What a wavefront slot holds for no neighbour. */
const NOT_LIVE = -1;

/** What the index of a refusal counts, by kind. A kind not here carries none (decision 17). */
export const REFUSAL_INDEX_WORDS = {
    'non-finite-vertex': 'vertex',
    'weight-change-without-corner': 'vertex',
    'weight-not-finite-positive': 'edge',
};

/** `isDeepStrictEqual` compares numbers by `Object.is`: by bits, any NaN equal to any other. */
export function assertSame(actual, expected, what) {
    if (!isDeepStrictEqual(actual, expected)) throw new Error(what);
}

function assertKnownOptions(options) {
    const unknown = [
        ...Object.keys(options).filter(key => !OPTION_KEYS.has(key)),
        ...(options.holes ?? []).flatMap(hole => Object.keys(hole).filter(key => !HOLE_KEYS.has(key))),
    ];
    if (unknown.length > 0) throw new Error(`unknown option: ${unknown.join(', ')}`);
}

/** The grammar says each hole and nothing of an array that holds none (decision 19). */
function assertNoEmptyHoles({holes}) {
    if (holes?.length === 0) throw new Error('an explicitly empty holes array');
}

/** The format keys nodes and edges by their place, and interior edges by the ids after the exterior ones. */
function assertIdsAreIndices({nodes, edges, interiorEdges, numExteriorNodes}) {
    const indexed = nodes.every((node, i) => node.id === i)
        && edges.every((edge, i) => edge.id === i)
        && edges.length === numExteriorNodes + interiorEdges.length
        && interiorEdges.every((edge, i) => edge.id === numExteriorNodes + i);
    if (!indexed) throw new Error('ids are not indices');
}

/** A slot holds no neighbour, or it is an interior edge's and holds an edge id. */
function isSoundSlot(id, neighbour, {edges, numExteriorNodes}) {
    return neighbour === NOT_LIVE
        || (id >= numExteriorNodes && Number.isInteger(neighbour) && neighbour >= 0 && neighbour < edges.length);
}

function neighbours(links, graph) {
    if (links.length > graph.edges.length) throw new Error('a wavefront link beyond the edges');
    return graph.edges.map((_edge, id) => {
        // A slot the context never opened is not live, as upstream's `checkWavefront` reads it.
        const neighbour = links[id] ?? NOT_LIVE;
        if (!isSoundSlot(id, neighbour, graph)) throw new Error(`edge ${id} holds the wavefront link ${neighbour}`);
        return neighbour;
    });
}

/** The state at one step boundary, copied out of the live context, which the solve goes on changing. */
function captureBoundary({graph, acceptedEdges, wavefront}, inputs) {
    assertIdsAreIndices(graph);
    return {
        inputs: inputs.map(input => [...input.interiorEdges]),
        positions: graph.nodes.map(({position}) => ({x: position.x, y: position.y})),
        maxOffsets: graph.edges.map((_edge, id) => graph.interiorEdges[id - graph.numExteriorNodes]?.maxOffset),
        accepted: Array.from(acceptedEdges, flag => flag === true),
        wavefront: {
            clockwiseNeighbour: neighbours(wavefront.clockwiseNeighbour, graph),
            widdershinsNeighbour: neighbours(wavefront.widdershinsNeighbour, graph),
        },
    };
}

/**
 * Runs `run` on its own copy of the input, and fails if it answers or refuses and leaves the copy changed. What it
 * throws it throws again.
 */
function onACopy({vertices, options}, run) {
    const copy = structuredClone({vertices, options});
    let outcome;
    try {
        outcome = {answer: run(copy)};
    } catch (error) {
        outcome = {thrown: error};
    }
    assertSame(copy, {vertices, options}, 'the solve mutated its input or options');
    if ('thrown' in outcome) throw outcome.thrown;
    return outcome.answer;
}

/** `solve` on a copy of the input, as `solveSkeleton` and `solveSkeletonStepped` take it. */
export const solveOnACopy = (item, solve) => onACopy(item, ({vertices, options}) => solve(vertices, options));

export function refusalOf({kind, loop, index}) {
    if (index !== undefined && !Object.hasOwn(REFUSAL_INDEX_WORDS, kind)) {
        throw new Error(`an index on the refusal kind ${kind}`);
    }
    return {kind, loop, index};
}

/** `run`'s answer on a copy of the input as `{answer}`, or the refusal upstream threw as `{refusal}`. */
export function answerOrRefusal({core}, item, run) {
    try {
        return {answer: onACopy(item, run)};
    } catch (error) {
        if (error instanceof core.SkeletonInputRefusal) return {refusal: refusalOf(error)};
        throw error;
    }
}

/** `solveSkeleton`'s answer for a case, or its refusal. */
export const solveOrRefusal = (upstream, item) => answerOrRefusal(upstream, item,
    ({vertices, options}) => upstream.core.solveSkeleton(vertices, options));

/** `solveSkeletonStepped` under upstream's probe: its answer, every boundary and its rings, or its refusal. */
function solveStepped(upstream, item) {
    const {core, probe} = upstream;
    const boundaries = [];
    const ringCounts = [];
    probe.setWavefrontProbe({
        stepBoundary: (context, inputs) => {
            boundaries.push(captureBoundary(context, inputs));
            ringCounts.push(
                inputs.map(input => upstream.unwatchedRingsOfWavefront(context, input.interiorEdges).length));
        },
    });
    try {
        const solved = answerOrRefusal(upstream, item,
            ({vertices, options}) => core.solveSkeletonStepped(vertices, options));
        return 'refusal' in solved ? solved : {stepped: solved.answer, boundaries, ringCounts};
    } finally {
        probe.setWavefrontProbe(null);
    }
}

/**
 * Fails where an input of a boundary is a step of several rings, by upstream's `ringsOfWavefront` read at that
 * boundary: a single-loop solve takes only steps of one ring (single-loop proof decision 5).
 */
function assertStepsOfOneRing(ringCounts) {
    ringCounts.forEach((counts, boundary) => counts.forEach((rings, input) => {
        if (rings > 1) throw new Error(`input ${input} of boundary ${boundary} is a step of ${rings} rings`);
    }));
}

function assertPublicResult(upstream, item, {stepped, boundaries}) {
    const {result, snapshots} = stepped;
    if (result.context === null) throw new Error('a self-intersecting solve gives a merged result');
    const plain = solveOnACopy(item, upstream.core.solveSkeleton);
    for (const field of ['graph', 'diagnostics', 'complete', 'normalisation', 'loopMaps']) {
        assertSame(plain[field], result[field], `solveSkeleton and solveSkeletonStepped differ in ${field}`);
    }
    assertSame(snapshots.at(-1), result.graph, 'the last snapshot is not the final graph');
    assertSame(result.weights, result.graph.exteriorWeights, "result.weights is not the graph's");
    for (const snapshot of snapshots) {
        assertIdsAreIndices(snapshot);
        // The format states these three once for all snapshots.
        for (const field of ['numExteriorNodes', 'exteriorWeights', 'loops']) {
            assertSame(snapshot[field], result.graph[field], `a snapshot differs from the graph in ${field}`);
        }
    }
    // A probe that was never called would leave an empty trace that reads back as itself.
    assertSame(boundaries.length, snapshots.length, 'the boundaries and the snapshots differ in number');
}

function solveCase(upstream, item) {
    assertKnownOptions(item.options);
    assertNoEmptyHoles(item.options);
    const outcome = solveStepped(upstream, item);
    if ('stepped' in outcome) {
        assertPublicResult(upstream, item, outcome);
        if (!hasHoles(item)) assertStepsOfOneRing(outcome.ringCounts);
    }
    return outcome;
}

/** `run`'s answer, where its failure names the case as `naming` identifies it (decision 19). */
export function namingCase(item, run, naming) {
    try {
        return run();
    } catch (error) {
        const reason = error instanceof Error ? error.message : String(error);
        throw new Error(`case ${naming.identify(item)}: ${reason}`, {cause: error});
    }
}

export function recordCase(upstream, item, naming) {
    return namingCase(item, () => ({item, outcome: solveCase(upstream, item)}), naming);
}
