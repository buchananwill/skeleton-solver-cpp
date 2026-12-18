// What each numeric primitive is: its parameters, the upstream call that gives its expectation, how its answer is
// written, and the operands and branches that are particular to it (numeric decisions 30, 31 and 32).
import {formatNumber} from './format_writer.mjs';
import {nextDown, nextUp} from './numeric_inputs.mjs';

const V = (x, y) => ({x, y});
const S = (ax, ay, bx, by) => ({a: V(ax, ay), b: V(bx, by)});
const R = (sx, sy, bx, by) => ({sourceVector: V(sx, sy), basisVector: V(bx, by)});
const around = value => [nextDown(value), value, nextUp(value)];

/** A parameter's kind: `take` reads its values from a context, `write` spells them in a vector's order. */
const NUMBER = {take: cx => cx.next(), write: value => [formatNumber(value)]};
const VECTOR = {
    take: cx => V(cx.next(), cx.next()),
    write: vector => [formatNumber(vector.x), formatNumber(vector.y)],
};
const SEGMENT = {
    take: cx => ({a: VECTOR.take(cx), b: VECTOR.take(cx)}),
    write: segment => [...VECTOR.write(segment.a), ...VECTOR.write(segment.b)],
};
const RAY = {
    take: cx => ({sourceVector: VECTOR.take(cx), basisVector: VECTOR.take(cx)}),
    write: ray => [...VECTOR.write(ray.sourceVector), ...VECTOR.write(ray.basisVector)],
};
const ROW = {
    take: cx => [cx.next(), cx.next(), cx.next()],
    write: row => row.map(formatNumber),
};
const RING = {
    take: cx => Array.from({length: cx.ringLength()}, () => VECTOR.take(cx)),
    write: ring => [String(ring.length), ...ring.flatMap(vertex => VECTOR.write(vertex))],
};
const LIST = {
    take: cx => Array.from({length: cx.listLength()}, () => cx.next()),
    write: values => [String(values.length), ...values.map(formatNumber)],
};

/** An answer's kind. `labels` are the outcomes that decision 32 requires a vector for, and `label` names one. */
const flag = value => (value ? '1' : '0');
const SCALAR = {write: value => [formatNumber(value)]};
const INTEGER = {write: value => [String(value)]};
const FLAG = {write: value => [flag(value)], labels: ['0', '1'], label: tokens => tokens[0]};
const VECTOR_ANSWER = {write: VECTOR.write};
const NORMALISED = {write: ([direction, size]) => [...VECTOR.write(direction), formatNumber(size)]};
const INTERSECTION_KINDS = [
    'converging', 'head_on', 'parallel', 'diverging', 'identical_source', 'co_linear_from_1', 'co_linear_from_2',
];
const RAY_ANSWER = {
    write: ([first, second, kind]) => [formatNumber(first), formatNumber(second), kind.replaceAll('-', '_')],
    labels: INTERSECTION_KINDS,
    label: tokens => tokens[2],
};
const optional = write => answer => (answer === null ? ['0'] : ['1', ...write(answer)]);
const SEGMENT_HIT = {
    write: optional(hit => [formatNumber(hit.tA), formatNumber(hit.tB), ...VECTOR.write(hit.point)]),
    labels: ['0', '1'],
    label: tokens => tokens[0],
};
const CROSSING = {
    write: optional(crossing => [String(crossing.edgeI), String(crossing.edgeJ)]),
    labels: ['0', '1'],
    label: tokens => tokens[0],
};

/** The perceptual floor that the hand-built operands are written for: `SKELETON_NOISE_FLOOR`. */
const FLOOR = 1e-6;

function primitive(name, params, call, answer, extras = {}) {
    return {name, params, call, answer, ...extras};
}

const sineOperands = () => [1e-8, 1e-6].flatMap(bar => around(bar).flatMap(turn => [
    [V(1, 0), V(1, turn), bar], [V(1, 0), V(-1, turn), bar],
])).concat([[V(0, 0), V(1, 0), 1e-8], [V(1, 0), V(0, 1), 1e-8], [V(1, 0), V(1, 0), 0]]);

