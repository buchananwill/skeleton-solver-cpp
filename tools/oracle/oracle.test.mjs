// Each refusal and each proof fires on a plant (oracle decision 42). The plants are temporary copies.
// Run: node tools/oracle/oracle.test.mjs [upstream-root [export-directory]]
// Without an export directory, the tests of the proofs make an export of their own.
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {appendFileSync, cpSync, mkdtempSync, readFileSync, rmSync, writeFileSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {dirname, join, resolve} from 'node:path';
import {after, before, describe, it} from 'node:test';
import {fileURLToPath} from 'node:url';
import {assertBoundaryCoverage} from './boundary_coverage.mjs';
import {gatherBoundaryCases} from './boundary_corpus.mjs';
import {formatBoundaryCase, parseBoundaryCase, parseBoundaryIndex, writeBoundary} from './boundary_format.mjs';
import {
    AS_GIVEN_DEGENERATE_HOLE, PINNED_UNDER_FLOOR, prepareRaw, setsDegenerateExtent,
} from './boundary_probe.mjs';
import {proveBoundary} from './boundary_proof.mjs';
import {gatherBoundary, recordBoundaryCase} from './boundary_record.mjs';
import {boundaryId, boundaryPath, reversedWeights} from './boundary_shapes.mjs';
import {casePath, gatherCases, writeUnder} from './corpus.mjs';
import {BOUNDARY_DIRECTORY, NUMERIC_DIRECTORY} from './data_sets.mjs';
import {around, aroundTwoBelow, doubleFromBits, leastHolding} from './double_bits.mjs';
import {parseCase, parseNumber, parseTrace} from './format_reader.mjs';
import {formatCase, formatIndex, formatNumber} from './format_writer.mjs';
import {gatherNumericGroups} from './numeric_corpus.mjs';
import {fusedMultiplyAdd, fusionDiffers} from './numeric_fusion.mjs';
import {formatVectors, parseVectors, writeNumeric} from './numeric_format.mjs';
import {sortGroups} from './numeric_sort.mjs';
import {COMPILER, UPSTREAM_COMMIT} from './pins.mjs';
import {
    DIGEST_TEST, NO_GOLDENS, PINNED_SUITES, assertNoGoldens, compareTrees, proveExport, proveNumeric, readGoldens, readIndex,
    readPinnedDigests,
} from './proof.mjs';
import {recordCase} from './solve_record.mjs';
import {
    DEFAULT_UPSTREAM, TSCONFIG, assertCheckoutUnchanged, checkoutRefusal, environmentWithout, parseBatch,
    readCheckoutState, readPinnedSources,
} from './upstream_checkout.mjs';
import {COMPILER_PACKAGE, ENTRIES, loadUpstream, runNode, toolchainRefusal} from './upstream_modules.mjs';

const TOOL = dirname(fileURLToPath(import.meta.url));
const MAIN = join(TOOL, 'main.mjs');
const [givenRoot, givenExport] = process.argv.slice(2);
const ROOT = resolve(givenRoot ?? DEFAULT_UPSTREAM);
/** The suites the plants are made in: they hold every pin and every refused case. */
const SUBSET_SUITES = ['single', 'weighted', 'holed'];
/** What the proof says of those suites for what they leave out, by decision 9's table. */
const LEFT_OUT = [
    ...[
        ['sweep_corpus', 120], ['sweep_fine', 92], ['sweep_offedge', 160], ['sweep_alongedge', 160],
        ['sweep_ladder', 48], ['sweep_regular', 62], ['sweep_holed', 336],
    ].map(([suite, count]) => `index.txt: suite ${suite} holds 0 cases, not ${count}`),
    'index.txt: 93 cases, not 1071',
];
const SQUARE_CASE = 'cases/single/square.case';
const SQUARE_TRACE = 'cases/single/square.trace';

const scratch = mkdtempSync(join(tmpdir(), 'oracle-test-'));
after(() => rmSync(scratch, {recursive: true, force: true}));
const emptyDirectory = name => mkdtempSync(join(scratch, `${name}-`));

/** A copy of `source` in a directory of its own, named for `label`, with `plant` applied to the copy. */
function plantedCopy(source, label, plant) {
    const copy = emptyDirectory(label);
    cpSync(source, copy, {recursive: true});
    plant(copy);
    return copy;
}

/** Applies `change` to a file, and fails if the plant changed nothing. */
function rewrite(directory, path, change) {
    const text = readFileSync(join(directory, path), 'utf8');
    const changed = change(text);
    assert.notEqual(changed, text, `the plant changed nothing in ${path}`);
    writeFileSync(join(directory, path), changed);
}

const dropFirst = kind => text => text.replace(new RegExp(`^${kind} .*\\n`, 'm'), '');

/** `installed`, seeing what `change` makes of the wavefront at each boundary. */
const changedProbe = (installed, change) => installed && {
    stepBoundary: ({graph, acceptedEdges, wavefront}, inputs) =>
        installed.stepBoundary({graph, acceptedEdges, wavefront: {...wavefront, ...change(graph)}}, inputs),
};

describe('the checkout refusals', () => {
    /** A repository of one commit, made without the user's Git configuration. */
    function repository() {
        const root = emptyDirectory('checkout');
        const config = join(emptyDirectory('config'), 'gitconfig');
        writeFileSync(config, '');
        const env = {
            ...environmentWithout(key => key.startsWith('GIT_')),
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
        assert.equal(checkoutRefusal(join(root, 'absent'), commit), 'not_repository_root');
        assert.equal(checkoutRefusal(join(root, 'inner', 'tracked'), commit), 'not_repository_root');
        assert.equal(checkoutRefusal(emptyDirectory('outside'), commit), 'not_repository_root');
    });

    it('throws a failure of Git that is no refusal', () => {
        const {root, commit} = repository();
        appendFileSync(join(root, '.git', 'config'), '[broken\n');
        assert.throws(() => checkoutRefusal(root, commit), /bad config/);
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

    it('fails an operation over which the state changed', () => {
        const {root} = repository();
        const state = readCheckoutState(root);
        assertCheckoutUnchanged(root, state);
        writeUnder(root, 'Saved/planted.oracle', 'two\n');
        assert.throws(() => assertCheckoutUnchanged(root, state), /status changed/);
    });
});

describe('the pinned blobs', () => {
    const ENTRIES = [{oid: 'a1', path: 'one'}];
    const read = answer => parseBatch(Buffer.from(answer), ENTRIES);

    it('reads each answer by its size', () => {
        assert.deepEqual(read('a1 blob 3\nab\n\n'), new Map([['one', 'ab\n']]));
    });

    it('fails on a size that is none or does not fit, and on what is no blob', () => {
        for (const answer of ['a1 blob x\nab\n', 'a1 blob 9\nab\n', 'a1 blob\nab\n']) {
            assert.throws(() => read(answer), /bytes for one/, answer);
        }
        assert.throws(() => read('a1 missing\n'), /no blob for one/);
    });
});

describe('the toolchain refusals', () => {
    function compilerRoot(manifest) {
        const root = emptyDirectory('toolchain');
        writeUnder(root, `${COMPILER_PACKAGE}/package.json`, manifest);
        writeUnder(root, `${COMPILER_PACKAGE}/lib/typescript.js`, '// not the pinned compiler\n');
        return root;
    }
    const versioned = version => compilerRoot(JSON.stringify({version}));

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
        assert.equal(toolchainRefusal(versioned('0.0.0')), 'compiler_version');
        assert.equal(toolchainRefusal(versioned(COMPILER.version)), 'compiler_hash');
    });

    it('fails by name on a manifest that is no JSON', () => {
        assert.throws(() => toolchainRefusal(compilerRoot('{')), /package\.json is not JSON/);
    });

    it('loads nothing with a refused toolchain', () => {
        assert.throws(() => loadUpstream(versioned(COMPILER.version), new Map()), /toolchain refused: compiler_hash/);
    });
});

describe('the child modes', () => {
    it('refuses an order that is neither, and a missing argument', () => {
        assert.throws(() => runNode([MAIN, 'emit', ROOT, emptyDirectory('export'), 'sideways']), /exit status 1/);
        assert.throws(() => runNode([MAIN, 'emit', ROOT]), /exit status 2/);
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
        for (const [spelling, bits] of SPELLINGS) {
            const value = doubleFromBits(BigInt(`0x${bits}`));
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
        'option winding -',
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

    it('reads a given winding as given', () => {
        for (const [word, normaliseWinding] of [['normalise', true], ['as_given', false]]) {
            const text = REFUSED.replace('option winding -', `option winding ${word}`);
            assert.deepEqual(parseCase(text).options, {normaliseWinding});
        }
    });

    /** Each cut of the text, beside what the reader says in refusing it. */
    const CUTS = {
        'an unknown record': [
            text => text.replace('end\n', 'colour red\nend\n'), /expected 'end', found 'colour red'/],
        'an unknown format number': [
            text => text.replace('skeleton_case 1', 'skeleton_case 2'), /'2' where '1' belongs/],
        'an unknown winding': [
            text => text.replace('option winding -', 'option winding widdershins'), /no winding 'widdershins'/],
        'a missing value': [text => text.replace('vertex 0 1 0 1', 'vertex 0 1 0'), /a missing value/],
        'a surplus value': [text => text.replace('vertex 0 1 0 1', 'vertex 0 1 0 1 1'), /a surplus value/],
        'a missing record': [text => text.replace('vertex 0 1 0 1\n', ''), /'2' where '1' belongs/],
        'a file without end': [text => text.replace('end\n', ''), /expected 'end', found 'the end'/],
        'a record after end': [text => `${text}end\n`, /a record after 'end'/],
        'another index word': [
            text => text.replace('vertex 2\nend', 'edge 2\nend'), /non_finite_vertex has no edge index/],
    };
    for (const [what, [cut, refusal]] of Object.entries(CUTS)) {
        it(`refuses ${what}`, () => {
            const text = cut(REFUSED);
            assert.notEqual(text, REFUSED);
            assert.throws(() => parseCase(text), refusal);
        });
    }

    it('writes no case whose diagnostic has an unknown oracle', () => {
        const centre = {x: 0, y: 0};
        const result = {
            complete: true,
            normalisation: {centre, toUnitScale: 1, fromUnitScale: 1, degenerateExtent: false},
            loopMaps: [],
            diagnostics: [{kind: 'causality-violation', oracle: 'area', elementId: 0, magnitude: 1}],
        };
        const record = {
            item: {suite: 'single', name: 'planted', vertices: [], options: {}},
            outcome: {stepped: {result, snapshots: [], firstFailedSnapshot: null}},
        };
        assert.throws(() => formatCase(record), /case single_planted: no causality oracle 'area'/);
    });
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
        assert.throws(() => gatherCases(upstreamTitled(['a\nb'])), /no naming rule/);
    });
});

describe('the record and the proofs of an export', () => {
    let sources;
    let upstream;
    let subset;

    function exported() {
        const directory = emptyDirectory('export');
        runNode([MAIN, 'emit', ROOT, directory, 'forward']);
        return directory;
    }

    /** The subset suites of an export, as an export of their own. */
    function subsetOf(full) {
        const directory = emptyDirectory('subset');
        const kept = readIndex(full).filter(row => SUBSET_SUITES.includes(row.suite));
        writeUnder(directory, 'index.txt', formatIndex(kept));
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

    const planted = plant => plantedCopy(subset, 'plant', plant);

    const plantedFile = (path, change) => planted(directory => rewrite(directory, path, change));

    /** The proof's failures of a copy, beyond those of its being a subset. */
    const failuresOf = copy => proveExport(upstream, sources, copy).filter(failure => !LEFT_OUT.includes(failure));

    function assertFailure(failures, pattern) {
        assert.ok(failures.some(failure => pattern.test(failure)), `no ${pattern} in ${JSON.stringify(failures)}`);
    }

    it('proves the unplanted copy but for the suites it leaves out', () => {
        const copy = planted(() => {});
        assert.deepEqual(proveExport(upstream, sources, copy), LEFT_OUT);
        assert.deepEqual(compareTrees(subset, copy), {failures: [], reports: []});
    });

    it('fails on a corpus shortened before its index was written', () => {
        const copy = planted(directory => {
            rewrite(directory, 'index.txt',
                text => text.replace(/^case single square .*\n/m, '').replace('cases 93', 'cases 92'));
            rmSync(join(directory, SQUARE_CASE));
            rmSync(join(directory, SQUARE_TRACE));
        });
        assert.deepEqual(failuresOf(copy), [
            'index.txt: suite single holds 59 cases, not 60',
            'index.txt: 92 cases, not 1071',
            'pin Square: 0 cases bear the name',
        ]);
    });

    it('fails on an index line that is not upstream\'s', () => {
        const enrolled = plantedFile('index.txt',
            text => text.replace('case single square upstream clean ', 'case single square upstream known_defect '));
        assertFailure(failuresOf(enrolled), /^index\.txt: the line of single_square is not upstream's$/);
        const renamed = plantedFile('index.txt', text => text.replace('case single square ', 'case single squarf '));
        assertFailure(failuresOf(renamed), /^index\.txt: upstream has no case single_squarf$/);
    });

    const solveOf = (vertices, options) =>
        () => recordCase(upstream, {suite: 'single', name: 'planted', title: 'planted', roster: '-', vertices, options});
    const BOW_TIE = [{x: 0, y: 0}, {x: 10, y: 10}, {x: 10, y: 0}, {x: 0, y: 10}];

    it('fails by name on what the format cannot say', () => {
        assert.throws(solveOf(BOW_TIE, {}), /case single_planted: a self-intersecting solve/);
        assert.throws(solveOf(BOW_TIE, {colour: 1}), /case single_planted: unknown option: colour/);
        assert.throws(solveOf(BOW_TIE, {holes: []}), /case single_planted: an explicitly empty holes array/);
        assert.throws(solveOf([null, null, null], {}), /case single_planted: /);
    });

    /** An upstream whose `entry` answers with what `change` makes of the real answer. */
    const answering = (entry, change) => ({
        ...upstream,
        core: {
            ...upstream.core,
            [entry]: (vertices, options) => change(upstream.core[entry](vertices, options), vertices),
        },
    });

    /** An upstream whose stepped solve has `change` made to its first snapshot. */
    const snapshotting = change => answering('solveSkeletonStepped', stepped =>
        ({...stepped, snapshots: [change(stepped.snapshots[0]), ...stepped.snapshots.slice(1)]}));

    /** An upstream whose probe shows the recorder what `change` makes of the wavefront at each boundary. */
    const linking = change => ({
        ...upstream,
        probe: {
            setWavefrontProbe: installed => upstream.probe.setWavefrontProbe(changedProbe(installed, change)),
        },
    });

    const ASSERTIONS = {
        'solveSkeleton differing from the stepped solve': [
            () => answering('solveSkeleton', result => ({...result, complete: !result.complete})),
            /differ in complete/,
        ],
        'a last snapshot that is not the final graph': [
            () => answering('solveSkeletonStepped',
                stepped => ({...stepped, snapshots: stepped.snapshots.slice(0, -1)})),
            /the last snapshot is not the final graph/,
        ],
        'weights that are not the graph\'s': [
            () => answering('solveSkeletonStepped', stepped => ({
                ...stepped,
                result: {...stepped.result, weights: stepped.result.weights.map(weight => 2 * weight)},
            })),
            /result\.weights is not the graph's/,
        ],
        'a solve that mutates its input': [
            () => answering('solveSkeletonStepped', (stepped, vertices) => {
                vertices.reverse();
                return stepped;
            }),
            /mutated its input or options/,
        ],
        'ids that are not indices': [
            () => snapshotting(graph =>
                ({...graph, nodes: graph.nodes.map(node => ({...node, id: node.id + 1}))})),
            /ids are not indices/,
        ],
        'a snapshot with other loops than the graph': [
            () => snapshotting(graph => ({...graph, loops: []})),
            /a snapshot differs from the graph in loops/,
        ],
        'a probe that is never called': [
            () => ({...upstream, probe: {setWavefrontProbe: () => {}}}),
            /the boundaries and the snapshots differ in number/,
        ],
        'an index on a refusal kind that has none': [
            () => answering('solveSkeletonStepped', () => {
                throw new upstream.core.SkeletonInputRefusal('loop-table', 'planted', {index: 0});
            }),
            /an index on the refusal kind loop-table/,
        ],
        'a link on an exterior edge': [
            () => linking(() => ({clockwiseNeighbour: [1]})),
            /edge 0 holds the wavefront link 1/,
        ],
        'a link to no edge': [
            () => linking(({edges, numExteriorNodes}) => ({
                clockwiseNeighbour: [...new Array(numExteriorNodes).fill(-1), edges.length],
            })),
            /holds the wavefront link/,
        ],
        'links beyond the edges': [
            () => linking(({edges}) => ({clockwiseNeighbour: new Array(edges.length + 1).fill(-1)})),
            /a wavefront link beyond the edges/,
        ],
    };
    for (const [what, [plant, failure]] of Object.entries(ASSERTIONS)) {
        it(`fails a record on ${what}`, () => {
            const square = gatherCases(upstream).find(item => item.suite === 'single' && item.name === 'square');
            assert.throws(() => recordCase(plant(), square), failure);
        });
    }

    it('loads nothing with Node options set', () => {
        process.env.NODE_OPTIONS = '--no-warnings';
        try {
            assert.throws(() => loadUpstream(ROOT, sources), /not loaded with NODE_OPTIONS set/);
        } finally {
            delete process.env.NODE_OPTIONS;
        }
    });

    it('loads no module from outside the pinned blobs', () => {
        const {probe} = ENTRIES;
        const importing = new Map(sources).set(probe, `import 'left-pad';\n${sources.get(probe)}`);
        assert.throws(() => loadUpstream(ROOT, importing), /module outside the pinned blobs: left-pad from /);
        const cut = new Map(sources);
        assert.ok(cut.delete(probe.replace('wavefront-check', 'wavefront-links')));
        assert.throws(() => loadUpstream(ROOT, cut), /module outside the pinned blobs: .*wavefront-links/);
    });

    it('loads nothing without upstream\'s compiler options', () => {
        const under = text => () => loadUpstream(ROOT, new Map(sources).set(TSCONFIG, text));
        assert.throws(under('{}'), /holds no compilerOptions/);
        assert.throws(under('{'), /tsconfig\.base\.json is not JSON/);
    });

    it('finds 60 and 21 pins, and fails on a table that holds another number', () => {
        assert.equal(readPinnedDigests(sources).size, 81);
        const short = sources.get(DIGEST_TEST).replace(/^ {4}'Triangle': .*\n/m, '');
        assert.throws(() => readPinnedDigests(new Map(sources).set(DIGEST_TEST, short)), /holds 59 pins, not 60/);
    });

    /** Moves node 0 of the final snapshot by one unit in the last place. */
    function moveNodeZero(text) {
        const lines = text.split('\n');
        const at = lines.findLastIndex(line => line.startsWith('node 0 '));
        const [, , x, y] = lines[at].split(' ');
        const view = new DataView(new ArrayBuffer(8));
        view.setFloat64(0, parseNumber(x));
        lines[at] = `node 0 ${formatNumber(doubleFromBits(view.getBigUint64(0) + 1n))} ${y}`;
        return lines.join('\n');
    }

    it('breaks each pin by a changed node coordinate', () => {
        const pinned = readIndex(subset).filter(row => PINNED_SUITES.has(row.suite))
            .map(row => casePath(row, 'case'));
        const copy = planted(directory => pinned.forEach(path => rewrite(directory, path, moveNodeZero)));
        const failures = failuresOf(copy).filter(failure => failure.startsWith('pin '));
        assert.equal(failures.length, 81);
        assert.ok(failures.every(failure => /the digest from .* differs/.test(failure)));
    });

    const ZEROES = {
        'of an input': /^(vertex 0 0 0) (0)$/m,
        'of a snapshot': /^(edge \d+ \d+(?: \S+)?) (-?0)(?=$| )/m,
    };
    const flipZero = pattern => text =>
        text.replace(pattern, (_line, head, zero) => `${head} ${zero === '0' ? '-0' : '0'}`);
    for (const [where, pattern] of Object.entries(ZEROES)) {
        it(`fails on a flipped zero ${where}`, () => {
            const copy = plantedFile(SQUARE_CASE, flipZero(pattern));
            assertFailure(failuresOf(copy), /single\/square\.case: differs from the live solve/);
        });
    }

    it('fails on a dropped record of a case and of a trace', () => {
        assertFailure(failuresOf(plantedFile(SQUARE_CASE, dropFirst('in'))), /single\/square\.case: .*missing/);
        assertFailure(failuresOf(plantedFile(SQUARE_TRACE, dropFirst('position'))), /single\/square\.trace: /);
    });

    const subsetText = path => readFileSync(join(subset, path), 'utf8');

    it('reads no trace that lacks a record of an interior edge, or its exterior count', () => {
        const trace = subsetText(SQUARE_TRACE);
        for (const kind of ['max_offset', 'link']) {
            assert.throws(() => parseTrace(dropFirst(kind)(trace)), new RegExp(`${kind} 4 is missing`));
        }
        assert.throws(() => parseTrace(dropFirst('exterior')(trace)), /expected 'exterior'/);
        assert.throws(() => parseTrace(trace.replace('\nexterior 4\n', '\nexterior 99\n')), /no ids lie from 99/);
    });

    it('reads no record out of place, and no unknown oracle', () => {
        const text = subsetText(SQUARE_CASE);
        assert.throws(() => parseCase(text.replace(/^(node 0 .*\n)/m, '$1$1')), /node 0 is out of place/);
        const diagnosed = text.replace('\ndiagnostics 0\n',
            '\ndiagnostics 1\ndiagnostic 0 causality_violation area edge 4 1\n');
        assert.throws(() => parseCase(diagnosed), /no causality oracle 'area'/);
    });

    const NUMBERS = {
        'a number that does not give its bits': [
            // The next double's spelling beside 0.1's bits.
            text => text.replace('number 0.1 ', 'number 0.10000000000000002 '),
            /^numbers\.txt: number 7 /,
        ],
        'a number that is not decision 26\'s': [
            text => text.replace(/^number 0\.1 .*$/m, 'number 1 3ff0000000000000'),
            /^numbers\.txt: number 7 /,
        ],
        'a number too few': [dropFirst('number'), /^numbers\.txt: 38 numbers, not 39$/],
    };
    for (const [what, [change, failure]] of Object.entries(NUMBERS)) {
        it(`fails on ${what}`, () => {
            assertFailure(failuresOf(plantedFile('numbers.txt', change)), failure);
        });
    }

    it('fails on a missing file', () => {
        const copy = planted(directory => rmSync(join(directory, SQUARE_CASE)));
        assertFailure(failuresOf(copy), /^missing: cases\/single\/square\.case$/);
        assert.deepEqual(compareTrees(subset, copy).failures, [`missing: ${SQUARE_CASE}`]);
    });

    it('fails on a surplus file', () => {
        const copy = planted(directory => writeUnder(directory, 'cases/single/planted.case', 'planted\n'));
        assertFailure(failuresOf(copy), /^surplus: cases\/single\/planted\.case$/);
        assert.deepEqual(compareTrees(subset, copy).failures, ['surplus: cases/single/planted.case']);
    });

    const incomplete = text => text.replace('\ncomplete 1\n', '\ncomplete 0\n');

    it('fails on a differing byte, and only reports it in the case file of a golden', () => {
        const changed = plantedFile(SQUARE_CASE, incomplete);
        assert.deepEqual(compareTrees(subset, changed), {failures: [`differs: ${SQUARE_CASE}`], reports: []});
        const golden = planted(directory => {
            rewrite(directory, 'index.txt',
                text => text.replace('case single square upstream ', 'case single square SSC.D1 '));
            rewrite(directory, SQUARE_CASE, incomplete);
        });
        assert.equal(readGoldens(subset).size, 0);
        assert.equal(readGoldens(golden).size, 1);
        assertNoGoldens(subset);
        assert.throws(() => assertNoGoldens(golden), /holds 1 golden case/);
        assert.deepEqual(compareTrees(subset, golden), {failures: [], reports: [`differs: ${SQUARE_CASE}`]});
        rewrite(golden, SQUARE_TRACE, dropFirst('position'));
        assert.deepEqual(compareTrees(subset, golden).failures, [`differs: ${SQUARE_TRACE}`]);
    });
});

describe('the numeric vectors', () => {
    const WINDOW = 1024;
    const SQUARE_ROOT = 'constants/square_root_of_two.vectors';
    const HYPOTENUSE = 'hypotenuse/hostile.vectors';
    let upstream;
    let groups;
    let written;

    before(() => {
        upstream = loadUpstream(ROOT, readPinnedSources(ROOT, UPSTREAM_COMMIT));
        groups = gatherNumericGroups(upstream, WINDOW);
        written = emptyDirectory('numeric');
        writeNumeric(groups, join(written, NUMERIC_DIRECTORY));
    });

    const planted = plant => plantedCopy(written, 'numeric-plant', plant);

    const failuresOf = copy => proveNumeric(upstream, copy, WINDOW);
    const plantedFile = (path, change) => failuresOf(planted(directory =>
        rewrite(directory, `${NUMERIC_DIRECTORY}/${path}`, change)));

    it('proves the unplanted vectors, and gives the same groups for any window', () => {
        assert.deepEqual(failuresOf(written), []);
        assert.deepEqual(gatherNumericGroups(upstream, 4 * WINDOW), groups);
    });

    it('fails on a changed result, a dropped vector and a changed index', () => {
        const changed = plantedFile(HYPOTENUSE, text => text.replace(/^(vector 40 .*) = .*$/m, '$1 = 7'));
        assert.ok(changed.some(failure => /^numeric\/hypotenuse\/hostile\.vectors: differs/.test(failure)));
        const dropped = plantedFile(HYPOTENUSE, text => text.replace('vectors 1521', 'vectors 1520'));
        assert.ok(dropped.some(failure => failure.startsWith('numeric/hypotenuse/hostile.vectors: ')));
        const indexed = plantedFile('index.txt',
            text => text.replace(/^files (\d+)$/m, (_line, count) => `files ${count - 1}`));
        assert.deepEqual(indexed, ['numeric/index.txt: differs from the live gather']);
    });

    it('decodes each double, and compares it by its bits and not by its spelling', () => {
        const EPSILON = 'constants/double_epsilon.vectors';
        const respelled = plantedFile(EPSILON, text => text.replace('2.220446049250313e-16', '2.2204460492503130e-16'));
        assert.deepEqual(respelled, []);
        const changed = plantedFile(EPSILON, text => text.replace('2.220446049250313e-16', '2.220446049250314e-16'));
        assert.deepEqual(changed, ['numeric/constants/double_epsilon.vectors: differs from the live gather']);
    });

    it('holds the group counts of decision 31', () => {
        const counts = new Map(groups.map(({primitive, group, vectors}) => [`${primitive}/${group}`, vectors.length]));
        const expected = {
            'hypotenuse/hostile': 1521, 'hypotenuse/boundary': 64, 'hypotenuse/fusion': 64, 'hypotenuse/random': 256,
            'nearest_exponent/thresholds': 4092, 'nearest_exponent/binade_ends': 4092, 'power_of_two/powers': 2045,
            'sort_stably/short_answers': 67011, 'sort_stably/keys': 68,
        };
        for (const [file, count] of Object.entries(expected)) assert.equal(counts.get(file), count, file);
    });

    it('detects a fused evaluation that differs, by exact arithmetic', () => {
        assert.equal(fusionDiffers([1 + 2 ** -27, 1 - 2 ** -27, -1, 1]), true);
        assert.equal(fusionDiffers([-1, 1, 1 + 2 ** -27, 1 - 2 ** -27]), true);
        assert.equal(fusionDiffers([1, 2, 3, 4]), false);
    });

    it('rounds a fused sum once where its products are subnormal or underflow', () => {
        // 2^-1075 + 2^-1074 is one and a half of the least subnormal, whose tie goes to two of them.
        assert.equal(fusedMultiplyAdd(2 ** -537, 2 ** -538, 2 ** -1074), 2 ** -1073);
        assert.equal(fusedMultiplyAdd(2 ** -540, 2 ** -540, 0), 0);
        assert.equal(fusedMultiplyAdd(-(2 ** -540), 2 ** -540, 0), -0);
        assert.equal(fusionDiffers([2 ** -537, 2 ** -538, 2 ** -537, 2 ** -537]), true);
        assert.equal(fusionDiffers([2 ** -600, 2 ** -600, 2 ** -600, 2 ** -600]), false);
    });

    it('fails on a missing file and a surplus file', () => {
        const missing = failuresOf(planted(directory => rmSync(join(directory, NUMERIC_DIRECTORY, SQUARE_ROOT))));
        assert.ok(missing.includes('missing: numeric/constants/square_root_of_two.vectors'));
        const surplus = failuresOf(planted(directory =>
            writeUnder(directory, `${NUMERIC_DIRECTORY}/cross/planted.vectors`, 'planted\n')));
        assert.deepEqual(surplus, ['surplus: numeric/cross/planted.vectors']);
    });

    it('compares equal as a tree with its own copy', () => {
        assert.deepEqual(compareTrees(written, planted(() => {}), NO_GOLDENS), {failures: [], reports: []});
    });

    const SAMPLE = formatVectors({
        primitive: 'cross',
        group: 'sample',
        vectors: [{inputs: ['1', '0'], results: ['0']}, {inputs: ['0', '1'], results: ['0']}],
    });
    const CUTS = {
        'an unknown record': [
            text => text.replace('end\n', 'colour red\nend\n'), /expected 'end', found 'colour red'/],
        'an unknown format number': [
            text => text.replace('skeleton_numeric 1', 'skeleton_numeric 2'), /'2' where '1' belongs/],
        'a missing result': [text => text.replace('vector 1 0 1 = 0', 'vector 1 0 1 ='), /a missing value/],
        'no equals sign': [text => text.replace('vector 1 0 1 = 0', 'vector 1 0 1 0'), /not one '='/],
        'two equals signs': [text => text.replace('vector 1 0 1 = 0', 'vector 1 0 1 = = 0'), /not one '='/],
        'a spelling that is no value': [
            text => text.replace('vector 1 0 1 = 0', 'vector 1 0 1 = 0x1'), /not a value: '0x1'/],
        'a vector out of order': [text => text.replace('vector 1 ', 'vector 2 '), /'2' where '1' belongs/],
        'a missing vector': [text => text.replace('vector 1 0 1 = 0\n', ''), /expected 'vector', found 'end'/],
        'a file without end': [text => text.replace('end\n', ''), /expected 'end', found 'the end'/],
        'a record after end': [text => `${text}end\n`, /a record after 'end'/],
    };
    for (const [what, [cut, refusal]] of Object.entries(CUTS)) {
        it(`refuses ${what}`, () => {
            const text = cut(SAMPLE);
            assert.notEqual(text, SAMPLE);
            assert.throws(() => parseVectors(text), refusal);
        });
    }

    it('reads with LF or CRLF, and a constant with no input', () => {
        const constant = {primitive: 'constants', group: 'one', vectors: [{inputs: [], results: ['1']}]};
        assert.deepEqual(parseVectors(formatVectors(constant)), constant);
        assert.deepEqual(parseVectors(formatVectors(constant).replaceAll('\n', '\r\n')), constant);
    });

    /** An upstream whose instance under coverage has `plant` in place of its functions. */
    const observing = plant => ({...upstream, freshNumeric: () => ({...upstream.freshNumeric(), ...plant})});

    it('fails the gather where a branch has no vector', () => {
        const never = observing({isEndpointTouch: () => false});
        assert.throws(() => gatherNumericGroups(never, WINDOW), /is_endpoint_touch: no vector for the answer 1/);
    });

    it('fails the gather where upstream is not seen to run a function', () => {
        const unseen = observing({lateralOffset: () => 0});
        assert.throws(() => gatherNumericGroups(unseen, WINDOW), /lateral_offset: no vector for .*lateralOffset/);
    });

    it('fails the gather on an unrun block of a function that was compiled and called before it', () => {
        const module = 'packages/core/src/straight-skeleton/intersection-edges.ts';
        const sources = new Map(readPinnedSources(ROOT, UPSTREAM_COMMIT));
        const line = 'const basisLength = sizeOfVector(basisVector);';
        const planted = sources.get(module).replace(line, `${line}\n    if (basisLength < 0) return 0;`);
        assert.notEqual(planted, sources.get(module), 'the plant changed nothing');
        const branching = loadUpstream(ROOT, sources.set(module, planted));
        branching.numeric.lateralOffset({x: 1, y: 0}, {x: 0, y: 1});
        assert.throws(() => gatherNumericGroups(branching, WINDOW),
            /lateral_offset: no vector for .*blocks of lateralOffset never run/);
    });

    it('fails the sort where the encodings of an answer matrix give no one order', () => {
        const original = Array.prototype.toSorted;
        Array.prototype.toSorted = function toSorted(compare) {
            const order = original.call(this, compare);
            return this.length > 1 && Object.is(compare(1, 0), NaN) ? order.reverse() : order;
        };
        try {
            assert.throws(() => sortGroups(), /no one order/);
        } finally {
            Array.prototype.toSorted = original;
        }
    });

    it('fails where a threshold is not decision 16\'s', () => {
        const log2 = Math.log2;
        Math.log2 = value => log2(value) + (value === Math.SQRT2 ? 1 : 0);
        try {
            assert.throws(() => gatherNumericGroups(upstream, WINDOW), /binade/);
        } finally {
            Math.log2 = log2;
        }
    });
});


describe('the boundary data', () => {
    const TRIANGLE = 'canonicalisation/triangle';
    const SQUARE_SIDE = 'extent/side_2_pow_1022';
    let upstream;
    let gathered;
    let written;

    before(() => {
        upstream = loadUpstream(ROOT, readPinnedSources(ROOT, UPSTREAM_COMMIT));
        gathered = gatherBoundary(upstream);
        written = emptyDirectory('boundary');
        writeBoundary(gathered, join(written, BOUNDARY_DIRECTORY));
    });

    const planted = plant => plantedCopy(written, 'boundary-plant', plant);
    const failuresOf = copy => proveBoundary(upstream, copy);
    const plantedFile = (path, change) => failuresOf(planted(directory =>
        rewrite(directory, `${BOUNDARY_DIRECTORY}/${path}`, change)));
    const recordNamed = id => gathered.records.find(({item}) => boundaryId(item) === id);
    const fileOf = id => boundaryPath(recordNamed(id).item);
    const writtenText = path => readFileSync(join(written, BOUNDARY_DIRECTORY, path), 'utf8');
    const without = keep => gathered.records.filter(keep);
    const replacing = (id, change) =>
        gathered.records.map(record => boundaryId(record.item) === id ? change(record) : record);

    it('proves the unplanted data', () => {
        assert.deepEqual(failuresOf(written), []);
    });

    it('classes the 13 diagnostic kinds as decision 46 does', () => {
        const informational = gathered.index.blocking.filter(({blocking}) => !blocking).map(({kind}) => kind);
        assert.deepEqual(informational, ['winding-normalised', 'vertices-canonicalised', 'coaxial-completion',
            'causality-violation', 'holed-unculled-self-loop']);
        assert.equal(gathered.index.blocking.length, 13);
    });

    it('fails on a changed result, a missing file, a surplus file and a changed index', () => {
        const changed = plantedFile(fileOf(SQUARE_SIDE),
            text => text.replace(/^unit_vertex 0 .*$/m, 'unit_vertex 0 7 7'));
        assert.ok(changed.includes(`boundary/${fileOf(SQUARE_SIDE)}: differs from the live gather`));
        const missing = failuresOf(planted(directory =>
            rmSync(join(directory, BOUNDARY_DIRECTORY, fileOf(SQUARE_SIDE)))));
        assert.ok(missing.includes(`missing: boundary/${fileOf(SQUARE_SIDE)}`));
        const surplus = failuresOf(planted(directory =>
            writeUnder(directory, `${BOUNDARY_DIRECTORY}/extent/planted.boundary`, 'planted\n')));
        assert.ok(surplus.includes('surplus: boundary/extent/planted.boundary'));
        const indexed = plantedFile('index.txt',
            text => text.replace(/^cases (\d+)$/m, (_line, count) => `cases ${count - 1}`));
        assert.ok(indexed.some(failure => failure.startsWith('boundary/index.txt: ')));
    });

    describe('the coverage of decision 56', () => {
        const fails = (records, pattern) => assert.throws(() => assertBoundaryCoverage(records), pattern);
        const reversedHole = ({outcome}) => 'prepared' in outcome
            && outcome.prepared.loopMaps.some(({reversed}, k) => reversed && k > 0);
        const sees = fact => ({observed}) => !observed.includes(fact);

        it('fails where a fact has no case', () => {
            fails(without(({outcome}) => outcome.refusal?.kind !== 'weight-ratio'), /no refusal weight-ratio none/);
            fails(without(({item}) => item.family !== 'extent'),
                /issue_half_side_4_4e307 is not refused as extent-out/);
            fails(without(sees('contact')), /never seen to give contact/);
            fails(without(sees(PINNED_UNDER_FLOOR)), /never seen to give pinned-under-floor/);
            fails(without(sees(AS_GIVEN_DEGENERATE_HOLE)), /never seen to give as-given-degenerate-hole/);
            fails(without(record => !reversedHole(record)), /no hole is reversed/);
            fails(without(({item}) => item.name !== 'staircase_above_the_floor'), /does not keep every vertex/);
        });

        it('fails where an extent row is not what its name says, whatever the flag', () => {
            const preparedFlagged = replacing('extent/side_first_flagged',
                record => ({...record, outcome: recordNamed('extent/side_below_first_flagged').outcome}));
            fails(preparedFlagged, /side_first_flagged is not refused as extent-out-of-range/);
            const flaggedCeiling = replacing('extent/side_2_pow_1022', record => ({...record, flagged: true}));
            fails(flaggedCeiling, /side_2_pow_1022 is not prepared with degenerate_extent clear/);
        });

        it('fails where the rows either side of a threshold do not differ as the bisection says', () => {
            const outcomeOf = id => recordNamed(id).outcome;
            const turnedBack = replacing('weight_door/turn_bar_below_1',
                record => ({...record, outcome: outcomeOf('weight_door/turn_bar_at')}));
            fails(turnedBack, /turn_bar_below_2, turn_bar_below_1, turn_bar_at: not alike/);
            const ratioAlike = replacing('weight_door/ratio_floor_default_above',
                record => ({...record, outcome: outcomeOf('weight_door/ratio_floor_default_below')}));
            fails(ratioAlike, /ratio_floor_default_below, ratio_floor_default_above: the rows do not differ/);
        });
    });

    it('fails where the solve disagrees with the boundary', () => {
        const solving = solve => ({...upstream, core: {...upstream.core, solveSkeleton: solve}});
        const refusing = solving(() => {
            throw new upstream.core.SkeletonInputRefusal('weight-count', 'planted');
        });
        const ratio = recordNamed('weight_door/ratio_floor_default_above').item;
        assert.throws(() => recordBoundaryCase(refusing, ratio), /refuse differently/);
        const weighing = solving((vertices, options) =>
            ({...upstream.core.solveSkeleton(vertices, options), weights: [7]}));
        assert.throws(() => recordBoundaryCase(weighing, recordNamed(TRIANGLE).item), /the solve has other weights/);
        const merged = solving((vertices, options) =>
            ({...upstream.core.solveSkeleton(vertices, options), loopMaps: null}));
        assert.throws(() => recordBoundaryCase(merged, recordNamed(TRIANGLE).item),
            /no loop maps but the outline does not cross/);
    });

    it('fails the gather where the roster is not decision 55\'s 93 cases', () => {
        const {fixtures} = upstream;
        const short = {...upstream, fixtures: {...fixtures, FULL_CORPUS: fixtures.FULL_CORPUS.slice(1)}};
        assert.throws(() => gatherBoundaryCases(short), /the roster holds 92 cases and 21 holed, not 93 and 21/);
    });

    describe('what upstream is asked and seen to do', () => {
        const watched = () => [upstream.loops.findLoopConflict, upstream.loops.isDegenerateHole,
            upstream.canonicalisation.canonicalisePolygon];
        const holed = () => recordNamed('loop_conflicts/contact_outline_hole').item;
        const preparing = prepare => ({...upstream, boundary: {...upstream.boundary, prepareBoundary: prepare}});

        it('puts back what it watched, after an answer and after a failure', () => {
            const before = watched();
            prepareRaw(upstream, holed());
            assert.deepEqual(watched(), before);
            const failing = preparing(() => {
                throw new Error('planted');
            });
            assert.throws(() => prepareRaw(failing, holed()), /planted/);
            assert.deepEqual(watched(), before);
        });

        it('fails where the boundary changes its input, whether it answers or refuses', () => {
            const mutating = refuses => preparing(request => {
                request.vertices.push({x: 0, y: 0});
                if (refuses) throw new upstream.core.SkeletonInputRefusal('weight-count', 'planted');
                return upstream.boundary.prepareBoundary(request, []);
            });
            assert.throws(() => prepareRaw(mutating(false), holed()), /mutated its input/);
            assert.throws(() => prepareRaw(mutating(true), holed()), /mutated its input/);
        });

        it('fails where a probe of the extent is refused', () => {
            assert.throws(() => setsDegenerateExtent(upstream, {vertices: [], options: {}}),
                /upstream refuses a probe: too-few-vertices/);
        });
    });

    /** A case's loops in the one unit space that upstream normalises them to. */
    function unitLoopsOf(id) {
        const {vertices, options} = recordNamed(id).item;
        const loops = [vertices, ...(options.holes ?? []).map(hole => hole.vertices)];
        const normalisation = upstream.numeric.makeSkeletonNormalisation(loops.flat());
        return loops.map(loop => upstream.numeric.normalisePolygon(loop, normalisation));
    }
    const PLACES = ['below_1', 'at', 'above_1'];

    it('holds a turn sine at the bar and one ulp either side', () => {
        const {makeBasis, crossProduct, minWeightTurnSine} = upstream.numeric;
        const sines = PLACES.map(place => {
            const [, hole] = unitLoopsOf(`weight_door/turn_bar_${place}`);
            return Math.abs(crossProduct(makeBasis(hole[0], hole[1]), makeBasis(hole.at(-1), hole[0])));
        });
        assert.deepEqual(sines, around(minWeightTurnSine(upstream.core.SKELETON_NOISE_FLOOR, 1)));
    });

    it('holds a near contact at the floor and one ulp either side', () => {
        const distances = PLACES.map(place => {
            const [outline] = unitLoopsOf(`outline_rules/near_contact_${place}`);
            return upstream.numeric.distanceToSegment(outline[9], outline[3], outline[4]);
        });
        assert.deepEqual(distances, around(upstream.core.SKELETON_NOISE_FLOOR));
    });

    it('removes the lower of two vertices whose deviations are the same', () => {
        const [unit] = unitLoopsOf('canonicalisation/equal_deviations');
        const deviationOf = i => upstream.numeric.distanceToSupportingLine(unit[i], unit[i - 1], unit[i + 1]);
        assert.equal(deviationOf(2), deviationOf(3));
        assert.deepEqual(recordNamed('canonicalisation/equal_deviations').forSolve.indexRemap, [0, 1, -1, 2, 3, 4]);
    });

    it('finds the least double that holds on the bit patterns, and refuses ends that do not switch', () => {
        const bar = 1 + 2 ** -40;
        assert.equal(leastHolding(1, 2, value => value >= bar), bar);
        assert.throws(() => leastHolding(1, 2, () => false), /no switch/);
        assert.throws(() => leastHolding(1, 2, () => true), /no switch/);
        assert.deepEqual(aroundTwoBelow(1), [1 - 2 ** -52, 1 - 2 ** -53, 1, 1 + 2 ** -52]);
    });

    it('reverses weights as the loop map does: edge j takes edge m - 2 - j', () => {
        assert.deepEqual(reversedWeights([1, 2, 3, 4]), [3, 2, 1, 4]);
    });

    const CUTS = {
        'an unknown record': [
            text => text.replace('end\n', 'colour red\nend\n'), /expected 'end', found 'colour red'/],
        'an unknown format number': [
            text => text.replace('skeleton_boundary 1', 'skeleton_boundary 2'), /'2' where '1' belongs/],
        'an unknown outcome': [text => text.replace('outcome prepared', 'outcome solved'), /no outcome 'solved'/],
        'an unknown outline predicate': [
            text => text.replace(/^outline .*$/m, 'outline 1 round'), /no outline predicate 'round'/],
        'an unknown for_solve word': [
            text => text.replace('for_solve solved', 'for_solve prepared'), /no for_solve 'prepared'/],
        'a for_solve count that is short': [
            text => text.replace(/^for_solve solved 3/m, 'for_solve solved 2'),
            /expected 'for_solve_remap', found 'for_solve_vertex 2 /],
        'a missing unit vertex': [
            text => text.replace(/^unit_vertex 2 .*\n/m, ''), /expected 'unit_vertex', found 'exterior_weights /],
        'a missing outline': [text => text.replace(/^outline .*\n/m, ''), /expected 'outline', found 'for_solve /],
        'a missing for_solve': [
            text => text.replace(/^for_solve[^]*(?=^end$)/m, ''), /expected 'for_solve', found 'end'/],
        'a file without end': [text => text.replace('end\n', ''), /expected 'end', found 'the end'/],
        'a record after end': [text => `${text}end\n`, /a record after 'end'/],
    };
    for (const [what, [cut, refusal]] of Object.entries(CUTS)) {
        it(`refuses ${what}`, () => {
            const text = writtenText(fileOf(TRIANGLE));
            assert.notEqual(cut(text), text);
            assert.throws(() => parseBoundaryCase(cut(text)), refusal);
        });
    }

    it('refuses the records of a single loop in a holed case', () => {
        const text = writtenText(fileOf('winding/outline_cw_hole_a_cw_hole_b_cw_normalise'));
        for (const line of ['outline 0', 'for_solve solved 0 0 0 0 0']) {
            const carrying = text.replace(/^end$/m, `${line}\nend`);
            assert.notEqual(carrying, text);
            assert.throws(() => parseBoundaryCase(carrying), /expected 'end', found '(outline|for_solve) /);
        }
    });

    const INDEX_CUTS = {
        'an unknown outline predicate': [
            text => text.replace(/^cases /m, 'corpus_outline single square 1 round\ncases '),
            /no outline predicate 'round'/],
        'a corpus outline of no predicate': [
            text => text.replace(/^cases /m, 'corpus_outline single square 0\ncases '), /holds no predicate/],
        'a missing blocking line': [
            dropFirst('blocking'), /'vertices_canonicalised' where 'winding_normalised' belongs/],
        'a kind that is none of the 13': [
            text => text.replace('blocking step_failure ', 'blocking step_fail '),
            /'step_fail' where 'step_failure' belongs/],
        'no last blocking line': [
            text => text.replace(/^blocking holed_unculled_self_loop .*\n/m, ''), /expected 'blocking', found /],
    };
    for (const [what, [cut, refusal]] of Object.entries(INDEX_CUTS)) {
        it(`refuses an index with ${what}`, () => {
            const text = writtenText('index.txt');
            assert.notEqual(cut(text), text);
            assert.throws(() => parseBoundaryIndex(cut(text)), refusal);
        });
    }

    it('reads with LF or CRLF, and writes again what it read', () => {
        const text = writtenText(fileOf(TRIANGLE));
        const read = parseBoundaryCase(text);
        assert.deepEqual(parseBoundaryCase(text.replaceAll('\n', '\r\n')), read);
        const {vertices, options, outcome, forSolve} = read;
        assert.equal(formatBoundaryCase({item: {vertices, options}, outcome, forSolve}), text);
    });
});
