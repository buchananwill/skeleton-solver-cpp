// The export fails unless the boundary data proves itself (boundary decision 56). Every fact here is read off the
// records, which hold what upstream answered and was seen to do.
import {EXTENT_REFUSAL, AS_GIVEN_DEGENERATE_HOLE, PINNED_UNDER_FLOOR} from './boundary_probe.mjs';
import {EXTENT_ROWS, NEAR_CONTACT_PREFIX, STAIRCASE_ROW} from './boundary_families_geometry.mjs';
import {RATIO_FLOORS, TURN_BAR_PREFIX, ratioRowName} from './boundary_families_input.mjs';

/** Decision 6's kinds that the library ports, and the places each admits: a loop (outline or hole) and an index. */
const REFUSAL_KINDS = {
    'too-few-vertices': {loops: ['outline', 'hole'], index: false},
    'non-finite-vertex': {loops: ['outline', 'hole'], index: true},
    'weight-count': {loops: ['outline', 'hole'], index: false},
    'weight-not-finite-positive': {loops: ['outline', 'hole'], index: true},
    'weight-ratio': {loops: ['none'], index: false},
    'weight-change-without-corner': {loops: ['outline', 'hole'], index: true},
    'mis-wound-loop': {loops: ['outline', 'hole'], index: false},
    'loop-conflict': {loops: ['outline', 'hole'], index: false},
};
/** What `prepareBoundary` is seen to do besides refuse: the six conflict kinds, and the two other facts. */
const OBSERVED_FACTS = ['self-crossing', 'degenerate-hole', 'crossing', 'contact', 'hole-outside-outline',
    'hole-inside-hole', AS_GIVEN_DEGENERATE_HOLE, PINNED_UNDER_FLOOR];
/** The rows the extent family places by name (decision 55): refused as the extent kind, or prepared and not set. */
const EXTENT_REFUSED_ROWS = [EXTENT_ROWS.issueNarrow, EXTENT_ROWS.issueInfinite, EXTENT_ROWS.issueSubnormal,
    EXTENT_ROWS.firstFlagged];
const EXTENT_PREPARED_ROWS = [EXTENT_ROWS.ceiling, EXTENT_ROWS.belowFirstFlagged];
const ZERO_SIDE_ROWS = [EXTENT_ROWS.zeroFour, EXTENT_ROWS.zeroThree];

const loopForm = loop => loop === undefined ? 'none' : loop === 0 ? 'outline' : 'hole';
/** One spelling of a refusal's form: its kind, the word for its loop, and whether it carries an index. */
const refusalForm = (kind, loopWord, indexed) => `${kind} ${loopWord}${indexed ? ' with an index' : ''}`;

function refusalGaps(records) {
    const seen = new Set(records.flatMap(({outcome}) => 'refusal' in outcome
        ? [refusalForm(outcome.refusal.kind, loopForm(outcome.refusal.loop), outcome.refusal.index !== undefined)]
        : []));
    return Object.entries(REFUSAL_KINDS).flatMap(([kind, {loops, index}]) => loops
        .map(loop => refusalForm(kind, loop, index))
        .filter(form => !seen.has(form))
        .map(form => `no refusal ${form}`));
}

/** The kinds of loop, `outline` or `hole`, that some prepared case reversed. */
const reversedLoops = records => records.flatMap(({outcome}) => 'prepared' in outcome
    ? outcome.prepared.loopMaps.flatMap(({reversed}, k) => reversed ? [loopForm(k)] : [])
    : []);

const rowNamed = (records, family, name) => records.find(({item}) => item.family === family && item.name === name);

/** What a record's outcome comes to, for comparing two rows: a refusal's kind, or what a prepared boundary says. */
function signatureOf({outcome}) {
    if ('refusal' in outcome) return `refused ${outcome.refusal.kind}`;
    const {outline, normalisation} = outcome.prepared;
    return `prepared ${outline?.join(',') ?? '-'} ${normalisation.degenerateExtent}`;
}

