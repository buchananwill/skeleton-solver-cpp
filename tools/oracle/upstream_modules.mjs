// Compiles and loads the pinned blobs in memory with upstream's own installed TypeScript (oracle decisions 4, 6, 7), in
// a process started with Node's options and compile cache cleared.
import {spawnSync} from 'node:child_process';
import {createHash} from 'node:crypto';
import {existsSync, readFileSync} from 'node:fs';
import {createRequire} from 'node:module';
import {join, posix, resolve} from 'node:path';
import {compileFunction} from 'node:vm';
import {COMPILER, RUNTIME} from './pins.mjs';
import {PACKAGE_ROOTS, REPOSITORY, TSCONFIG, environmentWithout} from './upstream_checkout.mjs';

const require = createRequire(import.meta.url);

export const COMPILER_PACKAGE = 'packages/core/node_modules/typescript';
export const ENTRIES = {
    core: 'packages/core/src/index.ts',
    probe: 'packages/core/src/straight-skeleton/wavefront-check.ts',
    fixtures: 'packages/test-fixtures/src/index.ts',
    sweep: 'packages/core/tests/sweep-harness/sweep.ts',
};
export const straightSkeleton = name => `packages/core/src/straight-skeleton/${name}.ts`;
const LOOPS_MODULE = straightSkeleton('skeleton-loops');
const CANONICALISATION_MODULE = straightSkeleton('canonicalisation');
/** The six modules whose exports are the numeric primitives' expectations (numeric decision 30), loaded as one. */
export const NUMERIC_MODULES = [
    'core-functions', 'planar-geometry', 'intersection-edges', 'constants', 'normalisation', 'polygon-decomposition',
].map(straightSkeleton);
/** What {@link loaderOf} puts after a module's path to name one instance of it: `?`, the kind and the count. */
const INSTANCE_MARK = '?';
const NUMERIC_KIND = 'numeric';
const SOLVER_KIND = 'solver';
const instanceName = (kind, count) => `${INSTANCE_MARK}${kind}=${count}`;
/** The path of the module that a script was compiled from, in whichever instance it was named. */
export const pathOfScript = url => url.split(INSTANCE_MARK)[0];
export const isNumericScript = url => NUMERIC_MODULES.includes(pathOfScript(url));
export const isSolverInstance = url => url.includes(instanceName(SOLVER_KIND, ''));
/** The modules whose exports are the boundary stage's expectations (boundary decision 54), loaded as one. */
export const BOUNDARY_MODULES = [
    straightSkeleton('boundary-stage'), LOOPS_MODULE, straightSkeleton('polygon-decomposition'),
    straightSkeleton('planar-geometry'), CANONICALISATION_MODULE, straightSkeleton('diagnostic-kinds'),
];
const CLEARED = new Set(['NODE_OPTIONS', 'NODE_COMPILE_CACHE']);

const none = () => {};
const SILENT_LOGGER = {setLevel: none, trace: none, debug: none, info: none, warn: none, error: none};
/** The modules upstream is given in place of what it imports from outside its packages (decisions 4 and 7). */
const SUBSTITUTES = new Map([
    ['node:fs', {}],
    ['node:crypto', {}],
    ['loglevel', {__esModule: true, default: {getLogger: () => SILENT_LOGGER}}],
]);

/** Runs a Node script with Node's options and compile cache cleared: how every child that loads upstream starts. */
export function runNode(args) {
    const env = {...environmentWithout(key => CLEARED.has(key)), NODE_DISABLE_COMPILE_CACHE: '1'};
    const {status, error} = spawnSync(process.execPath, args, {cwd: REPOSITORY, env, stdio: 'inherit'});
    if (error !== undefined) throw error;
    if (status !== 0) throw new Error(`node ${args.join(' ')}: exit status ${status}`);
}

/** Holds a process that {@link runNode} did not start to the same (decision 4). */
function assertClearedProcess() {
    const held = Object.keys(process.env).filter(key => CLEARED.has(key.toUpperCase()));
    if (held.length > 0) throw new Error(`upstream is not loaded with ${held.join(' and ')} set`);
}

function isPinnedRuntime() {
    return process.versions.node === RUNTIME.node && process.versions.v8 === RUNTIME.v8
        && process.platform === RUNTIME.platform && process.arch === RUNTIME.arch;
}

/** `JSON.parse`, naming the file whose text is no JSON. */
function parseJson(text, file) {
    try {
        return JSON.parse(text);
    } catch (error) {
        throw new Error(`${file} is not JSON`, {cause: error});
    }
}

const compilerPath = root => resolve(root, COMPILER_PACKAGE, 'lib', 'typescript.js');

export function toolchainRefusal(root) {
    if (!isPinnedRuntime()) return 'runtime';
    const manifest = join(root, COMPILER_PACKAGE, 'package.json');
    const compiler = compilerPath(root);
    if (!existsSync(manifest) || !existsSync(compiler)) return 'compiler_missing';
    // The version is read from the manifest, so that no unverified file is run to ask it.
    if (parseJson(readFileSync(manifest, 'utf8'), manifest)?.version !== COMPILER.version) return 'compiler_version';
    const sha256 = createHash('sha256').update(readFileSync(compiler)).digest('hex');
    return sha256 === COMPILER.sha256 ? null : 'compiler_hash';
}

const outsideTheBlobs = (specifier, importer) =>
    new Error(`module outside the pinned blobs: ${specifier} from ${importer}`);

/** The path a specifier names, before an extension or an index, as Jest's module map resolves it upstream. */
function basePath(specifier, importer) {
    const name = Object.keys(PACKAGE_ROOTS).find(known => specifier === known || specifier.startsWith(`${known}/`));
    if (name !== undefined) return `${PACKAGE_ROOTS[name]}${specifier.slice(name.length)}`;
    if (specifier.startsWith('.')) return posix.join(posix.dirname(importer), specifier);
    throw outsideTheBlobs(specifier, importer);
}

