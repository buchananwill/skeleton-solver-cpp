// What each numeric primitive is: its parameters, the upstream function that gives its expectation, how its answer is
// written, and the operands that are particular to it (numeric decisions 30, 31 and 32). Values are held as doubles and
// spelled by `formatVectors`.
import {flag, token} from './format_writer.mjs';
import {around, nextDown, nextUp} from './double_bits.mjs';
import {directionSites} from './geometry_sites.mjs';
import {genericArgumentGroups, range} from './numeric_inputs.mjs';
import {siteBuilders, underflowingPairs} from './numeric_sites.mjs';
import {thresholdGroups} from './numeric_thresholds.mjs';

const GREATEST_POWER = 1022;
const V = (x, y) => ({x, y});
const R = (sx, sy, bx, by) => ({sourceVector: V(sx, sy), basisVector: V(bx, by)});
/** The two ends of a segment, as the two vectors that its primitives take. */
const S = (ax, ay, bx, by) => [V(ax, ay), V(bx, by)];

/** A parameter's kind: `take` reads its values from a context, `write` lists them in a vector's order. */
const NUMBER = {take: cx => cx.next(), write: value => [value]};
const VECTOR = {take: cx => V(cx.next(), cx.next()), write: vector => [vector.x, vector.y]};
const RAY = {
    take: cx => ({sourceVector: VECTOR.take(cx), basisVector: VECTOR.take(cx)}),
    write: ray => [...VECTOR.write(ray.sourceVector), ...VECTOR.write(ray.basisVector)],
};
const ROW = {take: cx => [cx.next(), cx.next(), cx.next()], write: row => row};
/** A kind of sequence is empty for some of its values and not for others, and decision 32 needs a vector of each. */
const RING = {
    take: cx => Array.from({length: cx.ringLength()}, () => VECTOR.take(cx)),
    write: ring => [String(ring.length), ...ring.flatMap(vertex => VECTOR.write(vertex))],
    isEmpty: ring => ring.length === 0,
};
const LIST = {
    take: cx => Array.from({length: cx.listLength()}, () => cx.next()),
    write: values => [String(values.length), ...values],
    isEmpty: values => values.length === 0,
};
const INTEGER = {write: value => [String(value)]};

/** What an answer that is one of two outcomes says of them: its first token, and the outcomes that need a vector. */
const PRESENCE = {labels: ['0', '1'], label: tokens => tokens[0]};
const SCALAR = {write: NUMBER.write};
const FLAG = {write: value => [flag(value)], ...PRESENCE};
const VECTOR_ANSWER = {write: VECTOR.write};
const NORMALISED = {write: ([direction, size]) => [...VECTOR.write(direction), size]};
const INTERSECTION_KINDS = [
    'converging', 'head_on', 'parallel', 'diverging', 'identical_source', 'co_linear_from_1', 'co_linear_from_2',
];
const RAY_ANSWER = {
    write: ([first, second, kind]) => [first, second, token(kind)],
    labels: INTERSECTION_KINDS,
    label: tokens => tokens[2],
};
const optional = write => ({
    write: answer => (answer === null ? ['0'] : ['1', ...write(answer)]),
    ...PRESENCE,
});
const SEGMENT_HIT = optional(hit => [hit.tA, hit.tB, ...VECTOR.write(hit.point)]);
const CROSSING = optional(crossing => [String(crossing.edgeI), String(crossing.edgeJ)]);

/**
 * A primitive. `also` names the upstream functions that it reaches besides the one it calls, and the vectors must run
 * every block of them all (decision 32). `fusion` names the sites of its sum of products (decision 31), `drawFusion`
 * draws those sites' arguments where unit-space operands cannot differ, `groups` replaces the generic groups, and
 * `check` holds an answer to a second reading of upstream.
 */
const primitive = (name, params, call, answer, extras = {}) => ({name, params, call, answer, ...extras});

const sineOperands = () => [1e-8, 1e-6].flatMap(bar => around(bar).flatMap(turn => [
    [V(1, 0), V(1, turn), bar], [V(1, 0), V(-1, turn), bar],
])).concat([[V(0, 0), V(1, 0), 1e-8], [V(1, 0), V(0, 1), 1e-8], [V(1, 0), V(1, 0), 0]]);