/** The facts of the extent rows, each read by the row's name, not from the flag the record's outcome was built on. */
function extentGaps(records) {
    const row = name => rowNamed(records, 'extent', name);
    const gaps = [];
    for (const name of EXTENT_REFUSED_ROWS) {
        if (row(name)?.outcome.refusal?.kind !== EXTENT_REFUSAL.kind) {
            gaps.push(`${name} is not refused as ${EXTENT_REFUSAL.kind}`);
        }
    }
    for (const name of EXTENT_PREPARED_ROWS) {
        const found = row(name);
        if (found === undefined || !('prepared' in found.outcome) || found.flagged) {
            gaps.push(`${name} is not prepared with degenerate_extent clear`);
        }
    }
    for (const name of ZERO_SIDE_ROWS) {
        const found = row(name);
        if (!(found?.flagged && found.coincident && 'prepared' in found.outcome)) {
            gaps.push(`${name} is not prepared and flagged`);
        }
    }
    if (row(EXTENT_ROWS.besideCrossing)?.outcome.refusal?.kind !== 'loop-conflict') {
        gaps.push('the crossing beside an extent is not the refusal');
    }
    const unrefused = records.filter(({flagged, coincident, outcome}) =>
        flagged && !coincident && outcome.refusal?.kind !== EXTENT_REFUSAL.kind);
    return [...gaps, ...unrefused.map(({item}) => `${item.name} sets degenerate_extent and is not refused`)];
}

/**
 * The rows either side of each threshold the families found by bisection (safety: the bisection assumes one switch):
 * the two ulps below behave alike, and the threshold behaves otherwise.
 */
function thresholdGaps(records) {
    const triples = [
        ['weight_door', TURN_BAR_PREFIX],
        ['outline_rules', NEAR_CONTACT_PREFIX],
    ].map(([family, prefix]) => [family, ['below_2', 'below_1', 'at'].map(place => `${prefix}${place}`)]);
    const bounds = RATIO_FLOORS.map(([word]) =>
        ['weight_door', [ratioRowName(word, 'below'), ratioRowName(word, 'above')]]);
    const extents = [['extent', [EXTENT_ROWS.belowFirstFlagged, EXTENT_ROWS.firstFlagged]]];
    const signatures = (family, names) => names.map(name => {
        const found = rowNamed(records, family, name);
        return found === undefined ? undefined : signatureOf(found);
    });
    const missing = [...triples, ...bounds, ...extents].flatMap(([family, names]) => signatures(family, names)
        .flatMap((signature, i) => signature === undefined ? [`no ${family} row ${names[i]}`] : []));
    const alike = triples.flatMap(([family, names]) => {
        const [first, second, at] = signatures(family, names);
        return first === second && second !== at ? [] : [`${names.join(', ')}: not alike below and unlike at`];
    });
    const unlike = [...bounds, ...extents].flatMap(([family, names]) => {
        const [first, second] = signatures(family, names);
        return first !== second ? [] : [`${names.join(', ')}: the rows do not differ`];
    });
    return [...missing, ...(missing.length === 0 ? [...alike, ...unlike] : [])];
}

/** The staircase keeps every vertex: upstream's own report of removing none says each lies above the floor. */
function staircaseGaps(records) {
    const found = rowNamed(records, 'canonicalisation', STAIRCASE_ROW);
    const kept = found !== undefined && 'prepared' in found.outcome && found.forSolve?.removedCount === 0
        && found.outcome.prepared.vertices.length === found.item.vertices.length;
    return kept ? [] : [`${STAIRCASE_ROW} does not keep every vertex`];
}

/** Throws, naming each gap, unless the records between them hold every fact of decision 56. */
export function assertBoundaryCoverage(records) {
    const observed = new Set(records.flatMap(record => record.observed));
    const reversed = reversedLoops(records);
    const gaps = [
        ...refusalGaps(records),
        ...OBSERVED_FACTS.filter(fact => !observed.has(fact)).map(fact => `upstream was never seen to give ${fact}`),
        ...['outline', 'hole'].filter(form => !reversed.includes(form)).map(form => `no ${form} is reversed`),
        ...extentGaps(records),
        ...thresholdGaps(records),
        ...staircaseGaps(records),
    ];
    if (gaps.length > 0) throw new Error(`the boundary data does not prove itself:\n${gaps.join('\n')}`);
}
