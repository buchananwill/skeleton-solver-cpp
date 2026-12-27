// The holed inputs that the corpus lacks (holed proof decisions 2 and 3). Each entry is `[name, outline, options]`,
// the holes and weights in `options`. The exhibits are their issue notes' own numbers, written out. The specimens are
// upstream's holed tests' own: a rectangle is its test's `outlineRect` or `holeRect` of the same four numbers, and the
// six moved specimens are computed by the test's own expressions under the pinned runtime (SSC.D328, question 3).
import {caseOf, clockwiseBox, holeOf, ring, widdershinsBox} from './boundary_shapes.mjs';

/** Options of holes, each `[vertices]` or `[vertices, weights]`, and of the outline's weights where it has them. */
const holedOptions = (holes, weights) => ({
    ...weights === undefined ? {} : {weights},
    holes: holes.map(([vertices, holeWeights]) => holeOf(vertices, holeWeights)),
});

/** Seed 10 of `ISSUE-straight-bisector-collinear-walls`: two holes in an outline with two wings. */
const SEED_10 = [
    ring([
        [1500, 400], [900, 400], [900, 0], [100, 0], [100, 1800], [1500, 1800], [1500, 1600], [2300, 1600],
        [2300, 500], [1500, 500],
    ]),
    holedOptions([
        [ring([[500, 700], [1100, 700], [1100, 1300], [500, 1300]])],
        [ring([[1500, 800], [1700, 800], [1700, 1200], [1500, 1200]])],
    ]),
];

/** Three holes in a row, of the same note. */
const THREE_HOLES_IN_A_ROW = [
    ring([[0, 0], [0, 250], [950, 250], [950, 0]]),
    holedOptions([
        [ring([[100, 100], [300, 100], [300, 200], [100, 200]])],
        [ring([[400, 100], [650, 100], [650, 200], [400, 200]])],
        [ring([[750, 100], [850, 100], [850, 200], [750, 200]])],
    ]),
];

/** Grid draw uniform-1-129, of the same note. */
const GRID_129 = [
    ring([[0, 0], [0, 1300], [900, 1300], [900, 500], [1100, 500], [1100, 200], [900, 200], [900, 0]]),
    holedOptions([
        [ring([[100, 200], [600, 200], [600, 500], [100, 500]])],
        [ring([[350, 650], [600, 650], [600, 750], [350, 750]])],
    ]),
];

/** K2, three holes in a turned rectangle, of the same note. */
const K2 = [
    ring([
        [-778.2175857176126, -390.7012999936986], [-1333.2755067593791, 185.41561894619156],
        [-829.1732026869752, 671.0912998577373], [-274.1152816452086, 94.97438091784716],
    ]),
    holedOptions([
        [ring([
            [-559.5413663778883, -41.157724605329065], [-698.30584663833, 102.87150512964348],
            [-914.3496912407887, -105.27521526101901], [-775.585210980347, -249.30444499599156],
        ])],
        [ring([
            [-981.0995566337441, 108.13625460417438], [-1050.481796763965, 180.15086947166066],
            [-1122.4964116314513, 110.7686293414398], [-1053.1141715012304, 38.75401447395353],
        ])],
        [ring([
            [-765.0557120312853, 316.2829749948369], [-903.8201922917269, 460.3122047298094],
            [-975.8348071592131, 390.9299645995886], [-837.0703268987716, 246.90073486461603],
        ])],
    ]),
];

/** K2's rotated sibling, two holes turned by 1.4643 rad about the origin, of the same note. */
const K2_ROTATED = [
    ring([
        [0, 0], [-397.7338494803327, 42.518054724505326], [-302.0682263501957, 937.419216055254],
        [95.66562313013699, 894.9011613307487],
    ]),
    holedOptions([
        [ring([
            [-46.28589396445152, 507.79682553154225], [-35.656380283325184, 607.2302879016254],
            [-135.08984265340837, 617.8598015827517], [-145.7193563345347, 518.4263392126686],
        ])],
        [ring([
            [-78.17443500783051, 209.49643842129268], [-67.54492132670418, 308.92990079137587],
            [-166.97838369678735, 319.55941447250217], [-177.6078973779137, 220.125952102419],
        ])],
    ]),
];

