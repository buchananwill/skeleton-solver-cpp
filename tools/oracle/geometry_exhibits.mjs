// The inputs of the two issue notes that node 10 ports (geometry proof decision 3, last row), as the notes state them:
// every number is the note's own, written out. Each exhibit is a case of the suite `exhibits`, solved with its options
// at their defaults, and `offsets` gives from the solve's maximum offset the offsets and depths the note asks at.
import {ring} from './boundary_shapes.mjs';
import {oracleCase} from './corpus.mjs';

const EXHIBIT_SUITE = 'exhibits';

/** `ISSUE-offset-rings-lost-beside-event`: an offset a few ulps below an event, on an outline with one hole. */
const LOST_BESIDE_EVENT = {
    name: 'offset_rings_lost_beside_event',
    vertices: ring([[4, 6], [4, 8], [1, 8], [1, 14], [6, 14], [6, 12], [7, 12], [7, 6]]),
    options: {holes: [{vertices: ring([[5, 9], [6, 9], [6, 10], [5, 10]])}]},
    offsets: () => [0.999, 0.9999999999999997, 1],
};

/** `ISSUE-consumer-bars-in-caller-units`: a rectangle 83 by 37 at each scale, cut at 0.4 of its maximum offset. */
const RECTANGLE = [[0, 0], [0, 37], [83, 37], [83, 0]];
const DEPTH_FRACTION_OF_MAX_OFFSET = 0.4;
const SCALES = [['1', 1], ['1e_9', 1e-9], ['1e_10', 1e-10], ['1e_11', 1e-11]];

const scaledRectangle = ([name, scale]) => ({
    name: `consumer_bars_${name}`,
    vertices: ring(RECTANGLE.map(([x, y]) => [x * scale, y * scale])),
    options: {},
    offsets: maxOffset => [DEPTH_FRACTION_OF_MAX_OFFSET * maxOffset],
});

/** Each exhibit as a corpus case of its own suite, beside the offsets it is asked at. */
export const exhibitCases = () => [LOST_BESIDE_EVENT, ...SCALES.map(scaledRectangle)]
    .map(({name, vertices, options, offsets}) =>
        ({item: oracleCase(EXHIBIT_SUITE, '-', name, vertices, options), offsets}));
