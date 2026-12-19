// The queries asked of each kind of case (geometry proof decisions 2 and 3). The exporter restates only their
// arguments: each depth is a fraction times `computeMaxOffset`, the minimum edge length is the median of the case's
// wall lengths, the tolerances are 0, pi / 8 and pi, and every expectation is upstream's answer to them.
import {nextDown, nextUp} from './double_bits.mjs';

/** Upstream's tests' fractions, and the first query set's (decision 2). The index states them. */
export const INDEX_FRACTIONS = [0, 0.2, 0.25, 0.5, 0.6, 1];
const SWEEP_FRACTIONS = [0.2, 0.5, 1];
const MERGE_SIZES = [2, 3, 4];
const MERGE_FRACTIONS = [0.25, 0.6, 1];
const SWEEP_MERGE_SIZE = 2;
const SWEEP_MERGE_FRACTION = 0.6;
/** The depth of the option queries. */
const OPTION_FRACTION = 0.5;
const TOLERANCES = [0, Math.PI / 8, Math.PI];
const HOSTILE_DEPTHS = [-1, NaN, -0, Infinity];
const HOSTILE_MIN_EDGE_LENGTHS = [-1, NaN, Infinity, 0];
const HOSTILE_TOLERANCES = [-0.1, NaN, Math.PI, nextUp(Math.PI)];
/** What an incomplete case is asked: refused at every entry, whatever the argument. */
const INCOMPLETE_ARGUMENT = 0;

export const projectionQuery = (offset, form = 'values') => ({offset, form});

export function stripsQuery(depth, policy, argument, form = 'values') {
    return {depth, options: argument === undefined ? {policy} : {policy, argument}, form};
}

/**
 * The median of the case's wall lengths, each upstream's `Math.hypot` of an exterior edge: the middle one, or the mean
 * of the two middle ones where the walls are an even number.
 */
function medianWallLength({nodes, edges, numExteriorNodes}) {
    const lengths = edges.slice(0, numExteriorNodes).map(edge => {
        const [from, to] = [nodes[edge.source].position, nodes[edge.target].position];
        return Math.hypot(to.x - from.x, to.y - from.y);
    }).toSorted((a, b) => a - b);
    const middle = lengths.length >> 1;
    return lengths.length % 2 === 1 ? lengths[middle] : (lengths[middle - 1] + lengths[middle]) / 2;
}

/** What a plan is made from: upstream's maximum offset, the distinct positive node times ascending, the median wall. */
export function factsOf(core, result) {
    const times = [...new Set(core.computeNodeOffsets(result).values())].filter(time => time > 0)
        .toSorted((a, b) => a - b);
    return {maxOffset: core.computeMaxOffset(result), times, medianWall: medianWallLength(result.graph)};
}

/** Every distinct double that is a positive node time or the one either side of it, ascending. */
const aroundTimes = times => [...new Set(times.flatMap(time => [nextDown(time), time, nextUp(time)]))]
    .toSorted((a, b) => a - b);

const plan = (nodeOffsetsForm, projections, strips) => ({nodeOffsetsForm, projections, strips});

/** A roster case that solved completely: values, then the digests at every node time (decision 3, first two rows). */
export function rosterPlan({maxOffset, times, medianWall}) {
    const at = fraction => fraction * maxOffset;
    const mergeGroups = MERGE_SIZES.flatMap(size => MERGE_FRACTIONS.map(fraction =>
        stripsQuery(at(fraction), 'merge_group', size)));
    const depth = at(OPTION_FRACTION);
    return plan('values', [
        ...INDEX_FRACTIONS.map(fraction => projectionQuery(at(fraction))),
        ...aroundTimes(times).map(offset => projectionQuery(offset, 'digest')),
    ], [
        ...INDEX_FRACTIONS.map(fraction => stripsQuery(at(fraction), 'plain')),
        ...mergeGroups,
        stripsQuery(depth, 'min_edge_length', medianWall),
        ...TOLERANCES.map(tolerance => stripsQuery(depth, 'mitre', tolerance)),
        ...['corner_previous', 'corner_next', 'corner_none'].map(policy => stripsQuery(depth, policy)),
    ]);
}

/** A sweep cell that solved completely: digests alone (decision 3, third row). */
export function sweepPlan({maxOffset}) {
    return plan('digest',
        SWEEP_FRACTIONS.map(fraction => projectionQuery(fraction * maxOffset, 'digest')),
        [
            ...SWEEP_FRACTIONS.map(fraction => stripsQuery(fraction * maxOffset, 'plain', undefined, 'digest')),
            stripsQuery(SWEEP_MERGE_FRACTION * maxOffset, 'merge_group', SWEEP_MERGE_SIZE, 'digest'),
        ]);
}

/** A case that did not solve completely: every entry refused (decision 3, fourth row). */
export function incompletePlan() {
    return plan('values', [projectionQuery(INCOMPLETE_ARGUMENT)],
        [stripsQuery(INCOMPLETE_ARGUMENT, 'plain')]);
}

/** The argument queries that the first clean case of `single` is also asked (decision 3, fifth row). */
export function argumentPlan({maxOffset}) {
    const depth = OPTION_FRACTION * maxOffset;
    return plan('values', HOSTILE_DEPTHS.map(offset => projectionQuery(offset)), [
        ...HOSTILE_DEPTHS.map(hostile => stripsQuery(hostile, 'plain')),
        ...HOSTILE_MIN_EDGE_LENGTHS.map(length => stripsQuery(depth, 'min_edge_length', length)),
        ...HOSTILE_TOLERANCES.map(tolerance => stripsQuery(depth, 'mitre', tolerance)),
    ]);
}

/** An exhibit asked at each of the offsets and depths its note names: a projection and plain strips at each. */
export function exhibitPlan(offsets) {
    return plan('values', offsets.map(offset => projectionQuery(offset)),
        offsets.map(depth => stripsQuery(depth, 'plain')));
}

/** One plan of several, the queries of the second following those of the first. */
export const joinedPlans = (first, second) => plan(first.nodeOffsetsForm,
    [...first.projections, ...second.projections], [...first.strips, ...second.strips]);
