// The two operations (oracle decisions 38 to 42 and 47), and the child modes they run:
//   main.mjs export|check [upstream-root]
//   main.mjs emit <upstream-root> <directory> forward|reverse
//   main.mjs numeric <upstream-root> <directory> <window>
//   main.mjs boundary <upstream-root> <directory>
//   main.mjs solve <upstream-root> <directory>
//   main.mjs prove <upstream-root> <directory>
// An operation loads upstream in such children alone, which `runNode` starts.
import {cpSync, mkdirSync, mkdtempSync, rmSync} from 'node:fs';
import {dirname, join, resolve} from 'node:path';
import {fileURLToPath} from 'node:url';
import {writeBoundary} from './boundary_format.mjs';
import {proveBoundary} from './boundary_proof.mjs';
import {gatherBoundary} from './boundary_record.mjs';
import {casePath, gatherCases, writeUnder} from './corpus.mjs';
import {BOUNDARY_DIRECTORY, NUMERIC_DIRECTORY, SOLVE_DIRECTORY} from './data_sets.mjs';
import {formatCase, formatIndex, formatNumbers, formatTrace} from './format_writer.mjs';
import {gatherNumericGroups} from './numeric_corpus.mjs';
import {writeNumeric} from './numeric_format.mjs';
import {JITLESS_WINDOW, THRESHOLD_WINDOW} from './numeric_thresholds.mjs';
import {UPSTREAM_COMMIT} from './pins.mjs';
import {NO_GOLDENS, assertNoGoldens, compareTrees, proveExport, proveNumeric, readIndex} from './proof.mjs';
import {gatherSolve} from './solve_data.mjs';
import {writeSolve} from './solve_format.mjs';
import {proveSolveData} from './solve_proof.mjs';
import {recordCase} from './solve_record.mjs';
import {
    DEFAULT_UPSTREAM, REPOSITORY, assertCheckoutUnchanged, checkoutRefusal, readCheckoutState, readPinnedSources,
} from './upstream_checkout.mjs';
import {loadUpstream, runNode} from './upstream_modules.mjs';

const SCRIPT = fileURLToPath(import.meta.url);
const TEST = join(dirname(SCRIPT), 'oracle.test.mjs');
const CORPUS = join(REPOSITORY, 'tests', 'oracle');
const USAGE = 'usage: main.mjs export|check [upstream-root]';
/** The case list in each order `emit` takes (decision 40). */
const ORDERS = {forward: cases => cases, reverse: cases => cases.toReversed()};

/** Refuses the checkout before anything of it is loaded (decision 1). */
function assertPinnedCheckout(root) {
    const refusal = checkoutRefusal(root, UPSTREAM_COMMIT);
    if (refusal !== null) throw new Error(`upstream refused: ${refusal} (${root})`);
}

function openUpstream(root) {
    assertPinnedCheckout(root);
    const sources = readPinnedSources(root, UPSTREAM_COMMIT);
    return {sources, upstream: loadUpstream(root, sources)};
}

function assertNoFailures(what, failures) {
    if (failures.length > 0) throw new Error(`${what} failed:\n${failures.join('\n')}`);
}

/** The ulps of a window argument, which is a whole number of one or more. */
function ulpsOf(text) {
    if (!/^[1-9][0-9]*$/.test(text) || !Number.isSafeInteger(Number(text))) {
        throw new Error(`not a window in ulps: '${text}'`);
    }
    return Number(text);
}

/** The numeric vectors alone, which a child under another mode of Node writes. */
function emitNumeric(root, directory, window) {
    const {upstream} = openUpstream(root);
    writeNumeric(gatherNumericGroups(upstream, ulpsOf(window)), directory);
}

/** The boundary data alone, which fails unless it proves its coverage (boundary decision 56). */
function emitBoundary(root, directory) {
    const {upstream} = openUpstream(root);
    writeBoundary(gatherBoundary(upstream), join(directory, BOUNDARY_DIRECTORY));
}

/** The solve data alone, which a child under another mode of Node writes. */
function emitSolve(root, directory) {
    const {upstream} = openUpstream(root);
    writeSolve(gatherSolve(upstream), join(directory, SOLVE_DIRECTORY));
}

/**
 * Solves every case and writes the export, in list order or its reverse, the numeric vectors, the boundary data and the
 * solve data.
 */
function emit(root, directory, order) {
    if (!Object.hasOwn(ORDERS, order)) throw new Error(`no order '${order}': forward or reverse`);
    const {upstream} = openUpstream(root);
    const cases = gatherCases(upstream);
    for (const item of ORDERS[order](cases)) {
        const record = recordCase(upstream, item);
        writeUnder(directory, casePath(item, 'case'), formatCase(record));
        const trace = formatTrace(record);
        if (trace !== null) writeUnder(directory, casePath(item, 'trace'), trace);
    }
    writeUnder(directory, 'index.txt', formatIndex(cases));
    writeUnder(directory, 'numbers.txt', formatNumbers());
    writeNumeric(gatherNumericGroups(upstream, THRESHOLD_WINDOW), join(directory, NUMERIC_DIRECTORY));
    writeBoundary(gatherBoundary(upstream), join(directory, BOUNDARY_DIRECTORY));
    writeSolve(gatherSolve(upstream), join(directory, SOLVE_DIRECTORY));
}