const SQUARE = [V(0, 0), V(2, 0), V(2, 2), V(0, 2)];
const BOW_TIE = [V(0, 0), V(10, 10), V(10, 0), V(0, 10)];

export function numericPrimitives(upstream) {
    const up = upstream.numeric;
    const resolution = up.angularResolution(FLOOR);
    const rayOperands = () => [
        [R(0, 0, 1, 0), R(1, 1, 0, -1)], [R(1, 1, 0, -1), R(0, 0, 1, 0)],
        [R(0, 0, 1, 0), R(-1, 1, 0, 1)], [R(-1, 1, 0, 1), R(0, 0, 1, 0)],
        [R(0, 0, 1, 0), R(2, 0, -1, 0)], [R(2, 0, -1, 0), R(0, 0, 1, 0)], [R(0, 0, 1, 0), R(2, FLOOR / 2, -1, 0)],
        [R(0, 0, 1, 0), R(0, 1, 1, 0)], [R(0, 0, 1, 0), R(-2, 0, -1, 0)], [R(0, 0, 1, 0), R(2, 1e-3, -1, 0)],
        [R(1, 1, 1, 0), R(1, 1, 0, 1)], [R(1, 1, 1, 0), R(1, 1, 1, 0)],
        [R(0, 0, 1, 0), R(2, 0, 1, 0)], [R(0, 0, 1, 0), R(-2, 0, 1, 0)],
        ...around(resolution).flatMap(turn => [[R(0, 0, 1, 0), R(0, 1, 1, turn)], [R(0, 0, 1, 0), R(0, 1, -1, turn)]]),
    ].flatMap(rays => [[...rays, FLOOR, resolution], [...rays, 0, resolution]]);
    const segmentOperands = () => [
        [S(0, 0, 2, 2), S(0, 2, 2, 0)], [S(0, 0, 1, 1), S(1, 1, 2, 0)],
        [S(0, 0, 1, 0), S(1, -1, 1, 1)], [S(0, 0, 1, 0), S(nextUp(1), -1, nextUp(1), 1)],
        [S(0, 0, 1, 0), S(nextDown(1), -1, nextDown(1), 1)], [S(0, 0, 1, 0), S(-0, -1, -0, 1)],
        [S(0, 0, 1, 0), S(0, 1, 1, 1)], [S(0, 0, 1, 0), S(2, 0, 3, 0)], [S(0, 0, 0, 0), S(0, 0, 1, 1)],
    ];
    const isParallel = (first, second) => {
        const [dA, dB] = [up.subtractVectors(first.b, first.a), up.subtractVectors(second.b, second.a)];
        return Math.abs(up.crossProduct(dA, dB)) <= up.CROSS_PRODUCT_ROUNDING_UNITS * up.UNIT_ROUNDOFF
            * Math.hypot(dA.x, dA.y) * Math.hypot(dB.x, dB.y);
    };
    const zeroChord = segment => segment.a.x === segment.b.x && segment.a.y === segment.b.y;
    const spotsRotation = (i, j, cw, ws) => {
        const added = up.addVectors(up.scaleVector(i, ws), up.scaleVector(j, cw));
        return up.normalize(added)[1] <= up.basisSumRoundingBound(ws, cw);
    };

    return [
        primitive('is_nan', [NUMBER], value => Number.isNaN(value), FLAG),
        primitive('is_finite', [NUMBER], value => Number.isFinite(value), FLAG),
        primitive('is_truthy', [NUMBER], value => Boolean(value), FLAG),
        primitive('minimum', [NUMBER, NUMBER], (a, b) => Math.min(a, b), SCALAR, {
            boundary: () => [[0, -0], [-0, 0], [0, 0], [-0, -0], [NaN, 1], [1, NaN]],
        }),
        primitive('maximum', [NUMBER, NUMBER], (a, b) => Math.max(a, b), SCALAR, {
            boundary: () => [[0, -0], [-0, 0], [0, 0], [-0, -0], [NaN, 1], [1, NaN]],
        }),
        primitive('minimum_of', [LIST], values => Math.min(...values), SCALAR, {
            boundary: () => [[[]], [[-0, 0]], [[0, -0]], [[NaN, 1, 2]], [[1, 2, 3]]],
            branches: {'an empty span': ([values]) => values.length === 0},
        }),
        primitive('maximum_of', [LIST], values => Math.max(...values), SCALAR, {
            boundary: () => [[[]], [[-0, 0]], [[0, -0]], [[NaN, 1, 2]], [[1, 2, 3]]],
            branches: {'an empty span': ([values]) => values.length === 0},
        }),
        primitive('hypotenuse', [NUMBER, NUMBER], (a, b) => Math.hypot(a, b), SCALAR, {fused: true}),
        primitive('nearest_exponent', [NUMBER], side => {
            const exponent = Math.round(Math.log2(side));
            assertNormalisedBy(up, side, exponent);
            return exponent;
        }, INTEGER, {inDomain: side => Number.isFinite(side) && side >= up.SMALLEST_NORMAL_DOUBLE}),
        primitive('power_of_two', [], exponent => 2 ** exponent, SCALAR, {generic: false}),
        primitive('angular_resolution', [NUMBER], floor => up.angularResolution(floor), SCALAR),
        primitive('coaxiality_floor', [NUMBER], floor => up.coaxialityFloor(floor), SCALAR),
        primitive('simultaneity_window', [NUMBER], floor => up.simultaneityWindow(floor), SCALAR),
        primitive('degenerate_area_bar', [NUMBER, NUMBER], up.degenerateAreaBar, SCALAR),
        primitive('max_weight_ratio', [NUMBER], floor => up.maxWeightRatio(floor), SCALAR),
        primitive('min_weight_turn_sine', [NUMBER, NUMBER], up.minWeightTurnSine, SCALAR),
        primitive('basis_sum_rounding_bound', [NUMBER, NUMBER], up.basisSumRoundingBound, SCALAR),
        primitive('weighted_rate_sum_rounding_bound', [NUMBER, NUMBER, NUMBER, NUMBER],
            up.weightedRateSumRoundingBound, SCALAR, {fused: true}),
        primitive('determinant3_triple_sum', [ROW, ROW, ROW], up.determinant3TripleSum, SCALAR, {fused: true}),
        primitive('determinant3_rounding_bound', [NUMBER], tripleSum => up.determinant3RoundingBound(tripleSum),
            SCALAR),
        primitive('cramer_quotient_rounding_bound', [NUMBER, NUMBER, NUMBER, NUMBER], up.cramerQuotientRoundingBound,
            SCALAR, {fused: true}),
        primitive('add', [VECTOR, VECTOR], up.addVectors, VECTOR_ANSWER),
        primitive('subtract', [VECTOR, VECTOR], up.subtractVectors, VECTOR_ANSWER),
        primitive('scale', [VECTOR, NUMBER], up.scaleVector, VECTOR_ANSWER),
        primitive('negate', [VECTOR], vector => up.negateVector(vector), VECTOR_ANSWER),
        primitive('rotate_clockwise_90', [VECTOR], vector => up.rotateCw90(vector), VECTOR_ANSWER),
        primitive('rotate_widdershins_90', [VECTOR], vector => up.rotateWs90(vector), VECTOR_ANSWER),
        primitive('cross', [VECTOR, VECTOR], up.crossProduct, SCALAR, {fused: true}),
        primitive('dot', [VECTOR, VECTOR], up.dotProduct, SCALAR, {fused: true}),
        primitive('size_of_vector', [VECTOR], vector => up.sizeOfVector(vector), SCALAR, {fused: true}),
        primitive('normalise_vector', [VECTOR], vector => up.normalize(vector), NORMALISED, {
            fused: true,
            boundary: () => [[V(0, 0)], [V(-0, -0)], [V(1e-200, 0)], [V(3, 4)]],
            branches: {
                'a zero size': (_args, tokens) => tokens[2] === '0',
                'a non-zero size': (_args, tokens) => tokens[2] !== '0',
            },
        }),
        primitive('make_basis', [SEGMENT], segment => up.makeBasis(segment.a, segment.b), VECTOR_ANSWER),
        primitive('make_weighted_bisected_basis', [VECTOR, VECTOR, NUMBER, NUMBER], up.makeWeightedBisectedBasis,
            VECTOR_ANSWER, {
                fused: true,
                boundary: () => [
                    [V(1, 0), V(-1, 0), 1, 1], [V(1, 0), V(-nextDown(1), 0), 1, 1], [V(1, 0), V(0, 1), 1, 3],
                    [V(1, 0), V(0, 1), 1, 1], [V(0, 1), V(1, 0), 3, 1],
                ],
                branches: {
                    'the clockwise rotation': args => spotsRotation(...args),
                    'the normalised sum': args => !spotsRotation(...args),
                },
            }),
        primitive('position_along_ray', [RAY, NUMBER], up.findPositionAlongRay, VECTOR_ANSWER, {fused: true}),
        primitive('are_same_point', [VECTOR, VECTOR, NUMBER], up.vectorsAreEqual, FLAG, {
            boundary: () => around(1e-8).flatMap(gap => [
                [V(0, 0), V(gap, 0), 1e-8], [V(0, 0), V(0, -gap), 1e-8], [V(0, 0), V(gap, gap), 1e-8],
            ]).concat([[V(0, -0), V(-0, 0), 0], [V(1, 1), V(1, 1), 0]]),
        }),
        primitive('is_sine_below', [VECTOR, VECTOR, NUMBER], up.sineIsBelow, FLAG, {
            fused: true, boundary: sineOperands,
        }),
        primitive('are_directions_same', [VECTOR, VECTOR, NUMBER], up.directionsAreSame, FLAG, {
            fused: true, boundary: sineOperands,
        }),
        primitive('project_to_perpendicular', [VECTOR, VECTOR, NUMBER], up.projectToPerpendicular, SCALAR,
            {fused: true}),
        primitive('project_from_perpendicular', [VECTOR, VECTOR, NUMBER], up.projectFromPerpendicular, SCALAR, {
            fused: true,
            boundary: () => [-1, 1].flatMap(sign => [
                [V(1, 0), V(1, 0), 1],
                ...around(2 ** -52).map(turn => [V(1, 0), V(1, sign * turn), 1]),
            ]),
            branches: {
                'the guard': ([i, j]) => Math.abs(up.crossProduct(i, j)) <= up.UNIT_CROSS_PRODUCT_ROUNDING_BOUND,
                'the quotient': ([i, j]) => Math.abs(up.crossProduct(i, j)) > up.UNIT_CROSS_PRODUCT_ROUNDING_BOUND,
            },
        }),
        primitive('is_offset_rate_zero', [NUMBER], up.offsetRateIsArithmeticZero, FLAG, {
            boundary: () => [...around(2 ** -50), ...around(2 ** -50).map(rate => -rate), 0, -0].map(rate => [rate]),
        }),
        primitive('lateral_offset', [VECTOR, VECTOR], up.lateralOffset, SCALAR, {
            fused: true,
            boundary: () => [[V(1, 1), V(0, 0)], [V(1, 1), V(0, -0)], [V(1, 0), V(0, 1)], [V(1, 1), V(1, 1)]],
            branches: {
                'a zero basis': ([, basis]) => up.sizeOfVector(basis) === 0,
                'a basis with length': ([, basis]) => up.sizeOfVector(basis) !== 0,
            },
        }),
        primitive('symmetric_lateral_offset', [VECTOR, VECTOR, VECTOR], up.symmetricLateralOffset, SCALAR,
            {fused: true}),
        primitive('intersect_rays', [RAY, RAY, NUMBER, NUMBER], up.intersectRays, RAY_ANSWER,
            {fused: true, boundary: rayOperands}),
        primitive('intersect_segments', [SEGMENT, SEGMENT],
            (first, second) => up.segmentSegmentIntersection(first.a, first.b, second.a, second.b), SEGMENT_HIT, {
                fused: true,
                boundary: segmentOperands,
                branches: {
                    'rejected as parallel': ([first, second], tokens) => tokens[0] === '0' && isParallel(first, second),
                    'rejected out of range': ([first, second], tokens) =>
                        tokens[0] === '0' && !isParallel(first, second),
                },
            }),
        primitive('signed_area', [RING], ring => up.signedArea(ring), SCALAR, {
            fused: true, branches: {'an empty ring': ([ring]) => ring.length === 0},
        }),
        primitive('ring_perimeter', [RING], ring => up.ringPerimeter(ring), SCALAR, {
            fused: true, branches: {'an empty ring': ([ring]) => ring.length === 0},
        }),
        primitive('is_clockwise', [RING], ring => up.isClockwise(ring), FLAG),
        primitive('is_point_in_polygon', [VECTOR, RING], up.isPointInPolygon, FLAG, {
            boundary: () => [V(1, 1), V(3, 1), V(0, 1), V(2, 2), V(1, 0)].map(point => [point, SQUARE]),
        }),
        primitive('distance_to_supporting_line', [VECTOR, SEGMENT],
            (point, line) => up.distanceToSupportingLine(point, line.a, line.b), SCALAR, {
                fused: true,
                boundary: () => [[V(1, 1), S(0, 0, 0, 0)], [V(1, 1), S(0, 0, 2, 0)]],
                branches: {
                    'a zero chord': ([, line]) => zeroChord(line),
                    'a chord with length': ([, line]) => !zeroChord(line),
                },
            }),
        primitive('distance_to_segment', [VECTOR, SEGMENT],
            (point, target) => up.distanceToSegment(point, target.a, target.b), SCALAR, {
                fused: true,
                boundary: () => [V(-1, 1), V(3, 1), V(1, 1)].map(point => [point, S(0, 0, 2, 0)])
                    .concat([[V(1, 1), S(0, 0, 0, 0)]]),
                branches: {
                    'a zero segment': ([, target]) => zeroChord(target),
                    'a segment with length': ([, target]) => !zeroChord(target),
                },
            }),
        primitive('is_endpoint_touch', [NUMBER, NUMBER, NUMBER], up.isEndpointTouch, FLAG, {
            boundary: () => [[1, 1e-6], [1000, 1e-9]].flatMap(([length, gap]) =>
                [...around(gap), ...around(gap).map(touch => 1 - touch)].map(t => [t, length, FLOOR]))
                .concat([[0, 1, FLOOR], [1, 1, FLOOR], [0.5, 1, FLOOR]]),
        }),
        primitive('find_first_crossing', [RING, NUMBER], up.findFirstCrossing, CROSSING, {
            fused: true,
            boundary: () => [
                [BOW_TIE, FLOOR], [BOW_TIE, 0], [SQUARE, FLOOR], [[V(0, 0), V(1, 0), V(1, 1), V(1, 0)], FLOOR],
                [[V(0, 0), V(1, 0), V(0, 1)], FLOOR], [[], FLOOR],
            ],
            branches: {
                'fewer than four vertices': ([ring]) => ring.length < 4,
                'four vertices or more': ([ring]) => ring.length >= 4,
            },
        }),
    ];
}

/** `nearest_exponent`'s answer against `makeSkeletonNormalisation`, where that has a scale for it. */
function assertNormalisedBy(up, side, exponent) {
    if (exponent < -1022 || exponent > 1022) return;
    const {fromUnitScale} = up.makeSkeletonNormalisation([V(0, 0), V(side, 0)]);
    if (fromUnitScale !== 2 ** exponent) {
        throw new Error(`the normalisation of ${side} does not scale by 2^${exponent}`);
    }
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
