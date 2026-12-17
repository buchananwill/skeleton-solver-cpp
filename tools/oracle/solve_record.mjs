// One case solved, recorded and asserted (oracle decisions 14, 17, 19, 20 and 22). It records and does not judge.
import {isDeepStrictEqual} from 'node:util';
import {caseId} from './corpus.mjs';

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
function assertSame(actual, expected, what) {
    if (!isDeepStrictEqual(actual, expected)) throw new Error(what);
}

function assertKnownOptions(options) {
    const unknown = [
        ...Object.keys(options).filter(key => !OPTION_KEYS.has(key)),
        ...(options.holes ?? []).flatMap(hole => Object.keys(hole).filter(key => !HOLE_KEYS.has(key))),
    ];
    if (unknown.length > 0) throw new Error(`unknown option: ${unknown.join(', ')}`);
}

/** The format keys nodes and edges by their place, and interior edges by the ids after the exterior ones. */
function assertIdsAreIndices({nodes, edges, interiorEdges, numExteriorNodes}) {
    const indexed = nodes.every((node, i) => node.id === i)
        && edges.every((edge, i) => edge.id === i)
        && edges.length === numExteriorNodes + interiorEdges.length
        && interiorEdges.every((edge, i) => edge.id === numExteriorNodes + i);
    if (!indexed) throw new Error('ids are not indices');
}

function neighbours(links, graph) {
    if (links.length > graph.edges.length) throw new Error('a wavefront link beyond the edges');
    return graph.edges.map((_edge, id) => {
        const neighbour = links[id] ?? NOT_LIVE;
        const live = id >= graph.numExteriorNodes && neighbour >= 0 && neighbour < graph.edges.length;
        if (neighbour !== NOT_LIVE && !(live && Number.isInteger(neighbour))) {
            throw new Error(`edge ${id} holds the wavefront link ${neighbour}`);
        }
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

/** Runs `solve` on its own copy of the input, and fails if it answers and leaves the copy changed. */
function solveOnACopy({vertices, options}, solve) {
    const copy = structuredClone({vertices, options});
    const answer = solve(copy.vertices, copy.options);
    assertSame(copy, {vertices, options}, 'the solve mutated its input or options');
    return answer;
}

function refusalOf({kind, loop, index}) {
    if (index !== undefined && !Object.hasOwn(REFUSAL_INDEX_WORDS, kind)) {
        throw new Error(`an index on the refusal kind ${kind}`);
    }
    return {kind, loop, index};
}

/** `solveSkeletonStepped` under upstream's probe: its answer and every boundary, or its refusal. */
function solveStepped({core, probe}, item) {
    const boundaries = [];
    probe.setWavefrontProbe({
        stepBoundary: (context, inputs) => boundaries.push(captureBoundary(context, inputs)),
    });
    try {
        return {stepped: solveOnACopy(item, core.solveSkeletonStepped), boundaries};
    } catch (error) {
        if (error instanceof core.SkeletonInputRefusal) return {refusal: refusalOf(error)};
        throw error;
    } finally {
        probe.setWavefrontProbe(null);
    }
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
    const outcome = solveStepped(upstream, item);
    if ('stepped' in outcome) assertPublicResult(upstream, item, outcome);
    return outcome;
}

export function recordCase(upstream, item) {
    try {
        return {item, outcome: solveCase(upstream, item)};
    } catch (error) {
        const reason = error instanceof Error ? error.message : String(error);
        throw new Error(`case ${caseId(item)}: ${reason}`, {cause: error});
    }
}
