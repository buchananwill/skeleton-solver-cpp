// Compiles and loads the pinned blobs in memory with upstream's own installed TypeScript (oracle decisions 4, 6, 7).
import {createHash} from 'node:crypto';
import {existsSync, readFileSync} from 'node:fs';
import {createRequire} from 'node:module';
import {join, posix, resolve} from 'node:path';
import {compileFunction} from 'node:vm';
import {COMPILER, RUNTIME} from './pins.mjs';

const require = createRequire(import.meta.url);

const COMPILER_PACKAGE = 'packages/core/node_modules/typescript';
const PACKAGES = {'@proc-geo/core': 'packages/core/src', '@proc-geo/test-fixtures': 'packages/test-fixtures/src'};
const ENTRIES = {
    core: 'packages/core/src/index.ts',
    probe: 'packages/core/src/straight-skeleton/wavefront-check.ts',
    fixtures: 'packages/test-fixtures/src/index.ts',
    sweep: 'packages/core/tests/sweep-harness/sweep.ts',
};
const EMPTY_MODULES = new Set(['node:fs', 'node:crypto']);

const none = () => {};
const SILENT_LOGGER = {setLevel: none, trace: none, debug: none, info: none, warn: none, error: none};
const SILENT_LOGLEVEL = {__esModule: true, default: {getLogger: () => SILENT_LOGGER}};

function isPinnedRuntime() {
    return process.versions.node === RUNTIME.node && process.versions.v8 === RUNTIME.v8
        && process.platform === RUNTIME.platform && process.arch === RUNTIME.arch;
}

export function toolchainRefusal(root) {
    if (!isPinnedRuntime()) return 'runtime';
    const manifest = join(root, COMPILER_PACKAGE, 'package.json');
    const compiler = join(root, COMPILER_PACKAGE, 'lib', 'typescript.js');
    if (!existsSync(manifest) || !existsSync(compiler)) return 'compiler_missing';
    // The version is read from the manifest, so that no unverified file is run to ask it.
    if (JSON.parse(readFileSync(manifest, 'utf8')).version !== COMPILER.version) return 'compiler_version';
    const sha256 = createHash('sha256').update(readFileSync(compiler)).digest('hex');
    return sha256 === COMPILER.sha256 ? null : 'compiler_hash';
}

/** The pinned blob a specifier names, as Jest's module map resolves it upstream. */
function pinnedPath(sources, specifier, importer) {
    const name = Object.keys(PACKAGES).find(known => specifier === known || specifier.startsWith(`${known}/`));
    let base = null;
    if (name !== undefined) base = `${PACKAGES[name]}${specifier.slice(name.length)}`;
    else if (specifier.startsWith('.')) base = posix.join(posix.dirname(importer), specifier);
    const found = base === null
        ? undefined
        : [base, `${base}.ts`, `${base}/index.ts`].find(path => sources.has(path));
    if (found === undefined) throw new Error(`module outside the pinned blobs: ${specifier} from ${importer}`);
    return found;
}

function compilerOptions(ts, sources) {
    const base = JSON.parse(sources.get('tsconfig.base.json')).compilerOptions;
    const {options, errors} = ts.convertCompilerOptionsFromJson({...base, module: 'commonjs'}, '.');
    if (errors.length > 0) {
        throw new Error(`upstream's compiler options: ${errors.map(error => error.messageText).join('; ')}`);
    }
    return options;
}

export function loadUpstream(root, sources) {
    const refusal = toolchainRefusal(root);
    if (refusal !== null) throw new Error(`toolchain refused: ${refusal}`);
    // Absolute, because `require` reads a relative path against this module and not the working directory.
    const ts = require(resolve(root, COMPILER_PACKAGE, 'lib', 'typescript.js'));
    const options = compilerOptions(ts, sources);
    const loaded = new Map();

    function requireFrom(importer, specifier) {
        if (specifier === 'loglevel') return SILENT_LOGLEVEL;
        if (EMPTY_MODULES.has(specifier)) return {};
        return load(pinnedPath(sources, specifier, importer));
    }

    function load(path) {
        const known = loaded.get(path);
        if (known !== undefined) return known.exports;
        const module = {exports: {}};
        loaded.set(path, module);
        const {outputText} = ts.transpileModule(sources.get(path), {compilerOptions: options, fileName: path});
        const run = compileFunction(outputText, ['require', 'module', 'exports'], {filename: path});
        run(specifier => requireFrom(path, specifier), module, module.exports);
        return module.exports;
    }

    return Object.fromEntries(Object.entries(ENTRIES).map(([name, path]) => [name, load(path)]));
}