function prove(root, directory) {
    const {sources, upstream} = openUpstream(root);
    assertNoFailures('the proof', [
        ...proveExport(upstream, sources, directory),
        ...proveNumeric(upstream, directory, THRESHOLD_WINDOW),
        ...proveBoundary(upstream, directory),
        ...proveSolveData(upstream, directory),
    ]);
    console.log(`proved ${readIndex(directory).length} cases`);
}

/** Two exports, their determinism, every proof of the first and every detector. Answers with the first. */
function proveFreshExport(root, scratch) {
    const first = join(scratch, 'first');
    const second = join(scratch, 'second');
    runNode([SCRIPT, 'emit', root, first, 'forward']);
    runNode([SCRIPT, 'emit', root, second, 'reverse']);
    assertNoFailures('determinism', compareTrees(first, second).failures);
    // The numeric vectors, the boundary data and the solve data are the same bytes under `--jitless` (numeric decision
    // 33); they hold no golden.
    const jitlessNumeric = join(scratch, 'jitless-numeric');
    runNode(['--jitless', SCRIPT, 'numeric', root, jitlessNumeric, String(JITLESS_WINDOW)]);
    const jitlessBoundary = join(scratch, 'jitless-boundary');
    runNode(['--jitless', SCRIPT, 'boundary', root, jitlessBoundary]);
    const jitlessSolve = join(scratch, 'jitless-solve');
    runNode(['--jitless', SCRIPT, 'solve', root, jitlessSolve]);
    assertNoFailures('determinism under --jitless', [
        ...compareTrees(join(first, NUMERIC_DIRECTORY), jitlessNumeric, NO_GOLDENS).failures,
        ...compareTrees(join(first, BOUNDARY_DIRECTORY), join(jitlessBoundary, BOUNDARY_DIRECTORY), NO_GOLDENS)
            .failures,
        ...compareTrees(join(first, SOLVE_DIRECTORY), join(jitlessSolve, SOLVE_DIRECTORY), NO_GOLDENS).failures,
    ]);
    runNode([SCRIPT, 'prove', root, first]);
    // Each detector fires on a plant before any success is reported (decision 42).
    runNode([TEST, root, first]);
    return first;
}

function replaceCorpus(fresh) {
    rmSync(CORPUS, {recursive: true, force: true});
    cpSync(fresh, CORPUS, {recursive: true});
}

function checkCorpus(fresh) {
    const {failures, reports} = compareTrees(fresh, CORPUS);
    for (const report of reports) console.log(`golden ${report}`);
    assertNoFailures('the comparison with tests/oracle', failures);
}

/** A scratch directory under this repository's ignored `Saved/` (decision 40). */
function makeScratch() {
    const saved = join(REPOSITORY, 'Saved');
    mkdirSync(saved, {recursive: true});
    return mkdtempSync(join(saved, 'oracle-'));
}

/** An operation: what must hold before it exports, and what it does with a proved export. */
function operation(name, precondition, conclude) {
    return (givenRoot = DEFAULT_UPSTREAM) => {
        const root = resolve(givenRoot);
        assertPinnedCheckout(root);
        precondition();
        const before = readCheckoutState(root);
        // A failed operation leaves its scratch directory to be read.
        const scratch = makeScratch();
        console.log(`oracle ${name}: scratch ${scratch}`);
        const fresh = proveFreshExport(root, scratch);
        assertCheckoutUnchanged(root, before);
        conclude(fresh);
        rmSync(scratch, {recursive: true, force: true});
        console.log(`oracle ${name}: passed`);
    };
}

/** Every mode, with the fewest and the most arguments it takes. */
const MODES = {
    export: {fewest: 0, most: 1, run: operation('export', () => assertNoGoldens(CORPUS), replaceCorpus)},
    check: {fewest: 0, most: 1, run: operation('check', () => {}, checkCorpus)},
    emit: {fewest: 3, most: 3, run: emit},
    numeric: {fewest: 3, most: 3, run: emitNumeric},
    boundary: {fewest: 2, most: 2, run: emitBoundary},
    solve: {fewest: 2, most: 2, run: emitSolve},
    prove: {fewest: 2, most: 2, run: prove},
};

function main([name, ...args]) {
    const mode = Object.hasOwn(MODES, name) ? MODES[name] : undefined;
    if (mode !== undefined && args.length >= mode.fewest && args.length <= mode.most) {
        mode.run(...args);
    } else {
        console.error(USAGE);
        process.exitCode = 2;
    }
}

main(process.argv.slice(2));
