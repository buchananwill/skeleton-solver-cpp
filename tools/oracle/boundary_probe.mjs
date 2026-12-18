// What upstream itself does with one input at the boundary stage (boundary decisions 54 and 56): its refusal or its
// prepared boundary, the conflicts `findLoopConflict` gave while it prepared, and the outline predicates of a prepared
// outline. It restates no condition of upstream's; each answer is upstream's own, observed.
import {isDeepStrictEqual} from 'node:util';
import {refusalOf} from './solve_record.mjs';

/** The four outline predicates, in the order a record states them (boundary decision 57). */
export const OUTLINE_PREDICATES = ['crossing', 'degenerate', 'zero_perimeter', 'contact'];

/**
 * `solveSkeletonObserved`'s three defaults (boundary decision 54), the only thing restated, which the export proves
 * against the solve. The floor itself is upstream's own `resolvePerceptualFloor`.
 */
function requestOf({boundary}, {vertices, options}) {
    const perceptualFloor = boundary.resolvePerceptualFloor(options);
    return {
        vertices,
        weights: options.weights,
        holes: options.holes ?? [],
        perceptualFloor,
        noiseFloor: options.noiseFloor ?? perceptualFloor,
        normaliseWinding: options.normaliseWinding ?? true,
    };
}

/** Runs `run` while every `findLoopConflict` that `prepareBoundary` calls is noted: its answer and the kinds found. */
function observingConflicts({loops}, run) {
    const original = loops.findLoopConflict;
    const kinds = [];
    loops.findLoopConflict = (...args) => {
        const conflict = original(...args);
        if (conflict !== null) kinds.push(conflict.kind);
        return conflict;
    };
    try {
        return {answer: run(), kinds};
    } finally {
        loops.findLoopConflict = original;
    }
}

/**
 * `prepareBoundary` on a copy of the input: `{prepared, floor, conflicts}`, or `{refusal, conflicts}`. It fails where
 * upstream throws what is no refusal, and where it changed its input.
 */
export function prepareRaw(upstream, {vertices, options}) {
    const given = structuredClone({vertices, options});
    const copy = structuredClone(given);
    const request = requestOf(upstream, copy);
    const diagnostics = [];
    const {answer, kinds} = observingConflicts(upstream, () => {
        try {
            return {prepared: upstream.boundary.prepareBoundary(request, diagnostics)};
        } catch (error) {
            if (error instanceof upstream.core.SkeletonInputRefusal) return {refusal: refusalOf(error)};
            throw error;
        }
    });
    if (!isDeepStrictEqual(copy, given)) throw new Error('prepareBoundary changed its input');
    if ('refusal' in answer) return {...answer, conflicts: kinds};
    const prepared = structuredClone({...answer.prepared, diagnostics: diagnostics.map(({kind}) => ({kind}))});
    return {prepared, floor: request.perceptualFloor, conflicts: kinds};
}

/** The outline predicates that hold of a ring, in {@link OUTLINE_PREDICATES}' order, each answered by upstream. */
export function outlineHolding({boundary}, vertices, floor) {
    const outline = [...vertices];
    const holds = {
        crossing: boundary.findFirstCrossing(outline, floor) !== null,
        degenerate: boundary.isDegenerateHole(outline, floor),
        zero_perimeter: boundary.ringPerimeter(outline) === 0,
        contact: boundary.findLoopConflict([outline], floor)?.kind === 'contact',
    };
    return OUTLINE_PREDICATES.filter(name => holds[name]);
}

/** Whether upstream prepares the input and sets `degenerateExtent`: the flag the extent rows are placed by. */
export function setsDegenerateExtent(upstream, item) {
    const raw = prepareRaw(upstream, item);
    return 'prepared' in raw && raw.prepared.normalisation.degenerateExtent;
}
