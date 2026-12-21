// The proof of the geometry data of an export, from its text (geometry proof decisions 1, 3 and 6): the index, and
// every case file and exhibit graph read back against a fresh gather from upstream, bit for bit; decision 3's counts,
// held here apart from the case list; and the branches that decision 6 requires. Answers with the failures; empty:
// proved.
import {parseCase} from './format_reader.mjs';
import {GEOMETRY_DIRECTORY} from './data_sets.mjs';
import {findBranchGaps} from './geometry_branches.mjs';
import {formatGeometryIndex, geometryFile} from './geometry_format.mjs';
import {parseGeometryCase, parseGeometryIndex} from './geometry_read.mjs';
import {asParsed, indexFailures, matchesLive, proveDataSet} from './proof.mjs';

/** Decision 3's counts of the completely solved roster cases of each suite, and of the cases of each kind. */
const ROSTER_SUITE_COUNTS = {single: 59, weighted: 10, holed: 21};
const KIND_COUNTS = {
    roster: Object.values(ROSTER_SUITE_COUNTS).reduce((total, count) => total + count),
    sweep: 941,
    incomplete: 38,
    exhibit: 5,
};

/** The record in the shape the reader answers with: what the file holds of it. */
const asParsedGeometry = ({nodeOffsets, maxOffset, projections, strips}) =>
    ({nodeOffsets, maxOffset, projections, strips});

export function countFailures(records) {
    const failures = (counts, matches, said) => Object.entries(counts).flatMap(([name, count]) => {
        const found = records.filter(record => matches(record, name)).length;
        return found === count ? [] : [`geometry data: ${said(found, name)}, not ${count}`];
    });
    return [
        ...failures(KIND_COUNTS, ({kind}, name) => kind === name, (found, name) => `${found} ${name} cases`),
        ...failures(ROSTER_SUITE_COUNTS, ({kind, item}, name) => kind === 'roster' && item.suite === name,
            (found, name) => `${found} complete cases of ${name}`),
    ];
}

/** The index and every file of `gathered` read back against it, and that the directory holds those files alone. */
export function proveGeometryFiles({records, exhibitRecords, index}, directory) {
    const files = [
        ...records.map(record => ({
            path: geometryFile(record.item),
            check: matchesLive(parseGeometryCase, asParsedGeometry(record)),
        })),
        ...exhibitRecords.map(record => ({
            path: geometryFile(record.item, 'case'),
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