const segmentOperands = () => [
    [...S(0, 0, 2, 2), ...S(0, 2, 2, 0)], [...S(0, 0, 1, 1), ...S(1, 1, 2, 0)],
    [...S(0, 0, 1, 0), ...S(1, -1, 1, 1)], [...S(0, 0, 1, 0), ...S(nextUp(1), -1, nextUp(1), 1)],
    [...S(0, 0, 1, 0), ...S(nextDown(1), -1, nextDown(1), 1)], [...S(0, 0, 1, 0), ...S(-0, -1, -0, 1)],
    [...S(0, 0, 1, 0), ...S(0, 1, 1, 1)], [...S(0, 0, 1, 0), ...S(2, 0, 3, 0)], [...S(0, 0, 0, 0), ...S(0, 0, 1, 1)],
];

/** The directions whose angle is a boundary of `atan2`: the axes, both zeros, the infinities and equal magnitudes. */
const DIRECTION_MAGNITUDES = [1, 0.1, Number.MAX_VALUE, Infinity];
const directionBoundary = () => [
    V(1, 0), V(0, 1), V(-1, 0), V(0, -1), V(0, 0), V(-0, 0), V(0, -0), V(-0, -0),
    V(Infinity, 0), V(-Infinity, 0), V(0, Infinity), V(0, -Infinity),
    ...DIRECTION_MAGNITUDES.flatMap(magnitude => [[1, 1], [-1, 1], [-1, -1], [1, -1]]
        .map(([sx, sy]) => V(sx * magnitude, sy * magnitude))),
].map(direction => [direction]);

const SQUARE = [V(0, 0), V(2, 0), V(2, 2), V(0, 2)];
const BOW_TIE = [V(0, 0), V(10, 10), V(10, 0), V(0, 10)];
/** An edge that ends in the middle of another, and an edge that meets another at its end. */
const T_JUNCTION = [V(0, 0), V(2, 0), V(1, 1), V(1, 0)];
const TIES = () => [[0, -0], [-0, 0], [0, 0], [-0, -0], [NaN, 1], [1, NaN]];
const SPANS = () => [[], [-0, 0], [0, -0], [NaN, 1, 2], [1, 2, 3]].map(span => [span]);
const EXTREMES = [['minimum', 'minimum_of', Math.min], ['maximum', 'maximum_of', Math.max]];

/** `nearest_exponent`'s answer against `makeSkeletonNormalisation`, where that has a scale for it. */
function assertNormalisedBy(up, side, exponent) {
    if (exponent < -GREATEST_POWER || exponent > GREATEST_POWER) return;
    const {fromUnitScale} = up.makeSkeletonNormalisation([V(0, 0), V(side, 0)]);
    if (fromUnitScale !== 2 ** exponent) {
        throw new Error(`the normalisation of ${side} does not scale by 2^${exponent}`);
    }
}

/** The angle of a direction, as the pinned runtime's `Math.atan2` gives it. */
function directionAngleOf({x, y}) {
    return Math.atan2(y, x);
}

