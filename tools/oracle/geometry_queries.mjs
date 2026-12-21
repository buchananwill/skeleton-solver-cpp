// How one query is put to upstream: a refusal it throws read as its kind, and the options of a strips query with the
// callbacks they give it. The recorder and the `direction_angle` sites both ask through these.
import {planOf} from './geometry_plan.mjs';
import {REFUSAL, STRIP_POLICIES} from './geometry_words.mjs';

/** Each of upstream's refusals by what its message says, and the kind that it is (geometry 8, 11 to 13 and 16). */
const REFUSAL_MESSAGES = [
    [/requires a complete skeleton solve/, REFUSAL.incompleteResult],
    [/requires a non-negative (offset|depth)/, REFUSAL.invalidOffset],
    [/requires a non-negative finite minEdgeLength/, REFUSAL.invalidMinEdgeLength],
    [/requires mitreTolerance in \[0/, REFUSAL.invalidMitreTolerance],
    [/could not trace a skeleton face/, REFUSAL.untraceableFace],
];

/** `run`'s answer as `{value}`, or the refusal that upstream threw as `{refused}`. Any other throw is thrown again. */
export function settle(run) {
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

/**
 * The options that `computeStrips` is given for a strips query. `onCorner` hears each context the classifier is called
 * with and its answer, `onStreetCall` the two walls of each call of the predicate.
 */
export function stripOptionsOf(core, {depth, options: {policy, argument}}, {onCorner, onStreetCall}) {
    const {answer} = STRIP_POLICIES[policy];
    if (answer !== undefined) {
        return {depth, classifyCorner: context => {
            onCorner(context, answer);
            return answer;
        }};
    }
    switch (policy) {
        case 'plain':
            return {depth};
        case 'merge_group': {
            const together = core.makeMergeGroupPredicate(argument);
            return {depth, sameLogicalStreet: (first, second) => {
                onStreetCall(first, second);
                return together(first, second);
            }};
        }
        case 'min_edge_length':
            return {depth, minEdgeLength: argument};
        case 'mitre':
            return {depth, mitreTolerance: argument};
        default:
            throw new Error(`no strip policy ${policy}`);
    }
}

const IGNORE = {onCorner: () => {}, onStreetCall: () => {}};

/** Puts a case's queries to upstream in the recorder's order, keeping and checking nothing (SSC.D339). */
export function askQueries(core, geometryCase) {
    const {result} = geometryCase;
    const {projections, strips} = planOf(core, geometryCase);
    for (const {offset} of projections) settle(() => core.projectOffsetWavefront(result, offset));
    for (const query of strips) settle(() => core.computeStrips(result, stripOptionsOf(core, query, IGNORE)));
}
