// One case's geometry asked of upstream and recorded (geometry proof decisions 1 to 3). Upstream computes every
// expectation; the checks here are of what the format and the library's rules say upstream did: that its three ring
// entries agree, that each refusal is the throw its argument earns, and that the classifier and the predicate saw what
// upstream's own functions say they must. It records and does not judge.
import {isDeepStrictEqual} from 'node:util';
import {caseId} from './corpus.mjs';
import {planOf} from './geometry_corpus.mjs';
import {digestOf, nodeOffsetsLine, projectionLines, stripLines} from './geometry_format.mjs';
import {CHAIN_REASONS, STRIP_POLICIES} from './geometry_words.mjs';
import {assertSame, namingCase} from './solve_record.mjs';

/** Each of upstream's refusals by what its message says, and the kind that it is (geometry 8, 11 to 13 and 16). */
const REFUSAL_MESSAGES = [
    [/requires a complete skeleton solve/, 'incomplete_result'],
    [/requires a non-negative (offset|depth)/, 'invalid_offset'],
    [/requires a non-negative finite minEdgeLength/, 'invalid_min_edge_length'],
    [/requires mitreTolerance in \[0/, 'invalid_mitre_tolerance'],
    [/could not trace a skeleton face/, 'untraceable_face'],
];
/** The three entries that project the wavefront (decision 5), the widest first. */
const RING_ENTRIES = ['projectOffsetWavefront', 'computeOffsetRingsDetailed', 'computeOffsetRings'];

/** `run`'s answer as `{value}`, or the refusal that upstream threw as `{refused}`. Any other throw is thrown again. */
function settle(run) {
    try {
        return {value: run()};
    } catch (error) {
        const refusal = error instanceof Error
            ? REFUSAL_MESSAGES.find(([message]) => message.test(error.message))
            : undefined;
        if (refusal === undefined) throw error;
        return {refused: refusal[1]};
    }
}

/** The refusal that decisions 11 to 13 give a query of a result that is or is not `complete`, or `null`. */
function expectedRefusal(complete, {offset, depth, options}) {
    if (!complete) return 'incomplete_result';
    const {policy, argument} = options ?? {};
    if (!((offset ?? depth ?? 0) >= 0)) return 'invalid_offset';
    if (policy === 'min_edge_length' && !(argument >= 0 && Number.isFinite(argument))) {
        return 'invalid_min_edge_length';
    }
    return policy === 'mitre' && !(argument >= 0 && argument <= Math.PI) ? 'invalid_mitre_tolerance' : null;
}

function assertRefusalIsEarned(complete, query, answer, what) {
    const expected = expectedRefusal(complete, query);
    const recorded = 'refused' in answer ? answer.refused : null;
    if (recorded !== expected) throw new Error(`${what}: refused as ${recorded}, where its arguments earn ${expected}`);
}

const pointOf = ({x, y}) => ({x, y});

/** A ring's segments are its own vertices' walls and its own vertices: the representation of geometry 6. */
function assertRingOwnsItsSegments({vertices, segments}) {
    const owned = segments.length === vertices.length && segments.every((segment, i) =>
        segment.start === vertices[i] && segment.end === vertices[(i + 1) % vertices.length]);
    if (!owned) throw new Error('a ring has a segment that is not between two of its own vertices');
}

function neutralProjection({rings, unclosedChains, degenerateCycles}) {
    rings.forEach(assertRingOwnsItsSegments);
    return {
        rings: rings.map(({vertices, segments}) => ({
            vertices: vertices.map(({position, bisectorId}, i) =>
                ({position: pointOf(position), bisector: bisectorId, wall: segments[i].exteriorEdgeId})),
        })),
        chains: unclosedChains.map(({reason, exteriorEdgeIds, bisectorIds, start, end}) => ({
            reason: CHAIN_REASONS[reason],
            walls: [...exteriorEdgeIds],
            bisectors: [...bisectorIds],
            start: pointOf(start),
            end: pointOf(end),
        })),
        cycles: degenerateCycles.map(({bisectorIds, segmentCount, keptSegmentCount}) =>
            ({bisectors: [...bisectorIds], segments: segmentCount, kept: keptSegmentCount})),
    };
}

const neutralStrip = ({supportingEdgeIds, supportingEdgeWeights, boundary, holes, frontage}) => ({
    walls: [...supportingEdgeIds],
    weights: [...supportingEdgeWeights],
    boundary: boundary.map(pointOf),
    holes: holes.map(hole => hole.map(pointOf)),
    frontage: frontage.map(pointOf),
});

const neutralCorner = (context, answer) => ({
    vertex: pointOf(context.vertex),
    previousWalls: [...context.previousEdgeIds],
    nextWalls: [...context.nextEdgeIds],
    previousFrontage: context.previousFrontageLength,
    nextFrontage: context.nextFrontageLength,
    previousWall: context.previousEdgeLength,
    nextWall: context.nextEdgeLength,
    angle: context.interiorAngle,
    depth: context.depth,
    previousStrip: context.previousStripIndex,
    nextStrip: context.nextStripIndex,
    answer,
});

/** The projection at `offset` by each of the three entries, which must agree with each other and with the refusals. */
function askProjection(core, result, offset) {
    const [projected, detailed, plain] = RING_ENTRIES.map(name => settle(() => core[name](result, offset)));
    if ('refused' in projected) {
        assertSame(detailed, projected, 'computeOffsetRingsDetailed does not refuse as the projection does');
        assertSame(plain, projected, 'computeOffsetRings does not refuse as the projection does');
        return projected;
    }
    const {value} = projected;
    assertSame(value.offset, offset, 'the projection echoes another offset');
    assertSame(detailed.value, value.rings, "computeOffsetRingsDetailed differs from the projection's rings");
    assertSame(plain.value, value.rings.map(ring => ring.vertices.map(vertex => vertex.position)),
        "computeOffsetRings differs from the projection's rings");
    return {value: neutralProjection(value)};
}

/** The options of a strips query beside what records the calls upstream makes of its callbacks. */
function stripOptionsOf(core, {policy, argument}, {calls, corners}) {
    const {answer} = STRIP_POLICIES[policy];
    if (answer !== undefined) {
        return {classifyCorner: context => {
            corners.push(neutralCorner(context, answer));
            return answer;
        }};
    }
    switch (policy) {
        case 'plain':
            return {};
        case 'merge_group': {
            const together = core.makeMergeGroupPredicate(argument);
            return {sameLogicalStreet: (first, second) => {
                calls.push([first, second]);
                return together(first, second);
            }};
        }
        case 'min_edge_length':
            return {minEdgeLength: argument};
        case 'mitre':
            return {mitreTolerance: argument};
        default:
            throw new Error(`no strip policy ${policy}`);
    }
}

/** The calls the predicate must see: each edge of each loop of two or more, with the next of its own loop. */
const expectedStreetCalls = (core, graph) => graph.loops.flatMap(({start, count}) =>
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

const wallLength = (graph, wall) => {
    const {source, target} = graph.edges[wall];
    const [from, to] = [graph.nodes[source].position, graph.nodes[target].position];
    return Math.hypot(to.x - from.x, to.y - from.y);
};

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

/** Holds each corner to `expectedCorner`, its angle to an interior angle's range, its answer to the policy's. */
function assertCorners(core, graph, query, strips, corners) {
    const pairs = expectedCornerStrips(core, graph, strips);
    assertSame(corners.length, pairs.length, 'the classifier was called a number of times upstream does not say');
    const measuresFrontage = query.options.policy === 'corner_none';
    corners.forEach(({angle, answer, ...context}, i) => {
        const expected = expectedCorner(graph, strips, pairs[i], query.depth, measuresFrontage);
        const held = Object.fromEntries(Object.keys(expected).map(key => [key, context[key]]));
        assertSame(held, expected, `corner ${i} is not the one upstream's graph describes`);
        if (!(angle > 0 && angle <= 2 * Math.PI)) throw new Error(`corner ${i} has the interior angle ${angle}`);
        assertSame(answer, STRIP_POLICIES[query.options.policy].answer, `corner ${i} was answered otherwise`);
    });
}

/** The three corner policies of one depth are called with one context each way, whatever their answers. */
function assertContextsAgree(queries) {
    const contexts = ({corners}) => corners.map(({answer: _answer, ...context}) => context);
    const byDepth = Map.groupBy(queries.filter(({options}) => STRIP_POLICIES[options.policy].answer !== undefined),
        ({depth}) => String(depth));
    for (const [depth, group] of byDepth) {
        for (const query of group) {
            assertSame(contexts(query), contexts(group[0]), `the corner policies at depth ${depth} saw other contexts`);
        }
    }
}

/** The strips of a query, with what its callbacks saw, checked against upstream's own graph. */
function askStrips(core, result, query) {
    const recorders = {calls: [], corners: []};
    const options = {depth: query.depth, ...stripOptionsOf(core, query.options, recorders)};
    const settled = settle(() => core.computeStrips(result, options));
    const {calls, corners} = recorders;
    if ('refused' in settled) {
        assertSame([calls, corners], [[], []], 'a refused query called back');
        return {...query, answer: settled, streetCalls: [], corners: []};
    }
    const strips = settled.value.map(neutralStrip);
    const merging = query.options.policy === 'merge_group';
    assertSame(calls, merging ? expectedStreetCalls(core, result.graph) : [], 'the predicate was called otherwise');
    if (STRIP_POLICIES[query.options.policy].answer === undefined) assertSame(corners, [], 'a classifier nobody gave');
    else assertCorners(core, result.graph, query, strips, corners);
    return {...query, answer: {value: strips}, streetCalls: calls, corners};
}

const timesOf = (core, result) => {
    const table = core.computeNodeOffsets(result);
    const count = result.graph.nodes.length;
    if ([...table.keys()].some(id => !(id >= 0 && id < count))) throw new Error('a time of no node');
    return Array.from({length: count}, (_node, id) => table.get(id));
};

const countOf = (items, count) => items.reduce((total, item) => total + count(item), 0);
const chainsOf = (projections, reason) => countOf(projections, ({answer}) =>
    'value' in answer ? answer.value.chains.filter(chain => chain.reason === reason).length : 0);

/** The strips of `policy` that differ from the strips of `corner_none` at their depth: each moved a corner. */
function transfersBy(strips, policy) {
    const none = new Map(strips.filter(({options}) => options.policy === 'corner_none')
        .map(({depth, answer}) => [String(depth), answer]));
    return strips.filter(({options, depth, answer}) => options.policy === policy && 'value' in answer
        && !isDeepStrictEqual(answer, none.get(String(depth)))).length;
}

/**
 * What the case's queries reached, from the answers in full: the counts that decision 6 requires of the corpus, and
 * the unclosed chains of the values form and of the digest form apart, which the invariants of decision 11 judge.
 */
function branchesOf(projections, strips) {
    const stripsOf = ({answer}) => 'value' in answer ? answer.value : [];
    const chains = form => countOf(projections.filter(query => query.form === form),
        ({answer}) => 'value' in answer ? answer.value.chains.length : 0);
    return {
        degenerateCycles: countOf(projections, ({answer}) => 'value' in answer ? answer.value.cycles.length : 0),
        noSuccessorChains: chainsOf(projections, CHAIN_REASONS['no-successor']),
        rejoinedChains: chainsOf(projections, CHAIN_REASONS['rejoined-mid-chain']),
        mergedRuns: countOf(strips, query => stripsOf(query).filter(({walls}) => walls.length > 1).length),
        stripsWithHoles: countOf(strips, query => stripsOf(query).filter(({holes}) => holes.length > 0).length),
        transfersToPrevious: transfersBy(strips, 'corner_previous'),
        transfersToNext: transfersBy(strips, 'corner_next'),
        chainsInValues: chains('values'),
        chainsInDigests: chains('digest'),
    };
}

/** An answer as the file holds it: in full, or as the digest of its lines where the query is of the digest form. */
const heldAs = (form, answer, lines) =>
    form === 'digest' && 'value' in answer ? {digest: digestOf(lines, answer.value)} : answer;

function askPlan(core, geometryCase, plan) {
    const {result} = geometryCase;
    const complete = result.complete;
    const [nodeOffsets, maxOffset] = [
        settle(() => timesOf(core, result)), settle(() => core.computeMaxOffset(result)),
    ];
    assertRefusalIsEarned(complete, {}, nodeOffsets, 'the node offsets');
    assertRefusalIsEarned(complete, {}, maxOffset, 'the maximum offset');
    const projections = plan.projections.map(({offset, form}) =>
        ({offset, form, answer: askProjection(core, result, offset)}));
    projections.forEach(query =>
        assertRefusalIsEarned(complete, query, query.answer, `the projection at ${query.offset}`));
    const strips = plan.strips.map(query => askStrips(core, result, query));
    strips.forEach(query => assertRefusalIsEarned(complete, query, query.answer, `the strips at ${query.depth}`));
    assertContextsAgree(strips);
    return {nodeOffsets, maxOffset, projections, strips};
}

const timesLines = (times, spell) => [nodeOffsetsLine(times, spell)];

/**
 * A case's record: `{item, kind, form, nodeOffsets, maxOffset, projections, strips, branches}`. Each query holds its
 * answer as the file does, and `branches` is what the answers in full reached. Fails, naming the case, where an answer
 * is not what upstream's own functions and decisions 11 to 13 say, or where a query changed the result.
 */
export function recordGeometryCase(core, geometryCase) {
    const {item, kind, result} = geometryCase;
    return namingCase(item, () => {
        const before = structuredClone(result.graph);
        const plan = planOf(core, geometryCase);
        const asked = askPlan(core, geometryCase, plan);
        assertSame(result.graph, before, 'a query changed the result it was asked of');
        const {nodeOffsets, maxOffset} = asked;
        return {
            item,
            kind,
            form: plan.nodeOffsetsForm,
            nodeOffsets: {answer: heldAs(plan.nodeOffsetsForm, nodeOffsets, timesLines)},
            maxOffset: {answer: maxOffset},
            projections: asked.projections.map(({offset, form, answer}) =>
                ({offset, answer: heldAs(form, answer, projectionLines)})),
            strips: asked.strips.map(({depth, options, form, answer, streetCalls, corners}) => {
                const held = heldAs(form, answer, stripLines);
                const values = 'value' in held;
                return {
                    depth, options, answer: held,
                    streetCalls: values ? streetCalls : [],
                    corners: values ? corners : [],
                };
            }),
            branches: branchesOf(asked.projections, asked.strips),
        };
    }, caseId);
}