/** Fuzz 199 of `ISSUE-weighted-split-missed`. */
const FUZZ_199 = [
    ring([
        [4.644951381349675, -6.755622066955957], [-4.676706086567728, -1.8051107689625472],
        [-5.856314077244432, 4.453583238847551], [-7.110811353116291, 6.3960198401196955],
        [-4.502168286839199, 5.304885333975109],
    ]),
    holedOptions([[
        ring([
            [-2.3583155490914054, -0.9530021836380875], [-3.4866321902198325, -0.4669003737703935],
            [-4.160980778008071, -1.220304781069897], [-2.7476422531883373, -1.851482057156852],
            [-2.1273971586308535, -1.3570563212188393],
        ]),
        [1.3717782009392976, 0.8257213525474071, 0.9963533831760287, 1.449862015619874, 0.7138404082506895],
    ]]),
];

/** Fuzz 800 of the same note. */
const FUZZ_800 = [
    ring([
        [-6.602335913977526, -6.668006139997473], [-3.9093524745943293, -3.878506030517579],
        [-2.9418017942056904, 7.4402662313086765], [7.43598864339516, 4.6463272407510114],
        [8.884075923577859, 0.19246328079157604],
    ]),
    holedOptions([[
        ring([
            [0.2036690305547324, 1.9084273014829778], [0.46946680657551365, 2.3683546680153773],
            [-1.1255716930776942, 2.8056253542568053], [-1.4397061894934629, 2.8790860196263273],
            [0.26703867470469356, 1.4037669775484787],
        ]),
        [0.9728379851207136, 1.2841023184359073, 1.1056124160066247, 0.8931953536346554, 1.1638014920055866],
    ]]),
];

/** Fuzz 139 of the same note. */
const FUZZ_139 = [
    ring([
        [7.77980530363758, -4.37250839351537], [-2.0839613812627804, -9.418724644114338],
        [-4.0776719242663475, -5.033886572358891], [-5.669201715626355, -1.0269455579234053],
        [-7.625427329999916, 0.8879481266712327], [-7.972155331377354, 2.062775843180972],
        [-6.117117137536095, 5.299566350670847], [8.60694939356697, 0.5832995238042615],
    ]),
    holedOptions([
        [
            ring([
                [-5.510333638428296, 2.958206949707184], [-5.57826028224894, 3.1355792519887378],
                [-5.718861317723843, 3.0875843365772186], [-6.085686817520632, 3.0113902513344666],
                [-6.1481470210383, 2.78184923994022],
            ]),
            [0.9488593719899654, 1.1206445002928376, 0.7394697891548275, 0.8585677253082394, 0.997987462207675],
        ],
        [
            ring([
                [-0.8471440851927066, -5.228484662841618], [-1.885711451656845, -4.2538578999393515],
                [-2.271765642524117, -4.353280087751914], [-3.4228926739023375, -4.480785690271183],
                [-3.313875482078866, -5.135688543205228], [-1.6332965112443547, -7.112023584187958],
            ]),
            [
                1.3525788301602006, 1.3293772913515567, 1.3454960988834501, 0.869056830741465, 1.0938364401459695,
                0.8600298138335347,
            ],
        ],
    ]),
];

/** Grid draw uniform-1-523 of `ISSUE-three-run-vertex-event-refused`. */
const GRID_523 = [
    ring([[0, 0], [0, 700], [1350, 700], [1350, 650], [1700, 650], [1700, 450], [1350, 450], [1350, 0]]),
    holedOptions([
        [ring([[900, 300], [1150, 300], [1150, 450], [900, 450]])],
        [ring([[150, 200], [550, 200], [550, 600], [150, 600]])],
    ]),
];