function pinnedPath(sources, specifier, importer) {
    const base = basePath(specifier, importer);
    const found = [base, `${base}.ts`, `${base}/index.ts`].find(path => sources.has(path));
    if (found === undefined) throw outsideTheBlobs(specifier, importer);
    return found;
}

function compilerOptions(ts, sources) {
    const base = parseJson(sources.get(TSCONFIG), TSCONFIG)?.compilerOptions;
    if (!base) throw new Error(`${TSCONFIG} holds no compilerOptions`);
    const {options, errors} = ts.convertCompilerOptionsFromJson({...base, module: 'commonjs'}, '.');
    if (errors.length > 0) {
        throw new Error(`upstream's compiler options: ${errors.map(error => error.messageText).join('; ')}`);
    }
    return options;
}

/** The JavaScript that a pinned source compiles to: the text whose offsets V8's block coverage reports. */
const transpiled = ({ts, options, sources}, path) =>
    ts.transpileModule(sources.get(path), {compilerOptions: options, fileName: path}).outputText;

/** The initialiser that a declaration names its function by, as V8 names `const f = () => {}` `f`. */
const isFunctionValue = (ts, node) => node !== undefined && (ts.isArrowFunction(node) || ts.isFunctionExpression(node));

/**
 * The names of the functions that a pinned source's JavaScript declares, one per declaration, V8's way: a function, a
 * method, and a variable or property that holds a function. Anonymous functions are not among them.
 */
function declaredFunctionNames({ts, options, sources}, path) {
    const file = ts.createSourceFile(path, transpiled({ts, options, sources}, path), ts.ScriptTarget.ESNext, true);
    const names = [];
    const visit = node => {
        const holdsFunction = (ts.isVariableDeclaration(node) || ts.isPropertyAssignment(node))
            && isFunctionValue(ts, node.initializer);
        const isDeclaration = ts.isFunctionDeclaration(node) || ts.isMethodDeclaration(node);
        if ((holdsFunction || isDeclaration) && node.name !== undefined && ts.isIdentifier(node.name)) {
            names.push(node.name.text);
        }
        ts.forEachChild(node, visit);
    };
    visit(file);
    return names;
}

/** Counts the instances that `freshNumeric` and `freshSolver` gave, each of which names its scripts apart. */
let freshInstances = 0;

/**
 * A loader of one instance of the modules, which gives them `math` as their `Math`. It names each script by its path
 * and `suffix`: a source that V8 compiles again under a name it has seen gets the code it already holds, with no blocks.
 */
function loaderOf(compilation, suffix, math) {
    const {sources} = compilation;
    const loaded = new Map();
    const requireFrom = (importer, specifier) =>
        SUBSTITUTES.get(specifier) ?? load(pinnedPath(sources, specifier, importer));

    function load(path) {
        const known = loaded.get(path);
        if (known !== undefined) return known.exports;
        const module = {exports: {}};
        loaded.set(path, module);
        const run = compileFunction(transpiled(compilation, path), ['require', 'module', 'exports', 'Math'],
            {filename: `${path}${suffix}`});
        run(specifier => requireFrom(path, specifier), module, module.exports, math);
        return module.exports;
    }

    return load;
}

export function loadUpstream(root, sources) {
    assertClearedProcess();
    const refusal = toolchainRefusal(root);
    if (refusal !== null) throw new Error(`toolchain refused: ${refusal}`);
    // An absolute path, because `require` reads a relative one against this module and not the working directory.
    const ts = require(compilerPath(root));
    const compilation = {ts, options: compilerOptions(ts, sources), sources};
    const load = loaderOf(compilation, '', Math);
    const entries = Object.fromEntries(Object.entries(ENTRIES).map(([name, path]) => [name, load(path)]));
    // `loops` and `canonicalisation` are the module objects that `boundary-stage` calls `findLoopConflict`,
    // `isDegenerateHole` and `canonicalisePolygon` through, so that each can be observed where upstream reads it
    // (boundary decision 56).
    return {
        ...entries,
        numeric: mergedExports(NUMERIC_MODULES.map(load)),
        // The numeric modules compiled anew, for block coverage: V8 reports no blocks of a function already compiled.
        freshNumeric: math =>
            mergedExports(NUMERIC_MODULES.map(
                loaderOf(compilation, instanceName(NUMERIC_KIND, ++freshInstances), math))),
        // The solver compiled anew, for block coverage of a solve, under names of its own (see `freshNumeric`).
        freshSolver: () => {
            const loadFresh = loaderOf(compilation, instanceName(SOLVER_KIND, ++freshInstances), Math);
            return {core: loadFresh(ENTRIES.core), probe: loadFresh(ENTRIES.probe)};
        },
        transpiledSource: path => transpiled(compilation, path),
        declaredFunctions: path => declaredFunctionNames(compilation, path),
        // Read at each boundary of a solve, from the instance that no coverage session watches.
        ringsOfWavefront: entries.core.ringsOfWavefront,
        boundary: mergedExports(BOUNDARY_MODULES.map(load)),
        loops: load(LOOPS_MODULE),
        canonicalisation: load(CANONICALISATION_MODULE),
    };
}

/** The exports of several modules as one object; two modules exporting one name is an error. */
function mergedExports(modules) {
    const merged = {};
    for (const [name, value] of modules.flatMap(exports => Object.entries(exports))) {
        if (Object.hasOwn(merged, name)) throw new Error(`two modules export ${name}`);
        merged[name] = value;
    }
    return merged;
}
