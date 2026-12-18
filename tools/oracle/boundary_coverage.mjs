// The export fails unless the boundary data proves itself (boundary decision 56). Every fact here is read off the
// records, which hold what upstream answered; none is a condition of upstream's restated.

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
const CONFLICT_KINDS = ['self-crossing', 'degenerate-hole', 'crossing', 'contact', 'hole-outside-outline',
    'hole-inside-hole'];
/** The extreme-extent issue's three squares, which decision 44 refuses as `extent_out_of_range`. */
const ISSUE_SQUARES = ['issue_half_side_4_4e307', 'issue_half_side_1e308', 'issue_side_1e_310'];
const EXTENT_KIND = 'extent-out-of-range';

const loopForm = loop => loop === undefined ? 'none' : loop === 0 ? 'outline' : 'hole';
const formOf = ({kind, loop, index}) => `${kind} ${loopForm(loop)}${index === undefined ? '' : ' with an index'}`;

function refusalGaps(records) {
    const seen = new Set(records.flatMap(({outcome}) => 'refusal' in outcome ? [formOf(outcome.refusal)] : []));
    return Object.entries(REFUSAL_KINDS).flatMap(([kind, {loops, index}]) => loops
        .map(loop => `${kind} ${loop}${index ? ' with an index' : ''}`)
        .filter(form => !seen.has(form))
        .map(form => `no refusal ${form}`));
}

/** The kinds of loop, `outline` or `hole`, that some prepared case reversed. */
const reversedLoops = records => records.flatMap(({outcome}) => 'prepared' in outcome
    ? outcome.prepared.loopMaps.flatMap(({reversed}, k) => reversed ? [loopForm(k)] : [])
    : []);

function extentGaps(records) {
    const row = name => records.find(({item}) => item.family === 'extent' && item.name === name);
    const issue = ISSUE_SQUARES.filter(name => row(name)?.outcome.refusal?.kind !== EXTENT_KIND)
        .map(name => `${name} is not refused as ${EXTENT_KIND}`);
    const flagged = records.filter(({flagged: set}) => set);
    const unrefused = flagged.filter(({item, outcome, coincident}) => item.family === 'extent'
        && !coincident && outcome.refusal?.kind !== EXTENT_KIND);
    const wrongKind = unrefused.map(({item}) => `${item.name} sets degenerate_extent and is not refused`);
    const zero = row('zero_side_four_points');
    const crossing = row('beside_a_holed_crossing');
    return [
        ...issue,
        ...wrongKind,
        ...(flagged.length === 0 ? ['no case sets degenerate_extent'] : []),
        ...(zero?.flagged && zero.coincident && 'prepared' in zero.outcome
            ? [] : ['the zero side is not prepared and flagged']),
        ...(crossing?.outcome.refusal?.kind === 'loop-conflict'
            ? [] : ['the crossing beside an extent is not the refusal']),
    ];
}

/** Throws, naming each gap, unless the records between them hold every fact of decision 56. */
export function assertBoundaryCoverage(records) {
    const conflicts = new Set(records.flatMap(record => record.conflicts));
    const reversed = reversedLoops(records);
    const gaps = [
        ...refusalGaps(records),
        ...CONFLICT_KINDS.filter(kind => !conflicts.has(kind)).map(kind => `findLoopConflict never gave ${kind}`),
        ...['outline', 'hole'].filter(form => !reversed.includes(form)).map(form => `no ${form} is reversed`),
        ...(records.some(({forSolve}) => forSolve?.pinnedUnderFloorCount > 0) ? [] : ['no pinned vertex survives']),
        ...extentGaps(records),
    ];
    if (gaps.length > 0) throw new Error(`the boundary data does not prove itself:\n${gaps.join('\n')}`);
}
