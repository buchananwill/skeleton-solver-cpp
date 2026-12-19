// The sorts of the two `sort` witnesses (single-loop proof decision 2, DIFF-67): the 23-gon must make large sorts, each
// ordered as a textbook merge sort orders it, and the 27-gon some that the pinned runtime orders otherwise. Upstream's
// own sorts are watched while it solves; nothing of its comparators is restated.
import {caseNamed} from './boundary_shapes.mjs';
import {WITNESS_23_ID, WITNESS_27_ID} from './solve_families.mjs';
import {solveOnACopy} from './solve_record.mjs';

/** DIFF-67 begins at this many items. */
const LARGE_SORT = 64;
const WATCHED = ['sort', 'toSorted'];

/**
 * A textbook stable merge sort of node 5's decision 25: top-down, the first part the first `floor(n / 2)` items, each
 * merge taking from the second part only an item that precedes the first part's next one.
 */
function textbookSort(items, compare) {
    if (items.length <= 1) return [...items];
    const middle = Math.floor(items.length / 2);
    const first = textbookSort(items.slice(0, middle), compare);
    const second = textbookSort(items.slice(middle), compare);
    const merged = [];
    let taken = 0;
    let held = 0;
    while (taken < first.length && held < second.length) {
        if (compare(second[held], first[taken]) < 0) {
            merged.push(second[held++]);
        } else {
            merged.push(first[taken++]);
        }
    }
    return [...merged, ...first.slice(taken), ...second.slice(held)];
}

/** `sort` or `toSorted` that records each large sort under a comparator: its count and `differs`. */
function watching(original, observed) {
    return function watched(compare) {
        const items = [...this];
        const answer = original.call(this, compare);
        const isLargeComparatorSort = items.length >= LARGE_SORT && typeof compare === 'function';
        if (isLargeComparatorSort) {
            const textbook = textbookSort(items, compare);
            observed.push({count: items.length, differs: answer.some((item, i) => item !== textbook[i])});
        }
        return answer;
    };
}

/** The large sorts that `run` makes, each as `{count, differs}`. */
function largeSortsOf(run) {
    const observed = [];
    const originals = WATCHED.map(name => Array.prototype[name]);
    WATCHED.forEach((name, i) => {
        Array.prototype[name] = watching(originals[i], observed);
    });
    try {
        run();
    } finally {
        WATCHED.forEach((name, i) => {
            Array.prototype[name] = originals[i];
        });
    }
    return observed;
}

/**
 * Fails unless the 23-gon makes large sorts that a textbook sort orders alike, and the 27-gon some that a textbook sort
 * orders otherwise.
 */
export function assertSortWitnesses(upstream, cases) {
    const sortsOf = id => largeSortsOf(() => solveOnACopy(caseNamed(cases, id), upstream.core.solveSkeleton));
    const small = sortsOf(WITNESS_23_ID);
    if (small.length === 0) throw new Error(`the 23-gon makes no sort of ${LARGE_SORT} items or more`);
    if (small.some(({differs}) => differs)) {
        throw new Error(
            `the 23-gon makes a sort of ${LARGE_SORT} items or more that a textbook merge sort orders otherwise`);
    }
    if (!sortsOf(WITNESS_27_ID).some(({differs}) => differs)) {
        throw new Error(
            `the 27-gon makes no sort of ${LARGE_SORT} items or more that a textbook merge sort orders otherwise`);
    }
}
