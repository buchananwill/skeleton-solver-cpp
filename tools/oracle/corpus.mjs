// The case list in upstream's roster and cell order, its names, and where its files lie (oracle decisions 9, 10, 12,
// 33 to 37).
import {mkdirSync, writeFileSync} from 'node:fs';
import {dirname, join} from 'node:path';
import {boundaryId} from './boundary_shapes.mjs';

/** Upstream's name mechanically lowered (decision 33). */
function lowered(title) {
    const text = title.replaceAll('′', '_prime');
    // A control character is refused too: it would break the index line the title ends.
    if (/[^\x20-\x7e]/.test(text)) throw new Error(`no naming rule for the title ${JSON.stringify(title)}`);
    const name = text.toLowerCase().replace(/[^a-z0-9]+/g, '_').replace(/^_|_$/g, '');
    if (name === '') throw new Error(`the title ${JSON.stringify(title)} leaves no name`);
    return name;
}

function oracleCase(suite, roster, title, vertices, options = {}) {
    return {suite, name: lowered(title), title, roster, vertices, options};
}

export function caseId({suite, name}) {
    return `${suite}_${name}`;
}

/** Where a case's file lies under an export's directory. */
export function casePath({suite, name}, extension) {
    return `cases/${suite}/${name}.${extension}`;
}

/** Writes the file at `path` under `directory`, making the directories it needs. */
export function writeUnder(directory, path, text) {
    const target = join(directory, path);
    mkdirSync(dirname(target), {recursive: true});
    writeFileSync(target, text);
}

/** Fails where two items of a list have one id, by `identify`. */
export function assertUniqueIds(items, identify) {
    const ids = new Set();
    for (const item of items) {
        const id = identify(item);
        if (ids.has(id)) throw new Error(`two cases are named ${id}`);
        ids.add(id);
    }
}

const NAME = /^[a-z0-9_]+$/;

/** Fails where a case has a family or a name that is no lower-case words, or two cases have one id. */
export function assertNamedCases(cases) {
    for (const item of cases) {
        if (!NAME.test(item.family) || !NAME.test(item.name)) {
            throw new Error(`${boundaryId(item)} is no family and name`);
        }
    }
    assertUniqueIds(cases, boundaryId);
}

export function gatherCases(upstream) {
    const {fixtures, sweep} = upstream;
    const enrolment = title => fixtures.isKnownDefectPolygon(title) ? 'known_defect' : 'clean';
    const cases = [
        ...fixtures.FULL_CORPUS.map(f => oracleCase('single', enrolment(f.name), f.name, f.vertices)),
        ...fixtures.WEIGHTED_TEST_POLYGONS.map(f =>
            oracleCase('weighted', '-', f.name, f.vertices, {weights: f.weights})),
        ...fixtures.HOLED_TEST_POLYGONS.map(f =>
            oracleCase('holed', '-', f.name, f.outline, fixtures.holedSolveOptions(f))),
        ...[...sweep.allCells(), ...sweep.holedCells()].map(cell =>
            oracleCase(`sweep_${cell.group}`, '-', cell.name, cell.vertices, cell.options)),
    ];
    assertUniqueIds(cases, caseId);
    return cases;
}
