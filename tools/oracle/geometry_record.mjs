// One case's geometry asked of upstream and recorded (geometry proof decisions 1 to 3). Upstream computes every
// expectation, and `geometry_checks.mjs` holds the record to what upstream must have done. It records and does not
// judge.
import {CASE_NAMING} from './corpus.mjs';
import {branchesOf} from './geometry_branches.mjs';
import {assertRefusalIsEarned, assertRingOwnsItsSegments, expectedSameRunCalls, pointOf} from './geometry_checks.mjs';
import {token} from './format_writer.mjs';
import {digestOf, nodeOffsetsLine, projectionLines, stripLines} from './geometry_format.mjs';
import {planOf} from './geometry_plan.mjs';
import {settle, stripOptionsOf} from './geometry_queries.mjs';
import {CHAIN_REASONS} from './geometry_words.mjs';
import {assertSame, namingCase} from './solve_record.mjs';

/** Upstream's reason as the data spells it, or a failure where the data has no such reason. */
function chainReason(reason) {
    const word = token(reason);
    if (!CHAIN_REASONS.includes(word)) throw new Error(`no chain reason '${reason}'`);
    return word;
}

function neutralProjection({rings, unclosedChains, degenerateCycles}) {
    rings.forEach(assertRingOwnsItsSegments);
    return {
        rings: rings.map(({vertices, segments}) => ({
            vertices: vertices.map(({position, bisectorId}, i) =>
                ({position: pointOf(position), bisector: bisectorId, wall: segments[i].exteriorEdgeId})),
        })),
        chains: unclosedChains.map(({reason, exteriorEdgeIds, bisectorIds, start, end}) => ({
            reason: chainReason(reason),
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
    wallPath: frontage.map(pointOf),
});

/** The projection at `offset` by each of the three entries, which must agree with each other and with the refusals. */
function askProjection(core, result, offset) {
    const projected = settle(() => core.projectOffsetWavefront(result, offset));
    const detailed = settle(() => core.computeOffsetRingsDetailed(result, offset));
    const plain = settle(() => core.computeOffsetRings(result, offset));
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

/** The strips of a query, with what its predicate saw, checked against upstream's own graph. */
function askStrips(core, result, query) {
    const calls = [];
    const options = stripOptionsOf(core, query, {onSameRunCall: (first, second) => calls.push([first, second])});
    const settled = settle(() => core.computeStrips(result, options));
    if ('refused' in settled) {
        assertSame(calls, [], 'a refused query called back');
        return {...query, answer: settled, sameRunCalls: []};
    }
    const strips = settled.value.map(neutralStrip);
    const merging = query.options.policy === 'merge_group';
    assertSame(calls, merging ? expectedSameRunCalls(core, result.graph) : [], 'the predicate was called otherwise');
    return {...query, answer: {value: strips}, sameRunCalls: calls};
}

const timesOf = (core, result) => {
    const table = core.computeNodeOffsets(result);
    const count = result.graph.nodes.length;
    if ([...table.keys()].some(id => !(id >= 0 && id < count))) throw new Error('a time of no node');
    return Array.from({length: count}, (_node, id) => table.get(id));
};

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
    return {nodeOffsets, maxOffset, projections, strips};
}

const timesLines = (times, spell) => [nodeOffsetsLine(times, spell)];

/** A case's answers as its file holds them: each in full or as a digest, and calls only beside values. */
function heldRecord(form, {nodeOffsets, maxOffset, projections, strips}) {
    return {
        nodeOffsets: heldAs(form, nodeOffsets, timesLines),
        maxOffset,
        projections: projections.map(({offset, form: asked, answer}) =>
            ({offset, answer: heldAs(asked, answer, projectionLines)})),
        strips: strips.map(({depth, options, form: asked, answer, sameRunCalls}) => {
            const held = heldAs(asked, answer, stripLines);
            return {depth, options, answer: held, sameRunCalls: 'value' in held ? sameRunCalls : []};
        }),
    };
}

/**
 * A case's record: `{item, kind, form, nodeOffsets, maxOffset, projections, strips, branches}`. Each query holds its
 * answer as the file does, and `branches` is what the answers in full reached. Fails, naming the case, where an answer
 * is not what upstream's own functions and geometry 11 to 13 say, or where a query changed the result.
 */
export function recordGeometryCase(core, geometryCase) {
    const {item, kind, result} = geometryCase;
    return namingCase(item, () => {
        const before = structuredClone(result.graph);
        const plan = planOf(core, geometryCase);
        const asked = askPlan(core, geometryCase, plan);
        assertSame(result.graph, before, 'a query changed the result it was asked of');
        return {
            item,
            kind,
            form: plan.form,
            ...heldRecord(plan.form, asked),
            branches: branchesOf(asked.projections, asked.strips),
        };
    }, CASE_NAMING);
}
