// The two operations (oracle decisions 38 to 42 and 47), and the two child modes they run:
//   main.mjs export|check [upstream-root]
//   main.mjs emit <upstream-root> <directory> forward|reverse
//   main.mjs prove <upstream-root> <directory>
// Every process that loads upstream is such a child, started with Node's options and compile cache cleared.
import {spawnSync} from 'node:child_process';
import {cpSync, mkdirSync, mkdtempSync, rmSync, writeFileSync} from 'node:fs';
import {dirname, join, resolve} from 'node:path';
import {fileURLToPath} from 'node:url';
import {casePath, gatherCases} from './corpus.mjs';
import {formatCase, formatIndex, formatNumbers, formatTrace} from './format_writer.mjs';
import {UPSTREAM_COMMIT} from './pins.mjs';
import {compareTrees, proveExport, provePins, readGoldens} from './proof.mjs';
import {recordCase} from './solve_record.mjs';
import {checkoutRefusal, readCheckoutState, readPinnedSources} from './upstream_checkout.mjs';
import {loadUpstream} from './upstream_modules.mjs';

const SCRIPT = fileURLToPath(import.meta.url);
const TOOL = dirname(SCRIPT);
const REPOSITORY = resolve(TOOL, '..', '..');
const CORPUS = join(REPOSITORY, 'tests', 'oracle');
const DEFAULT_UPSTREAM = resolve(REPOSITORY, '..', 'procedural-geometry-ideas');
const CLEARED = new Set(['NODE_OPTIONS', 'NODE_COMPILE_CACHE']);
const USAGE = 'usage: main.mjs export|check [upstream-root]';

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

function write(directory, path, text) {
    const target = join(directory, path);
    mkdirSync(dirname(target), {recursive: true});
    writeFileSync(target, text);
}

/** Solves every case and writes the export, in list order or its reverse. */
function emit(root, directory, order) {
    const {upstream} = openUpstream(root);
    const cases = gatherCases(upstream);
    for (const item of order === 'reverse' ? cases.toReversed() : cases) {
        const record = recordCase(upstream, item);
        write(directory, casePath(item, 'case'), formatCase(record));
        const trace = formatTrace(record);
        if (trace !== null) write(directory, casePath(item, 'trace'), trace);
    }
    write(directory, 'index.txt', formatIndex(cases));
    write(directory, 'numbers.txt', formatNumbers());
}

function prove(root, directory) {
    const {sources, upstream} = openUpstream(root);
    assertNoFailures('the proof', [...proveExport(upstream, directory), ...provePins(sources, directory)]);
    console.log(`proved ${gatherCases(upstream).length} cases`);
}

function runNode(args) {
    const inherited = Object.entries(process.env).filter(([key]) => !CLEARED.has(key.toUpperCase()));
    const env = {...Object.fromEntries(inherited), NODE_DISABLE_COMPILE_CACHE: '1'};
    const {status, error} = spawnSync(process.execPath, args, {cwd: REPOSITORY, env, stdio: 'inherit'});
    if (error !== undefined) throw error;
    if (status !== 0) throw new Error(`node ${args.join(' ')}: exit status ${status}`);
}

/** Two exports, their determinism, every proof of the first and every detector. Answers with the first. */
function proveFreshExport(root, scratch) {
    const first = join(scratch, 'first');
    const second = join(scratch, 'second');
    runNode([SCRIPT, 'emit', root, first, 'forward']);
    runNode([SCRIPT, 'emit', root, second, 'reverse']);
    assertNoFailures('determinism', compareTrees(first, second).failures);
    runNode([SCRIPT, 'prove', root, first]);
    // Each detector fires on a plant before any success is reported (decision 42).
    runNode([join(TOOL, 'oracle.test.mjs'), root, first]);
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

/** What each operation does with a proved export. */
const CONCLUSIONS = {export: replaceCorpus, check: checkCorpus};

function operate(operation, root) {
    assertPinnedCheckout(root);
    if (operation === 'export') {
        const goldens = readGoldens(CORPUS);
        if (goldens.size > 0) throw new Error(`export refused: tests/oracle holds ${goldens.size} golden case(s)`);
    }
    const before = readCheckoutState(root);
    // A failed operation leaves its scratch directory to be read.
    mkdirSync(join(REPOSITORY, 'Saved'), {recursive: true});
    const scratch = mkdtempSync(join(REPOSITORY, 'Saved', 'oracle-'));
    console.log(`oracle ${operation}: scratch ${scratch}`);
    const fresh = proveFreshExport(root, scratch);
    if (!readCheckoutState(root).equals(before)) throw new Error("upstream's HEAD or status changed");
    CONCLUSIONS[operation](fresh);
    rmSync(scratch, {recursive: true, force: true});
    console.log(`oracle ${operation}: passed`);
}

function main([mode, ...args]) {
    if (Object.hasOwn(CONCLUSIONS, mode) && args.length <= 1) operate(mode, resolve(args[0] ?? DEFAULT_UPSTREAM));
    else if (mode === 'emit') emit(...args);
    else if (mode === 'prove') prove(...args);
    else {
        console.error(USAGE);
        process.exitCode = 2;
    }
}

main(process.argv.slice(2));
