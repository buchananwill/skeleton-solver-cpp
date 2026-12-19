// The `branches` family: the fewest inputs, from integers, that reach blocks of the ported solver which the corpus and
// the other families leave unreached (single-loop proof decision 2). Each is named for the block it reaches.
import {ring} from './boundary_shapes.mjs';
import {solveCase} from './solve_families.mjs';

const FAMILY = 'branches';

/** Where a sorted pair of events ties on its first member, and where it ties on its second. */
const TIE_FIRST = [[4, -3], [8, -4], [6, 2], [5, 2], [8, 5], [-4, 7]];
const TIE_SECOND = [[-3, 8], [-2, 8], [1, 3], [6, 7], [6, -7], [1, -3], [-2, -8], [-3, -8]];
/** Four towers and four bays, symmetric under every turn of a quarter: its terminal triangle closes on a pair. */
const CASTLE = [
    [0, 0], [3, 0], [6, 0], [6, 3], [9, 3], [9, 0], [12, 0], [12, 3], [15, 3], [15, 6], [15, 9], [12, 9], [12, 6],
    [9, 6], [9, 9], [6, 9], [6, 6], [3, 6], [3, 9], [0, 9], [0, 6], [0, 3],
];

export function branchCases() {
    return [
        ['event_order_tie_first', TIE_FIRST],
        ['event_order_tie_second', TIE_SECOND],
        ['castle_triangle_completion', CASTLE],
    ].map(([name, points]) => solveCase(FAMILY, name, ring(points)));
}
