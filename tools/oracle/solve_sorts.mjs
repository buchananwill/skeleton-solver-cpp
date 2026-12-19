// The sorts of the two `sort` witnesses (single-loop proof decision 2, DIFF-67): the 27-gon must make a sort of 64
// items or more whose order in the pinned runtime differs from a textbook merge sort's, and the 23-gon a sort of that
// size. Upstream's own sorts are watched while it solves; nothing of its comparators is restated.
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
    let [taken, held] = [0, 0];
    while (taken < first.length && held < second.length) {
        if (compare(second[held], first[taken]) < 0) {
            merged.push(second[held++]);
        } else {
            merged.push(first[taken++]);
        }
    }
    return [...merged, ...first.slice(taken), ...second.slice(held)];
}

/** `sort` or `toSorted` that records each sort of 64 items or more under a comparator: its count and `differs`. */
function watching(original, observed) {
    return function watched(compare) {
        const items = [...this];
        const answer = original.call(this, compare);
        if (items.length >= LARGE_SORT && typeof compare === 'function') {
            const textbook = textbookSort(items, compare);
            observed.push({count: items.length, differs: answer.some((item, i) => item !== textbook[i])});
        }
        return answer;
    };
}

/** The sorts of 64 items or more that `run` makes, each as `{count, differs}`. */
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

/** Fails unless the 23-gon sorts 64 items or more, and the 27-gon some so that a textbook sort orders otherwise. */
export function assertSortWitnesses(upstream, cases) {
    const sortsOf = name => largeSortsOf(() => solveOnACopy(
        cases.find(item => item.family === 'sort' && item.name === name), upstream.core.solveSkeleton));
    if (sortsOf('regular_23').length === 0) throw new Error('the 23-gon makes no sort of 64 items or more');
    if (!sortsOf('regular_27').some(({differs}) => differs)) {
        throw new Error('the 27-gon makes no sort of 64 items or more that a textbook merge sort orders otherwise');
    }
}
