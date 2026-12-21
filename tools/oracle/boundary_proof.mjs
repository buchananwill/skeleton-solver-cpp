// The proof of the boundary data of an export, from its text (boundary decisions 53 and 56): the index, and every
// case file read back against a fresh gather from upstream, bit for bit. The gather itself fails unless the data
// proves its coverage. Answers with the failures; empty: proved.
import {BOUNDARY_DIRECTORY} from './data_sets.mjs';
import {formatBoundaryIndex, parseBoundaryCase, parseBoundaryIndex} from './boundary_format.mjs';
import {gatherBoundary} from './boundary_record.mjs';
import {boundaryPath} from './boundary_shapes.mjs';
import {indexFailures, matchesLive, proveDataSet} from './proof.mjs';

/** A live record in the shape the reader answers with. */
const asParsed = ({item, outcome, forSolve}) => ({vertices: item.vertices, options: item.options, outcome, forSolve});

export function proveBoundary(upstream, directory) {
    const {records, index} = gatherBoundary(upstream);
    return proveDataSet(directory, BOUNDARY_DIRECTORY, {
        index: indexFailures(formatBoundaryIndex, parseBoundaryIndex, index),
        files: records.map(record => ({
            path: boundaryPath(record.item),
            check: matchesLive(parseBoundaryCase, asParsed(record)),
        })),
    });
}
