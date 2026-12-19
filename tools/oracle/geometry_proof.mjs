// The proof of the geometry data of an export, from its text (geometry proof decisions 1, 3 and 6): the index, and
// every case file and exhibit graph read back against a fresh gather from upstream, bit for bit; decision 3's counts,
// held here apart from the case list; and the branches that decision 6 requires. Answers with the failures; empty:
// proved.
import {parseCase} from './format_reader.mjs';
import {GEOMETRY_DIRECTORY} from './data_sets.mjs';
import {exhibitGraphPath, formatGeometryIndex, geometryPath} from './geometry_format.mjs';
import {findBranchGaps} from './geometry_gather.mjs';
import {parseGeometryCase, parseGeometryIndex} from './geometry_read.mjs';
import {asParsed, indexFailures, matchesLive, proveDataSet} from './proof.mjs';

/** Decision 3's counts of the cases of each kind, and of the completely solved roster cases of each suite. */
const KIND_COUNTS = {roster: 90, sweep: 941, incomplete: 38, exhibit: 5};
const ROSTER_SUITE_COUNTS = {single: 59, weighted: 10, holed: 21};

/** The record in the shape the reader answers with: what the file holds of it. */
const asRead = ({nodeOffsets, maxOffset, projections, strips}) => ({nodeOffsets, maxOffset, projections, strips});

export function countFailures(records) {
    const kinds = Object.entries(KIND_COUNTS).flatMap(([kind, count]) => {
        const found = records.filter(record => record.kind === kind).length;
        return found === count ? [] : [`${found} ${kind} cases, not ${count}`];
    });
    const suites = Object.entries(ROSTER_SUITE_COUNTS).flatMap(([suite, count]) => {
        const found = records.filter(({kind, item}) => kind === 'roster' && item.suite === suite).length;
        return found === count ? [] : [`${found} complete cases of ${suite}, not ${count}`];
    });
    return [...kinds, ...suites].map(failure => `geometry data: ${failure}`);
}

/** The index and every file of `gathered` read back against it, and that the directory holds those files alone. */
export function proveGeometryFiles({records, exhibitRecords, index}, directory) {
    const files = [
        ...records.map(record => ({
            path: geometryPath(record.item),
            check: matchesLive(parseGeometryCase, asRead(record)),
        })),
        ...exhibitRecords.map(record => ({
            path: exhibitGraphPath(record.item),
            check: matchesLive(parseCase, asParsed(record)),
        })),
    ];
    return proveDataSet(directory, GEOMETRY_DIRECTORY, {
        index: indexFailures(formatGeometryIndex, parseGeometryIndex, index),
        files,
    });
}

/** The files of `gathered`, its counts, and the branches of its queries. */
export function proveGeometryData(gathered, directory) {
    return [
        ...proveGeometryFiles(gathered, directory),
        ...countFailures(gathered.records),
        ...findBranchGaps(gathered.records).map(gap => `geometry data: ${gap}`),
    ];
}