export function numericPrimitives(upstream, window) {
    const up = upstream.numeric;
    const sites = siteBuilders(up);
    /** The perceptual floor that the hand-built operands are written for. */
    const floor = upstream.core.SKELETON_NOISE_FLOOR;
    const resolution = up.angularResolution(floor);
    const rayOperands = () => [
        [R(0, 0, 1, 0), R(1, 1, 0, -1)], [R(1, 1, 0, -1), R(0, 0, 1, 0)],
        [R(0, 0, 1, 0), R(-1, 1, 0, 1)], [R(-1, 1, 0, 1), R(0, 0, 1, 0)],
        [R(0, 0, 1, 0), R(2, 0, -1, 0)], [R(2, 0, -1, 0), R(0, 0, 1, 0)], [R(0, 0, 1, 0), R(2, floor / 2, -1, 0)],
        [R(0, 0, 1, 0), R(0, 1, 1, 0)], [R(0, 0, 1, 0), R(-2, 0, -1, 0)], [R(0, 0, 1, 0), R(2, 1e-3, -1, 0)],
        [R(1, 1, 1, 0), R(1, 1, 0, 1)], [R(1, 1, 1, 0), R(1, 1, 1, 0)],
        [R(0, 0, 1, 0), R(2, 0, 1, 0)], [R(0, 0, 1, 0), R(-2, 0, 1, 0)], [R(0, 0, 1, 0), R(0, floor / 2, 1, 0)],
        ...around(resolution).flatMap(turn => [[R(0, 0, 1, 0), R(0, 1, 1, turn)], [R(0, 0, 1, 0), R(0, 1, -1, turn)]]),
    ].flatMap(rays => [[...rays, floor, resolution], [...rays, 0, resolution]]);

    const primitives = [
        primitive('is_nan', [NUMBER], Number.isNaN, FLAG),
        primitive('is_finite', [NUMBER], Number.isFinite, FLAG),
        primitive('is_truthy', [NUMBER], Boolean, FLAG),
        ...EXTREMES.map(([name, , pick]) => primitive(name, [NUMBER, NUMBER], pick, SCALAR, {boundary: TIES})),
        ...EXTREMES.map(([, name, pick]) =>
            primitive(name, [LIST], values => pick(...values), SCALAR, {boundary: SPANS})),
        primitive('hypotenuse', [NUMBER, NUMBER], Math.hypot, SCALAR, {fusion: sites.hypotenuse}),
        primitive('direction_angle', [VECTOR], directionAngleOf, SCALAR, {
            boundary: directionBoundary,
            groups: held => [
                ...genericArgumentGroups(held),
                ['sites', directionSites(upstream).map(direction => [direction])],
            ],
        }),
        primitive('nearest_exponent', [NUMBER], side => Math.round(Math.log2(side)), INTEGER, {
            inDomain: side => Number.isFinite(side) && side >= up.SMALLEST_NORMAL_DOUBLE,
            check: ([side], exponent) => assertNormalisedBy(up, side, exponent),
            groups: held => [...genericArgumentGroups(held), ...thresholdGroups(window)],
        }),
        primitive('power_of_two', [INTEGER], exponent => 2 ** exponent, SCALAR, {
            groups: () => [['powers', range(-GREATEST_POWER, GREATEST_POWER).map(exponent => [exponent])]],
        }),
        primitive('angular_resolution', [NUMBER], up.angularResolution, SCALAR),
        primitive('coaxiality_floor', [NUMBER], up.coaxialityFloor, SCALAR),
        primitive('simultaneity_window', [NUMBER], up.simultaneityWindow, SCALAR),
        primitive('degenerate_area_bar', [NUMBER, NUMBER], up.degenerateAreaBar, SCALAR),
        primitive('max_weight_ratio', [NUMBER], up.maxWeightRatio, SCALAR),
        primitive('min_weight_turn_sine', [NUMBER, NUMBER], up.minWeightTurnSine, SCALAR),
        primitive('basis_sum_rounding_bound', [NUMBER, NUMBER], up.basisSumRoundingBound, SCALAR),
        primitive('weighted_rate_sum_rounding_bound', [NUMBER, NUMBER, NUMBER, NUMBER],
            up.weightedRateSumRoundingBound, SCALAR, {
                fusion: sites.weightedRateSum,
                // Both coefficients are powers of two, so only a product that underflows can round.
                drawFusion: underflowingPairs,
            }),
        primitive('determinant3_triple_sum', [ROW, ROW, ROW], up.determinant3TripleSum, SCALAR,
            {fusion: sites.triples}),
        primitive('determinant3_rounding_bound', [NUMBER], up.determinant3RoundingBound, SCALAR),
        primitive('cramer_quotient_rounding_bound', [NUMBER, NUMBER, NUMBER, NUMBER], up.cramerQuotientRoundingBound,
            SCALAR, {fusion: sites.cramer}),
        primitive('add', [VECTOR, VECTOR], up.addVectors, VECTOR_ANSWER),
        primitive('subtract', [VECTOR, VECTOR], up.subtractVectors, VECTOR_ANSWER),
        primitive('scale', [VECTOR, NUMBER], up.scaleVector, VECTOR_ANSWER),
        primitive('negate', [VECTOR], up.negateVector, VECTOR_ANSWER),
        primitive('rotate_clockwise_90', [VECTOR], up.rotateCw90, VECTOR_ANSWER),
        primitive('rotate_widdershins_90', [VECTOR], up.rotateWs90, VECTOR_ANSWER),
        primitive('cross', [VECTOR, VECTOR], up.crossProduct, SCALAR, {fusion: sites.cross}),
        primitive('dot', [VECTOR, VECTOR], up.dotProduct, SCALAR, {fusion: sites.dot}),
        primitive('size_of_vector', [VECTOR], up.sizeOfVector, SCALAR, {fusion: sites.size}),
        primitive('normalise_vector', [VECTOR], up.normalize, NORMALISED, {
            fusion: sites.size, boundary: () => [[V(0, 0)], [V(-0, -0)], [V(1e-200, 0)], [V(3, 4)]],
        }),
        primitive('make_basis', [VECTOR, VECTOR], up.makeBasis, VECTOR_ANSWER, {
            fusion: sites.basis, also: [up.normalize.name],
        }),
        primitive('make_weighted_bisected_basis', [VECTOR, VECTOR, NUMBER, NUMBER], up.makeWeightedBisectedBasis,
            VECTOR_ANSWER, {
                fusion: sites.weightedBasis,
                also: [up.normalize.name],
                boundary: () => [
                    [V(1, 0), V(-1, 0), 1, 1], [V(1, 0), V(-nextDown(1), 0), 1, 1], [V(1, 0), V(0, 1), 1, 3],
                    [V(1, 0), V(0, 1), 1, 1], [V(0, 1), V(1, 0), 3, 1],
                ],
            }),
        primitive('position_along_ray', [RAY, NUMBER], up.findPositionAlongRay, VECTOR_ANSWER,
            {fusion: sites.alongRay}),
        primitive('are_same_point', [VECTOR, VECTOR, NUMBER], up.vectorsAreEqual, FLAG, {
            boundary: () => around(1e-8).flatMap(gap => [
                [V(0, 0), V(gap, 0), 1e-8], [V(0, 0), V(0, -gap), 1e-8], [V(0, 0), V(gap, gap), 1e-8],
            ]).concat([[V(0, -0), V(-0, 0), 0], [V(1, 1), V(1, 1), 0]]),
        }),
        primitive('is_sine_below', [VECTOR, VECTOR, NUMBER], up.sineIsBelow, FLAG,
            {fusion: sites.sine, boundary: sineOperands}),
        primitive('are_directions_same', [VECTOR, VECTOR, NUMBER], up.directionsAreSame, FLAG,
            {fusion: sites.direction, boundary: sineOperands}),
        primitive('project_to_perpendicular', [VECTOR, VECTOR, NUMBER], up.projectToPerpendicular, SCALAR,
            {fusion: sites.cross}),
        primitive('project_from_perpendicular', [VECTOR, VECTOR, NUMBER], up.projectFromPerpendicular, SCALAR, {
            fusion: sites.cross,
            boundary: () => [-1, 1].flatMap(sign => [
                [V(1, 0), V(1, 0), 1],
                ...around(2 ** -52).map(turn => [V(1, 0), V(1, sign * turn), 1]),
            ]),
        }),
        primitive('is_offset_rate_zero', [NUMBER], up.offsetRateIsArithmeticZero, FLAG, {
            boundary: () => [...around(2 ** -50), ...around(2 ** -50).map(rate => -rate), 0, -0].map(rate => [rate]),
        }),
        primitive('lateral_offset', [VECTOR, VECTOR], up.lateralOffset, SCALAR, {
            fusion: sites.lateral,
            boundary: () => [[V(1, 1), V(0, 0)], [V(1, 1), V(0, -0)], [V(1, 0), V(0, 1)], [V(1, 1), V(1, 1)]],
        }),
        primitive('symmetric_lateral_offset', [VECTOR, VECTOR, VECTOR], up.symmetricLateralOffset, SCALAR,
            {fusion: sites.symmetricLateral}),
        primitive('intersect_rays', [RAY, RAY, NUMBER, NUMBER], up.intersectRays, RAY_ANSWER,
            {fusion: sites.rays, boundary: rayOperands}),
        primitive('intersect_segments', [VECTOR, VECTOR, VECTOR, VECTOR], up.segmentSegmentIntersection, SEGMENT_HIT,
            {fusion: sites.segments, boundary: segmentOperands}),
        primitive('signed_area', [RING], up.signedArea, SCALAR, {fusion: sites.area}),
        primitive('ring_perimeter', [RING], up.ringPerimeter, SCALAR, {fusion: sites.perimeter}),
        primitive('is_clockwise', [RING], up.isClockwise, FLAG),
        primitive('is_point_in_polygon', [VECTOR, RING], up.isPointInPolygon, FLAG, {
            boundary: () => [V(1, 1), V(3, 1), V(0, 1), V(2, 2), V(1, 0)].map(point => [point, SQUARE]),
        }),
        primitive('distance_to_supporting_line', [VECTOR, VECTOR, VECTOR], up.distanceToSupportingLine, SCALAR, {
            fusion: sites.supportingLine,
            boundary: () => [[V(1, 1), ...S(0, 0, 0, 0)], [V(1, 1), ...S(0, 0, 2, 0)]],
        }),
        primitive('distance_to_segment', [VECTOR, VECTOR, VECTOR], up.distanceToSegment, SCALAR, {
            fusion: sites.segment,
            boundary: () => [V(-1, 1), V(3, 1), V(1, 1)].map(point => [point, ...S(0, 0, 2, 0)])
                .concat([[V(1, 1), ...S(0, 0, 0, 0)]]),
        }),
        primitive('is_endpoint_touch', [NUMBER, NUMBER, NUMBER], up.isEndpointTouch, FLAG, {
            boundary: () => [[1, 1e-6], [1000, 1e-9]].flatMap(([length, gap]) =>
                [...around(gap), ...around(gap).map(touch => 1 - touch)].map(t => [t, length, floor]))
                .concat([[0, 1, floor], [1, 1, floor], [0.5, 1, floor]]),
        }),
        primitive('find_first_crossing', [RING, NUMBER], up.findFirstCrossing, CROSSING, {
            fusion: sites.crossings,
            boundary: () => [
                [BOW_TIE, floor], [BOW_TIE, 0], [SQUARE, floor], [T_JUNCTION, floor],
                [[V(0, 0), V(1, 0), V(1, 1), V(1, 0)], floor], [[V(0, 0), V(1, 0), V(0, 1)], floor], [[], floor],
            ],
        }),
    ];
    // What a primitive covers is upstream's own functions, which the runtime's `Math` and the tool's lambdas are not.
    const upstreamNames = new Set(Object.values(up).filter(held => typeof held === 'function').map(held => held.name));
    return primitives.map(held => ({
        ...held,
        covers: [held.call.name, ...(held.also ?? [])].filter(name => upstreamNames.has(name)),
    }));
}

