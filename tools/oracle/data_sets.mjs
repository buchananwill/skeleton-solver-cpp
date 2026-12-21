// The data sets of an export besides the case corpus (numeric decision 29, boundary decision 53, single-loop proof
// decision 1, geometry proof decision 1): where each lies under an export's directory, and how one is written. A
// set's files are a path and a text each, and its `index.txt`.
import {writeUnder} from './corpus.mjs';

/** Where the numeric vectors lie under an export's directory, and under `tests/oracle`. */
export const NUMERIC_DIRECTORY = 'numeric';
/** Where the boundary data lies under them. */
export const BOUNDARY_DIRECTORY = 'boundary';
/** Where the single-loop solve data lies under them (single-loop proof decision 1). */
export const SOLVE_DIRECTORY = 'solve';
/** Where the geometry data lies under them (geometry proof decision 1). */
export const GEOMETRY_DIRECTORY = 'geometry';
/** Every such directory: the case proof leaves what lies under these to each set's own proof. */
export const DATA_DIRECTORIES = [NUMERIC_DIRECTORY, BOUNDARY_DIRECTORY, SOLVE_DIRECTORY, GEOMETRY_DIRECTORY];

/** The beginning of the paths under a data set's directory. */
export const dataPrefix = name => `${name}/`;

/** Writes a set's files and its index under `directory`. */
export function writeDataSet({files, index}, directory) {
    for (const {path, text} of files) writeUnder(directory, path, text);
    writeUnder(directory, 'index.txt', index);
}
