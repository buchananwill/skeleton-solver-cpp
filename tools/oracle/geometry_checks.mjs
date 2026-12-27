// What a record is held to (geometry proof decision 1): that each refusal is the throw its argument earns, and that the
// predicate saw what upstream's own functions and graph say it must. These change with upstream's contract, apart from
// how a query is asked.
import {CASE_NAMING} from './corpus.mjs';
import {REFUSAL} from './geometry_words.mjs';
import {assertSame, namingCase} from './solve_record.mjs';

export const pointOf = ({x, y}) => ({x, y});

/** The refusal that geometry 11 to 13 give a query of a result that is or is not `complete`, or `null`. */
function expectedRefusal(complete, {offset, depth, options}) {
    if (!complete) return REFUSAL.incompleteResult;
    const {policy, argument} = options ?? {};
    if (!((offset ?? depth ?? 0) >= 0)) return REFUSAL.invalidOffset;
    return policy === 'min_edge_length' && !(argument >= 0 && Number.isFinite(argument))
        ? REFUSAL.invalidMinEdgeLength
        : null;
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
export const expectedSameRunCalls = (core, graph) => graph.loops.flatMap(({start, count}) =>
    count < 2 ? [] : Array.from({length: count}, (_edge, local) =>
        [start + local, core.adjacentExteriorEdge(graph, start + local, core.SkeletonDirection.Clockwise)]));

/** A copy of core compiled anew must record each case alike: fails, naming the case, where one is not. */
export function assertRecordsAgree(cases, again, records) {
    again.forEach((record, i) => namingCase(cases[i].item,
        () => assertSame(record, records[i], 'a copy of core compiled anew answered otherwise'), CASE_NAMING));
}