/** Grid draw uniform-1-1977 of the same note. */
const GRID_1977 = [
    ring([[0, 0], [0, 1000], [1750, 1000], [1750, 900], [2000, 900], [2000, 700], [1750, 700], [1750, 0]]),
    holedOptions([
        [ring([[1050, 500], [1550, 500], [1550, 700], [1050, 700]])],
        [ring([[100, 450], [250, 450], [250, 700], [100, 700]])],
    ]),
];

const named = (name, [outline, options]) => [name, outline, options];

/** The holed exhibits of three issue notes, in proof decision 2's order. */
export const HOLED_EXHIBITS = [
    named('seed_10', SEED_10),
    named('three_holes_in_a_row', THREE_HOLES_IN_A_ROW),
    named('grid_129', GRID_129),
    named('k2', K2),
    named('k2_rotated', K2_ROTATED),
    named('fuzz_199', FUZZ_199),
    named('fuzz_800', FUZZ_800),
    named('fuzz_139', FUZZ_139),
    named('grid_523', GRID_523),
    named('grid_1977', GRID_1977),
];

/** E′ of `holed-flat-and-third-front.test.ts`: two holes, every gap 3. */
const E_PRIME = [
    clockwiseBox(0, 0, 21, 10),
    holedOptions([[widdershinsBox(3, 3, 9, 7)], [widdershinsBox(12, 3, 18, 7)]]),
];

/** E′w of the same test: E′ with both hole bottoms of weight 2. */
const WEIGHTED_HOLE = [2, 1, 1, 1];
const E_PRIME_W = [
    clockwiseBox(0, 0, 21, 10),
    holedOptions([[widdershinsBox(3, 4.5, 9, 7), WEIGHTED_HOLE], [widdershinsBox(12, 4.5, 18, 7), WEIGHTED_HOLE]]),
];

/** 2h-int-1 of the same test: two holes with collinear tops. */
const TWO_H_INT_1 = [
    clockwiseBox(0, 0, 9, 11), holedOptions([[widdershinsBox(6, 8, 7, 9)], [widdershinsBox(3, 8, 5, 9)]]),
];

/** 2h-int-1w of the same test: 2h-int-1 with both hole tops of weight 2. */
const TOP_WEIGHTED = [1, 1, 2, 1];
const TWO_H_INT_1W = [
    clockwiseBox(0, 0, 9, 12),
    holedOptions([[widdershinsBox(6, 8, 7, 9), TOP_WEIGHTED], [widdershinsBox(3, 8, 5, 9), TOP_WEIGHTED]]),
];

/** The weighted facing-band specimen of the same test, and its asymmetric variant. */
const BAND_OUTLINE_WEIGHTS = [1, 1, 1, 2];
const BAND_HOLE_1 = ring([[70, 60], [190, 110], [190, 150]]);
const FACING_BAND = [
    clockwiseBox(-300, 0, 300, 300),
    holedOptions([[BAND_HOLE_1], [ring([[-70, 60], [-190, 150], [-190, 110]])]], BAND_OUTLINE_WEIGHTS),
];
const FACING_BAND_ASYMMETRIC = [
    clockwiseBox(-300, 0, 300, 300),
    holedOptions([[BAND_HOLE_1], [ring([[-26, 38], [-146, 198], [-146, 73]])]], BAND_OUTLINE_WEIGHTS),
];

/** The issue note's other three fuzz cases, of the same test. */
const TWO_H_INT_86 = [
    clockwiseBox(0, 0, 19, 19), holedOptions([[widdershinsBox(15, 11, 16, 13)], [widdershinsBox(3, 14, 16, 15)]]),
];
const TWO_H_INT_144 = [
    clockwiseBox(0, 0, 27, 10), holedOptions([[widdershinsBox(18, 2, 19, 5)], [widdershinsBox(4, 2, 17, 6)]]),
];
const TWO_H_INT_371 = [
    clockwiseBox(0, 0, 27, 17), holedOptions([[widdershinsBox(8, 3, 20, 14)], [widdershinsBox(22, 9, 23, 14)]]),
];

