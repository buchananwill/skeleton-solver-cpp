// What upstream itself does with one input at the boundary stage (boundary decisions 54 and 56): its refusal or its
// prepared boundary, what it was seen to do while it prepared, and the outline predicates of a prepared outline. Each
// answer is upstream's own, observed.
import {answerOrRefusal} from './solve_record.mjs';

/** The four outline predicates, in the order a record states them (boundary decision 57). */
export const OUTLINE_PREDICATES = ['crossing', 'degenerate', 'zero_perimeter', 'contact'];

/** Scope §1's thirteen diagnostic kinds, in its order, as upstream spells them: the `blocking` lines of the index. */
export const DIAGNOSTIC_KINDS = [
    'winding-normalised', 'vertices-canonicalised', 'step-failure', 'unresolved-edges', 'coaxial-completion',
    'causality-violation', 'simultaneous-across-rings', 'multi-ring-step-refused', 'holed-topology-violation',
    'holed-equal-time-violation', 'holed-time-order-violation', 'holed-planarity-violation',
    'holed-unculled-self-loop',
];

/** What a prepared boundary whose extent upstream could not scale is refused as (DIFF-68, boundary decision 44). */
export const EXTENT_REFUSAL = Object.freeze({kind: 'extent-out-of-range'});

/** What `prepareBoundary` is seen to do that is not in its answer: a fact of the `observed` list, by its word. */
export const AS_GIVEN_DEGENERATE_HOLE = 'as-given-degenerate-hole';
export const PINNED_UNDER_FLOOR = 'pinned-under-floor';

/**
 * `solveSkeletonObserved`'s three defaults (boundary decision 54), the only thing restated, which the export proves
 * against the solve. The floor itself is upstream's own `resolvePerceptualFloor`.
 */
function requestOf(perceptualFloor, {vertices, options}) {
    return {
        vertices,
        weights: options.weights,
        holes: options.holes ?? [],
        perceptualFloor,
        noiseFloor: options.noiseFloor ?? perceptualFloor,
        normaliseWinding: options.normaliseWinding ?? true,
    };
}

/** `module[name]` made to pass each answer to `note`; answers the function that puts the original back. */
function noting(module, name, note) {
    const original = module[name];
    module[name] = (...args) => {
        const answer = original(...args);
        note(answer);
        return answer;
    };
    return () => {
        module[name] = original;
    };
}

/**
 * Runs `run` while three calls that `prepareBoundary` makes are watched, each where upstream reads it: the kind of each
 * `findLoopConflict` it gets, an `isDegenerateHole` that is true (the sliver hole refused before its winding), and a
 * `canonicalisePolygon` that leaves a pinned vertex under the floor. Answers `{answer, observed}`.
 */
function observing({loops, canonicalisation}, run) {
    const observed = [];
    const restores = [
        noting(loops, 'findLoopConflict', conflict => conflict !== null && observed.push(conflict.kind)),
        noting(loops, 'isDegenerateHole', holds => holds && observed.push(AS_GIVEN_DEGENERATE_HOLE)),
        noting(canonicalisation, 'canonicalisePolygon',
            ({pinnedUnderFloorCount}) => pinnedUnderFloorCount > 0 && observed.push(PINNED_UNDER_FLOOR)),
    ];
    try {
        return {answer: run(), observed};
    } finally {
        restores.forEach(restore => restore());
    }
}

/**
 * `prepareBoundary` on a copy of the input: `{prepared, floor, observed}`, or `{refusal, observed}`. It fails where
 * upstream throws what is no refusal, and where it changed its input.
 */
export function prepareRaw(upstream, item) {
    const floor = upstream.boundary.resolvePerceptualFloor(item.options);
    const diagnostics = [];
    const {answer, observed} = observing(upstream, () => answerOrRefusal(upstream, item,
        copy => upstream.boundary.prepareBoundary(requestOf(floor, copy), diagnostics)));
    if ('refusal' in answer) return {...answer, observed};
    const prepared = structuredClone({...answer.answer, diagnostics: diagnostics.map(({kind}) => ({kind}))});
    return {prepared, floor, observed};
}

/** Whether a raw answer is a prepared boundary that sets `degenerateExtent`: the flag the extent rows are placed by. */
export const degenerateExtentOf = raw => 'prepared' in raw && raw.prepared.normalisation.degenerateExtent;

/**
 * The outline predicates that hold of a prepared single loop, in {@link OUTLINE_PREDICATES}' order, each answered by
 * upstream; `undefined` for a refusal and for holes, which the record states none for.
 */
export function outlineOf({boundary}, raw) {
    if (!('prepared' in raw) || raw.prepared.loops.length !== 1) return undefined;
    const {floor, prepared} = raw;
    const outline = [...prepared.vertices];
    const holds = {
        crossing: boundary.findFirstCrossing(outline, floor) !== null,
        degenerate: boundary.isDegenerateHole(outline, floor),
        zero_perimeter: boundary.ringPerimeter(outline) === 0,
        contact: boundary.findLoopConflict([outline], floor)?.kind === 'contact',
    };
    return OUTLINE_PREDICATES.filter(name => holds[name]);
}

/** Whether upstream prepares the input and sets `degenerateExtent`; fails where it refuses it. */
export function setsDegenerateExtent(upstream, item) {
    const raw = prepareRaw(upstream, item);
    if ('refusal' in raw) throw new Error(`upstream refuses a probe: ${raw.refusal.kind}`);
    return degenerateExtentOf(raw);
}
