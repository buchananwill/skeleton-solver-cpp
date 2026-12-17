// Each refusal and each proof fires on a plant (oracle decision 42). The plants are temporary copies.
// Run: node tools/oracle/oracle.test.mjs [upstream-root [export-directory]]
// Without an export directory, the tests of the proofs make an export of their own.
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {cpSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {dirname, join, resolve} from 'node:path';
import {after, before, describe, it} from 'node:test';
import {fileURLToPath} from 'node:url';
import {gatherCases} from './corpus.mjs';
import {parseCase, parseNumber} from './format_reader.mjs';
import {formatNumber} from './format_writer.mjs';
import {UPSTREAM_COMMIT} from './pins.mjs';
import {compareTrees, proveExport, provePins, readGoldens, readPinnedDigests} from './proof.mjs';
import {recordCase} from './solve_record.mjs';
import {checkoutRefusal, readCheckoutState, readPinnedSources} from './upstream_checkout.mjs';
import {loadUpstream, toolchainRefusal} from './upstream_modules.mjs';

const TOOL = dirname(fileURLToPath(import.meta.url));
const [givenRoot, givenExport] = process.argv.slice(2);
const ROOT = resolve(givenRoot ?? join(TOOL, '..', '..', '..', 'procedural-geometry-ideas'));
/** The suites the plants are made in: they hold every pin and every refused case. */
const SUBSET_SUITES = ['single', 'weighted', 'holed'];
const SQUARE_CASE = 'cases/single/square.case';
const SQUARE_TRACE = 'cases/single/square.trace';

const scratch = mkdtempSync(join(tmpdir(), 'oracle-test-'));
after(() => rmSync(scratch, {recursive: true, force: true}));
const emptyDirectory = name => mkdtempSync(join(scratch, `${name}-`));

function writeUnder(directory, path, text) {
    const file = join(directory, path);
    mkdirSync(dirname(file), {recursive: true});
    writeFileSync(file, text);
}

/** Applies `change` to a file, and fails if the plant changed nothing. */
function rewrite(directory, path, change) {
    const text = readFileSync(join(directory, path), 'utf8');
    const changed = change(text);
    assert.notEqual(changed, text, `the plant changed nothing in ${path}`);
    writeFileSync(join(directory, path), changed);
}

const dropFirst = kind => text => text.replace(new RegExp(`^${kind} .*\\n`, 'm'), '');

describe('the checkout refusals', () => {
    /** A repository of one commit, made without the user's Git configuration. */
    function repository() {
        const root = emptyDirectory('checkout');
        const config = join(emptyDirectory('config'), 'gitconfig');
        writeFileSync(config, '');
        const env = {
            ...Object.fromEntries(Object.entries(process.env).filter(([key]) => !key.startsWith('GIT_'))),
            GIT_CONFIG_GLOBAL: config,
            GIT_CONFIG_NOSYSTEM: '1',
            GIT_AUTHOR_NAME: 'plant',
            GIT_AUTHOR_EMAIL: 'plant@example.invalid',
            GIT_COMMITTER_NAME: 'plant',
            GIT_COMMITTER_EMAIL: 'plant@example.invalid',
        };
        const git = (...args) => execFileSync('git', ['-C', root, ...args], {env, stdio: 'pipe'}).toString().trim();
        git('init', '--quiet');
        writeUnder(root, 'inner/tracked', 'one\n');
        git('add', 'inner/tracked');
        git('commit', '--quiet', '-m', 'plant');
        return {root, git, commit: git('rev-parse', 'HEAD')};
    }

    it('passes a clean checkout, untracked paths under its own Saved/ included', () => {
        const {root, commit} = repository();
        assert.equal(checkoutRefusal(root, commit), null);
        writeUnder(root, 'Saved/notes/kept', 'kept\n');
        assert.equal(checkoutRefusal(root, commit), null);
    });

    it('refuses what is not the root of a checkout', () => {
        const {root, commit} = repository();
        assert.equal(checkoutRefusal(join(root, 'inner'), commit), 'not_repository_root');
        assert.equal(checkoutRefusal(join(root, '.git'), commit), 'not_repository_root');
        assert.equal(checkoutRefusal(emptyDirectory('outside'), commit), 'not_repository_root');
    });

    it('refuses another commit', () => {
        const {root} = repository();
        assert.equal(checkoutRefusal(root, '0'.repeat(40)), 'wrong_commit');
    });

    const DIRT = {
        'an untracked path': ({root}) => writeUnder(root, 'planted.oracle', 'two\n'),
        'a nested Saved/': ({root}) => writeUnder(root, 'inner/Saved/planted.oracle', 'two\n'),
        'an unstaged change': ({root}) => writeUnder(root, 'inner/tracked', 'two\n'),
        'a staged change': ({root, git}) => {
            writeUnder(root, 'inner/tracked', 'two\n');
            git('add', 'inner/tracked');
        },
    };
    for (const [what, plant] of Object.entries(DIRT)) {
        it(`refuses ${what} as dirty`, () => {
            const checkout = repository();
            plant(checkout);
            assert.equal(checkoutRefusal(checkout.root, checkout.commit), 'dirty');
        });
    }

    it('reads a state that a new path changes', () => {
        const {root} = repository();
        const state = readCheckoutState(root);
        assert.deepEqual(readCheckoutState(root), state);
        writeUnder(root, 'Saved/planted.oracle', 'two\n');
        assert.notDeepEqual(readCheckoutState(root), state);
    });
});

describe('the toolchain refusals', () => {
    function compilerRoot(version) {
        const root = emptyDirectory('toolchain');
        const installed = 'packages/core/node_modules/typescript';
        writeUnder(root, `${installed}/package.json`, JSON.stringify({version}));
        writeUnder(root, `${installed}/lib/typescript.js`, '// not the pinned compiler\n');
        return root;
    }

    it('passes the pinned toolchain', () => {
        assert.equal(toolchainRefusal(ROOT), null);
    });

    it('refuses another runtime', () => {
        const arch = Object.getOwnPropertyDescriptor(process, 'arch');
        Object.defineProperty(process, 'arch', {...arch, value: 'arm64'});
        try {
            assert.equal(toolchainRefusal(ROOT), 'runtime');
        } finally {
            Object.defineProperty(process, 'arch', arch);
        }
    });

    it('refuses a missing compiler, another version and other bytes', () => {
        assert.equal(toolchainRefusal(emptyDirectory('toolchain')), 'compiler_missing');
        assert.equal(toolchainRefusal(compilerRoot('0.0.0')), 'compiler_version');
        assert.equal(toolchainRefusal(compilerRoot('5.9.3')), 'compiler_hash');
    });

    it('loads nothing with a refused toolchain', () => {
        assert.throws(() => loadUpstream(compilerRoot('5.9.3'), new Map()), /toolchain refused: compiler_hash/);
    });
});

describe('the format', () => {
    // Bit patterns from IEEE 754, not from the writer.
    const SPELLINGS = [
        ['0', '0000000000000000'],
        ['-0', '8000000000000000'],
        ['5e-324', '0000000000000001'],
        ['1.7976931348623157e+308', '7fefffffffffffff'],
        ['0.1', '3fb999999999999a'],
        ['-0.3333333333333333', 'bfd5555555555555'],
        ['1.0000000000000002', '3ff0000000000001'],
        ['inf', '7ff0000000000000'],
        ['-inf', 'fff0000000000000'],
        ['nan', '7ff8000000000000'],
    ];

    it('spells and reads each number by its bits', () => {
        const view = new DataView(new ArrayBuffer(8));
        for (const [spelling, bits] of SPELLINGS) {
            view.setBigUint64(0, BigInt(`0x${bits}`));
            const value = view.getFloat64(0);
            assert.equal(formatNumber(value), spelling);
            assert.equal(parseNumber(spelling), value);
        }
    });

    it('refuses what is no number', () => {
        for (const token of ['', '-', '+1', '1.', '.5', '0x1', 'NaN', 'Infinity', '1e999']) {
            assert.throws(() => parseNumber(token), /not a number/, token);
        }
    });

    const REFUSED = [
        'skeleton_case 1',
        'loops 1',
        'loop 0 3',
        'vertex 0 0 0 -0',
        'vertex 0 1 0 1',
        'vertex 0 2 1 nan',
        'weights 0 -',
        'option perceptual_floor -',
        'option noise_floor -',
        'option winding normalise',
        'outcome refused non_finite_vertex 0 vertex 2',
        'end',
        '',
    ].join('\n');

    it('reads a refused case, with LF or CRLF', () => {
        const expected = {
            vertices: [{x: 0, y: -0}, {x: 0, y: 1}, {x: 1, y: NaN}],
            options: {},
            outcome: {refusal: {kind: 'non-finite-vertex', loop: 0, index: 2}},
        };
        assert.deepEqual(parseCase(REFUSED), expected);
        assert.deepEqual(parseCase(REFUSED.replaceAll('\n', '\r\n')), expected);
    });

    const CUTS = {
        'an unknown record': text => text.replace('end\n', 'colour red\nend\n'),
        'an unknown format number': text => text.replace('skeleton_case 1', 'skeleton_case 2'),
        'a missing value': text => text.replace('vertex 0 1 0 1', 'vertex 0 1 0'),
        'a surplus value': text => text.replace('vertex 0 1 0 1', 'vertex 0 1 0 1 1'),
        'a missing record': text => text.replace('vertex 0 1 0 1\n', ''),
        'a file without end': text => text.replace('end\n', ''),
        'a record after end': text => `${text}end\n`,
        'another index word': text => text.replace('vertex 2\nend', 'edge 2\nend'),
    };
    for (const [what, cut] of Object.entries(CUTS)) {
        it(`refuses ${what}`, () => {
            const text = cut(REFUSED);
            assert.notEqual(text, REFUSED);
            assert.throws(() => parseCase(text), Error);
        });
    }
});

describe('the case names', () => {
    const upstreamTitled = titles => ({
        fixtures: {
            FULL_CORPUS: titles.map(name => ({name, vertices: []})),
            WEIGHTED_TEST_POLYGONS: [],
            HOLED_TEST_POLYGONS: [],
            isKnownDefectPolygon: () => false,
        },
        sweep: {allCells: () => [], holedCells: () => []},
    });

    it('lowers a title mechanically', () => {
        const [item] = gatherCases(upstreamTitled(['(Holed) C2′: from (6,4)']));
        assert.equal(item.name, 'holed_c2_prime_from_6_4');
    });

    it('fails on a collision, and on a character it has no rule for', () => {
        assert.throws(() => gatherCases(upstreamTitled(['A b', 'a-B'])), /two cases are named single_a_b/);
        assert.throws(() => gatherCases(upstreamTitled(['café'])), /no naming rule/);
    });
});

describe('the record and the proofs of an export', () => {
    let sources;
    let upstream;
    let subset;

    function exported() {
        const directory = emptyDirectory('export');
        execFileSync(process.execPath, [join(TOOL, 'main.mjs'), 'emit', ROOT, directory, 'forward'], {stdio: 'pipe'});
        return directory;
    }

    /** The subset suites of an export, as an export of their own. */
    function subsetOf(full) {
        const directory = emptyDirectory('subset');
        const [format, pin, runtime, compiler, , ...rows] = readFileSync(join(full, 'index.txt'), 'utf8').split('\n');
        const kept = rows.filter(row => SUBSET_SUITES.includes(row.split(' ')[1]));
        const index = [format, pin, runtime, compiler, `cases ${kept.length}`, ...kept, 'end', ''];
        writeUnder(directory, 'index.txt', index.join('\n'));
        cpSync(join(full, 'numbers.txt'), join(directory, 'numbers.txt'));
        for (const suite of SUBSET_SUITES) {
            cpSync(join(full, 'cases', suite), join(directory, 'cases', suite), {recursive: true});
        }
        return directory;
    }

    before(() => {
        sources = readPinnedSources(ROOT, UPSTREAM_COMMIT);
        upstream = loadUpstream(ROOT, sources);
        subset = subsetOf(givenExport ?? exported());
    });

    /** A copy of the subset with `plant` applied. */
    function planted(plant) {
        const copy = emptyDirectory('plant');
        cpSync(subset, copy, {recursive: true});
        plant(copy);
        return copy;
    }

    function assertFailure(failures, pattern) {
        assert.ok(failures.some(failure => pattern.test(failure)), `no ${pattern} in ${JSON.stringify(failures)}`);
    }

    it('proves the unplanted copy', () => {
        const copy = planted(() => {});
        assert.deepEqual(proveExport(upstream, copy), []);
        assert.deepEqual(provePins(sources, copy), []);
        assert.deepEqual(compareTrees(subset, copy), {failures: [], reports: []});
    });

    const solveOf = (vertices, options) =>
        () => recordCase(upstream, {suite: 'single', name: 'planted', title: 'planted', roster: '-', vertices, options});
    const BOW_TIE = [{x: 0, y: 0}, {x: 10, y: 10}, {x: 10, y: 0}, {x: 0, y: 10}];

    it('fails by name on what the format cannot say', () => {
        assert.throws(solveOf(BOW_TIE, {}), /case single_planted: a self-intersecting solve/);
        assert.throws(solveOf(BOW_TIE, {colour: 1}), /case single_planted: unknown option: colour/);
        assert.throws(solveOf([null, null, null], {}), /case single_planted: /);
    });

    it('finds 60 and 21 pins, and fails on a table that holds another number', () => {
        assert.equal(readPinnedDigests(sources).size, 81);
        const digestTest = 'packages/core/tests/straight-skeleton/full-graph-digest.test.ts';
        const short = sources.get(digestTest).replace(/^ {4}'Triangle': .*\n/m, '');
        assert.throws(() => readPinnedDigests(new Map(sources).set(digestTest, short)), /holds 59 pins, not 60/);
    });

    /** Moves node 0 of the final snapshot by one unit in the last place. */
    function moveNodeZero(text) {
        const lines = text.split('\n');
        const at = lines.findLastIndex(line => line.startsWith('node 0 '));
        const [, , x, y] = lines[at].split(' ');
        const view = new DataView(new ArrayBuffer(8));
        view.setFloat64(0, parseNumber(x));
        view.setBigUint64(0, view.getBigUint64(0) + 1n);
        lines[at] = `node 0 ${formatNumber(view.getFloat64(0))} ${y}`;
        return lines.join('\n');
    }

    it('breaks each pin by a changed node coordinate', () => {
        const pinned = readFileSync(join(subset, 'index.txt'), 'utf8').split('\n')
            .map(line => line.split(' '))
            .filter(([kind, suite]) => kind === 'case' && (suite === 'single' || suite === 'holed'))
            .map(([, suite, name]) => `cases/${suite}/${name}.case`);
        const copy = planted(directory => pinned.forEach(path => rewrite(directory, path, moveNodeZero)));
        const failures = provePins(sources, copy);
        assert.equal(failures.length, 81);
        assert.ok(failures.every(failure => /the digest from .* differs/.test(failure)));
    });

    const flipped = zero => zero === '0' ? '-0' : '0';
    const ZEROES = {
        'of an input': text => text.replace(/^(vertex 0 0 0) (0)$/m, (_line, head, zero) => `${head} ${flipped(zero)}`),
        'of a snapshot': text => text.replace(/^(edge \d+ \d+(?: \S+)?) (-?0)(?=$| )/m,
            (_line, head, zero) => `${head} ${flipped(zero)}`),
    };
    for (const [where, flip] of Object.entries(ZEROES)) {
        it(`fails on a flipped zero ${where}`, () => {
            const copy = planted(directory => rewrite(directory, SQUARE_CASE, flip));
            assertFailure(proveExport(upstream, copy), /single\/square\.case: differs from the live solve/);
        });
    }

    it('fails on a dropped record of a case and of a trace', () => {
        const cut = planted(directory => rewrite(directory, SQUARE_CASE, dropFirst('in')));
        assertFailure(proveExport(upstream, cut), /single\/square\.case: .*missing/);
        const trace = planted(directory => rewrite(directory, SQUARE_TRACE, dropFirst('position')));
        assertFailure(proveExport(upstream, trace), /single\/square\.trace: /);
    });

    it('fails on a number that does not give its bits', () => {
        const copy = planted(directory => rewrite(directory, 'numbers.txt',
            text => text.replace('3fb999999999999a', '3fb999999999999b')));
        assertFailure(proveExport(upstream, copy), /numbers\.txt: number 0\.1 /);
    });

    it('fails on a missing file', () => {
        const copy = planted(directory => rmSync(join(directory, SQUARE_CASE)));
        assertFailure(proveExport(upstream, copy), /^missing: cases\/single\/square\.case$/);
        assert.deepEqual(compareTrees(subset, copy).failures, [`missing: ${SQUARE_CASE}`]);
    });

    it('fails on a surplus file', () => {
        const copy = planted(directory => writeUnder(directory, 'cases/single/planted.case', 'planted\n'));
        assertFailure(proveExport(upstream, copy), /^surplus: cases\/single\/planted\.case$/);
        assert.deepEqual(compareTrees(subset, copy).failures, ['surplus: cases/single/planted.case']);
    });

    const incomplete = text => text.replace('\ncomplete 1\n', '\ncomplete 0\n');

    it('fails on a differing byte, and only reports it in the case file of a golden', () => {
        const changed = planted(directory => rewrite(directory, SQUARE_CASE, incomplete));
        assert.deepEqual(compareTrees(subset, changed), {failures: [`differs: ${SQUARE_CASE}`], reports: []});
        const golden = planted(directory => {
            rewrite(directory, 'index.txt',
                text => text.replace('case single square upstream ', 'case single square SSC.D1 '));
            rewrite(directory, SQUARE_CASE, incomplete);
        });
        assert.equal(readGoldens(subset).size, 0);
        assert.equal(readGoldens(golden).size, 1);
        assert.deepEqual(compareTrees(subset, golden), {failures: [], reports: [`differs: ${SQUARE_CASE}`]});
        rewrite(golden, SQUARE_TRACE, dropFirst('position'));
        assert.deepEqual(compareTrees(subset, golden).failures, [`differs: ${SQUARE_TRACE}`]);
    });
});