/** 2h-int-113 of `holed-simultaneous-rings.test.ts`: two holes with collinear left walls. */
const TWO_H_INT_113 = [
    clockwiseBox(0, 0, 8, 14), holedOptions([[widdershinsBox(4, 6, 5, 8)], [widdershinsBox(4, 12, 7, 13)]]),
];

/** Scan 2072 of `holed-guard.test.ts` at `6ae0121`: a weighted holed solve with two edges backwards in time. */
const SCAN_2072 = [
    ring([
        [7.108288621672421, 1.9453672571314689], [3.2915024262672876, -7.079706980319254],
        [-5.750244261190172, -6.890872860257991], [-6.727647993080648, 2.79872335599528],
        [1.2218056626068836, 6.582437114527187],
    ]),
    holedOptions([[
        ring([
            [1.593180589992278, 1.0207679519623813], [-0.007938227433104295, 2.2532808145157928],
            [-1.8772115713200899, 1.7036353763071446], [-1.173400201958462, -0.23584290899523874],
            [0.2416304089946294, 0.001883064593767303],
        ]),
        [0.9095952033996582, 1.3304032325744628, 0.7432049751281737, 1.4137902498245238, 0.7137252807617187],
    ]], [1.4381210565567017, 0.8658320426940918, 0.7224257707595825, 1.414079138636589, 1.1219491004943847]),
];

/** The test's translation by (1/3, 1/7), written as its `translated` adds an offset. */
const TRANSLATION = {x: 1 / 3, y: 1 / 7};
const translate = v => ({x: v.x + TRANSLATION.x, y: v.y + TRANSLATION.y});

/** The test's turn by √2 rad and move, written as its `turnAndMove`. */
const THETA = Math.SQRT2;
const OFFSET = {x: 271.8281828, y: -314.1592654};
const turnAndMove = v => ({
    x: Math.cos(THETA) * v.x - Math.sin(THETA) * v.y + OFFSET.x,
    y: Math.sin(THETA) * v.x + Math.cos(THETA) * v.y + OFFSET.y,
});

/** A specimen under a rigid motion, as the test's `moved` makes it: every loop moved, every weight kept. */
const moved = ([outline, options], motion) => [
    outline.map(motion),
    {...options, holes: options.holes.map(hole => ({...hole, vertices: hole.vertices.map(motion)}))},
];

/** Upstream's flat-ring, third-front, simultaneous-ring and guard specimens, in proof decision 2's order. */
export const HOLED_SPECIMENS = [
    named('e_prime', E_PRIME),
    named('e_prime_translated', moved(E_PRIME, translate)),
    named('e_prime_turned', moved(E_PRIME, turnAndMove)),
    named('e_prime_w', E_PRIME_W),
    named('facing_band', FACING_BAND),
    named('facing_band_asymmetric', FACING_BAND_ASYMMETRIC),
    named('two_h_int_1', TWO_H_INT_1),
    named('two_h_int_1_translated', moved(TWO_H_INT_1, translate)),
    named('two_h_int_1_turned', moved(TWO_H_INT_1, turnAndMove)),
    named('two_h_int_1w', TWO_H_INT_1W),
    named('two_h_int_1w_translated', moved(TWO_H_INT_1W, translate)),
    named('two_h_int_1w_turned', moved(TWO_H_INT_1W, turnAndMove)),
    named('two_h_int_86', TWO_H_INT_86),
    named('two_h_int_144', TWO_H_INT_144),
    named('two_h_int_371', TWO_H_INT_371),
    named('two_h_int_113', TWO_H_INT_113),
    named('scan_2072', SCAN_2072),
];

const familyOf = (family, entries) => entries.map(([name, outline, options]) => caseOf(family)(name, outline, options));

/** The exhibits and the specimens as cases of their two families. */
export const gatherHoledFamilies = () => [
    ...familyOf('holed_exhibits', HOLED_EXHIBITS), ...familyOf('holed_specimens', HOLED_SPECIMENS),
];
