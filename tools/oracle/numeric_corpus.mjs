// The numeric vectors' groups: every primitive of numeric decision 1, its inputs from the tool's generator and its
// expectations from upstream (decisions 30 to 33). A branch that no vector reaches fails the gather (decision 32).
import {genericArgumentGroups} from './numeric_inputs.mjs';
import {underBlockCoverage, unreachedBy} from './numeric_observation.mjs';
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

/**
 * The groups a primitive draws (decision 31), evaluated by `observed`, the same primitive over an instance of upstream
 * that was loaded under coverage, while what it runs is observed (decision 32).
 */
function groupsOfPrimitive(coverageOf, {primitive, lists}, observed) {
    let answers;
    const unreached = unreachedBy(coverageOf, () => {
        answers = lists.map(([, argumentLists]) => argumentLists.map(args => observed.call(...args)));
    }, observed.covers);
    const groups = lists.map(([group, argumentLists], g) => ({
        group,
        entries: argumentLists.map((args, i) => entryOf(primitive, args, answers[g][i])),
    }));
    assertCovered(primitive, groups, unreached);
    return groups;
}

/** Every primitive's groups. The arguments are drawn before the coverage is opened, which slows what runs under it. */
function primitiveGroups(upstream, window) {
    const drawn = numericPrimitives(upstream, window).map(primitive => ({
        primitive,
        lists: (primitive.groups ?? genericArgumentGroups)(primitive),
    }));
    return underBlockCoverage(coverageOf => {
        const observed = numericPrimitives({...upstream, numeric: upstream.freshNumeric()}, window);
        return drawn.flatMap((held, i) => groupsOfPrimitive(coverageOf, held, observed[i])
            .map(group => ({primitive: held.primitive.name, ...group})));
    });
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
    const gathered = [...primitiveGroups(upstream, window), ...sortGroups(), ...constantGroups(upstream)];
    return gathered.map(({primitive, group, entries}) => ({
        primitive,
        group,
        vectors: entries.map(({inputs, results}) => ({inputs, results})),
    }));
}
