// The numeric vectors' groups: every primitive of numeric decision 1, its inputs from the tool's generator and its
// expectations from upstream (decisions 30 to 33). A branch that no vector reaches fails the gather (decision 32).
import {genericArgumentGroups} from './numeric_inputs.mjs';
import {unreachedBy} from './numeric_observation.mjs';
import {numericConstants, numericPrimitives} from './numeric_primitives.mjs';
import {sortGroups} from './numeric_sort.mjs';
import {THRESHOLD_WINDOW} from './numeric_thresholds.mjs';

function entryOf(primitive, args, answer) {
    primitive.check?.(args, answer);
    return {
        args,
        inputs: primitive.params.flatMap((kind, i) => kind.write(args[i])),
        results: primitive.answer.write(answer),
    };
}

/** Fails where the answer's outcomes, a sequence's emptiness or what upstream was seen to leave have no vector. */
function assertCovered(primitive, groups, unreached) {
    const entries = groups.flatMap(({entries: held}) => held);
    const {labels = [], label} = primitive.answer;
    const seen = new Set(entries.map(entry => label?.(entry.results)));
    const emptiness = primitive.params.flatMap((kind, i) => [true, false]
        .filter(empty => kind.isEmpty !== undefined && !entries.some(entry => kind.isEmpty(entry.args[i]) === empty))
        .map(empty => `${empty ? 'an empty' : 'a non-empty'} argument ${i}`));
    const missing = [
        ...labels.filter(outcome => !seen.has(outcome)).map(outcome => `the answer ${outcome}`),
        ...emptiness,
        ...unreached,
    ];
    if (missing.length > 0) throw new Error(`${primitive.name}: no vector for ${missing.join(', ')}`);
}

/** The groups a primitive draws (decision 31), evaluated by upstream while what it runs is observed (decision 32). */
function groupsOfPrimitive(primitive) {
    const lists = (primitive.groups ?? genericArgumentGroups)(primitive);
    let answers;
    const unreached = unreachedBy(() => {
        answers = lists.map(([, argumentLists]) => argumentLists.map(args => primitive.call(...args)));
    }, primitive.covers);
    const groups = lists.map(([group, argumentLists], g) => ({
        group,
        entries: argumentLists.map((args, i) => entryOf(primitive, args, answers[g][i])),
    }));
    assertCovered(primitive, groups, unreached);
    return groups;
}

function constantGroups(upstream) {
    return numericConstants(upstream).map(([name, value]) => ({
        primitive: 'constants',
        group: name,
        entries: [{inputs: [], results: [value]}],
    }));
}

/**
 * Every group of the numeric vectors, as `{primitive, group, vectors}` in a fixed order, each vector's tokens being
 * doubles and the words around them. `window` is how many ulps each side of a threshold are evaluated, which the
 * vectors do not depend on (decision 33).
 */
export function gatherNumericGroups(upstream, window = THRESHOLD_WINDOW) {
    const covered = numericPrimitives(upstream, window).flatMap(primitive =>
        groupsOfPrimitive(primitive).map(group => ({primitive: primitive.name, ...group})));
    return [...covered, ...sortGroups(), ...constantGroups(upstream)].map(({primitive, group, entries}) => ({
        primitive,
        group,
        vectors: entries.map(({inputs, results}) => ({inputs, results})),
    }));
}