/** The constants of §1, each with the upstream value that is its expectation (decision 30). */
export function numericConstants(upstream) {
    const up = upstream.numeric;
    return [
        ['double_epsilon', Number.EPSILON],
        ['unit_roundoff', up.UNIT_ROUNDOFF],
        ['square_root_of_two', Math.SQRT2],
        ['smallest_normal_double', up.SMALLEST_NORMAL_DOUBLE],
        ['largest_finite_double', Number.MAX_VALUE],
        ['positive_infinity', Infinity],
        ['cross_product_rounding_units', up.CROSS_PRODUCT_ROUNDING_UNITS],
        ['determinant3_rounding_units', up.DETERMINANT3_ROUNDING_UNITS],
        ['arrival_moment_ulps', up.ARRIVAL_MOMENT_ULPS],
        ['flat_stretch_bar_floors', up.FLAT_STRETCH_BAR_FLOORS],
        ['unit_cross_product_rounding_bound', up.UNIT_CROSS_PRODUCT_ROUNDING_BOUND],
        ['offset_rate_forward_rounding_bound', up.OFFSET_RATE_FORWARD_ROUNDING_BOUND],
        ['default_perceptual_floor', upstream.core.SKELETON_NOISE_FLOOR],
        ['held_simultaneity_window', up.HELD_SIMULTANEITY_WINDOW],
        ['arithmetic_same_point_box', up.ARITHMETIC_SAME_POINT_BOX],
        ['point_on_ray_sine_bar', up.POINT_ON_RAY_SINE_BAR],
        ['zero_rate_sine_bar', up.ZERO_RATE_SINE_BAR],
    ];
}
