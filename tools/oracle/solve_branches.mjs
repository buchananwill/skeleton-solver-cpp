// The `branches` family: inputs from integers that reach blocks of the ported solver which the corpus and the other
// families leave unreached (single-loop proof decision 2). Each is named for the block it reaches.
//
// The search drew about 170,000 integer polygons (stars, mirrored and symmetric rings, random simple polygons) and
// recorded which of the 189 blocks that were then unreached each reached: 4 were. Each case below reaches two of
// them; the other two were reached by a case that records a `causality_violation`, which was removed as unsound, and
// stand on the reviewed list. One generator hung and was abandoned. The rest stay on the reviewed list with a stage
// test, and whether inputs of upstream's own constants would reach more was not measured.
import {caseOf, ring} from './boundary_shapes.mjs';

/** Where a sorted pair of events ties on its first member, and where it ties on its second. */
const TIE_FIRST = [[4, -3], [8, -4], [6, 2], [5, 2], [8, 5], [-4, 7]];
const TIE_SECOND = [[-3, 8], [-2, 8], [1, 3], [6, 7], [6, -7], [1, -3], [-2, -8], [-3, -8]];

export function branchCases() {
    const make = caseOf('branches');
    return [
        make('event_order_tie_first', ring(TIE_FIRST)),
        make('event_order_tie_second', ring(TIE_SECOND)),
    ];
}
