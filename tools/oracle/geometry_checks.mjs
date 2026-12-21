// What a record is held to (geometry proof decision 1): that each refusal is the throw its argument earns, and that the
// classifier and the predicate saw what upstream's own functions and graph say they must. These change with upstream's
// contract, apart from how a query is asked.
import {CASE_NAMING} from './corpus.mjs';
import {wallLength} from './geometry_plan.mjs';
import {REFUSAL, isCornerPolicy} from './geometry_words.mjs';
import {assertSame, namingCase} from './solve_record.mjs';

export const pointOf = ({x, y}) => ({x, y});

/** The refusal that geometry 11 to 13 give a query of a result that is or is not `complete`, or `null`. */
function expectedRefusal(complete, {offset, depth, options}) {
    if (!complete) return REFUSAL.incompleteResult;
    const {policy, argument} = options ?? {};
    if (!((offset ?? depth ?? 0) >= 0)) return REFUSAL.invalidOffset;
    if (policy === 'min_edge_length' && !(argument >= 0 && Number.isFinite(argument))) {
        return REFUSAL.invalidMinEdgeLength;
    }
    return policy === 'mitre' && !(argument >= 0 && argument <= Math.PI) ? REFUSAL.invalidMitreTolerance : null;
}

export function assertRefusalIsEarned(complete, query, answer, what) {
    const expected = expectedRefusal(complete, query);
    const recorded = 'refused' in answer ? answer.refused : null;
    if (recorded !== expected) throw new Error(`${what}: refused as ${recorded}, where its arguments earn ${expected}`);
}

/** A ring's segments are its own vertices' walls and its own vertices: the representation of geometry 6. */
export function assertRingOwnsItsSegments({vertices, segments}) {
    const owned = segments.length === vertices.length && segments.every((segment, i) =>
        segment.start === vertices[i] && segment.end === vertices[(i + 1) % vertices.length]);
    if (!owned) throw new Error('a ring has a segment that is not between two of its own vertices');
}

/** The calls the predicate must see: each edge of each loop of two or more, with the next of its own loop. */
export const expectedStreetCalls = (core, graph) => graph.loops.flatMap(({start, count}) =>
    count < 2 ? [] : Array.from({length: count}, (_edge, local) =>
        [start + local, core.adjacentExteriorEdge(graph, start + local, core.SkeletonDirection.Clockwise)]));

/** The strips' indices grouped by the loop of their first wall, each group contiguous as upstream walks them. */
function stripsByLoop(core, graph, strips) {
    const groups = [];
    for (const [index, {walls}] of strips.entries()) {
        const loop = core.loopOfExteriorEdge(graph, walls[0]);
        if (groups.at(-1)?.loop === loop) groups.at(-1).indices.push(index);
        else groups.push({loop, indices: [index]});
    }
    return groups;
}

/** Each corner's strips: every strip of a loop of two or more with the next of its loop, the last wrapping. */
const expectedCornerStrips = (core, graph, strips) => stripsByLoop(core, graph, strips)
    .filter(({indices}) => indices.length >= 2)
    .flatMap(({indices}) => indices.map((index, i) => [index, indices[(i + 1) % indices.length]]));

const polylineLength = points => points.slice(1)
    .reduce((total, {x, y}, i) => total + Math.hypot(x - points[i].x, y - points[i].y), 0);

/**
 * What a corner's context must say, from the graph and the strips alone. The frontages are measured before any
 * transfer, so only strips that no transfer changed can say them.
 */
function expectedCorner(graph, strips, [previous, next], depth, measuresFrontage) {
    const [before, after] = [strips[previous], strips[next]];
    const incoming = before.walls.at(-1);
    const frontages = measuresFrontage
        ? {previousFrontage: polylineLength(before.frontage), nextFrontage: polylineLength(after.frontage)}
        : {};
    return {
        ...frontages,
        vertex: pointOf(graph.nodes[graph.edges[incoming].target].position),
        previousWalls: before.walls,
        nextWalls: after.walls,
        previousWall: wallLength(graph, incoming),
        nextWall: wallLength(graph, after.walls[0]),
        depth,
        previousStrip: previous,
        nextStrip: next,
    };
}

/** Holds each corner to `expectedCorner`, and its angle to an interior angle's range. */
export function assertCorners(core, graph, query, strips, corners) {
    const pairs = expectedCornerStrips(core, graph, strips);
    assertSame(corners.length, pairs.length, 'the classifier was called a number of times upstream does not say');
    const measuresFrontage = query.options.policy === 'corner_none';
    corners.forEach(({angle, answer: _answer, ...context}, i) => {
        const expected = expectedCorner(graph, strips, pairs[i], query.depth, measuresFrontage);
        const held = Object.fromEntries(Object.keys(expected).map(key => [key, context[key]]));
        assertSame(held, expected, `corner ${i} is not the one upstream's graph describes`);
        if (!(angle > 0 && angle <= 2 * Math.PI)) throw new Error(`corner ${i} has the interior angle ${angle}`);
    });
}

/** The three corner policies of one depth are called with one context each way, whatever their answers. */
export function assertContextsAgree(queries) {
    const contexts = ({corners}) => corners.map(({answer: _answer, ...context}) => context);
    const byDepth = Map.groupBy(queries.filter(({options}) => isCornerPolicy(options.policy)),
        ({depth}) => String(depth));
    for (const [depth, group] of byDepth) {
        for (const query of group) {
            assertSame(contexts(query), contexts(group[0]), `the corner policies at depth ${depth} saw other contexts`);
        }
    }
}

/** A copy of core compiled anew must record each case alike: fails, naming the case, where one is not. */
export function assertRecordsAgree(cases, again, records) {
    again.forEach((record, i) => namingCase(cases[i].item,
        () => assertSame(record, records[i], 'a copy of core compiled anew answered otherwise'), CASE_NAMING));
}
