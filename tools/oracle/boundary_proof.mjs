// The proof of the boundary data of an export, from its text (boundary decisions 53 and 56): the index, and every
// case file read back against a fresh gather from upstream, bit for bit. The gather itself fails unless the data
// proves its coverage. Answers with the failures; empty: proved.
import {isDeepStrictEqual} from 'node:util';
import {
    BOUNDARY_DIRECTORY, boundaryPath, formatBoundaryIndex, parseBoundaryCase, parseBoundaryIndex,
} from './boundary_format.mjs';
import {gatherBoundary} from './boundary_record.mjs';
import {difference, fileFailures, fileSetFailures, filesUnder} from './proof.mjs';

const PREFIX = `${BOUNDARY_DIRECTORY}/`;

/** A live record in the shape the reader answers with. */
const asParsed = ({item, outcome, forSolve}) => ({vertices: item.vertices, options: item.options, outcome, forSolve});

function indexFailures(path, index) {
    return text => {
        const failures = [];
        if (text !== formatBoundaryIndex(index)) failures.push(`${path}: differs from the live gather`);
        if (!isDeepStrictEqual(parseBoundaryIndex(text), index)) failures.push(`${path}: reads back as another index`);
        return failures;
    };
}

export function proveBoundary(upstream, directory) {
    const {records, index} = gatherBoundary(upstream);
    const indexPath = `${PREFIX}index.txt`;
    const filed = ({item}) => `${PREFIX}${boundaryPath(item)}`;
    const named = new Set([indexPath, ...records.map(filed)]);
    return [
        ...fileFailures(directory, indexPath, indexFailures(indexPath, index)),
        ...records.flatMap(record => difference(directory, filed(record), parseBoundaryCase, asParsed(record))),
        ...fileSetFailures(named, new Set(filesUnder(directory).filter(path => path.startsWith(PREFIX)))),
    ];
}
